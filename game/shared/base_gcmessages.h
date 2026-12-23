//====== Copyright (C), Valve Corporation, All rights reserved. =======
//
// Purpose: This file defines all of our over-the-wire net protocols for the
//			Game Coordinator for all games.  Message structs themselves are
//			defined in base_gcmessages.proto.
//
//=============================================================================

#ifndef BASE_GCMESSAGES_H
#define BASE_GCMESSAGES_H
#ifdef _WIN32
#pragma once
#endif

// Protobuf headers interfere with the valve min/max/malloc overrides. so we need to do all
// this funky wrapping to make the include happy.
#include <tier0/valve_minmax_off.h>
#include "base_gcmessages.pb.h"
#include <tier0/valve_minmax_on.h>

#pragma pack( push, 1 )

enum EGCBaseMsg
{
	k_EMsgGCGameBase =							4000,

	k_EMsgGCSystemMessage =						k_EMsgGCGameBase + 1, // broadcast announcements from the GC
	k_EMsgGCReplicateConVars =					k_EMsgGCGameBase + 2, // GC => client
	k_EMsgGCConVarUpdated =						k_EMsgGCGameBase + 3, // GC => client

	// Matchmaking messages
	k_EMsgGCMatchmakingBase =					4500,
	k_EMsgGCInviteToParty =						k_EMsgGCMatchmakingBase + 1, // inviting another player to your party
	k_EMsgGCInvitationCreated =					k_EMsgGCMatchmakingBase + 2, // sent from GC to sender
	k_EMsgGCPartyInviteResponse =				k_EMsgGCMatchmakingBase + 3, // client accepting a party invite
	k_EMsgGCKickFromParty =						k_EMsgGCMatchmakingBase + 4, // sent from party leader to GC to kick a player from the party
	k_EMsgGCLeaveParty = 						k_EMsgGCMatchmakingBase + 5, // sent from party member to GC to leave a party
	k_EMsgGCServerAvailable =					k_EMsgGCMatchmakingBase + 6, // send from a dedicated server when its ready
	k_EMsgGCClientConnectToServer =				k_EMsgGCMatchmakingBase + 7, // sent to a client to connect to a server
	k_EMsgGCGameServerInfo =					k_EMsgGCMatchmakingBase + 8, // send from a dedicated server for server address information
	k_EMsgGCError =								k_EMsgGCMatchmakingBase + 9, // sent from GC to client telling client about an error

	k_EMsgGCReplay_UploadedToYouTube =			k_EMsgGCMatchmakingBase + 10, // client => GC
};

// If you must define a message struct for one of these types it should go here. A better
// option would be to add your new message to base_gcmessages.proto.

enum EGCBaseProtoObjectTypes
{
	k_EProtoObjectTypesBase =					1000,
	k_EProtoObjectPartyInvite =					k_EProtoObjectTypesBase + 1,
	k_EProtoObjectLobbyInvite =					k_EProtoObjectTypesBase + 2,

	// game specific type IDs start from this
	k_EProtoObjectTypesGameBase =				2000,
};

#pragma pack( pop )

#endif
