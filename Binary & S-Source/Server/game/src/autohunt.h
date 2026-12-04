#ifndef __INC_METIN_II_AUTOHUNT_H__
#define __INC_METIN_II_AUTOHUNT_H__

//auto_hunt: server-side state, actions, and configuration interface.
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
	AUTO_HUNT_ACTION_USE_ITEM = 2,
	AUTO_HUNT_ACTION_STOP = 3
};

enum { AUTO_HUNT_PROFILE_COUNT = 10, AUTO_HUNT_PROFILE_NAME_BYTES = 16 };

class CAutoHunt
{
	public:
		explicit CAutoHunt(CHARACTER* owner);
		~CAutoHunt();

		bool Start();
		void Stop();
		bool IsRunning() const;
		bool RefreshSubscription();
		bool HasActiveSubscription() const;
		EAutoHuntState GetState() const;
		void SetManualTarget(LPCHARACTER victim);
		void ClearConfiguration();
		bool SetSkill(DWORD skillVnum, DWORD cooldownSeconds = 0);
		bool SetItemSlot(WORD itemCell, BYTE autoHuntSlot, DWORD value = 0);
		bool ClearItemSlot(BYTE autoHuntSlot);
		void SetSkillsEnabled(bool enabled);
		bool SetDragonBuffMask(BYTE mask);
		BYTE GetDragonBuffMask() const { return m_dragonBuffMask; }
		bool IsCastingDragonBuff(DWORD skillVnum) const;
		bool UseDragonBuffSkill(DWORD skillVnum);
		void SetPotionsEnabled(bool enabled);
		bool SaveConfiguration(bool resumeOnLogin);
		void LoadConfiguration();
	bool SaveProfile(BYTE profileIndex, const char* profileNameHex);
	bool LoadProfile(BYTE profileIndex);
	void SendProfileListToClient();
		void SetResumeOnLogin(bool enabled);
		bool SetTargetOptions(bool levelFilterEnabled, bool metinsOnly,
			int minLevelOffset, int maxLevelOffset);
		bool SetFocusRange(bool enabled, int rangeMeters);
		bool SetAutoReviveEnabled(bool enabled);
	void SyncClientState();

		int OnPulse();

	private:
		DynamicCharacterPtr m_owner;
		LPEVENT m_event;
		EAutoHuntState m_state;
		DWORD m_targetVID;
		DWORD m_manualTargetVID;
		DWORD m_skillVnums[12];
		DWORD m_skillCooldowns[12];
		DWORD m_skillNextUseTimes[12];
		BYTE m_skillCount;
		BYTE m_nextSkillIndex;
		bool m_skillsEnabled;
		BYTE m_dragonBuffMask;
		DWORD m_dragonBuffNextUseTimes[3];
		DWORD m_dwCastingDragonBuff;
		bool m_potionsEnabled;
		WORD m_itemCells[12];
		DWORD m_itemValues[12];
		bool m_itemUsed[12];
		DWORD m_itemPendingUntil[12];
		DWORD m_itemNextUseTimes[12];
		DWORD m_dwNextActionTime;
		bool m_levelFilterEnabled;
		bool m_metinsOnly;
		bool m_focusEnabled;
		int m_focusRangeMeters;
		int m_minLevelOffset;
		int m_maxLevelOffset;
		bool m_autoReviveEnabled;
		DWORD m_dwNextReviveAttemptTime;
	BYTE m_currentProfile;
		bool PrepareConfiguredEffects(LPCHARACTER owner, DWORD now);
		void SendConfigurationToClient(bool active);
};

#endif
