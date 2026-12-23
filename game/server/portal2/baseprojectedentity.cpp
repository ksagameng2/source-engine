//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: File for the common functionality between game objects that recursively 
//			"flow" through portals. These objects will be managed by a baseprojector entity. 
//
//=====================================================================================//

#include "cbase.h"					
#include "baseprojectedentity_shared.h"
#include "info_placement_helper.h"
#include "baseprojector.h"

#include "prop_weightedcube.h"


BEGIN_DATADESC( CBaseProjectedEntity )
	DEFINE_FIELD( m_hHitPortal, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hSourcePortal, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecSourcePortalCenter, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSourcePortalRemoteCenter, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSourcePortalAngle, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSourcePortalRemoteAngle, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecStartPoint, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecEndPoint, FIELD_VECTOR ),
	DEFINE_FIELD( m_hChildSegment, FIELD_EHANDLE ),
	//DEFINE_FIELD( m_hPlacementHelper, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iMaxRemainingRecursions, FIELD_INTEGER ),

	DEFINE_FIELD( m_bCreatePlacementHelper, FIELD_BOOLEAN ),
	
END_DATADESC()


extern void SendProxy_Origin( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

IMPLEMENT_SERVERCLASS_ST( CBaseProjectedEntity, DT_BaseProjectedEntity )
	//upgrade origin and angles to high precision to prevent prediction errors with projected entities.
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO(m_vecOrigin), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropVector( SENDINFO(m_angRotation), -1, SPROP_NOSCALE, 0.0f, HIGH_DEFAULT, SendProxy_Angles ),

	SendPropEHandle( SENDINFO( m_hHitPortal ) ),
	SendPropEHandle( SENDINFO( m_hSourcePortal ) ),

	SendPropVector( SENDINFO( m_vecSourcePortalCenter ), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropVector( SENDINFO( m_vecSourcePortalRemoteCenter ), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),

	SendPropVector( SENDINFO( m_vecSourcePortalAngle ), 0, SPROP_NOSCALE ),
	SendPropVector( SENDINFO( m_vecSourcePortalRemoteAngle ), 0, SPROP_NOSCALE ),

	SendPropVector( SENDINFO( m_vecStartPoint ), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropVector( SENDINFO( m_vecEndPoint ), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),

	SendPropEHandle( SENDINFO( m_hChildSegment ) ),
	SendPropEHandle( SENDINFO( m_hPlacementHelper ) ),

	SendPropInt( SENDINFO( m_iMaxRemainingRecursions ) ),
END_SEND_TABLE()

CBaseProjectedEntity::CBaseProjectedEntity()
{
}

void CBaseProjectedEntity::Spawn( void )
{
	BaseClass::Spawn();
	FindProjectedEndpoints();
}

void CBaseProjectedEntity::OnRestore( void )
{
	BaseClass::OnRestore();

	if( m_bCreatePlacementHelper )
	{
		bool bCreatePlacement = m_hPlacementHelper.Get() == NULL;
		if( bCreatePlacement )
		{
			m_hPlacementHelper = (CInfoPlacementHelper *) CreateEntityByName( "info_placement_helper" );
		}

		PlacePlacementHelper( m_hPlacementHelper );

		if( bCreatePlacement )
		{
			DispatchSpawn( m_hPlacementHelper );
		}
	}
}

void CBaseProjectedEntity::UpdateOnRemove( void )
{
	if( m_hChildSegment.Get() )
	{
		UTIL_Remove( m_hChildSegment.Get() ); //and all children
	}

	if( m_hPlacementHelper.Get() )
	{
		UTIL_Remove( (CBaseEntity *)m_hPlacementHelper.Get() );
	}

	BaseClass::UpdateOnRemove();
}

void CBaseProjectedEntity::PlacePlacementHelper( CInfoPlacementHelper *pHelper )
{
	Vector vecPosition = GetEndPoint();
	
	if ( pHelper != NULL )
	{
		// Back the helper off the surface by one unit (otherwise we're embedded)
		Vector vForward;
		GetVectors( &vForward, NULL, NULL );
		pHelper->SetAbsOrigin( vecPosition - ( vForward * 1.0f ) );

		pHelper->KeyValue( "radius", "52" );
		pHelper->KeyValue( "force_placement", "1" );
		pHelper->SetOwnerEntity( this );
	}
}

void CBaseProjectedEntity::SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	BaseClass::SetTransmit( pInfo, bAlways );
	if( m_hChildSegment != NULL )
		m_hChildSegment->SetTransmit( pInfo, bAlways );
}

void CBaseProjectedEntity::CheckForSettledReflectorCubes( void )
{
	//The bridge hasn't been projected yet so don't check for cubes
	if( m_vecStartPoint == vec3_origin && m_vecEndPoint == vec3_origin )
		return;

	//Make all the cubes exit their disabled state
	for ( int i = 0; i < IPropWeightedCubeAutoList::AutoList().Count(); ++i )
	{
		CPropWeightedCube *pCube = static_cast< CPropWeightedCube* >( IPropWeightedCubeAutoList::AutoList()[i] );
		if( pCube )
		{
			pCube->ExitDisabledState();
		}
	}
}
