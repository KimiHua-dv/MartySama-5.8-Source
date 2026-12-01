#include "stdafx.h"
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

static const long AUTO_HUNT_SEARCH_RANGE = 3000;
static const long AUTO_HUNT_ATTACK_RANGE = 300;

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
	DWORD targetVID;
	long distance;

	explicit AutoHuntTargetFinder(LPCHARACTER ch)
		: owner(ch),
		  targetVID(0),
		  distance(AUTO_HUNT_SEARCH_RANGE + 1)
	{
	}

	void operator()(LPENTITY entity)
	{
		if (!entity || !entity->IsType(ENTITY_CHARACTER))
			return;

		LPCHARACTER candidate = static_cast<LPCHARACTER>(entity);

		if (candidate == owner ||
			(!candidate->IsMonster() && !candidate->IsStone()) ||
			candidate->IsDead() ||
			candidate->GetMapIndex() != owner->GetMapIndex() ||
			!battle_is_attackable(owner, candidate))
		{
			return;
		}

		const long candidateDistance = DISTANCE_APPROX(
			owner->GetX() - candidate->GetX(),
			owner->GetY() - candidate->GetY());

		if (candidateDistance > AUTO_HUNT_SEARCH_RANGE ||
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
	  m_skillCount(0),
	  m_nextSkillIndex(0),
	  m_itemCell(WORD(-1)),
	  m_dwNextActionTime(0)
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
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

	if (m_event)
		return true;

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

	if (!owner || !owner->IsPC() || !owner->GetDesc() ||
		owner->IsDead() || owner->IsStun() ||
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
	LPITEM configuredItem = m_itemCell == WORD(-1)
		? NULL : owner->GetItem(TItemPos(INVENTORY, m_itemCell));
	const bool needConfiguredPotion = configuredItem &&
		configuredItem->GetType() == ITEM_USE &&
		configuredItem->GetSubType() == USE_POTION &&
		!IsNativeAutoRecoveryItem(configuredItem->GetVnum()) &&
		((configuredItem->GetValue(0) != 0 &&
			owner->GetHP() * 100 <= owner->GetMaxHP() * 50) ||
		 (configuredItem->GetValue(1) != 0 &&
			owner->GetSP() * 100 <= owner->GetMaxSP() * 50));
	if (needConfiguredPotion && now >= m_dwNextActionTime)
	{
		SendAutoHuntAction(owner, 0, AUTO_HUNT_ACTION_USE_ITEM, 0, m_itemCell);
		m_dwNextActionTime = now + 5000;
	}

	LPCHARACTER target = NULL;
	LPSECTREE sectree = owner->GetSectree();

	if (sectree)
	{
		AutoHuntTargetFinder finder(owner);
		sectree->ForEachAround(finder);

		if (finder.targetVID)
			target = CHARACTER_MANAGER::instance().Find(finder.targetVID);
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
		if (distance <= AUTO_HUNT_ATTACK_RANGE && now >= m_dwNextActionTime)
		{
			if (m_skillCount)
			{
				for (BYTE tries = 0; tries < m_skillCount; ++tries)
				{
					const DWORD skillVnum = m_skillVnums[m_nextSkillIndex];
					m_nextSkillIndex = (m_nextSkillIndex + 1) % m_skillCount;
					if (!owner->CanUseSkill(skillVnum) ||
						owner->GetSkillLevel(skillVnum) == 0)
						continue;

					SendAutoHuntAction(owner, m_targetVID,
						AUTO_HUNT_ACTION_USE_SKILL, skillVnum);
					m_dwNextActionTime = now + 2500;
					break;
				}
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
	m_state = AUTO_HUNT_STOPPED;
}

bool CAutoHunt::IsRunning() const
{
	return m_event != NULL;
}

EAutoHuntState CAutoHunt::GetState() const
{
	return m_state;
}

bool CAutoHunt::CanAttackTarget(LPCHARACTER victim)
{
	LPCHARACTER owner = m_owner;

	if (!owner || !victim || victim == owner)
		return false;

	if (victim->IsDead() ||
		victim->GetMapIndex() != owner->GetMapIndex() ||
		(!victim->IsMonster() && !victim->IsStone()) ||
		!battle_is_attackable(owner, victim))
	{
		return false;
	}

	// O alvo escolhido pelo Auto Hunt é permitido.
	if (victim->GetVID() == m_targetVID)
		return true;

	// Também permite os mobs que estão atacando este personagem.
	return victim->GetVictim() == owner;
}

bool CAutoHunt::SetSkill(DWORD skillVnum)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || skillVnum == 0 || skillVnum == SKILL_COMBO ||
		skillVnum >= SKILL_MAX_NUM || !owner->CanUseSkill(skillVnum) ||
		owner->GetSkillLevel(skillVnum) == 0)
		return false;

	CSkillProto* skill = CSkillManager::instance().Get(skillVnum);
	if (!skill || !IS_SET(skill->dwFlag, SKILL_FLAG_ATTACK))
		return false;

	for (BYTE i = 0; i < m_skillCount; ++i)
	{
		if (m_skillVnums[i] == skillVnum)
			return true;
	}

	if (m_skillCount >= sizeof(m_skillVnums) / sizeof(m_skillVnums[0]))
		return false;

	m_skillVnums[m_skillCount++] = skillVnum;
	m_dwNextActionTime = 0;
	return true;
}

void CAutoHunt::ClearConfiguration()
{
	memset(m_skillVnums, 0, sizeof(m_skillVnums));
	m_skillCount = 0;
	m_nextSkillIndex = 0;
	m_itemCell = WORD(-1);
	m_dwNextActionTime = 0;
}

bool CAutoHunt::SetItemSlot(WORD itemCell)
{
	LPCHARACTER owner = m_owner;
	if (!owner || !owner->IsPC() || itemCell >= INVENTORY_MAX_NUM)
		return false;

	LPITEM item = owner->GetItem(TItemPos(INVENTORY, itemCell));
	if (!item || item->GetType() != ITEM_USE ||
		item->GetSubType() != USE_POTION ||
		IsNativeAutoRecoveryItem(item->GetVnum()))
		return false;

	m_itemCell = itemCell;
	m_dwNextActionTime = 0;
	return true;
}
