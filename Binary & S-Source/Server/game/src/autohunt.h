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
	WORD	wAction;
	DWORD	dwTargetVID;
	DWORD	dwSkillVnum;
	WORD	wItemCell;
} TPacketGCAutoHuntAttack;

enum EAutoHuntAction
{
	AUTO_HUNT_ACTION_TARGET = 0,
	AUTO_HUNT_ACTION_USE_SKILL = 1,
	AUTO_HUNT_ACTION_USE_ITEM = 2
};

class CAutoHunt
{
	public:
		explicit CAutoHunt(CHARACTER* owner);
		~CAutoHunt();

		bool Start();
		void Stop();
		bool IsRunning() const;
		bool HasActiveSubscription() const;
		EAutoHuntState GetState() const;
		bool CanAttackTarget(LPCHARACTER victim);
		void ClearConfiguration();
		bool SetSkill(DWORD skillVnum);
		bool SetItemSlot(WORD itemCell, BYTE autoHuntSlot);

		int OnPulse();

	private:
		DynamicCharacterPtr m_owner;
		LPEVENT m_event;
		EAutoHuntState m_state;
		DWORD m_targetVID;
		DWORD m_skillVnums[12];
		DWORD m_skillCooldowns[12];
		DWORD m_skillNextUseTimes[12];
		BYTE m_skillCount;
		BYTE m_nextSkillIndex;
		WORD m_itemCells[12];
		bool m_itemUsed[12];
		DWORD m_dwNextActionTime;
};

#endif
