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

static bool NeedsAutoHuntItem(LPCHARACTER owner, LPITEM item, bool alreadyUsed)
{
	if (!owner || !item || alreadyUsed || HasAutoHuntItemAffect(owner, item))
		return false;
	if (item->GetType() == ITEM_BLEND)
		return true;

	if (item->GetType() == ITEM_USE &&
		(item->GetSubType() == USE_POTION ||
		 item->GetSubType() == USE_POTION_NODELAY))
	{
		return (item->GetValue(0) != 0 &&
			owner->GetHP() * 100 <= owner->GetMaxHP() * 50) ||
			(item->GetValue(1) != 0 &&
			owner->GetSP() * 100 <= owner->GetMaxSP() * 50) ||
			(item->GetSubType() == USE_POTION_NODELAY &&
			 item->GetValue(3) != 0 &&
			 owner->GetHP() * 100 <= owner->GetMaxHP() * 50) ||
			(item->GetSubType() == USE_POTION_NODELAY &&
			 item->GetValue(4) != 0 &&
			 owner->GetSP() * 100 <= owner->GetMaxSP() * 50);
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
	  m_dwNextActionTime(0),
	  m_levelFilterEnabled(false),
	  m_metinsOnly(false),
	  m_focusEnabled(false),
	  m_focusRangeMeters(AUTO_HUNT_MAX_FOCUS_RANGE_METERS),
	  m_minLevelOffset(-15),
	  m_maxLevelOffset(15),
	  m_autoReviveEnabled(false),
	  m_dwNextReviveAttemptTime(0)
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	for (BYTE i = 0; i < 12; ++i)
		m_itemCells[i] = WORD(-1);
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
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
		return true;

	memset(m_itemUsed, 0, sizeof(m_itemUsed));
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

	return true;
}

int CAutoHunt::OnPulse()
{
	LPCHARACTER owner = m_owner;

	if (!owner || !owner->IsPC() || !owner->GetDesc())
	{
		SendAutoHuntAction(owner, 0);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	if (owner->IsDead())
	{
		if (m_state != AUTO_HUNT_PAUSED)
		{
			SendAutoHuntAction(owner, 0);
			m_targetVID = 0;
			m_state = AUTO_HUNT_PAUSED;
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
		SendAutoHuntAction(owner, 0);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	m_dwNextReviveAttemptTime = 0;

	if (owner->IsStun() ||
		owner->IsObserverMode() || owner->IsWarping() ||
		!owner->CanMove())
	{
		if (owner && owner->GetDesc())
			owner->ChatPacket(CHAT_TYPE_COMMAND, "AutoHuntStatus 0");
		SendAutoHuntAction(owner, 0);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	const DWORD now = get_dword_time();
	if (HasActiveSubscription() && now >= m_dwNextActionTime)
	{
		for (BYTE i = 0; i < 12; ++i)
		{
			if (m_itemCells[i] == WORD(-1))
				continue;

			LPITEM configuredItem = owner->GetItem(
				TItemPos(INVENTORY, m_itemCells[i]));
			if (!IsAutoHuntItem(configuredItem) ||
				!NeedsAutoHuntItem(owner, configuredItem, m_itemUsed[i]))
				continue;

			SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_USE_ITEM,
				0, m_itemCells[i]);
			if (configuredItem->GetSubType() == USE_SPECIAL)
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
		if (HasActiveSubscription() && distance <= AUTO_HUNT_ATTACK_RANGE && m_skillCount)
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
				if (IS_SET(skill->dwFlag, SKILL_FLAG_TOGGLE) &&
					owner->FindAffect(skillVnum))
					continue;

				SendAutoHuntAction(owner, m_targetVID,
					AUTO_HUNT_ACTION_USE_SKILL, skillVnum);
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
	SendAutoHuntAction(owner, 0);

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

bool CAutoHunt::SetSkill(DWORD skillVnum)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || !HasActiveSubscription() ||
		skillVnum == 0 || skillVnum == SKILL_COMBO ||
		skillVnum >= SKILL_MAX_NUM || !owner->CanUseSkill(skillVnum) ||
		owner->GetSkillLevel(skillVnum) == 0)
		return false;

	CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
	if (!skill || (!IS_SET(skill->dwFlag, SKILL_FLAG_ATTACK) &&
		!IS_SET(skill->dwFlag, SKILL_FLAG_TOGGLE)))
		return false;

	for (BYTE i = 0; i < m_skillCount; ++i)
	{
		if (m_skillVnums[i] == skillVnum)
			return true;
	}

	if (m_skillCount >= sizeof(m_skillVnums) / sizeof(m_skillVnums[0]))
		return false;

	const BYTE skillIndex = m_skillCount++;
	m_skillVnums[skillIndex] = skillVnum;

	const float skillPower = 1.0f * owner->GetSkillPower(skillVnum) *
		skill->bMaxLevel / 100;
	skill->kCooldownPoly.SetVar("k", skillPower);
	const int baseCooldown = static_cast<int>(skill->kCooldownPoly.Eval());
	const int calculatedCooldown = baseCooldown > 0
		? owner->ComputeCooltime(baseCooldown * 1000)
		: 0;
	m_skillCooldowns[skillIndex] = calculatedCooldown > 0
		? static_cast<DWORD>(calculatedCooldown)
		: 1000;
	m_skillNextUseTimes[skillIndex] = 0;
	m_dwNextActionTime = 0;
	return true;
}

void CAutoHunt::ClearConfiguration()
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	memset(m_skillCooldowns, 0, sizeof(m_skillCooldowns));
	memset(m_skillNextUseTimes, 0, sizeof(m_skillNextUseTimes));
	m_skillCount = 0;
	m_nextSkillIndex = 0;
	for (BYTE i = 0; i < 12; ++i)
		m_itemCells[i] = WORD(-1);
	memset(m_itemUsed, 0, sizeof(m_itemUsed));
	m_dwNextActionTime = 0;
}

bool CAutoHunt::SetItemSlot(WORD itemCell, BYTE autoHuntSlot)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || autoHuntSlot >= 12 ||
		itemCell >= INVENTORY_MAX_NUM || !HasActiveSubscription())
		return false;

	LPITEM item = owner->GetItem(TItemPos(INVENTORY, itemCell));
	if (!IsAutoHuntItem(item))
		return false;

	m_itemCells[autoHuntSlot] = itemCell;
	m_itemUsed[autoHuntSlot] = false;
	m_dwNextActionTime = 0;
	return true;
}
