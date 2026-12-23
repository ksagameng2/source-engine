#include "cbase.h"
#include "asw_buff_entrench.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_entrench, CASW_Buff_Entrench );

#define ASW_ENTRENCH_MAX_ANGLE 40.0f

CASW_Buff_Entrench::CASW_Buff_Entrench()
{
	
}

CASW_Buff_Entrench::~CASW_Buff_Entrench()
{

}

void CASW_Buff_Entrench::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	BaseClass::Init( iBuffID, flDuration, bGenerateAttributes );

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

#ifdef GAME_DLL	

#else
	pMarine->m_flEntrenchYaw = GetMarine()->ASWEyeAngles()[ YAW ];
#endif
}

void CASW_Buff_Entrench::Update( float flFrameTime )
{
#ifdef CLIENT_DLL
	Scan();
#endif
	BaseClass::Update( flFrameTime );

	// cancel the buff if the marine moves
// 	CASW_Marine *pMarine = GetMarine();
// 	if ( pMarine )
// 	{
// 		float speed = pMarine->GetAbsVelocity().Length();
// 		if ( speed > 30 )
// 		{
// 			CASW_Marine *pMarine = GetMarine();
// 			if ( pMarine )
// 			{
// 				pMarine->BuffManager()->RemoveBuff( this );
// 				pMarine->EndCastSelectedSuitAbility();
// 				return;
// 			}
// 		}
// 	}
}

#ifdef CLIENT_DLL

void CASW_Buff_Entrench::AddEffects()
{
	BaseClass::AddEffects();
}

void CASW_Buff_Entrench::RemoveEffects()
{
	BaseClass::RemoveEffects();

	if ( m_hRadiusDisplay && GetOuter() )
	{
		GetOuter()->ParticleProp()->StopEmissionAndDestroyImmediately( m_hRadiusDisplay );
		m_hRadiusDisplay = NULL;
	}
#ifdef GAME_DLL
	CASW_Marine *pMarine = GetMarine();
	if ( pMarine )
	{
		pMarine->DoAnimationEvent( PLAYERANIMEVENT_ENTRENCH_OUT );	// TODO: Play this earlier, so marine can't move while it's playing
	}
#endif
}

void CASW_Buff_Entrench::AdjustMove( float flInputSampleTime, CUserCmd *pCmd )
{	
	// slow the player down
	pCmd->forwardmove *= 0.05f;
	pCmd->sidemove *= 0.05f;

	CASW_Marine *pMarine = GetMarine();
	if ( pMarine )
	{
		float flEntrenchYaw = pMarine->m_flEntrenchYaw;
		float flAngleDiff = AngleDiff( pCmd->viewangles[ YAW ], flEntrenchYaw );
		if ( flAngleDiff > ASW_ENTRENCH_MAX_ANGLE )
		{
			pCmd->viewangles[ YAW ] = flEntrenchYaw + ASW_ENTRENCH_MAX_ANGLE;
		}
		else if ( flAngleDiff < -ASW_ENTRENCH_MAX_ANGLE )
		{
			pCmd->viewangles[ YAW ] = flEntrenchYaw - ASW_ENTRENCH_MAX_ANGLE;
		}
	}
}

void CASW_Buff_Entrench::Scan()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
	{
		if ( m_hRadiusDisplay )
		{
			m_hRadiusDisplay->StopEmission( false, false , true );
			m_hRadiusDisplay = NULL;
		}
		return;
	}

	QAngle angEntrench = pMarine->GetAbsAngles();
	angEntrench[ YAW ] = pMarine->m_flEntrenchYaw;
	float flEntrenchConeAngle = ASW_ENTRENCH_MAX_ANGLE;

	QAngle	scanAngle;
	Vector	forward;
	Vector	vecEye = GetOuter()->GetAbsOrigin() + Vector( 0, 0, 70 );// + m_vecLightOffset;

	if ( !m_hRadiusDisplay )
	{
		// this sets up the outer, "heavier" lines that make up the edges and the middle
		m_hRadiusDisplay = GetOuter()->ParticleProp()->Create( "sentry_radius_display_beam", PATTACH_ABSORIGIN_FOLLOW, -1, vecEye - GetOuter()->GetAbsOrigin() );
		//m_hRadiusDisplay->SetControlPoint( 0, vecEye );

		// Draw the outer extents
		scanAngle = angEntrench;
		scanAngle.y -= flEntrenchConeAngle;
		AngleVectors( scanAngle, &forward, NULL, NULL );
		CreateRadiusBeamEdges( vecEye, forward, 1 );

		scanAngle = angEntrench;
		scanAngle.y += flEntrenchConeAngle;
		AngleVectors( scanAngle, &forward, NULL, NULL );
		CreateRadiusBeamEdges( vecEye, forward, 2 );

		scanAngle = angEntrench;
		AngleVectors( scanAngle, &forward, NULL, NULL );
		CreateRadiusBeamEdges( vecEye, forward, 3 );

		// create the sweeping beam control points
		GetOuter()->ParticleProp()->AddControlPoint( m_hRadiusDisplay, 4, GetOuter(), PATTACH_CUSTOMORIGIN );
		m_hRadiusDisplay->SetControlPointEntity( 4, GetOuter() );
		GetOuter()->ParticleProp()->AddControlPoint( m_hRadiusDisplay, 5, GetOuter(), PATTACH_CUSTOMORIGIN );
		m_hRadiusDisplay->SetControlPointEntity( 5, GetOuter() );
	}

	if ( m_hRadiusDisplay )
	{
		// now move the sweeping beams
		scanAngle = angEntrench;
		scanAngle.y += flEntrenchConeAngle * sin( gpGlobals->curtime * 3.0f );

		Vector	vecBase = GetOuter()->GetAbsOrigin() + Vector( 0, 0, 2 );// + m_vecLightOffset;
		AngleVectors( scanAngle, &forward, NULL, NULL );

		m_hRadiusDisplay->SetControlPoint( 4, vecBase + forward * 190.0f );
		m_hRadiusDisplay->SetControlPoint( 5, vecBase + forward * 80.0f );
	}
}

void CASW_Buff_Entrench::CreateRadiusBeamEdges( const Vector &vecStart, const Vector &vecDir, int iControlPoint )
{
	if ( !m_hRadiusDisplay || !GetOuter() )
		return;

	//GetOuter()->ParticleProp()->AddControlPoint( m_hRadiusDisplay, iControlPoint, GetOuter(), PATTACH_CUSTOMORIGIN );
	m_hRadiusDisplay->SetControlPointEntity( iControlPoint, GetOuter() );

	CTraceFilterSimple traceFilter( GetOuter(), COLLISION_GROUP_DEBRIS );

	trace_t tr;
	UTIL_TraceLine( vecStart, vecStart + vecDir * 500.0f, MASK_SHOT, &traceFilter, &tr );

	GetOuter()->ParticleProp()->AddControlPoint( m_hRadiusDisplay, iControlPoint, GetOuter(), PATTACH_ABSORIGIN_FOLLOW, NULL, tr.endpos - GetOuter()->GetAbsOrigin() );
}

#endif