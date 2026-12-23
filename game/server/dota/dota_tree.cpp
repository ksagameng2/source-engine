//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "dota\dota_fog_of_war.h"
#include "dota_tree.h"
#include "dota_gridnav.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


LINK_ENTITY_TO_CLASS( ent_dota_tree, CDOTA_Tree );


/*
IMPLEMENT_SERVERCLASS_ST( CDOTA_Item, DT_DOTA_Item )
	SendPropInt( SENDINFO( m_iCurrentCharges ), 5, SPROP_UNSIGNED ),
END_SEND_TABLE()
*/

#define TREE_RADIUS	128


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output : 
//-----------------------------------------------------------------------------
void CDOTA_Tree::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

#ifdef DOTA_TREE_USE_FOW
	m_nOccluderIndex = g_DOTAFogOfWarSystem.GetFoW()->AddOccluder( true );

	Vector vLocation = GetAbsOrigin();

	g_DOTAFogOfWarSystem.GetFoW()->UpdateOccluderSize( m_nOccluderIndex, TREE_RADIUS );
	g_DOTAFogOfWarSystem.GetFoW()->UpdateOccluderLocation( m_nOccluderIndex, vLocation );
	g_DOTAFogOfWarSystem.GetFoW()->UpdateOccluderHeightGroup( m_nOccluderIndex, g_DOTAFogOfWarSystem.FindHeightLevelForEntity( this ) );
#endif	// #ifdef DOTA_TREE_USE_FOW

	m_pObstructionRecord = NULL;
	g_GridNav.SetTreeBlocked( GetAbsOrigin(), true, m_pObstructionRecord );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : 
// Output : 
//-----------------------------------------------------------------------------
void CDOTA_Tree::SetActive( bool bActive, bool bCheckDirty )
{
	BaseClass::SetActive( bActive, bCheckDirty );

	if ( !bActive )
	{
		// Make the tree reappear in 60 seconds
		g_CDOTA_BinaryObjectSystem.ActivateIn( this, 60.0f );
	}

#ifdef DOTA_TREE_USE_FOW
	g_DOTAFogOfWarSystem.GetFoW()->EnableOccluder( m_nOccluderIndex, bActive );
#endif // #ifdef DOTA_TREE_USE_FOW

	g_GridNav.SetTreeBlocked( GetAbsOrigin(), bActive, m_pObstructionRecord );
}

void CDOTA_Tree::Precache( void )
{
	PrecacheModel( STRING( GetModelName() ) );

	BaseClass::Precache();
}
