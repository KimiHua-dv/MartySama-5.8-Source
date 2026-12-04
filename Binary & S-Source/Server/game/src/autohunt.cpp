#include "stdafx.h"
//auto_hunt: authoritative target selection, movement, skills, and item cycle.
#include "autohunt.h"

#include "char.h"
#include "config.h"

#include "battle.h"
#include "char_manager.h"
#include "sectree.h"
#include "utils.h"
#include "desc.h"
#include "skill.h"
#include "item.h"
#include "unique_item.h"
#include "blend_item.h"
#include "db.h"
#include "cmd.h"

static const long AUTO_HUNT_SEARCH_RANGE = 3000;
static const long AUTO_HUNT_ATTACK_RANGE = 300;
static const int AUTO_HUNT_MIN_FOCUS_RANGE_METERS = 3;
static const int AUTO_HUNT_MAX_FOCUS_RANGE_METERS = 30;
static const long AUTO_HUNT_UNITS_PER_METER = 100;
static const DWORD AUTO_HUNT_DRAGON_BUFF_SKILLS[3] = {
	SKILL_HOSIN, SKILL_REFLECT, SKILL_GICHEON
};

static bool IsDragonShaman(LPCHARACTER character)
{
	return character && character->GetJob() == JOB_SHAMAN &&
		character->GetSkillGroup() == 1;
}

//auto_hunt: include self-only skills that apply an affect (for example Sword
//Aura); this source's skill_proto does not mark every persistent buff as toggle.
static bool IsAutoHuntBuffSkill(const CSkillProto* skill)
{
	if (!skill)
		return false;

	if (IS_SET(skill->dwFlag, SKILL_FLAG_TOGGLE))
		return true;

	return IS_SET(skill->dwFlag, SKILL_FLAG_SELFONLY) &&
		(skill->dwAffectFlag != 0 || skill->dwAffectFlag2 != 0);
}

static bool IsAutoHuntSupportedSkill(const CSkillProto* skill)
{
	return skill && (IS_SET(skill->dwFlag, SKILL_FLAG_ATTACK) ||
		IsAutoHuntBuffSkill(skill));
}

static bool IsNativeAutoRecoveryItem(DWORD vnum)
{
	switch (vnum)
	{
		case ITEM_AUTO_HP_RECOVERY_S:
		case ITEM_AUTO_HP_RECOVERY_M:
		case ITEM_AUTO_HP_RECOVERY_L:
		case ITEM_AUTO_HP_RECOVERY_X:
		case ITEM_AUTO_SP_RECOVERY_S:
		case ITEM_AUTO_SP_RECOVERY_M:
		case ITEM_AUTO_SP_RECOVERY_L:
		case ITEM_AUTO_SP_RECOVERY_X:
		case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_XS:
		case REWARD_BOX_ITEM_AUTO_SP_RECOVERY_S:
		case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_XS:
		case REWARD_BOX_ITEM_AUTO_HP_RECOVERY_S:
		case FUCKING_BRAZIL_ITEM_AUTO_SP_RECOVERY_S:
		case FUCKING_BRAZIL_ITEM_AUTO_HP_RECOVERY_S:
			return true;
	}
	return false;
}

static bool IsAutoHuntItem(LPITEM item)
{
	if (!item || IsNativeAutoRecoveryItem(item->GetVnum()))
		return false;
	if (item->GetType() == ITEM_BLEND)
		return Blend_Item_find(item->GetVnum()) &&
			item->GetSocket(0) >= 0 && item->GetSocket(0) < MAX_APPLY_NUM;

	if (item->GetType() == ITEM_USE)
	{
		switch (item->GetSubType())
		{
			case USE_POTION:
			case USE_POTION_NODELAY:
			case USE_POTION_CONTINUE:
			case USE_ABILITY_UP:
			case USE_AFFECT:
			case USE_SPECIAL:
				return true;
		}
	}
	else if (item->GetType() == ITEM_UNIQUE)
	{
		return item->GetSubType() == USE_ABILITY_UP ||
			item->GetSubType() == USE_SPECIAL;
	}

	return false;
}

static bool IsAutoHuntHealthPotion(LPITEM item)
{
	return item && item->GetType() == ITEM_USE &&
		(item->GetSubType() == USE_POTION ||
		 item->GetSubType() == USE_POTION_NODELAY);
}

static DWORD GetAutoHuntItemDefaultValue(LPITEM item)
{
	if (!item || IsAutoHuntHealthPotion(item))
		return 50;
	//auto_hunt: courage cape is repeatable; its slot value is the use interval.
	if (item->GetVnum() == UNIQUE_ITEM_CAPE_OF_COURAGE)
		return 5;

	long seconds = 1;
	if (item->GetType() == ITEM_BLEND)
		seconds = item->GetSocket(2);
	else if (item->GetSubType() == USE_ABILITY_UP)
		seconds = item->GetValue(1);
	else if (item->GetSubType() == USE_POTION_CONTINUE)
		seconds = item->GetValue(2);
	else if (item->GetSubType() == USE_AFFECT)
		seconds = item->GetValue(3);

	return static_cast<DWORD>(MAX(1, MIN(3600, seconds)));
}

static bool HasAutoHuntItemAffect(LPCHARACTER owner, LPITEM item)
{
	if (!owner || !item)
		return false;
	if (item->GetType() == ITEM_BLEND)
	{
		const long apply = item->GetSocket(0);
		return apply >= 0 && apply < MAX_APPLY_NUM &&
			(owner->FindAffect(AFFECT_BLEND,
				aApplyInfo[apply].bPointType) != NULL ||
			 owner->FindAffect(AFFECT_EXP_BONUS_EURO_FREE,
				POINT_RESIST_MAGIC) != NULL);
	}

	const long apply = item->GetValue(0);
	if (item->GetSubType() == USE_ABILITY_UP &&
		apply >= 0 && apply < MAX_APPLY_NUM)
	{
		const DWORD affectType = item->GetType() == ITEM_UNIQUE
			? AFFECT_UNIQUE_ABILITY : AFFECT_EXP_BONUS_EURO_FREE;
		return owner->FindAffect(affectType,
			aApplyInfo[apply].bPointType) != NULL;
	}

	if (item->GetSubType() == USE_AFFECT)
	{
		const long applyIndex = item->GetValue(1);
		if (applyIndex >= 0 && applyIndex < MAX_APPLY_NUM)
			return owner->FindAffect(item->GetValue(0),
				aApplyInfo[applyIndex].bPointType) != NULL;
	}

	if (item->GetSubType() == USE_POTION_CONTINUE)
	{
		if (item->GetValue(0) != 0)
			return owner->FindAffect(AFFECT_HP_RECOVER_CONTINUE) != NULL;
		if (item->GetValue(1) != 0)
			return owner->FindAffect(AFFECT_SP_RECOVER_CONTINUE) != NULL;
	}

	return false;
}

static bool NeedsAutoHuntItem(LPCHARACTER owner, LPITEM item,
	bool alreadyUsed, DWORD value)
{
	const bool repeatableCourageCape = item &&
		item->GetVnum() == UNIQUE_ITEM_CAPE_OF_COURAGE;
	if (!owner || !item || (alreadyUsed && !repeatableCourageCape) ||
		HasAutoHuntItemAffect(owner, item))
		return false;
	if (item->GetType() == ITEM_BLEND)
		return true;

	if (IsAutoHuntHealthPotion(item))
	{
		return (item->GetValue(0) != 0 &&
			owner->GetHP() * 100 <= owner->GetMaxHP() * value) ||
			(item->GetValue(1) != 0 &&
			owner->GetSP() * 100 <= owner->GetMaxSP() * value) ||
			(item->GetSubType() == USE_POTION_NODELAY &&
			 item->GetValue(3) != 0 &&
			 owner->GetHP() * 100 <= owner->GetMaxHP() * value) ||
			(item->GetSubType() == USE_POTION_NODELAY &&
			 item->GetValue(4) != 0 &&
			 owner->GetSP() * 100 <= owner->GetMaxSP() * value);
	}

	// Buffs and one-use survival items are only sent when their effect is absent.
	return item->GetSubType() == USE_ABILITY_UP ||
		item->GetSubType() == USE_AFFECT ||
		item->GetSubType() == USE_POTION_CONTINUE ||
		item->GetSubType() == USE_SPECIAL;
}

static void SendAutoHuntAction(LPCHARACTER owner, DWORD targetVID,
		WORD action = AUTO_HUNT_ACTION_TARGET, DWORD skillVnum = 0,
		WORD itemCell = 0)
{
	if (!owner || !owner->GetDesc())
		return;

	TPacketGCAutoHuntAttack packet = {};
	packet.bHeader = HEADER_GC_AUTO_HUNT_ATTACK;
	packet.wAction = action;
	packet.dwTargetVID = targetVID;
	packet.dwSkillVnum = skillVnum;
	packet.wItemCell = itemCell;

	owner->GetDesc()->Packet(&packet, sizeof(packet));
}

EVENTINFO(auto_hunt_event_info)
{
	DynamicCharacterPtr character;
};

struct AutoHuntTargetFinder
{
	LPCHARACTER owner;
	bool levelFilterEnabled;
	bool metinsOnly;
	long searchRange;
	int minLevelOffset;
	int maxLevelOffset;
	DWORD targetVID;
	long distance;

	AutoHuntTargetFinder(LPCHARACTER ch, bool filterEnabled, bool onlyMetins,
		long targetSearchRange, int minOffset, int maxOffset)
		: owner(ch),
		  levelFilterEnabled(filterEnabled),
		  metinsOnly(onlyMetins),
		  searchRange(targetSearchRange),
		  minLevelOffset(minOffset),
		  maxLevelOffset(maxOffset),
		  targetVID(0),
		  distance(targetSearchRange + 1)
	{
	}

	void operator()(LPENTITY entity)
	{
		if (!entity || !entity->IsType(ENTITY_CHARACTER))
			return;

		LPCHARACTER candidate = static_cast<LPCHARACTER>(entity);

		if (candidate == owner ||
			(!candidate->IsMonster() && !candidate->IsStone()) ||
			(metinsOnly && !candidate->IsStone()) ||
			(levelFilterEnabled &&
			 (candidate->IsMonster() || candidate->IsStone()) &&
			 (candidate->GetLevel() < owner->GetLevel() + minLevelOffset ||
			  candidate->GetLevel() > owner->GetLevel() + maxLevelOffset)) ||
			candidate->IsDead() ||
			candidate->GetMapIndex() != owner->GetMapIndex() ||
			!battle_is_attackable(owner, candidate))
		{
			return;
		}

		const long candidateDistance = DISTANCE_APPROX(
			owner->GetX() - candidate->GetX(),
			owner->GetY() - candidate->GetY());

		if (candidateDistance > searchRange ||
			candidateDistance >= distance)
		{
			return;
		}

		distance = candidateDistance;
		targetVID = candidate->GetVID();
	}
};

EVENTFUNC(auto_hunt_event)
{
	auto_hunt_event_info* info =
		dynamic_cast<auto_hunt_event_info*>(event->info);

	if (!info)
	{
		sys_err("auto_hunt_event: Null event info");
		return 0;
	}

	LPCHARACTER ch = info->character;

	if (!ch)
		return 0;

	CAutoHunt* autoHunt = ch->GetAutoHunt();

	if (!autoHunt)
		return 0;

	return autoHunt->OnPulse();
}

CAutoHunt::CAutoHunt(CHARACTER* owner)
	: m_owner(),
	  m_event(NULL),
	  m_state(AUTO_HUNT_STOPPED),
	  m_targetVID(0),
	  m_manualTargetVID(0),
	  m_skillCount(0),
	  m_nextSkillIndex(0),
	  m_skillsEnabled(false),
	  m_dragonBuffMask(0),
	  m_dwCastingDragonBuff(0),
	  m_potionsEnabled(false),
	  m_dwNextActionTime(0),
	  m_levelFilterEnabled(false),
	  m_metinsOnly(false),
	  m_focusEnabled(false),
	  m_focusRangeMeters(AUTO_HUNT_MAX_FOCUS_RANGE_METERS),
	  m_minLevelOffset(-15),
	  m_maxLevelOffset(15),
	  m_autoReviveEnabled(false),
	  m_dwNextReviveAttemptTime(0),
	  m_currentProfile(0)
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	memset(m_dragonBuffNextUseTimes, 0, sizeof(m_dragonBuffNextUseTimes));
	for (BYTE i = 0; i < 12; ++i)
	{
		m_itemCells[i] = WORD(-1);
		m_itemValues[i] = 50;
	}
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
	memset(m_itemNextUseTimes, 0, sizeof(m_itemNextUseTimes));
	m_owner = owner;
}

CAutoHunt::~CAutoHunt()
{
	Stop();
	m_owner = NULL;
}

bool CAutoHunt::Start()
{
	LPCHARACTER owner = m_owner;

	if (!owner || !owner->IsPC() || !owner->GetDesc())
		return false;

	// Refresh account.premium whenever the player activates Auto Hunt.
	RefreshSubscription();

	if (m_event)
	{
		SaveConfiguration(true);
		return true;
	}

	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
	memset(m_itemNextUseTimes, 0, sizeof(m_itemNextUseTimes));
	memset(m_dragonBuffNextUseTimes, 0, sizeof(m_dragonBuffNextUseTimes));
	m_dwNextActionTime = 0;

	auto_hunt_event_info* info =
		AllocEventInfo<auto_hunt_event_info>();

	info->character = owner;
	m_state = AUTO_HUNT_SEARCHING;
	m_event = event_create(auto_hunt_event, info, PASSES_PER_SEC(1));

	if (!m_event)
	{
		m_state = AUTO_HUNT_STOPPED;
		return false;
	}

	SaveConfiguration(true);
	sys_log(0, "AUTO_HUNT start: %s premium=%d skills=%u skills_on=%d items_on=%d",
		owner->GetName(), HasActiveSubscription() ? 1 : 0, m_skillCount,
		m_skillsEnabled ? 1 : 0, m_potionsEnabled ? 1 : 0);
	return true;
}

bool CAutoHunt::ClearItemSlot(BYTE autoHuntSlot)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || autoHuntSlot >= 12)
		return false;

	m_itemCells[autoHuntSlot] = WORD(-1);
	m_itemValues[autoHuntSlot] = 50;
	m_itemUsed[autoHuntSlot] = false;
	m_itemPendingUntil[autoHuntSlot] = 0;
	m_itemNextUseTimes[autoHuntSlot] = 0;
	char profileFlag[64];
	snprintf(profileFlag, sizeof(profileFlag), "ah.p%u.i%u",
		static_cast<unsigned>(m_currentProfile),
		static_cast<unsigned>(autoHuntSlot));
	owner->SetQuestFlag(profileFlag, 0);
	snprintf(profileFlag, sizeof(profileFlag), "ah.p%u.v%u",
		static_cast<unsigned>(m_currentProfile),
		static_cast<unsigned>(autoHuntSlot));
	owner->SetQuestFlag(profileFlag, 50);
	SaveConfiguration(IsRunning());
	SendConfigurationToClient(IsRunning());
	return true;
}

bool CAutoHunt::SaveConfiguration(bool resumeOnLogin)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC())
		return false;

	owner->SetQuestFlag("auto_hunt.saved", 1);
	owner->SetQuestFlag("auto_hunt.resume", resumeOnLogin ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.skills_enabled", m_skillsEnabled ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.dragon_buffs", m_dragonBuffMask);
	owner->SetQuestFlag("auto_hunt.potions_enabled", m_potionsEnabled ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.level_filter", m_levelFilterEnabled ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.metins_only", m_metinsOnly ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.min_level", m_minLevelOffset);
	owner->SetQuestFlag("auto_hunt.max_level", m_maxLevelOffset);
	owner->SetQuestFlag("auto_hunt.focus", m_focusEnabled ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.focus_range", m_focusRangeMeters);
	owner->SetQuestFlag("auto_hunt.revive", m_autoReviveEnabled ? 1 : 0);
	owner->SetQuestFlag("auto_hunt.item_value_version", 3);

	char flagName[64];
	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "auto_hunt.skill.%u", i);
		owner->SetQuestFlag(flagName, i < m_skillCount ?
			static_cast<int>(m_skillVnums[i]) : 0);

		snprintf(flagName, sizeof(flagName),
			"auto_hunt.skill_cooldown.%u", i);
		owner->SetQuestFlag(flagName, i < m_skillCount ?
			static_cast<int>(m_skillCooldowns[i] / 1000) : 0);

		snprintf(flagName, sizeof(flagName), "auto_hunt.item.%u", i);
		owner->SetQuestFlag(flagName,
			m_itemCells[i] == WORD(-1) ? 0 : m_itemCells[i] + 1);
		snprintf(flagName, sizeof(flagName), "auto_hunt.item_value.%u", i);
		owner->SetQuestFlag(flagName, static_cast<int>(m_itemValues[i]));
	}

	sys_log(0, "AUTO_HUNT save: %s skills=%u skills_on=%d items_on=%d resume=%d",
		owner->GetName(), m_skillCount, m_skillsEnabled ? 1 : 0,
		m_potionsEnabled ? 1 : 0, resumeOnLogin ? 1 : 0);

	return true;
}

static void MakeAutoHuntProfileFlag(char* flagName, size_t flagNameSize,
	BYTE profileIndex, const char* suffix)
{
	snprintf(flagName, flagNameSize, "ah.p%u.%s",
		static_cast<unsigned>(profileIndex), suffix);
}

static int AutoHuntHexValue(char value)
{
	if (value >= '0' && value <= '9')
		return value - '0';
	if (value >= 'a' && value <= 'f')
		return value - 'a' + 10;
	if (value >= 'A' && value <= 'F')
		return value - 'A' + 10;
	return -1;
}

bool CAutoHunt::SaveProfile(BYTE profileIndex, const char* profileNameHex)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || !owner->GetDesc() ||
		profileIndex >= AUTO_HUNT_PROFILE_COUNT || IsRunning() ||
		!profileNameHex)
		return false;

	const size_t nameHexLength = strlen(profileNameHex);
	if (nameHexLength == 0 || nameHexLength > AUTO_HUNT_PROFILE_NAME_BYTES * 2 ||
		(nameHexLength & 1) != 0)
		return false;
	for (size_t i = 0; i < nameHexLength; i += 2)
	{
		const int high = AutoHuntHexValue(profileNameHex[i]);
		const int low = AutoHuntHexValue(profileNameHex[i + 1]);
		const int byteValue = high * 16 + low;
		if (high < 0 || low < 0 || byteValue < 32 || byteValue == 127)
			return false;
	}

	if (!SaveConfiguration(false))
		return false;

	m_currentProfile = profileIndex;
	owner->SetQuestFlag("ah.current", m_currentProfile);

	char flagName[96];
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"skills_enabled");
	owner->SetQuestFlag(flagName, m_skillsEnabled ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"potions_enabled");
	owner->SetQuestFlag(flagName, m_potionsEnabled ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"level_filter");
	owner->SetQuestFlag(flagName, m_levelFilterEnabled ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"metins_only");
	owner->SetQuestFlag(flagName, m_metinsOnly ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"min_level");
	owner->SetQuestFlag(flagName, m_minLevelOffset);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"max_level");
	owner->SetQuestFlag(flagName, m_maxLevelOffset);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"focus");
	owner->SetQuestFlag(flagName, m_focusEnabled ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"focus_range");
	owner->SetQuestFlag(flagName, m_focusRangeMeters);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"revive");
	owner->SetQuestFlag(flagName, m_autoReviveEnabled ? 1 : 0);
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"dragon_buffs");
	owner->SetQuestFlag(flagName, m_dragonBuffMask);

	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "ah.p%u.s%u", profileIndex, i);
		owner->SetQuestFlag(flagName,
			i < m_skillCount ? static_cast<int>(m_skillVnums[i]) : 0);

		snprintf(flagName, sizeof(flagName), "ah.p%u.c%u", profileIndex, i);
		owner->SetQuestFlag(flagName, i < m_skillCount
			? static_cast<int>(m_skillCooldowns[i] / 1000) : 0);

		snprintf(flagName, sizeof(flagName), "ah.p%u.i%u", profileIndex, i);
		owner->SetQuestFlag(flagName,
			m_itemCells[i] == WORD(-1) ? 0 : m_itemCells[i] + 1);
		snprintf(flagName, sizeof(flagName), "ah.p%u.v%u", profileIndex, i);
		owner->SetQuestFlag(flagName, static_cast<int>(m_itemValues[i]));
	}
	snprintf(flagName, sizeof(flagName), "ah.p%u.vver", profileIndex);
	owner->SetQuestFlag(flagName, 3);

	snprintf(flagName, sizeof(flagName), "ah.p%u.nl", profileIndex);
	owner->SetQuestFlag(flagName, static_cast<int>(nameHexLength / 2));
	for (BYTE i = 0; i < AUTO_HUNT_PROFILE_NAME_BYTES; ++i)
	{
		int byteValue = 0;
		if (i < nameHexLength / 2)
			byteValue = AutoHuntHexValue(profileNameHex[i * 2]) * 16 +
				AutoHuntHexValue(profileNameHex[i * 2 + 1]);
		snprintf(flagName, sizeof(flagName), "ah.p%u.n%u", profileIndex, i);
		owner->SetQuestFlag(flagName, byteValue);
	}
	snprintf(flagName, sizeof(flagName), "ah.p%u.saved", profileIndex);
	owner->SetQuestFlag(flagName, 1);

	sys_log(0, "AUTO_HUNT profile saved: %s profile=%u skills=%u items_on=%d",
		owner->GetName(), profileIndex + 1, m_skillCount,
		m_potionsEnabled ? 1 : 0);
	SendProfileListToClient();
	return true;
}

bool CAutoHunt::LoadProfile(BYTE profileIndex)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || !owner->GetDesc() ||
		profileIndex >= AUTO_HUNT_PROFILE_COUNT || IsRunning())
		return false;

	char flagName[96];
	snprintf(flagName, sizeof(flagName), "ah.p%u.saved", profileIndex);
	if (!owner->GetQuestFlag(flagName))
		return false;

	int value;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"skills_enabled");
	m_skillsEnabled = owner->GetQuestFlag(flagName) != 0;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"dragon_buffs");
	m_dragonBuffMask = IsDragonShaman(owner)
		? 0 : static_cast<BYTE>(owner->GetQuestFlag(flagName) & 7);
	memset(m_dragonBuffNextUseTimes, 0, sizeof(m_dragonBuffNextUseTimes));
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"potions_enabled");
	m_potionsEnabled = owner->GetQuestFlag(flagName) != 0;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"level_filter");
	m_levelFilterEnabled = owner->GetQuestFlag(flagName) != 0;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"metins_only");
	m_metinsOnly = owner->GetQuestFlag(flagName) != 0;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"min_level");
	m_minLevelOffset = MAX(-100, MIN(0, owner->GetQuestFlag(flagName)));
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"max_level");
	m_maxLevelOffset = MAX(0, MIN(100, owner->GetQuestFlag(flagName)));
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"focus");
	m_focusEnabled = owner->GetQuestFlag(flagName) != 0;
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"focus_range");
	m_focusRangeMeters = MAX(AUTO_HUNT_MIN_FOCUS_RANGE_METERS,
		MIN(AUTO_HUNT_MAX_FOCUS_RANGE_METERS,
			owner->GetQuestFlag(flagName)));
	MakeAutoHuntProfileFlag(flagName, sizeof(flagName), profileIndex,
		"revive");
	m_autoReviveEnabled = owner->GetQuestFlag(flagName) != 0 &&
		HasActiveSubscription();
	snprintf(flagName, sizeof(flagName), "ah.p%u.vver", profileIndex);
	const int profileItemValueVersion = owner->GetQuestFlag(flagName);

	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	m_skillCount = 0;
	m_nextSkillIndex = 0;
	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "ah.p%u.s%u", profileIndex, i);
		const int storedSkill = owner->GetQuestFlag(flagName);
		if (storedSkill <= 0 || storedSkill >= SKILL_MAX_NUM ||
			!owner->CanUseSkill(storedSkill) ||
			owner->GetSkillLevel(storedSkill) == 0)
			continue;

		CSkillProto* skill = CSkillManager::instance().Get(storedSkill);
		if (!IsAutoHuntSupportedSkill(skill))
			continue;

		const BYTE skillIndex = m_skillCount++;
		m_skillVnums[skillIndex] = storedSkill;
		const float skillPower = 1.0f * owner->GetSkillPower(storedSkill) *
			skill->bMaxLevel / 100;
		skill->kCooldownPoly.SetVar("k", skillPower);
		const int baseCooldown = static_cast<int>(skill->kCooldownPoly.Eval());
		const int calculatedCooldown = baseCooldown > 0
			? owner->ComputeCooltime(baseCooldown * 1000) : 0;
		snprintf(flagName, sizeof(flagName), "ah.p%u.c%u", profileIndex, i);
		value = owner->GetQuestFlag(flagName);
		m_skillCooldowns[skillIndex] = value > 0 && value <= 3600
			? static_cast<DWORD>(value) * 1000
			: calculatedCooldown > 0
			? static_cast<DWORD>(calculatedCooldown) : 1000;
	}

	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "ah.p%u.i%u", profileIndex, i);
		const int storedCell = owner->GetQuestFlag(flagName);
		m_itemCells[i] = storedCell > 0 && storedCell <= INVENTORY_MAX_NUM
			? static_cast<WORD>(storedCell - 1) : WORD(-1);
		snprintf(flagName, sizeof(flagName), "ah.p%u.v%u", profileIndex, i);
		value = owner->GetQuestFlag(flagName);
		LPITEM configuredItem = m_itemCells[i] == WORD(-1) ? NULL :
			owner->GetItem(TItemPos(INVENTORY, m_itemCells[i]));
		m_itemValues[i] = value > 0
			? static_cast<DWORD>(MIN(3600, value))
			: GetAutoHuntItemDefaultValue(configuredItem);
		if (profileItemValueVersion < 2 && value == 50 &&
			configuredItem && !IsAutoHuntHealthPotion(configuredItem))
			m_itemValues[i] = GetAutoHuntItemDefaultValue(configuredItem);
		if (profileItemValueVersion < 3 && value == 1 && configuredItem &&
			configuredItem->GetVnum() == UNIQUE_ITEM_CAPE_OF_COURAGE)
			m_itemValues[i] = GetAutoHuntItemDefaultValue(configuredItem);
		owner->SetQuestFlag(flagName, static_cast<int>(m_itemValues[i]));
		m_itemNextUseTimes[i] = 0;
	}
	snprintf(flagName, sizeof(flagName), "ah.p%u.vver", profileIndex);
	owner->SetQuestFlag(flagName, 3);
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
	m_dwNextActionTime = 0;
	m_currentProfile = profileIndex;
	owner->SetQuestFlag("ah.current", m_currentProfile);

	if (!SaveConfiguration(false))
		return false;

	sys_log(0, "AUTO_HUNT profile loaded: %s profile=%u skills=%u items_on=%d",
		owner->GetName(), profileIndex + 1, m_skillCount,
		m_potionsEnabled ? 1 : 0);
	SendConfigurationToClient(false);
	SendProfileListToClient();
	return true;
}

void CAutoHunt::SendProfileListToClient()
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->GetDesc())
		return;

	int savedMask = 0;
	char flagName[64];
	for (BYTE i = 0; i < AUTO_HUNT_PROFILE_COUNT; ++i)
	{
		snprintf(flagName, sizeof(flagName), "ah.p%u.saved", i);
		if (owner->GetQuestFlag(flagName))
			savedMask |= (1 << i);
	}

	char command[1024];
	int length = snprintf(command, sizeof(command), "AutoHuntProfiles %u %d",
		static_cast<unsigned>(m_currentProfile), savedMask);
	if (length < 0 || static_cast<size_t>(length) >= sizeof(command))
		return;
	for (BYTE profileIndex = 0; profileIndex < AUTO_HUNT_PROFILE_COUNT;
		++profileIndex)
	{
		char nameHex[AUTO_HUNT_PROFILE_NAME_BYTES * 2 + 1];
		size_t hexLength = 0;
		if (savedMask & (1 << profileIndex))
		{
			snprintf(flagName, sizeof(flagName), "ah.p%u.nl", profileIndex);
			const int nameLength = MAX(0, MIN(AUTO_HUNT_PROFILE_NAME_BYTES,
				owner->GetQuestFlag(flagName)));
			if (nameLength == 0)
			{
				char defaultName[16];
				snprintf(defaultName, sizeof(defaultName), "Perfil %u",
					static_cast<unsigned>(profileIndex + 1));
				for (size_t i = 0; defaultName[i]; ++i)
				{
					const BYTE byteValue = static_cast<BYTE>(defaultName[i]);
					static const char hexDigits[] = "0123456789abcdef";
					nameHex[hexLength++] = hexDigits[(byteValue >> 4) & 0x0f];
					nameHex[hexLength++] = hexDigits[byteValue & 0x0f];
				}
			}
			for (int i = 0; i < nameLength; ++i)
			{
				snprintf(flagName, sizeof(flagName), "ah.p%u.n%d",
					profileIndex, i);
				const int byteValue = MAX(0, MIN(255,
					owner->GetQuestFlag(flagName)));
				static const char hexDigits[] = "0123456789abcdef";
				nameHex[hexLength++] = hexDigits[(byteValue >> 4) & 0x0f];
				nameHex[hexLength++] = hexDigits[byteValue & 0x0f];
			}
		}
		nameHex[hexLength] = '\0';
		const int written = snprintf(command + length, sizeof(command) - length,
			" %s", hexLength ? nameHex : "-");
		if (written < 0 || static_cast<size_t>(length + written) >= sizeof(command))
			return;
		length += written;
	}
	owner->ChatPacket(CHAT_TYPE_COMMAND, "%s", command);
}

void CAutoHunt::SetResumeOnLogin(bool enabled)
{
	LPCHARACTER owner = m_owner;
	if (owner && owner->IsPC())
		owner->SetQuestFlag("auto_hunt.resume", enabled ? 1 : 0);
}

void CAutoHunt::SendConfigurationToClient(bool active)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->GetDesc())
		return;

	char command[512];
	int length = snprintf(command, sizeof(command),
		"AutoHuntConfig %d %d %d %d %d %d %d %d %d %d",
		active ? 1 : 0,
		m_skillsEnabled ? 1 : 0,
		m_potionsEnabled ? 1 : 0,
		m_levelFilterEnabled ? 1 : 0,
		m_metinsOnly ? 1 : 0,
		m_minLevelOffset,
		m_maxLevelOffset,
		m_focusEnabled ? 1 : 0,
		m_focusRangeMeters,
		m_autoReviveEnabled ? 1 : 0);
	if (length < 0 || static_cast<size_t>(length) >= sizeof(command))
		return;

	for (BYTE i = 0; i < 12; ++i)
	{
		const int written = snprintf(command + length,
			sizeof(command) - length, " %u",
			i < m_skillCount ? m_skillVnums[i] : 0);
		if (written < 0 || static_cast<size_t>(length + written) >= sizeof(command))
			return;
		length += written;
	}

	for (BYTE i = 0; i < 12; ++i)
	{
		const int cooldownSeconds = i < m_skillCount
			? static_cast<int>(m_skillCooldowns[i] / 1000) : 0;
		const int written = snprintf(command + length,
			sizeof(command) - length, " %d", cooldownSeconds);
		if (written < 0 || static_cast<size_t>(length + written) >= sizeof(command))
			return;
		length += written;
	}

	for (BYTE i = 0; i < 12; ++i)
	{
		const int cellValue = m_itemCells[i] == WORD(-1)
			? 0 : m_itemCells[i] + 1;
		const int written = snprintf(command + length,
			sizeof(command) - length, " %d", cellValue);
		if (written < 0 || static_cast<size_t>(length + written) >= sizeof(command))
			return;
		length += written;
	}

	for (BYTE i = 0; i < 12; ++i)
	{
		const int written = snprintf(command + length,
			sizeof(command) - length, " %u", m_itemValues[i]);
		if (written < 0 || static_cast<size_t>(length + written) >= sizeof(command))
			return;
		length += written;
	}
	const int buffMaskWritten = snprintf(command + length,
		sizeof(command) - length, " %u", m_dragonBuffMask);
	if (buffMaskWritten < 0 ||
		static_cast<size_t>(length + buffMaskWritten) >= sizeof(command))
		return;
	length += buffMaskWritten;

	owner->ChatPacket(CHAT_TYPE_COMMAND, "%s", command);
	sys_log(0, "AUTO_HUNT config sent: %s active=%d skills=%u skills_on=%d items_on=%d",
		owner->GetName(), active ? 1 : 0, m_skillCount,
		m_skillsEnabled ? 1 : 0, m_potionsEnabled ? 1 : 0);
}

void CAutoHunt::SyncClientState()
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->GetDesc() || !m_event)
		return;

	m_targetVID = 0;
	m_manualTargetVID = 0;
	m_state = AUTO_HUNT_SEARCHING;
	SendConfigurationToClient(true);
	owner->ChatPacket(CHAT_TYPE_COMMAND, "AutoHuntStatus 1");
	sys_log(0, "AUTO_HUNT client state synchronized after warp: %s skills=%u",
		owner->GetName(), m_skillCount);
}

void CAutoHunt::LoadConfiguration()
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || !owner->GetDesc() ||
		owner->GetQuestFlag("auto_hunt.saved") == 0)
		return;

	RefreshSubscription();
	m_skillsEnabled = owner->GetQuestFlag("auto_hunt.skills_enabled") != 0;
	m_dragonBuffMask = IsDragonShaman(owner) ? 0 :
		static_cast<BYTE>(owner->GetQuestFlag("auto_hunt.dragon_buffs") & 7);
	m_potionsEnabled = owner->GetQuestFlag("auto_hunt.potions_enabled") != 0;
	m_levelFilterEnabled = owner->GetQuestFlag("auto_hunt.level_filter") != 0;
	m_metinsOnly = owner->GetQuestFlag("auto_hunt.metins_only") != 0;
	m_minLevelOffset = MAX(-100, MIN(0,
		owner->GetQuestFlag("auto_hunt.min_level")));
	m_maxLevelOffset = MAX(0, MIN(100,
		owner->GetQuestFlag("auto_hunt.max_level")));
	m_focusEnabled = owner->GetQuestFlag("auto_hunt.focus") != 0;
	m_focusRangeMeters = MAX(AUTO_HUNT_MIN_FOCUS_RANGE_METERS,
		MIN(AUTO_HUNT_MAX_FOCUS_RANGE_METERS,
			owner->GetQuestFlag("auto_hunt.focus_range")));
	m_autoReviveEnabled = owner->GetQuestFlag("auto_hunt.revive") != 0;

	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	m_skillCount = 0;
	m_nextSkillIndex = 0;
	char flagName[64];
	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "auto_hunt.skill.%u", i);
		const int storedSkill = owner->GetQuestFlag(flagName);
		if (storedSkill <= 0 || storedSkill >= SKILL_MAX_NUM ||
			owner->GetSkillLevel(storedSkill) == 0)
			continue;

		CSkillProto* skill = CSkillManager::instance().Get(storedSkill);
		if (!IsAutoHuntSupportedSkill(skill))
			continue;

		const BYTE skillIndex = m_skillCount++;
		m_skillVnums[skillIndex] = storedSkill;
		const float skillPower = 1.0f * owner->GetSkillPower(storedSkill) *
			skill->bMaxLevel / 100;
		skill->kCooldownPoly.SetVar("k", skillPower);
		const int baseCooldown = static_cast<int>(skill->kCooldownPoly.Eval());
		const int calculatedCooldown = baseCooldown > 0
			? owner->ComputeCooltime(baseCooldown * 1000) : 0;
		const DWORD defaultCooldown = calculatedCooldown > 0
			? static_cast<DWORD>(calculatedCooldown) : 1000;
		snprintf(flagName, sizeof(flagName),
			"auto_hunt.skill_cooldown.%u", i);
		const int storedCooldown = owner->GetQuestFlag(flagName);
		m_skillCooldowns[skillIndex] = storedCooldown > 0 && storedCooldown <= 3600
			? static_cast<DWORD>(storedCooldown) * 1000
			: defaultCooldown;
	}

	const int itemValueVersion =
		owner->GetQuestFlag("auto_hunt.item_value_version");
	for (BYTE i = 0; i < 12; ++i)
	{
		snprintf(flagName, sizeof(flagName), "auto_hunt.item.%u", i);
		const int storedCell = owner->GetQuestFlag(flagName);
		m_itemCells[i] = storedCell > 0 && storedCell <= INVENTORY_MAX_NUM
			? static_cast<WORD>(storedCell - 1) : WORD(-1);
		snprintf(flagName, sizeof(flagName), "auto_hunt.item_value.%u", i);
		const int storedValue = owner->GetQuestFlag(flagName);
		LPITEM configuredItem = m_itemCells[i] == WORD(-1) ? NULL :
			owner->GetItem(TItemPos(INVENTORY, m_itemCells[i]));
		m_itemValues[i] = storedValue > 0
			? static_cast<DWORD>(MIN(3600, storedValue))
			: GetAutoHuntItemDefaultValue(configuredItem);
		if (itemValueVersion < 2 && storedValue == 50 && configuredItem &&
			!IsAutoHuntHealthPotion(configuredItem))
			m_itemValues[i] = GetAutoHuntItemDefaultValue(configuredItem);
		if (itemValueVersion < 3 && storedValue == 1 && configuredItem &&
			configuredItem->GetVnum() == UNIQUE_ITEM_CAPE_OF_COURAGE)
			m_itemValues[i] = GetAutoHuntItemDefaultValue(configuredItem);
		owner->SetQuestFlag(flagName, static_cast<int>(m_itemValues[i]));
		m_itemNextUseTimes[i] = 0;
	}
	owner->SetQuestFlag("auto_hunt.item_value_version", 3);
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
	m_dwNextActionTime = 0;

	const int storedProfile = owner->GetQuestFlag("ah.current");
	m_currentProfile = storedProfile >= 0 &&
		storedProfile < AUTO_HUNT_PROFILE_COUNT
		? static_cast<BYTE>(storedProfile) : 0;
	const bool resume = owner->GetQuestFlag("auto_hunt.resume") != 0;
	sys_log(0, "AUTO_HUNT load: %s skills=%u skills_on=%d items_on=%d resume=%d",
		owner->GetName(), m_skillCount, m_skillsEnabled ? 1 : 0,
		m_potionsEnabled ? 1 : 0, resume ? 1 : 0);
	SendConfigurationToClient(resume);
	SendProfileListToClient();
	if (resume)
		Start();
}

//auto_hunt: activate configured toggle buffs and blend effects before combat.
bool CAutoHunt::PrepareConfiguredEffects(LPCHARACTER owner, DWORD now)
{
	if (!owner || !HasActiveSubscription())
		return false;

	bool waitingForDragonBuff = false;
	if (m_dragonBuffMask && !IsDragonShaman(owner))
	{
		for (BYTE i = 0; i < 3; ++i)
		{
			if (!(m_dragonBuffMask & (1 << i)))
				continue;
			const DWORD skillVnum = AUTO_HUNT_DRAGON_BUFF_SKILLS[i];
			if (owner->FindAffect(skillVnum))
				continue;

			CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
			if (!skill)
				continue;
			waitingForDragonBuff = true;
			if (now < m_dragonBuffNextUseTimes[i] ||
				now < m_dwNextActionTime)
				continue;
			const float skillPower = 1.0f *
				owner->GetSkillPowerByLevel(SKILL_MAX_LEVEL) *
				skill->bMaxLevel / 100;
			skill->kCooldownPoly.SetVar("k", skillPower);
			const int baseCooldown = static_cast<int>(
				skill->kCooldownPoly.Eval());
			const DWORD cooldown = baseCooldown > 0
				? static_cast<DWORD>(owner->ComputeCooltime(baseCooldown * 1000))
				: 1000;

			const bool activated = UseDragonBuffSkill(skillVnum);
			m_dragonBuffNextUseTimes[i] = now + MAX(1000, cooldown);
			m_dwNextActionTime = now + 1000;
			sys_log(0, "AUTO_HUNT dragon buff: %s vnum=%u level=%d result=%d cooldown=%u",
				owner->GetName(), skillVnum, SKILL_MAX_LEVEL,
				activated ? 1 : 0, cooldown / 1000);
			return true;
		}
	}

	bool waitingForSkillBuff = false;
	for (BYTE i = 0; m_skillsEnabled && i < m_skillCount; ++i)
	{
		const DWORD skillVnum = m_skillVnums[i];
		CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
		if (!IsAutoHuntBuffSkill(skill) ||
			owner->FindAffect(skillVnum))
			continue;

		// A removed or no-longer-usable skill must not block hunting forever.
		if (!owner->CanUseSkill(skillVnum) ||
			owner->GetSkillLevel(skillVnum) == 0)
			continue;

		waitingForSkillBuff = true;
		if ((m_skillNextUseTimes[i] && now < m_skillNextUseTimes[i]) ||
			now < m_dwNextActionTime)
			continue;

		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_USE_SKILL, skillVnum);
		sys_log(0, "AUTO_HUNT prepare skill: %s vnum=%u",
			owner->GetName(), skillVnum);
		// The client queues this request until it can act. Use the same
		// player-configured cooldown as regular skill requests; the affect check
		// above prevents a toggle buff from being activated twice.
		m_skillNextUseTimes[i] = now + m_skillCooldowns[i];
		m_dwNextActionTime = now + 1000;
		return true;
	}

	bool waitingForBlend = false;
	for (BYTE i = 0; m_potionsEnabled && i < 12; ++i)
	{
		if (m_itemCells[i] == WORD(-1))
			continue;

		LPITEM item = owner->GetItem(TItemPos(INVENTORY, m_itemCells[i]));
		if (!IsAutoHuntItem(item) || item->GetType() != ITEM_BLEND ||
			!NeedsAutoHuntItem(owner, item, m_itemUsed[i], m_itemValues[i]))
			continue;

		if (now < m_itemPendingUntil[i])
		{
			waitingForBlend = true;
			continue;
		}
		if (now < m_itemNextUseTimes[i])
			continue;
		waitingForBlend = true;
		if (now < m_dwNextActionTime)
			continue;

		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_USE_ITEM,
			0, m_itemCells[i]);
		sys_log(0, "AUTO_HUNT prepare blend: %s cell=%u vnum=%u",
			owner->GetName(), m_itemCells[i], item->GetVnum());
		m_itemPendingUntil[i] = now + 5000;
		m_itemNextUseTimes[i] = now + m_itemValues[i] * 1000;
		m_dwNextActionTime = now + 1000;
		return true;
	}

	// Don't let the first attack (or post-revive attacks) begin until each
	// usable configured toggle buff and blend effect is active on the server.
	return waitingForDragonBuff || waitingForSkillBuff || waitingForBlend;
}

int CAutoHunt::OnPulse()
{
	LPCHARACTER owner = m_owner;

	if (!owner || !owner->IsPC() || !owner->GetDesc())
	{
		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	if (owner->IsDead())
	{
		if (m_state != AUTO_HUNT_PAUSED)
		{
			SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);
			m_targetVID = 0;
			m_state = AUTO_HUNT_PAUSED;
			memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
			memset(m_itemNextUseTimes, 0, sizeof(m_itemNextUseTimes));
		}

		if (m_autoReviveEnabled && HasActiveSubscription() &&
			owner->m_pkDeadEvent)
		{
			const DWORD now = get_dword_time();
			const int secondsUntilNativeHereRevive =
				event_time(owner->m_pkDeadEvent) / passes_per_sec;

			if (secondsUntilNativeHereRevive <= 170 &&
				now >= m_dwNextReviveAttemptTime)
			{
				static const char command[] = "restart_here";
				m_dwNextReviveAttemptTime = now + 30000;
				interpret_command(owner, command, sizeof(command) - 1);
			}

			return PASSES_PER_SEC(1);
		}

		owner->ChatPacket(CHAT_TYPE_COMMAND, "AutoHuntStatus 0");
		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	m_dwNextReviveAttemptTime = 0;

	if (owner->IsWarping())
	{
		if (m_state != AUTO_HUNT_PAUSED)
		{
			SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);
			m_targetVID = 0;
			m_manualTargetVID = 0;
			m_state = AUTO_HUNT_PAUSED;
		}
		return PASSES_PER_SEC(1);
	}

	//auto_hunt: warp/revive clears client skill state; restore saved UI data and
	//resume status once the same server-side event sees the character again.
	if (m_state == AUTO_HUNT_PAUSED)
	{
		SendConfigurationToClient(true);
		owner->ChatPacket(CHAT_TYPE_COMMAND, "AutoHuntStatus 1");
		sys_log(0, "AUTO_HUNT resume after pause: %s skills=%u", owner->GetName(),
			m_skillCount);
	}

	if (owner->IsStun() || owner->IsObserverMode() || !owner->CanMove())
	{
		if (owner && owner->GetDesc())
			owner->ChatPacket(CHAT_TYPE_COMMAND, "AutoHuntStatus 0");
		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	const DWORD now = get_dword_time();
	if (PrepareConfiguredEffects(owner, now))
		return PASSES_PER_SEC(1);

	if (HasActiveSubscription() && m_potionsEnabled &&
		now >= m_dwNextActionTime)
	{
		for (BYTE i = 0; i < 12; ++i)
		{
			if (m_itemCells[i] == WORD(-1))
				continue;

			LPITEM configuredItem = owner->GetItem(
				TItemPos(INVENTORY, m_itemCells[i]));
			if (!IsAutoHuntItem(configuredItem))
			{
				ClearItemSlot(i);
				continue;
			}
			if ((!IsAutoHuntHealthPotion(configuredItem) &&
				 now < m_itemNextUseTimes[i]) ||
				!NeedsAutoHuntItem(owner, configuredItem, m_itemUsed[i],
					m_itemValues[i]))
				continue;

			SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_USE_ITEM,
				0, m_itemCells[i]);
			if (!IsAutoHuntHealthPotion(configuredItem))
				m_itemNextUseTimes[i] = now + m_itemValues[i] * 1000;
			if (configuredItem->GetSubType() == USE_SPECIAL &&
				configuredItem->GetVnum() != UNIQUE_ITEM_CAPE_OF_COURAGE)
				m_itemUsed[i] = true;
			m_dwNextActionTime = now + 1000;
			break;
		}
	}

	const long focusSearchRange = m_focusEnabled
		? m_focusRangeMeters * AUTO_HUNT_UNITS_PER_METER
		: AUTO_HUNT_SEARCH_RANGE;
	LPCHARACTER target = NULL;
	LPSECTREE sectree = owner->GetSectree();
	if (m_manualTargetVID)
	{
		LPCHARACTER manualTarget = CHARACTER_MANAGER::instance().Find(m_manualTargetVID);
		if (manualTarget && !manualTarget->IsDead() &&
			manualTarget->GetMapIndex() == owner->GetMapIndex() &&
			(manualTarget->IsMonster() || manualTarget->IsStone()) &&
			DISTANCE_APPROX(owner->GetX() - manualTarget->GetX(),
				owner->GetY() - manualTarget->GetY()) <= focusSearchRange &&
			battle_is_attackable(owner, manualTarget))
		{
			target = manualTarget;
		}
		else
		{
			m_manualTargetVID = 0;
		}
	}

	if (!target && sectree)
	{
		AutoHuntTargetFinder finder(owner, m_levelFilterEnabled, m_metinsOnly,
			focusSearchRange,
			m_minLevelOffset, m_maxLevelOffset);
		sectree->ForEachAround(finder);

		if (finder.targetVID)
			target = CHARACTER_MANAGER::instance().Find(finder.targetVID);
	}

	if (target && m_focusEnabled &&
		DISTANCE_APPROX(owner->GetX() - target->GetX(),
			owner->GetY() - target->GetY()) > focusSearchRange)
	{
		if (m_manualTargetVID == target->GetVID())
			m_manualTargetVID = 0;
		target = NULL;
	}

	if (!target)
	{
		m_targetVID = 0;
		SendAutoHuntAction(owner, 0);
		m_state = AUTO_HUNT_SEARCHING;
	}
	else
	{
		m_targetVID = target->GetVID();

		const long distance = DISTANCE_APPROX(
			owner->GetX() - target->GetX(),
			owner->GetY() - target->GetY());

		SendAutoHuntAction(owner, m_targetVID);

		m_state = distance <= AUTO_HUNT_ATTACK_RANGE
			? AUTO_HUNT_ATTACKING
			: AUTO_HUNT_MOVING;

		// Skills/items are dispatched through the client's normal packet path.
		// The server remains authoritative: UseSkill/UseItem perform all native
		// validation when the client returns the corresponding CG packet.
		if (HasActiveSubscription() && m_skillsEnabled &&
			distance <= AUTO_HUNT_ATTACK_RANGE && m_skillCount)
		{
			for (BYTE tries = 0; tries < m_skillCount; ++tries)
			{
				const BYTE skillIndex = m_nextSkillIndex;
				m_nextSkillIndex = (m_nextSkillIndex + 1) % m_skillCount;
				const DWORD skillVnum = m_skillVnums[skillIndex];

				if (m_skillNextUseTimes[skillIndex] &&
					now < m_skillNextUseTimes[skillIndex])
					continue;

				if (!owner->CanUseSkill(skillVnum) ||
					owner->GetSkillLevel(skillVnum) == 0)
					continue;

				CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
				if (!skill)
					continue;

				// Toggle skills turn off when cast again. Keep an existing buff active.
				if (IsAutoHuntBuffSkill(skill) &&
					owner->FindAffect(skillVnum))
					continue;

				SendAutoHuntAction(owner, m_targetVID,
					AUTO_HUNT_ACTION_USE_SKILL, skillVnum);
				sys_log(0, "AUTO_HUNT skill request: %s vnum=%u target=%u level=%d cooldown=%u",
					owner->GetName(), skillVnum, m_targetVID,
					owner->GetSkillLevel(skillVnum), m_skillCooldowns[skillIndex] / 1000);
				m_skillNextUseTimes[skillIndex] =
					now + m_skillCooldowns[skillIndex];
				break;
			}
		}
	}

	return PASSES_PER_SEC(1);
}

void CAutoHunt::Stop()
{
	LPCHARACTER owner = m_owner;
	SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_STOP);

	if (m_event)
		event_cancel(&m_event);

	m_targetVID = 0;
	m_manualTargetVID = 0;
	m_state = AUTO_HUNT_STOPPED;
}

bool CAutoHunt::IsRunning() const
{
	return m_event != NULL;
}

bool CAutoHunt::HasActiveSubscription() const
{
	LPCHARACTER owner = m_owner;
	return owner && owner->GetDesc() &&
		owner->GetDesc()->GetAccountTable().dwAutoHuntPremiumExpire >
		static_cast<DWORD>(get_global_time());
}

bool CAutoHunt::RefreshSubscription()
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->GetDesc())
		return false;

	const DWORD accountID = owner->GetDesc()->GetAccountTable().id;
	auto pMsg = DBManager::instance().DirectQuery(
		"SELECT UNIX_TIMESTAMP(premium) "
		"FROM srv1_account.account WHERE id = %u",
		accountID);

	if (!pMsg || pMsg->uiSQLErrno != 0 || !pMsg->Get() ||
		!pMsg->Get()->pSQLResult)
	{
		sys_err("Auto Hunt: falha ao atualizar premium da conta %u (SQL error %u)",
			accountID, pMsg ? pMsg->uiSQLErrno : 0);
		owner->GetDesc()->GetAccountTable().dwAutoHuntPremiumExpire = 0;
		return false;
	}

	MYSQL_ROW row = mysql_fetch_row(pMsg->Get()->pSQLResult);
	DWORD expiration = 0;
	if (row && row[0])
		str_to_number(expiration, row[0]);

	owner->GetDesc()->GetAccountTable().dwAutoHuntPremiumExpire = expiration;
	return true;
}

EAutoHuntState CAutoHunt::GetState() const
{
	return m_state;
}

void CAutoHunt::SetManualTarget(LPCHARACTER victim)
{
	LPCHARACTER owner = m_owner;
	if (!m_event || !owner || !victim || victim == owner || victim->IsDead() ||
		victim->GetMapIndex() != owner->GetMapIndex() ||
		(!victim->IsMonster() && !victim->IsStone()))
		return;

	if (victim->GetVID() != m_targetVID)
		m_manualTargetVID = victim->GetVID();
}

bool CAutoHunt::SetTargetOptions(bool levelFilterEnabled, bool metinsOnly,
	int minLevelOffset, int maxLevelOffset)
{
	if (minLevelOffset < -100 || minLevelOffset > 0 ||
		maxLevelOffset < 0 || maxLevelOffset > 100)
		return false;

	m_minLevelOffset = minLevelOffset;
	m_maxLevelOffset = maxLevelOffset;
	m_levelFilterEnabled = levelFilterEnabled;
	m_metinsOnly = metinsOnly;
	m_targetVID = 0;
	return true;
}

bool CAutoHunt::SetFocusRange(bool enabled, int rangeMeters)
{
	if (rangeMeters < AUTO_HUNT_MIN_FOCUS_RANGE_METERS ||
		rangeMeters > AUTO_HUNT_MAX_FOCUS_RANGE_METERS)
		return false;

	m_focusEnabled = enabled;
	m_focusRangeMeters = rangeMeters;
	m_targetVID = 0;
	return true;
}

bool CAutoHunt::SetAutoReviveEnabled(bool enabled)
{
	if (enabled && !HasActiveSubscription())
		return false;

	m_autoReviveEnabled = enabled;
	m_dwNextReviveAttemptTime = 0;
	return true;
}

void CAutoHunt::SetSkillsEnabled(bool enabled)
{
	m_skillsEnabled = enabled;
}

bool CAutoHunt::SetDragonBuffMask(BYTE mask)
{
	LPCHARACTER owner = m_owner;
	if (!owner || mask > 7 || IsRunning())
		return false;
	if (IsDragonShaman(owner))
	{
		m_dragonBuffMask = 0;
		SendConfigurationToClient(false);
		return mask == 0;
	}
	if (mask && !HasActiveSubscription())
		return false;

	m_dragonBuffMask = mask;
	memset(m_dragonBuffNextUseTimes, 0, sizeof(m_dragonBuffNextUseTimes));
	SendConfigurationToClient(false);
	return true;
}

bool CAutoHunt::IsCastingDragonBuff(DWORD skillVnum) const
{
	return m_dwCastingDragonBuff == skillVnum &&
		(m_dragonBuffMask != 0) && !IsDragonShaman(m_owner);
}

bool CAutoHunt::UseDragonBuffSkill(DWORD skillVnum)
{
	LPCHARACTER owner = m_owner;
	BYTE buffIndex = 0;
	for (; buffIndex < 3; ++buffIndex)
	{
		if (AUTO_HUNT_DRAGON_BUFF_SKILLS[buffIndex] == skillVnum)
			break;
	}
	if (!owner || buffIndex >= 3 || !(m_dragonBuffMask & (1 << buffIndex)) ||
		IsDragonShaman(owner) || !HasActiveSubscription() || !owner->CanMove() ||
		owner->IsDead() || owner->IsStun())
		return false;

	CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
	if (!skill || IS_SET(skill->dwFlag, SKILL_FLAG_ATTACK))
		return false;

	const int previousLevel = owner->GetSkillLevel(skillVnum);
	owner->SetSkillLevel(skillVnum, SKILL_MAX_LEVEL);
	m_dwCastingDragonBuff = skillVnum;
	const bool result = owner->UseSkill(skillVnum, owner, true);
	m_dwCastingDragonBuff = 0;
	owner->SetSkillLevel(skillVnum, static_cast<BYTE>(previousLevel));
	return result;
}

void CAutoHunt::SetPotionsEnabled(bool enabled)
{
	m_potionsEnabled = enabled;
}

bool CAutoHunt::SetSkill(DWORD skillVnum, DWORD cooldownSeconds)
{
	LPCHARACTER owner = m_owner;
	const bool validOwner = owner && owner->IsPC();
	const bool premium = HasActiveSubscription();
	const bool validVnum = skillVnum > 0 && skillVnum != SKILL_COMBO &&
		skillVnum < SKILL_MAX_NUM;
	const bool canUse = validOwner && validVnum && owner->CanUseSkill(skillVnum);
	const int skillLevel = validOwner && validVnum
		? owner->GetSkillLevel(skillVnum) : 0;
	if (!validOwner || !premium || !validVnum || !canUse ||
		skillLevel == 0 || cooldownSeconds > 3600)
	{
		sys_log(0, "AUTO_HUNT skill rejected: %s vnum=%u cooldown=%u owner=%d premium=%d validVnum=%d canUse=%d level=%d",
			owner ? owner->GetName() : "<null>", skillVnum, cooldownSeconds,
			validOwner ? 1 : 0, premium ? 1 : 0, validVnum ? 1 : 0,
			canUse ? 1 : 0, skillLevel);
		return false;
	}

	CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
	if (!IsAutoHuntSupportedSkill(skill))
	{
		sys_log(0, "AUTO_HUNT skill rejected by proto: %s vnum=%u proto=%d flags=%u affect=%u affect2=%u",
			owner->GetName(), skillVnum, skill ? 1 : 0,
			skill ? skill->dwFlag : 0,
			skill ? skill->dwAffectFlag : 0,
			skill ? skill->dwAffectFlag2 : 0);
		return false;
	}

	for (BYTE i = 0; i < m_skillCount; ++i)
	{
		if (m_skillVnums[i] == skillVnum)
		{
			if (cooldownSeconds > 0)
				m_skillCooldowns[i] = cooldownSeconds * 1000;
			sys_log(0, "AUTO_HUNT skill accepted: %s vnum=%u slot=%u cooldown=%u count=%u",
				owner->GetName(), skillVnum, i,
				m_skillCooldowns[i] / 1000, m_skillCount);
			return true;
		}
	}

	if (m_skillCount >= sizeof(m_skillVnums) / sizeof(m_skillVnums[0]))
	{
		sys_log(0, "AUTO_HUNT skill rejected: %s skill limit=%u vnum=%u",
			owner->GetName(), static_cast<unsigned>(sizeof(m_skillVnums) / sizeof(m_skillVnums[0])),
			skillVnum);
		return false;
	}

	const BYTE skillIndex = m_skillCount++;
	m_skillsEnabled = true;
	m_skillVnums[skillIndex] = skillVnum;

	const float skillPower = 1.0f * owner->GetSkillPower(skillVnum) *
		skill->bMaxLevel / 100;
	skill->kCooldownPoly.SetVar("k", skillPower);
	const int baseCooldown = static_cast<int>(skill->kCooldownPoly.Eval());
	const int calculatedCooldown = baseCooldown > 0
		? owner->ComputeCooltime(baseCooldown * 1000)
		: 0;
	m_skillCooldowns[skillIndex] = cooldownSeconds > 0
		? cooldownSeconds * 1000
		: calculatedCooldown > 0
		? static_cast<DWORD>(calculatedCooldown)
		: 1000;
	m_skillNextUseTimes[skillIndex] = 0;
	m_dwNextActionTime = 0;
	sys_log(0, "AUTO_HUNT skill accepted: %s vnum=%u slot=%u cooldown=%u count=%u",
		owner->GetName(), skillVnum, skillIndex,
		m_skillCooldowns[skillIndex] / 1000, m_skillCount);
	return true;
}

void CAutoHunt::ClearConfiguration()
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	m_skillCount = 0;
	m_nextSkillIndex = 0;
	m_skillsEnabled = false;
	m_dragonBuffMask = 0;
	m_dwCastingDragonBuff = 0;
	m_potionsEnabled = false;
	for (BYTE i = 0; i < 12; ++i)
	{
		m_itemCells[i] = WORD(-1);
		m_itemValues[i] = 50;
	}
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	memset(m_itemPendingUntil, 0, sizeof(m_itemPendingUntil));
	memset(m_itemNextUseTimes, 0, sizeof(m_itemNextUseTimes));
	memset(m_dragonBuffNextUseTimes, 0, sizeof(m_dragonBuffNextUseTimes));
	m_dwNextActionTime = 0;
}

bool CAutoHunt::SetItemSlot(WORD itemCell, BYTE autoHuntSlot, DWORD value)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || autoHuntSlot >= 12 ||
		itemCell >= INVENTORY_MAX_NUM || !HasActiveSubscription() ||
		value > 3600)
		return false;

	LPITEM item = owner->GetItem(TItemPos(INVENTORY, itemCell));
	if (!IsAutoHuntItem(item))
		return false;
	if (value == 0)
		value = item->GetVnum() == UNIQUE_ITEM_CAPE_OF_COURAGE ? 5 : 50;

	m_itemCells[autoHuntSlot] = itemCell;
	m_itemValues[autoHuntSlot] = IsAutoHuntHealthPotion(item)
		? MIN(100, value) : value;
	m_itemUsed[autoHuntSlot] = false;
	m_itemPendingUntil[autoHuntSlot] = 0;
	m_itemNextUseTimes[autoHuntSlot] = 0;
	m_potionsEnabled = true;
	m_dwNextActionTime = 0;
	return true;
}
