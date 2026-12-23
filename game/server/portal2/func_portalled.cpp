//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume which forwards an output when an entity portals using a portal
//			in its area to either depart or arrive.
//
// $NoKeywords: $
//======================================================================================//

#include "cbase.h"
#include "func_portalled.h"
#include "prop_portal.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( func_portalled, CFunc_Portalled );

BEGIN_DATADESC( CFunc_Portalled )
	DEFINE_KEYFIELD( m_bFireOnPlayer, FIELD_BOOLEAN, "FireOnPlayer" ),
	DEFINE_KEYFIELD( m_bFireOnDeparture, FIELD_BOOLEAN, "FireOnDeparture" ),
	DEFINE_KEYFIELD( m_bFireOnArrival, FIELD_BOOLEAN, "FireOnArrival" ),

	DEFINE_OUTPUT( m_OnEntityPrePortalled, "OnEntityPrePortalled" ),
	DEFINE_OUTPUT( m_OnEntityPostPortalled, "OnEntityPostPortalled" ),
END_DATADESC()

void CFunc_Portalled::PortalPlacedInsideBounds( CProp_Portal* pPortal )
{
	pPortal->SetFuncPortalled( this );
}

void CFunc_Portalled::OnPrePortalled( CBaseEntity *pOther, bool bDeparting )
{
	if( bDeparting )
	{
		if( !m_bFireOnDeparture )
			return;
	}
	else
	{
		if( !m_bFireOnArrival )
			return;
	}

	if( m_bFireOnPlayer && pOther->IsPlayer() )
	{
		m_OnEntityPrePortalled.FireOutput( pOther, this );
	}
}

void CFunc_Portalled::OnPostPortalled( CBaseEntity *pOther, bool bDeparting )
{
	if( bDeparting )
	{
		if( !m_bFireOnDeparture )
			return;
	}
	else
	{
		if( !m_bFireOnArrival )
			return;
	}

	if( m_bFireOnPlayer && pOther->IsPlayer() )
	{
		m_OnEntityPostPortalled.FireOutput( pOther, this );
	}
}

