#include "stdafx.h"
#include "autohunt.h"

#include "char.h"
#include "config.h"

#include "battle.h"
#include "char_manager.h"
#include "sectree.h"
#include "utils.h"
#include "desc.h"

static const long AUTO_HUNT_SEARCH_RANGE = 3000;
static const long AUTO_HUNT_ATTACK_RANGE = 300;

static void SendAutoHuntTarget(LPCHARACTER owner, DWORD targetVID)
{
	if (!owner || !owner->GetDesc())
		return;

	TPacketGCAutoHuntAttack packet = {};
	packet.bHeader = HEADER_GC_AUTO_HUNT_ATTACK;
	packet.dwTargetVID = targetVID;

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
		SendAutoHuntTarget(owner, 0);
		m_event = NULL;
		m_targetVID = 0;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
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
		SendAutoHuntTarget(owner, 0);
		m_state = AUTO_HUNT_SEARCHING;
	}
	else
	{
		m_targetVID = target->GetVID();

		const long distance = DISTANCE_APPROX(
			owner->GetX() - target->GetX(),
			owner->GetY() - target->GetY());

		SendAutoHuntTarget(owner, m_targetVID);

		m_state = distance <= AUTO_HUNT_ATTACK_RANGE
			? AUTO_HUNT_ATTACKING
			: AUTO_HUNT_MOVING;
	}

	return PASSES_PER_SEC(1);
}

void CAutoHunt::Stop()
{
	LPCHARACTER owner = m_owner;
	SendAutoHuntTarget(owner, 0);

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