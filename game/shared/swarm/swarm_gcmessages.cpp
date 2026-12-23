//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: Provides names for GC message types for Swarm
//
//=============================================================================


#include "cbase.h"
#include "gcsdk/gcsdk.h"
#include "swarm_gcmessages.h"

//-----------------------------------------------------------------------------
// Purpose: A big array of message types for keeping track of their names
//-----------------------------------------------------------------------------
GCSDK::MsgInfo_t g_MsgInfo[] =
{
	DECLARE_GC_MSG( k_EMsgGCGenericReply ),

	DECLARE_GC_MSG( k_EMsgGCKVCommand ),
	DECLARE_GC_MSG( k_EMsgGCKVCommandResponse ),
};

void InitGCSwarmMessageTypes()
{
	static GCSDK::CMessageListRegistration m_reg( g_MsgInfo, Q_ARRAYSIZE(g_MsgInfo) );
}

