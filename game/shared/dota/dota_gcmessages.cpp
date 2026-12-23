//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: Provides names for GC message types for DOTA
//
//=============================================================================
#include "cbase.h"
#include "gcsdk/gcsdk.h"
#include "dota_gcmessages.h"

// Response codes strings for GC results.
const char* GCResponseString[MSG_RESPONSE_COUNT] =
{
	"k_EGCMsgResponseOK",			// Request succeeded
	"k_EGCMsgResponseDenied",		// Request denied
	"k_EGCMsgResponseServerError",	// Request failed due to a temporary server error
	"k_EGCMsgResponseTimeout",		// Request timed out
	"k_EGCMsgResponseInvalid",		// Request was corrupt
	"k_EGCMsgResponseNoMatch",		// Could not find a match for the request
	"k_EGCMsgResponseUnknownError",	// Request failed with an unknown error
	"k_EGCMsgResponseNotLoggedOn",	// Client not logged on to steam
};


//-----------------------------------------------------------------------------
// Purpose: A big array of message types for keeping track of their names
//-----------------------------------------------------------------------------
GCSDK::MsgInfo_t g_MsgInfo[] =
{
	DECLARE_GC_MSG( k_EMsgGCVerifyCacheSubscription ),
	DECLARE_GC_MSG( k_EMsgGCHeroStandings ),
	//Dev.
	DECLARE_GC_MSG( k_EMsgGCDev_GrantWarKill ),
};

void InitGCDOTAMessageTypes()
{
	static GCSDK::CMessageListRegistration m_reg( g_MsgInfo, Q_ARRAYSIZE(g_MsgInfo) );
}

