//====== Copyright (C), Valve Corporation, All rights reserved. =======
//
// Purpose: This file defines all of our over-the-wire net protocols for the
//			Game Coordinator for DotA.  Note that we never use types
//			with undefined length (like int).  Always use an explicit type 
//			(like int32).
//
//=============================================================================

#ifndef DOTA_GCMESSAGES_H
#define DOTA_GCMESSAGES_H
#ifdef _WIN32
#pragma once
#endif

enum EGCMsg
{
	k_EMsgGCDOTABase =								5000,
	k_EMsgGCGeneralResponse =						k_EMsgGCDOTABase + 1,
	k_EMsgGCVerifyCacheSubscription =				k_EMsgGCDOTABase + 2,
	k_EMsgGCHeroStandings =							k_EMsgGCDOTABase + 3,

	// Development only messages
	k_EMsgGCDOTADEVBase =							6000,
	k_EMsgGCDev_GrantWarKill =						k_EMsgGCDOTADEVBase + 1, // just an example. Put dev-mode messages here
};


enum EGCMsgResponse
{
	k_EGCMsgResponseOK = 0,				// Request general success
	k_EGCMsgResponseDenied = 1,			// Request general denial
	k_EGCMsgResponseServerError = 2,	// Request failed due to a temporary server error
	k_EGCMsgResponseTimeout = 3,		// Request timed out
	k_EGCMsgResponseInvalid = 4,		// Request was corrupt
	k_EGCMsgResponseNoMatch = 5,		// Could not find a match for the request
	k_EGCMsgResponseUnknownError = 6,	// Request failed with an unknown error
	k_EGCMsgResponseNotLoggedOn = 7,	// Client not logged on to steam
	k_EGCMsgFailedToCreate = 8,			// Failed to create whatever object the GC was asked to create

	// Keep this as last.
	MSG_RESPONSE_COUNT
};

extern const char* GCResponseString[MSG_RESPONSE_COUNT];


// k_EMsgGCGeneralResponse
struct MsgGCGeneralResponse_t
{
	EGCMsgResponse	m_nResponse;
};


// k_EMsgGCVerifyCacheSubscription
struct MsgGCVerifyCacheSubscription_t
{
	uint64 m_ulSteamID;
};


// k_EMsgGCHeroStandings
struct MsgGCHeroStandingsData_t
{
	uint8	m_unHeroID;
	bool	m_bWin;
};

#endif
