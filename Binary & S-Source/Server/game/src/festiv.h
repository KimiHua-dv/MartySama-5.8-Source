#ifndef __INC_FESTIV_H__
#define __INC_FESTIV_H__

#include <string>

#include "char.h"

namespace Festival
{
    // Identificador do evento.
    static const DWORD FESTIVAL_EVENT_ID = 1;

    // Duração padrão dos ciclos: 24 horas.
    static const DWORD FESTIVAL_DEFAULT_CYCLE_MINUTES = 1440;

    bool DistributeMissionsForAllGuilds(DWORD cycleID);

    bool StartEvent(DWORD cycleDurationMinutes);
    bool CloseEvent();

    void SendOpen(LPCHARACTER ch);
    void SendMission(LPCHARACTER ch);
    bool AcceptMission(LPCHARACTER ch, DWORD templateID);
	
	bool ProcessCycle();
	void OnMetinKilled(LPCHARACTER ch, DWORD metinVnum);
	void OnMonsterKilled(LPCHARACTER ch, DWORD monsterVnum);
	void OnPlayerKilled(LPCHARACTER killer, LPCHARACTER victim, bool isDuel);
	void OnItemCollected(LPCHARACTER ch, DWORD itemVnum, DWORD itemCount);
	
	bool InitializeGuildState(DWORD guildID);
	int GetFestivalConfig(const char* configKey, int defaultValue);
	bool AddGuildPoints(DWORD guildID, DWORD points);
	void SendGuildState(LPCHARACTER ch);
	bool PreparePlayerChestClaims(LPCHARACTER ch);
	bool ClaimPendingChests(LPCHARACTER ch);
	void SendMissionProgress(LPCHARACTER ch, DWORD templateID);
	bool RenewGuildMissions(LPCHARACTER ch);
	void SendGuildRanking(LPCHARACTER ch);
	void SendChestRewards(LPCHARACTER ch);
	void SendPlayerParticipations(LPCHARACTER ch);
	void SendGuildParticipations(LPCHARACTER ch);
}

enum EFestivalGuildHeader
{
	HEADER_CG_FESTIVAL = 115,
	HEADER_GC_FESTIVAL
};

enum EFestivalGuildSubHeader
{
	FEST_GUILD_OPEN = 0,
	FEST_GC_MISSION_LIST,
	FEST_CG_ACCEPT_MISSION,
	FEST_GC_GUILD_STATE,
	FEST_CG_CLAIM_PENDING,
	FEST_GC_MISSION_UPDATE,
	FEST_CG_RENEW_MISSIONS,
	 FEST_CG_REQUEST_RANKING,
	FEST_GC_RANKING,
	FEST_GC_CHEST_REWARDS,
	FEST_CG_REQUEST_PARTICIPATIONS,
	FEST_GC_PARTICIPATIONS,
	FEST_CG_REQUEST_GUILD_PARTICIPATIONS,
	FEST_GC_GUILD_PARTICIPATIONS
};


#pragma pack(push, 1)

typedef struct SFestivalGuildParticipationList
{
	WORD count;
} TPacketGCFestivalGuildParticipationList;

typedef struct SFestivalGuildParticipationEntry
{
	DWORD points;
	BYTE status;
	char player_name[CHARACTER_NAME_MAX_LEN + 1];
	char mission_title[101];
} TPacketGCFestivalGuildParticipationEntry;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct SFestivalParticipationList
{
    WORD count;
} TPacketGCFestivalParticipationList;

typedef struct SFestivalParticipationEntry
{
    DWORD mission_id;
    DWORD points;
    BYTE status;
    char title[101];
} TPacketGCFestivalParticipationEntry;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct SFestivalChestRewardList
{
    WORD count;
} TPacketGCFestivalChestRewardList;

typedef struct SFestivalChestRewardEntry
{
    BYTE chest_index;
    DWORD required_points;
    DWORD vnum;
    DWORD weight;
    WORD min_count;
    WORD max_count;
} TPacketGCFestivalChestRewardEntry;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct SFestivalGuildRankingList
{
    BYTE count;
} TPacketGCFestivalRankingList;

typedef struct SFestivalGuildRankingEntry
{
    DWORD rank;
    DWORD points;
    BYTE is_self;
    char name[CHARACTER_NAME_MAX_LEN + 1];
} TPacketGCFestivalRankingEntry;

#pragma pack(pop)

#pragma pack(push, 1)
typedef struct SFestivalMissionUpdatePacket
{
    DWORD template_id;
    DWORD progress;
    BYTE status;
} TPacketGCFestivalMissionUpdate;
#pragma pack(pop)

enum EFestivalMissionListStatus
{
    FESTIVAL_LIST_ACTIVE = 0,
    FESTIVAL_LIST_UNAVAILABLE = 1
};

#pragma pack(push, 1)
typedef struct SPacketGCFestivalMissionList
{
    BYTE status;
    WORD count;
} TPacketGCFestivalMissionList;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct SPacketCGFestival
{
	BYTE header;
	BYTE subheader;
	DWORD template_id;
} TPacketCGFestivGuild;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct SPacketGCFestival
{
	BYTE header;
	WORD size;
	BYTE subheader;
} TPacketGCFestival;
#pragma pack(pop)

// Dados internos do servidor; nao fazem parte do formato de rede.
typedef struct SMission
{
	int id;
	std::string title;
	std::string description;
	int points;
	BYTE type;
	int target_vnum;
	int target_count;
	int time_limit;
	BYTE status;
	DWORD progress;
	DWORD remaining_time;
	DWORD player_id;
	bool is_owner;
	std::string player_name;
} TMission;

enum EFestivalMissionStatus
{
	FEST_MISSION_AVAILABLE = 0,
	FEST_MISSION_IN_PROGRESS = 1,
	FEST_MISSION_COMPLETED = 2,
	FEST_MISSION_FAILED = 3
};

#pragma pack(push, 1)
typedef struct SFestivalMissionPacket
{
	DWORD id;
	char title[101];
	char description[256];
	DWORD points;
	BYTE type;
	DWORD target_vnum;
	DWORD target_count;
	DWORD time_limit;
	BYTE status;
	DWORD progress;
	DWORD remaining_time;
	BYTE is_owner;
	char player_name[CHARACTER_NAME_MAX_LEN + 1];
} TFestivalMissionPacket;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct SFestivalGuildStatePacket
{
    DWORD total_points;
    DWORD reward_progress;
    DWORD pending_points;
    BYTE claimed_chests;

    DWORD pending_chest_200;
    DWORD pending_chest_500;
    DWORD pending_chest_1000;
    DWORD pending_chest_1500;
    DWORD pending_chest_2000;
	
	DWORD accepted_missions;
	// Informacoes individuais e renovacao da guilda.
    DWORD personal_contribution;
    DWORD contribution_rank;
    DWORD renewal_count;
    DWORD next_renewal_seconds;
	// Informacoes gerais da edicao do Festival.
    DWORD event_remaining_seconds;
    char event_started_at[20];
    char event_ends_at[20];
} TPacketGCFestivalGuildState;
#pragma pack(pop)

#endif
