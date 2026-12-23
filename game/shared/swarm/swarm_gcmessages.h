//====== Copyright (C), Valve Corporation, All rights reserved. =======
//
// Purpose: This file defines all of our over-the-wire net protocols for the
//			Game Coordinator for Swarm.  Note that we never use types
//			with undefined length (like int).  Always use an explicit type 
//			(like int32).
//
//=============================================================================

#ifndef SWARM_GCMESSAGES_H
#define SWARM_GCMESSAGES_H
#ifdef _WIN32
#pragma once
#endif

#include "generic_gcmessages.h"

enum EGCMsgSwarm
{
	k_EMsgGCSwarmDummy =						k_EMsgGCModBase + 1,
};

// generic zero-length message struct
struct MsgGCSwarmDummy_t
{

};

#endif