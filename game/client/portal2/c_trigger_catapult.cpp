//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
//  Purpose: Mousetrap
//
//===========================================================================//

#include "cbase.h"

#include "c_trigger_catapult.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_AUTO_LIST( ITriggerCatapultAutoList );

IMPLEMENT_CLIENTCLASS_DT( C_TriggerCatapult, DT_TriggerCatapult, CTriggerCatapult )
	RecvPropArray3( RECVINFO_ARRAY(m_flRefireDelay), RecvPropFloat( RECVINFO( m_flRefireDelay[0] ) ) ),
	RecvPropFloat( RECVINFO( m_flPlayerVelocity ) ),
	RecvPropFloat( RECVINFO( m_flPhysicsVelocity ) ),
	RecvPropQAngles( RECVINFO( m_vecLaunchAngles ) ),
	//RecvPropString( RECVINFO( m_strLaunchTarget ) ),
	RecvPropInt( RECVINFO( m_ExactVelocityChoice ) ),
	RecvPropBool( RECVINFO( m_bUseExactVelocity ) ),
	RecvPropBool( RECVINFO( m_bUseThresholdCheck ) ),
	RecvPropBool( RECVINFO( m_bOnlyVelocityCheck ) ),
	RecvPropFloat( RECVINFO( m_flLowerThreshold ) ),
	RecvPropFloat( RECVINFO( m_flUpperThreshold ) ),
	RecvPropBool( RECVINFO( m_bApplyAngularImpulse ) ),
	RecvPropFloat( RECVINFO( m_flEntryAngleTolerance ) ),
	RecvPropFloat( RECVINFO( m_flAirControlSupressionTime ) ),
	RecvPropEHandle( RECVINFO( m_hLaunchTarget ) ),
	RecvPropBool( RECVINFO( m_bPlayersPassTriggerFilters ) ),
	RecvPropBool( RECVINFO( m_bDirectionSuppressAirControl ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( trigger_catapult, C_TriggerCatapult );

BEGIN_PREDICTION_DATA( C_TriggerCatapult ) 
	DEFINE_PRED_ARRAY( m_flRefireDelay, FIELD_FLOAT, MAX_PLAYERS + 1, FTYPEDESC_INSENDTABLE|FTYPEDESC_NOERRORCHECK ), //turn off error checking because it always spews a delta of 0 even with a tolerance
END_PREDICTION_DATA()

ConVar cl_predict_catapults( "cl_predict_catapults", "1" );

C_TriggerCatapult::C_TriggerCatapult():m_flAirControlSupressionTime( -1.0f )
{
}

C_TriggerCatapult::~C_TriggerCatapult()
{
}

void C_TriggerCatapult::Spawn( void )
{
	BaseClass::Spawn();

	if( cl_predict_catapults.GetBool() )
	{
		SetPredictionEligible( true );
	}
}

C_BasePlayer *C_TriggerCatapult::GetPredictionOwner( void )
{
	if( !cl_predict_catapults.GetBool() )
		return NULL;

	//just pick a player, really we only want to predict the refire times
	FOR_EACH_VALID_SPLITSCREEN_PLAYER( hh )
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer( hh );
		if( pPlayer && pPlayer->IsLocalPlayer() )
			return pPlayer;
	}

	return NULL;
}


void C_TriggerCatapult::UpdatePartitionListEntry() //make this trigger touchable on the client
{
	if( !cl_predict_catapults.GetBool() || !GetPredictable() )
		return BaseClass::UpdatePartitionListEntry();

	partition->RemoveAndInsert( 
		PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS,  // remove
		PARTITION_CLIENT_TRIGGER_ENTITIES,  // add
		CollisionProp()->GetPartitionHandle() );
}
