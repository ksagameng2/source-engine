//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: Game rules for Paint.
//
//=============================================================================//

#include "cbase.h"
#include "paint_mp_gamerules.h"
#include "ammodef.h"
//#include "hl2_shareddefs.h"
#include "paint_shareddefs.h"

#ifdef CLIENT_DLL

#else
	#include "player.h"
	#include "game.h"
	#include "gamerules.h"
	#include "teamplay_gamerules.h"
	#include "paint_player.h"
	#include "globalstate.h"
	#include "ai_basenpc.h"
	#include "portal/weapon_physcannon.h"
	#include "props.h"		// For props flags used in making the portal weight box
	#include "datacache/imdlcache.h"	// For precaching box model

	extern ConVar sv_can_carry_both_guns;
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// make player be a box
static PaintViewVectors g_PaintViewVectors(
											Vector( 0, 0, 64 ),       //VEC_VIEW (m_vView) 

											Vector(-16, -16, 0 ),	  //VEC_HULL_MIN (m_vHullMin)
											Vector( 16,  16,  32 ),	  //VEC_HULL_MAX (m_vHullMax)

											Vector(-16, -16, 0 ),	  //VEC_DUCK_HULL_MIN (m_vDuckHullMin)
											Vector( 16,  16,  32 ),	  //VEC_DUCK_HULL_MAX	(m_vDuckHullMax)
											Vector( 0, 0, 28 ),		  //VEC_DUCK_VIEW		(m_vDuckView)

											Vector(-10, -10, -10 ),	  //VEC_OBS_HULL_MIN	(m_vObsHullMin)
											Vector( 10,  10,  10 ),	  //VEC_OBS_HULL_MAX	(m_vObsHullMax)

											Vector( 0, 0, 14 ),		  //VEC_DEAD_VIEWHEIGHT (m_vDeadViewHeight)

											Vector(-16, -16, 0 ),	  //VEC_CROUCH_TRACE_MIN (m_vCrouchTraceMin)
											Vector( 16,  16,  60 )	  //VEC_CROUCH_TRACE_MAX (m_vCrouchTraceMax)
											);


REGISTER_GAMERULES_CLASS( CPaintMPGameRules )

BEGIN_NETWORK_TABLE_NOBASE( CPaintMPGameRules, DT_PaintMPGameRules )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( paint_mp_gamerules, CPaintMPGameRulesProxy )
IMPLEMENT_NETWORKCLASS_ALIASED( PaintMPGameRulesProxy, DT_PaintMPGameRulesProxy )


#ifdef CLIENT_DLL
	void RecvProxy_PaintMPGameRules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
	{
		CPaintMPGameRules *pRules = PaintMPGameRules();
		Assert( pRules );
		*pOut = pRules;
	}

	BEGIN_RECV_TABLE( CPaintMPGameRulesProxy, DT_PaintMPGameRulesProxy )
	RecvPropDataTable( "paint_mp_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_PaintMPGameRules ), RecvProxy_PaintMPGameRules )
	END_RECV_TABLE()
#else
	void* SendProxy_PaintMPGameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
	{
		CPaintMPGameRules *pRules = PaintMPGameRules();
		Assert( pRules );
		pRecipients->SetAllRecipients();
		return pRules;
	}

	BEGIN_SEND_TABLE( CPaintMPGameRulesProxy, DT_PaintMPGameRulesProxy )
	SendPropDataTable( "paint_mp_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_PaintMPGameRules ), SendProxy_PaintMPGameRules )
	END_SEND_TABLE()
#endif


//-----------------------------------------------------------------------------
// Purpose:
// Input  :
// Output :
//-----------------------------------------------------------------------------
CPaintMPGameRules::CPaintMPGameRules()
{
#ifndef CLIENT_DLL
	g_pCVar->FindVar( "sv_maxreplay" )->SetValue( "1.5" );

	if ( !GlobalEntity_IsInTable( "player_regenerates_health" ) )
		GlobalEntity_Add( MAKE_STRING("player_regenerates_health"), gpGlobals->mapname, GLOBAL_ON );
	else
		GlobalEntity_SetState( MAKE_STRING("player_regenerates_health"), GLOBAL_ON );
#endif
}



const char *CPaintMPGameRules::GetGameDescription()
{
	return "Paint";
}


const CViewVectors *CPaintMPGameRules::GetViewVectors() const
{
	return &g_PaintViewVectors;
}


#ifndef CLIENT_DLL

bool CPaintMPGameRules::CanHavePlayerItem( CBasePlayer *pPlayer, CBaseCombatWeapon *pItem )
{
	if ( pPlayer->GetActiveWeapon() )
	{
		if ( ( FClassnameIs( pPlayer->GetActiveWeapon(), "weapon_paintgun" ) && FClassnameIs( pItem, "weapon_portalgun" ) ) ||
			 ( FClassnameIs( pPlayer->GetActiveWeapon(), "weapon_portalgun" ) && FClassnameIs( pItem, "weapon_paintgun" ) ) )
		{
			return sv_can_carry_both_guns.GetBool();
		}
	}

	return BaseClass::CanHavePlayerItem( pPlayer, pItem );
}

#endif


int CPaintMPGameRules::WeaponShouldRespawn( CBaseCombatWeapon *pWeapon )
{
	return GR_WEAPON_RESPAWN_NO;
}
