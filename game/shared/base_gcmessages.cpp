//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: Provides names for GC message types for TF
//
//=============================================================================


#include "cbase.h"
#include "gcsdk/gcsdk_auto.h"
#include "base_gcmessages.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: A big array of message types for keeping track of their names
//-----------------------------------------------------------------------------
GCSDK::MsgInfo_t g_BaseMsgInfo[] =
{
	DECLARE_GC_MSG( k_EMsgGCSystemMessage ),
	DECLARE_GC_MSG( k_EMsgGCInviteToParty ),
	DECLARE_GC_MSG( k_EMsgGCInvitationCreated ),
	DECLARE_GC_MSG( k_EMsgGCPartyInviteResponse ),
	DECLARE_GC_MSG( k_EMsgGCKickFromParty ),
	DECLARE_GC_MSG( k_EMsgGCLeaveParty ),
	DECLARE_GC_MSG( k_EMsgGCServerAvailable ),
	DECLARE_GC_MSG( k_EMsgGCClientConnectToServer ),
	DECLARE_GC_MSG( k_EMsgGCGameServerInfo ),
	DECLARE_GC_MSG( k_EMsgGCError ),

	DECLARE_GC_MSG( k_EMsgGCReplicateConVars ),
	DECLARE_GC_MSG( k_EMsgGCConVarUpdated ),

	DECLARE_GC_MSG( k_EMsgGCReplay_UploadedToYouTube ),
};

void InitGCBaseMessageTypes()
{
	static GCSDK::CMessageListRegistration m_reg( g_BaseMsgInfo, Q_ARRAYSIZE(g_BaseMsgInfo) );
}

