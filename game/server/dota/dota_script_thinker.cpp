//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "cbase.h"
#include "particle_parse.h"
#include "dota_npc_base.h"

CDOTA_BaseNPC *Thinker_Create( CBaseEntity *pEntity, CBaseEntity *pAbility, const char *pScriptName, KeyValues *pKV, Vector vOrigin, int iTeam, bool bExactPosition )
{
	CDOTA_BaseNPC *pThinker = DOTA_Character_ScriptSpawn( "npc_dota_units_base", vOrigin );

	Vector vReturnPosition = vOrigin;
	if ( bExactPosition || FindClearSpaceForUnit( pThinker, vOrigin, vReturnPosition ) )
	{
		pThinker->SetAbsOrigin( vReturnPosition );
		pThinker->ChangeTeam( iTeam );
		pThinker->AddNewModifier( pEntity, pAbility, pScriptName, pKV );
		pThinker->SetPhantomState( true );
	}

	return pThinker;
}
