#ifndef __INC_METIN_II_AUTOHUNT_H__
#define __INC_METIN_II_AUTOHUNT_H__

#include "char.h"
#include "event.h"

enum headerAutoHunt
{
	HEADER_GC_AUTO_HUNT_ATTACK = 154
};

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



typedef struct packet_auto_hunt_attack
{
	BYTE	bHeader;
	BYTE	bRot;
	WORD	wReserved;
	DWORD	dwTargetVID;
} TPacketGCAutoHuntAttack;

class CAutoHunt
{
	public:
		explicit CAutoHunt(CHARACTER* owner);
		~CAutoHunt();

		bool Start();
		void Stop();
		bool IsRunning() const;
		EAutoHuntState GetState() const;
		bool CanAttackTarget(LPCHARACTER victim);

		int OnPulse();

	private:
		DynamicCharacterPtr m_owner;
		LPEVENT m_event;
		EAutoHuntState m_state;
		DWORD m_targetVID;
};

#endif