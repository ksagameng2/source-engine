//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//===========================================================================//

#include "cbase.h"
#include "c_baseprojectedentity.h"
#include "c_prop_portal.h"
#include "prediction.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_BaseProjectedEntity, DT_BaseProjectedEntity, CBaseProjectedEntity )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),

	RecvPropEHandle( RECVINFO( m_hHitPortal ) ),
	RecvPropEHandle( RECVINFO( m_hSourcePortal ) ),

	RecvPropVector( RECVINFO( m_vecSourcePortalCenter ) ),
	RecvPropVector( RECVINFO( m_vecSourcePortalRemoteCenter ) ),
	RecvPropVector( RECVINFO( m_vecSourcePortalAngle ) ),
	RecvPropVector( RECVINFO( m_vecSourcePortalRemoteAngle ) ),
	RecvPropVector( RECVINFO( m_vecStartPoint ) ),
	RecvPropVector( RECVINFO( m_vecEndPoint ) ),

	RecvPropEHandle( RECVINFO(m_hChildSegment) ),
	RecvPropEHandle( RECVINFO(m_hPlacementHelper) ),

	RecvPropInt( RECVINFO( m_iMaxRemainingRecursions ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_BaseProjectedEntity )
	DEFINE_PRED_FIELD( m_hHitPortal, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_hSourcePortal, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),

	DEFINE_PRED_FIELD( m_vecSourcePortalCenter, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vecSourcePortalRemoteCenter, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),

	DEFINE_PRED_FIELD( m_vecSourcePortalAngle, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vecSourcePortalRemoteAngle, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),

	DEFINE_PRED_FIELD( m_vecStartPoint, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vecEndPoint, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),

	//DEFINE_PRED_FIELD( m_hChildSegment, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_hPlacementHelper, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()

static CUtlVector<C_BaseProjectedEntity *> s_AllProjectedEntities;
C_BaseProjectedEntity::C_BaseProjectedEntity( void )
{
	s_AllProjectedEntities.AddToTail( this );
}

C_BaseProjectedEntity::~C_BaseProjectedEntity( void )
{
	s_AllProjectedEntities.FindAndFastRemove( this );
}

C_BasePlayer *C_BaseProjectedEntity::GetPredictionOwner( void )
{
	C_Portal_Base2D *pSourcePortal = m_hSourcePortal;
	if( pSourcePortal )
	{
		C_Prop_Portal *pSourcePropPortal = dynamic_cast<C_Prop_Portal *>(pSourcePortal);
		if( pSourcePropPortal )
		{
			C_BaseEntity *pFiredBy = pSourcePropPortal->m_hFiredByPlayer.Get();
			if( pFiredBy && pFiredBy->IsPlayer() )
			{
				return (C_BasePlayer *)pFiredBy;
			}
		}
	}

	return NULL;
}


void C_BaseProjectedEntity::HandleDataChange( void )
{
	if( (PreDataChanged.vStartPoint != GetStartPoint()) ||
		(PreDataChanged.vEndPoint != GetEndPoint()) ||
		(PreDataChanged.qAngles != GetNetworkAngles()) )
	{
		OnProjected();
	}
}

void C_BaseProjectedEntity::HandlePredictionError( bool bErrorInThisEntity )
{
	BaseClass::HandlePredictionError( bErrorInThisEntity );
	if( bErrorInThisEntity )
	{
		HandleDataChange();
	}
}

void C_BaseProjectedEntity::OnPreDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnPreDataChanged( updateType );
	PreDataChanged.vStartPoint = GetStartPoint();
	PreDataChanged.vEndPoint = GetEndPoint();
	PreDataChanged.qAngles = GetNetworkAngles();
}

void C_BaseProjectedEntity::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	HandleDataChange();

	C_Portal_Base2D *pSourcePortal = m_hSourcePortal.Get();

	if( pSourcePortal )
	{
		SetPredictionEligible( true );
		if( pSourcePortal->IsPlayerSimulated() )
		{
			SetPlayerSimulated( pSourcePortal->GetSimulatingPlayer() );
		}
		else
		{
			UnsetPlayerSimulated();
		}
	}
	else
	{
		SetPredictionEligible( false );
		UnsetPlayerSimulated();
	}
}


void C_BaseProjectedEntity::TestAllForProjectionChanges( void )
{
	for( int i = 0; i < s_AllProjectedEntities.Count(); ++i )
	{
		s_AllProjectedEntities[i]->TestForProjectionChanges();
	}
}