//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"
#include "c_portal_pointpush.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_Portal_PointPush, DT_PortalPointPush, CPortal_PointPush )
	RecvPropBool( RECVINFO( m_bEnabled ) ),
	RecvPropFloat( RECVINFO( m_flMagnitude ) ),
	RecvPropFloat( RECVINFO( m_flRadius ) ),
	RecvPropFloat( RECVINFO( m_flInnerRadius ) ),
	RecvPropFloat( RECVINFO( m_flConeOfInfluence ) ),
END_RECV_TABLE()


C_Portal_PointPush::C_Portal_PointPush( void )
{
}


void C_Portal_PointPush::Spawn( void )
{
	BaseClass::Spawn();
}


void C_Portal_PointPush::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if( type == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( gpGlobals->curtime + 0.05f );
	}
}


void C_Portal_PointPush::ClientThink( void )
{
	PushThink();
}
