//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================


#include "cbase.h"
#include "gcsdk/gcsdk_auto.h"
#include "base_gcmessages.h"
#include "lobby.h"
#include "gcsdk/accountdetails.h"

using namespace GCSDK;

#ifdef GC
void CLobbyInvite::YldInitFromPlayerGroup( GCSDK::IPlayerGroup *pPlayerGroup )
{
	const char *szAccountName = "Unknown Player";
	CAccountDetails *pDetails = GGCBase()->YieldingGetAccountDetails( pPlayerGroup->GetLeader() );
	if ( pDetails )
	{
		szAccountName = pDetails->GetPersonaName();
	}

	SetGroupID( pPlayerGroup->GetGroupID() );
	SetSenderID( pPlayerGroup->GetLeader().ConvertToUint64() );
	SetSenderName( szAccountName );
}
#endif