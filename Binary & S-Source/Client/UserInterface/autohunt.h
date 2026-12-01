#pragma once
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
	WORD	wReserved;
	DWORD	dwTargetVID;
} TPacketGCAutoHuntAttack;