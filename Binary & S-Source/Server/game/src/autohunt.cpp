#include "stdafx.h"
#include "autohunt.h"

#include "char.h"
#include "config.h"

EVENTINFO(auto_hunt_event_info)
{
	DynamicCharacterPtr character;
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
	: m_owner(owner),
	  m_event(NULL),
	  m_state(AUTO_HUNT_STOPPED)
{
}

CAutoHunt::~CAutoHunt()
{
	Stop();
	m_owner = NULL;
}

bool CAutoHunt::Start()
{
	if (!m_owner || !m_owner->IsPC() || !m_owner->GetDesc())
		return false;

	if (m_event)
		return true;

	auto_hunt_event_info* info =
		AllocEventInfo<auto_hunt_event_info>();

	info->character = m_owner;
	m_state = AUTO_HUNT_SEARCHING;
	m_event = event_create(auto_hunt_event, info, PASSES_PER_SEC(1));

	if (!m_event)
	{
		m_state = AUTO_HUNT_STOPPED;
		return false;
	}

	return true;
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

int CAutoHunt::OnPulse()
{
	if (!m_owner || !m_owner->IsPC() || !m_owner->GetDesc())
	{
		m_event = NULL;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	if (m_owner->IsDead() ||
		m_owner->IsStun() ||
		m_owner->IsObserverMode() ||
		m_owner->IsWarping() ||
		!m_owner->CanMove())
	{
		m_event = NULL;
		m_state = AUTO_HUNT_STOPPED;
		return 0;
	}

	// Etapa 1: apenas mantém o ciclo de vida do evento.
	// Busca, movimento e combate serão adicionados em etapas posteriores.
	return PASSES_PER_SEC(1);
}