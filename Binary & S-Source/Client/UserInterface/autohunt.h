#pragma once
//auto_hunt: shared client/server packet layout and action identifiers.
#include <Python27/bitset.h>
#include <minwindef.h>
enum headerAutoHunt
{
	HEADER_GC_AUTO_HUNT_ATTACK = 154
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
