#include "stdafx.h"
#include "autohunt.h"

#include "char.h"
#include "config.h"

#include "battle.h"
#include "char_manager.h"
#include "sectree.h"
#include "utils.h"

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
		: owner(ch), targetVID(0), distance(301)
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
			return;

		const long candidateDistance = DISTANCE_APPROX(
			owner->GetX() - candidate->GetX(),
			owner->GetY() - candidate->GetY());

		if (candidateDistance > 300 || candidateDistance >= distance)
			return;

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
	  m_targetVID(0)
{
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
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	LPCHARACTER target = NULL;

	if (m_targetVID)
		target = CHARACTER_MANAGER::instance().Find(m_targetVID);

	if (!target ||
		target->IsDead() ||
		target->GetMapIndex() != owner->GetMapIndex() ||
		(!target->IsMonster() && !target->IsStone()) ||
		!battle_is_attackable(owner, target))
	{
		m_targetVID = 0;
		target = NULL;
	}

	if (target)
	{
		const long distance = DISTANCE_APPROX(
			owner->GetX() - target->GetX(),
			owner->GetY() - target->GetY());

		if (distance > 300)
		{
			m_targetVID = 0;
			target = NULL;
		}
	}

	if (!target)
	{
		LPSECTREE sectree = owner->GetSectree();

		if (sectree)
		{
			AutoHuntTargetFinder finder(owner);
			sectree->ForEachAround(finder);
			m_targetVID = finder.targetVID;

			if (m_targetVID)
				target = CHARACTER_MANAGER::instance().Find(m_targetVID);
		}
	}

	if (target &&
	!target->IsDead() &&
	battle_is_attackable(owner, target))
	{
		const long targetX = target->GetX();
		const long targetY = target->GetY();

		owner->SetRotationToXY(targetX, targetY);
		owner->Attack(target, 0);

		TPacketGCAutoHuntAttack packet = {};
		packet.bHeader = HEADER_GC_AUTO_HUNT_ATTACK;
		packet.bRot = static_cast<BYTE>(
			static_cast<int>(owner->GetRotation()) / 5);
		packet.dwVID = owner->GetVID();

		owner->PacketView(&packet, sizeof(packet), owner);
		m_state = AUTO_HUNT_ATTACKING;
	}
	else
	{
		m_targetVID = 0;
		m_state = AUTO_HUNT_SEARCHING;
	}

	return PASSES_PER_SEC(1);
}

void CAutoHunt::Stop()
{
	if (m_event)
		event_cancel(&m_event);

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
