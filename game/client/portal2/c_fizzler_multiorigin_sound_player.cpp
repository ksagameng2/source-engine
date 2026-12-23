//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: An entity which plays a multi-origin sound from all members of the fizzler
//			autolist.
//
// $NoKeywords: $
//======================================================================================//

#include "cbase.h"

#include "c_fizzler_multiorigin_sound_player.h"
#include "c_trigger_portal_cleanser.h"
#include "soundinfo.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( ClientFizzlerMultiOriginSoundPlayer, DT_FizzlerMultiOriginSoundPlayer, FizzlerMultiOriginSoundPlayer )
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( fizzler_multiorigin_sound_player, ClientFizzlerMultiOriginSoundPlayer );

bool ClientFizzlerMultiOriginSoundPlayer::GetSoundSpatialization( SpatializationInfo_t& info )
{
	bool didFindOrigin = false;

	const CUtlVector< ITriggerPortalCleanserAutoList* >& fizzlers = C_TriggerPortalCleanser::AutoList();
	if( fizzlers.Count() > 0 && info.m_pUtlVecMultiOrigins )
	{
		// Set the first origin
		didFindOrigin = GetSoundSpatializationFromFizzler( info, assert_cast<C_TriggerPortalCleanser*>( fizzlers[0] ) );

		RANDOM_CEG_TEST_SECRET();

		// Add the other origins
		info.m_pUtlVecMultiOrigins->EnsureCapacity( fizzlers.Count() - 1 );
		for( int i = 1; i < fizzlers.Count(); ++i )
		{
			C_TriggerPortalCleanser* pFizzler = assert_cast<C_TriggerPortalCleanser*>( fizzlers[i] );
			Vector origin;
			SpatializationInfo_t fizzlerInfo = info;
			fizzlerInfo.pOrigin = &origin;
			if( GetSoundSpatializationFromFizzler( fizzlerInfo, pFizzler ) )
			{
				info.m_pUtlVecMultiOrigins->AddToTail( origin );
				didFindOrigin = true;
			}
		}
	}

	return didFindOrigin;
}

bool ClientFizzlerMultiOriginSoundPlayer::GetSoundSpatializationFromFizzler( SpatializationInfo_t& info, C_TriggerPortalCleanser* pFizzler ) const
{
	if( pFizzler && pFizzler->IsEnabled() )
		return pFizzler->GetSoundSpatialization( info );

	return false;
}
