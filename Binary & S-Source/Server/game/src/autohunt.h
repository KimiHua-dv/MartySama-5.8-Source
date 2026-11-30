#ifndef __INC_METIN_II_AUTOHUNT_H__
#define __INC_METIN_II_AUTOHUNT_H__

#include "event.h"

class CHARACTER;

enum EAutoHuntState
{
	AUTO_HUNT_STOPPED,
	AUTO_HUNT_SEARCHING,
	AUTO_HUNT_MOVING,
	AUTO_HUNT_ATTACKING,
	AUTO_HUNT_USING_SKILL,
	AUTO_HUNT_RETURNING,
	AUTO_HUNT_PAUSED
};

class CAutoHunt
{
	public:
		explicit CAutoHunt(CHARACTER* owner);
		~CAutoHunt();

		bool Start();
		void Stop();
		bool IsRunning() const;
		EAutoHuntState GetState() const;

		int OnPulse();

	private:
		CHARACTER* m_owner;
		LPEVENT m_event;
		EAutoHuntState m_state;
};

#endif