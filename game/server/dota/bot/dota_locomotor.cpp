// dota_locomotor.cpp
// NextBot locomotor for DOTA units
// Michael Booth, July 2009

#include "cbase.h"
#include "world.h"
#include "NextBot.h"
#include "NextBotUtil.h"
#include "dota_npc_base.h"
#include "dota_locomotor.h"
#include "dota_gridnav.h"


ConVar dota_unit_show_bounding_radius( "dota_unit_show_bounding_radius", "0", FCVAR_CHEAT );
ConVar dota_unit_show_collision_radius( "dota_unit_show_collision_radius", "0", FCVAR_CHEAT );
ConVar dota_debug_stuck( "dota_debug_stuck", "0", FCVAR_CHEAT );
ConVar dota_gravity( "dota_gravity", "10000", FCVAR_CHEAT );
ConVar dota_unit_blocked_wait_time( "dota_unit_blocked_wait_time", "0.15", FCVAR_CHEAT );
ConVar dota_unit_blocked_angle_threshold( "dota_unit_blocked_angle_threshold", "0.6", FCVAR_CHEAT );


//-----------------------------------------------------------------------------------------------------
class CSelectBot
{
public:
	CSelectBot( void )
	{
		m_selected = NULL;
	}

	bool operator() ( INextBot *bot )
	{
		CDOTA_BaseNPC *npc = (CDOTA_BaseNPC *)bot;

		if ( npc->m_debugOverlays & OVERLAY_NPC_SELECTED_BIT )
		{
			m_selected = npc;
		}

		return true;
	}

	CDOTA_BaseNPC *m_selected;
};


//-----------------------------------------------------------------------------------------------------
void CC_DOTADebugJump( const CCommand& args )
{
	CSelectBot picker;
	TheNextBots().ForEachBot( picker );

	if ( picker.m_selected )
	{
		Vector vel = picker.m_selected->GetAbsVelocity();

		vel.z = atof( args[1] );

		picker.m_selected->SetAbsVelocity( vel );
	}
}

static ConCommand dota_debug_jump( "dota_debug_jump", CC_DOTADebugJump, "Force npc_selected unit into the air (2500 generates a good hop)", FCVAR_GAMEDLL | FCVAR_CHEAT );


//-----------------------------------------------------------------------------------------------------
void CC_DOTADebugSetMass( const CCommand& args )
{
	CSelectBot picker;
	TheNextBots().ForEachBot( picker );

	if ( picker.m_selected )
	{
		picker.m_selected->GetLocomotionInterface()->SetMass( atof( args[1] ) );
	}
}

static ConCommand dota_debug_set_mass( "dota_debug_set_mass", CC_DOTADebugSetMass, "Set the mass of the npc_selected unit", FCVAR_GAMEDLL | FCVAR_CHEAT );


//-----------------------------------------------------------------------------------------------------
CDOTALocomotor::CDOTALocomotor( CDOTA_BaseNPC *unit ) : ILocomotion( unit )
{
	m_unit = unit;
	m_approachAttempt = NO_APPROACH;
	m_isOnGround = true;
	m_mass = 1.0f;
	m_bMovedThisFrame = false;
}


//-----------------------------------------------------------------------------------------------------
void CDOTALocomotor::Update( void )
{
	VPROF_BUDGET( "CDOTALocomotor::Update", "DOTA::AI" );

	CDOTA_BaseNPC *me = (CDOTA_BaseNPC *)GetBot()->GetEntity();

	if ( me->IsPhantom() ) // Phantoms don't update their locomotor
		return;

	const float CAMERA_DRAW_RADIUS_SQU = Square( 1500.0f );
	CBasePlayer *pPlayer = UTIL_PlayerByIndex( 1 );
	if ( pPlayer && ( me->GetAbsOrigin() - pPlayer->GetAbsOrigin() ).Length2DSqr() < CAMERA_DRAW_RADIUS_SQU )
	{
		if ( dota_unit_show_bounding_radius.GetBool() )
		{
			NDebugOverlay::Circle( me->GetAbsOrigin(), QAngle( -90.0f, 0, 0 ), me->GetHullRadius(), 255, 255, 0, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		}

		if ( dota_unit_show_collision_radius.GetBool() )
		{
			NDebugOverlay::Circle( me->GetAbsOrigin(), QAngle( -90.0f, 0, 0 ), me->GetUnitCollisionRadius(), 255, 128, 0, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		}
	}

	if ( me->IsBuilding() )
	{
		g_GridNav.m_ObstructionManager.UpdateObjectObstruction( me );
		return;
	}

	BaseClass::Update();

	// UPDATE OBSTRUCTION PROPERTIES

	// Are we moving?
	if ( m_bMovedThisFrame )
	{
		me->AddObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_MOVING );
	}
	else
	{
		me->RemoveObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_MOVING );
	}
	m_bMovedThisFrame = false;

	// Are we phased?
	if ( me->IsPhased() )
	{
		me->AddObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_PHASED );
	}
	else
	{
		me->RemoveObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_PHASED );
	}

	UpdateGroundCollision();

	g_GridNav.m_ObstructionManager.UpdateObjectObstruction( me );
}


bool GetSimpleGroundHeight( const Vector &pos, float *height, Vector *normal = NULL )
{
	VPROF_BUDGET( "GetSimpleGroundHeight", "DOTA" );

	Vector to;
	to.x = pos.x;
	to.y = pos.y;
	to.z = pos.z - 9999.9f;

	trace_t result;

	UTIL_TraceLine( pos, to, MASK_NPCSOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &result );

	if (result.startsolid)
		return false;

	*height = result.endpos.z;

	if (normal)
		*normal = result.plane.normal;

	return true;
}


//-----------------------------------------------------------------------------------------------------
// Keep the unit on the ground, and handle jumping/falling through the air
void CDOTALocomotor::UpdateGroundCollision( void )
{
	Vector myVelocity = m_unit->GetAbsVelocity();

	// resolve "on ground" status
	if ( m_isOnGround )
	{
		if ( myVelocity.z > 0.0f )
		{
			// I've become airborne
			m_isOnGround = false;
			GetBot()->OnLeaveGround( GetGround() );
		}
		else
		{
			// still on the ground
			return;
		}
	}
	
	// airborne
	Vector myPos = m_unit->GetAbsOrigin();
	Vector myGroundPos = myPos;
	myGroundPos.z += 1000.0f;
	GetSimpleGroundHeight( myGroundPos, &myGroundPos.z );

	if ( myVelocity.z < 0.0f && myPos.z <= myGroundPos.z )
	{
		// back on the ground
		m_isOnGround = true;

		m_unit->SetAbsOrigin( myGroundPos );

		myVelocity.z = 0.0f;
		m_unit->SetAbsVelocity( myVelocity );

		GetBot()->OnLandOnGround( GetGround() );
	}
	else
	{
		// falling/jumping in the air
		const float deltaT = GetUpdateInterval();

		myVelocity.z -= m_mass * dota_gravity.GetFloat() * deltaT;
		myPos += myVelocity * deltaT;

		m_unit->SetAbsOrigin( myPos );
		m_unit->SetAbsVelocity( myVelocity );
	}
}


//-----------------------------------------------------------------------------------------------------
void CDOTALocomotor::StuckMonitor( void )
{
	if ( m_approachAttempt == APPROACH_HINDERED )
	{
		if ( !m_stuckTimer.HasStarted() )
		{
			// just became stuck
			m_stuckTimer.Start();
			m_stillStuckTimer.Invalidate();
		}
	}
	else if ( m_approachAttempt == APPROACH_SUCCESSFUL && m_stuckTimer.HasStarted() )
	{
		m_stuckTimer.Invalidate();

		// tell other components we're no longer stuck
		GetBot()->OnUnStuck();

		if ( GetBot()->IsDebugging( NEXTBOT_LOCOMOTION ) )
		{
			DevMsg( "%3.2f: Unstuck: %s\n", gpGlobals->curtime, GetBot()->GetDebugIdentifier() );
		}
	}

	m_approachAttempt = NO_APPROACH;


	// periodically issue OnStuck() as long as we are stuck
	if ( m_stuckTimer.HasStarted() && m_stillStuckTimer.IsElapsed() )
	{
		m_stillStuckTimer.Start( 1.0f );

		// tell other components we've become stuck
		GetBot()->OnStuck();

		if ( dota_debug_stuck.GetBool() )
		{
			NDebugOverlay::Cross3D( GetFeet(), 5.0f, 255, 0, 0, true, 60.0f );
			DevMsg( "%3.2f: %s STUCK at position( %3.2f, %3.2f, %3.2f )\n", gpGlobals->curtime, GetBot()->GetDebugIdentifier(), m_unit->GetAbsOrigin().x, m_unit->GetAbsOrigin().y, m_unit->GetAbsOrigin().z );
		}

		if ( GetBot()->IsDebugging( NEXTBOT_ERRORS ) )
		{
			DevMsg( "%3.2f: %s STUCK at position( %3.2f, %3.2f, %3.2f )\n", gpGlobals->curtime, GetBot()->GetDebugIdentifier(), m_unit->GetAbsOrigin().x, m_unit->GetAbsOrigin().y, m_unit->GetAbsOrigin().z );

			NDebugOverlay::Circle( m_unit->GetAbsOrigin() + Vector( 0, 0, 15.0f ), QAngle( -90.0f, 0, 0 ), 3.0f, 255, 255, 0, 255, true, 1.0f );
			NDebugOverlay::Circle( m_unit->GetAbsOrigin() + Vector( 0, 0, 5.0f ), QAngle( -90.0f, 0, 0 ), 5.0f, 255, 0, 0, 255, true, 9999999.9f );
		}
	}
}


//-----------------------------------------------------------------------------------------------------
void CDOTALocomotor::Approach( const Vector &goalPos, float goalWeight )
{
	VPROF_BUDGET( "CDOTALocomotor::Approach", "DOTA::AI" );

	BaseClass::Approach( goalPos, goalWeight );

	if ( !IsOnGround() )
		return;

	Vector originalPos = m_unit->GetAbsOrigin();

	const float deltaT = GetUpdateInterval();

	Vector to = goalPos - m_unit->GetAbsOrigin();
	to.z = 0.0f;
	float fullMoveRange = to.NormalizeInPlace();
	float flSpeed = GetRunSpeed();

	Vector vForward = m_unit->ScriptGetForward();

	float flDot  = DotProduct2D( to.AsVector2D(), vForward.AsVector2D() );

	if ( flDot < 0 )
	{
		flSpeed = GetRunSpeed() * m_unit->GetTurnRate();
	}

	float step = fullMoveRange;
	float maxStep = flSpeed * deltaT;
	if ( step > maxStep )
		step = maxStep;

	// update my position
	Vector myPos = m_unit->GetAbsOrigin();
	Vector newGroundPos = myPos + step * to;

	// snap to the ground surface
	newGroundPos.z += 1000.0f;
	GetSimpleGroundHeight( newGroundPos, &newGroundPos.z );

	m_unit->SetAbsOrigin( newGroundPos );
	m_unit->SetAbsVelocity( flSpeed * to );

	// resolve collisions with other units
	m_approachAttempt = APPROACH_SUCCESSFUL;

	m_bMovedThisFrame = true;

	Vector vAvoid( 0.f, 0.f, 0.f );
	CUtlVector< CDOTA_BaseNPC* > contactedUnits;

	C2DGridObstructionManager &obMan = g_GridNav.m_ObstructionManager;
	CUtlVector< IntersectionRecord_t > intersectionResults;
	const float flMyRadius = m_unit->GetUnitCollisionRadius();
	obMan.SetCollisionRadius( true, flMyRadius + .2f );
	obMan.SetObstructionPropertyMaskNone( DOTA_OBSTRUCTION_PROPERTY_DEAD | DOTA_OBSTRUCTION_PROPERTY_PHASED );
	obMan.SetObstructionPropertyMaskAll( m_unit->IsPhased() ? DOTA_OBSTRUCTION_PROPERTY_BUILDING : 0 );
	obMan.CheckForCollisions( newGroundPos.x, newGroundPos.y, newGroundPos.x, newGroundPos.y, &intersectionResults, EHANDLE( m_unit ), OBCHECK_CHECK_POINT1_CONTAINED );

	bool bPushedHorizontal = false; // Only push along each axis once each frame. This fixes double-popping issues when pushing against the border between two tiles.
	bool bPushedVertical = false;

	for ( int i = 0; i < intersectionResults.Count(); ++i )
	{
		ObstructionRecord_t &record = *( intersectionResults[ i ].m_pObsRec );

		CDOTA_BaseNPC* them = record.m_pBaseNPC;
		if ( them )
		{
			contactedUnits.AddToTail( them );
		}

		const Vector vMyPos2D( newGroundPos.x, newGroundPos.y, 0.0f );

		if ( record.m_ObsType == cObstructionTypeCircle )
		{
			const Vector vCenter( record.X, record.Y, 0.0f );
			Vector vToCenterDir = vCenter - vMyPos2D;
			const float flDistToCenter = vToCenterDir.NormalizeInPlace();
			if ( vToCenterDir.IsZero() )
				vToCenterDir = Vector( 1.f, 0.f, 0.f );
			const float flDesiredSeparation = record.Radius + flMyRadius + .2f;
			const Vector vSeparation = ( flDesiredSeparation - flDistToCenter ) * -vToCenterDir;
			vAvoid += vSeparation;
		}
		else if ( record.m_ObsType == cObstructionTypeSquare )
		{
			// Determine which direction is shortest to push out
			const float minX = record.X1 - flMyRadius;
			const float minY = record.Y1 - flMyRadius;
			const float maxX = record.X2 + flMyRadius;
			const float maxY = record.Y2 + flMyRadius;
			const float x = newGroundPos.x;
			const float y = newGroundPos.y;
			const float dxLeftAbs = abs( minX - x );
			const float dxRightAbs = abs( maxX - x );
			const float dyDownAbs = abs( minY - y );
			const float dyUpAbs = abs( maxY - y );
			if ( dxLeftAbs <= dxRightAbs && dxLeftAbs <= dyDownAbs && dxLeftAbs <= dyUpAbs )
			{
				// Push out left
				if ( !bPushedHorizontal )
				{
					bPushedHorizontal = true;
					vAvoid += Vector( minX - .1f - vMyPos2D.x, 0.0f, 0.0f );
				}
			}
			else if ( dxRightAbs <= dyDownAbs && dxRightAbs <= dyUpAbs )
			{
				// Push out right
				if ( !bPushedHorizontal )
				{
					bPushedHorizontal = true;					
					vAvoid += Vector( maxX + .1f - vMyPos2D.x, 0.0f, 0.0f );
				}
			}
			else if ( dyDownAbs <= dyUpAbs )
			{
				// Push out down
				if ( !bPushedVertical )
				{					
					bPushedVertical = true;
					vAvoid += Vector( 0.0f, minY - .1f - vMyPos2D.y, 0.0f );
				}
			}
			else
			{
				// Push out up
				if ( !bPushedVertical )
				{					
					bPushedVertical = true;
					vAvoid += Vector ( 0.0f, maxY + .1f - vMyPos2D.y, 0.0f );
				}
			}
		}
	}

	if ( !vAvoid.IsZero() )
	{
		m_unit->SetAbsOrigin( newGroundPos + vAvoid );

		GetBot()->OnContact( NULL );
	}

	// Report contacts and find if we are movement stunned
	bool bMoveStun = false;
	for ( int i = 0; i < contactedUnits.Count(); ++i )
	{
		CDOTA_BaseNPC* them = contactedUnits[ i ];
		GetBot()->OnContact( them );
		them->OnContact( m_unit );

		if ( !bMoveStun )
		{
			const Vector &vTheirPos = them->GetAbsOrigin();
			Vector vToTheirPos = vTheirPos - myPos; // Intentionally using my old position
			vToTheirPos.NormalizeInPlace();
			if ( vToTheirPos.Dot( to ) > dota_unit_blocked_angle_threshold.GetFloat() )
			{
				bMoveStun = true;
			}
		}		
	}

	if ( bMoveStun )
	{
		const float stunDurationMiddle = dota_unit_blocked_wait_time.GetFloat();
		const float STUN_DURATION_HALF_RANGE = 0.05f;
		m_movementStunTimer.Start( RandomFloat( stunDurationMiddle - STUN_DURATION_HALF_RANGE, stunDurationMiddle + STUN_DURATION_HALF_RANGE ) );
	}
}


//-----------------------------------------------------------------------------------------------------
float CDOTALocomotor::GetRunSpeed( void ) const
{
	return m_unit->GetIdealSpeed();
}


//-----------------------------------------------------------------------------------------------------
float CDOTALocomotor::GetWalkSpeed( void ) const
{
	// the path follower uses this speed when we turn sharply
	return 0.5f * GetRunSpeed();
}


//-----------------------------------------------------------------------------------------------------
float CDOTALocomotor::GetDesiredSpeed( void ) const
{
	return GetRunSpeed();
}


//-----------------------------------------------------------------------------------------------------
bool CDOTALocomotor::IsOnGround( void ) const
{
	return m_isOnGround;
}


//-----------------------------------------------------------------------------------------------------
CBaseEntity *CDOTALocomotor::GetGround( void ) const
{
	return m_isOnGround ? GetWorldEntity() : NULL;
}


//-----------------------------------------------------------------------------------------------------
const Vector &CDOTALocomotor::GetGroundNormal( void ) const
{
	static Vector up( 0, 0, 1.0f );
	return up;
}


//-----------------------------------------------------------------------------------------------------
bool CDOTALocomotor::IsFacingLocation( const Vector &target )
{
	return m_unit->FInViewCone( target );
}


//-----------------------------------------------------------------------------------------------------
// rotate body to face towards "target"
void CDOTALocomotor::FaceTowards( const Vector &target )
{
	const float deltaT = GetUpdateInterval();

	QAngle angles = m_unit->GetLocalAngles();

	float desiredYaw = UTIL_VecToYaw( target - GetFeet() );
	float angleDiff = UTIL_AngleDiff( desiredYaw, angles.y );

//	Msg( "SERVER: %f\n", angleDiff );

	m_unit->m_anglediff = angleDiff;

	const float maxYawRate = 360;

	float deltaYaw = maxYawRate * deltaT;

	if (angleDiff < -deltaYaw)
	{
		angles.y -= deltaYaw;
	}
	else if (angleDiff > deltaYaw)
	{
		angles.y += deltaYaw;
	}
	else
	{
		angles.y = desiredYaw;
	}

	m_unit->SetLocalAngles( angles );
}


//-----------------------------------------------------------------------------------------------------
// return position of "feet" - the driving point where the bot contacts the ground
const Vector &CDOTALocomotor::GetFeet( void ) const
{
	return m_unit->GetAbsOrigin();
}


//-----------------------------------------------------------------------------------------------------
// return current world space velocity
const Vector &CDOTALocomotor::GetVelocity( void ) const
{
	return GetBot()->GetEntity()->GetAbsVelocity();
}


//-----------------------------------------------------------------------------------------------------
// return true if bot is stuck 
bool CDOTALocomotor::IsStuck( void ) const
{
	return m_stuckTimer.HasStarted();
}


//-----------------------------------------------------------------------------------------------------
// return how long we've been stuck
float CDOTALocomotor::GetStuckDuration( void ) const
{
	return m_stuckTimer.GetElapsedTime();
}


//-----------------------------------------------------------------------------------------------------
// reset stuck status to un-stuck
void CDOTALocomotor::ClearStuckStatus( const char *reason )
{
	m_stuckTimer.Invalidate();
}