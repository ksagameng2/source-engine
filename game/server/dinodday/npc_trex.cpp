//========= Copyright © 2009 800 North, LLC All rights reserved. ============//
//
// Purpose:	Tyrannosaurus Rex for Dino D-Day
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_hull.h"
#include "ai_movetypes.h"
#include "ai_moveprobe.h"
#include "player_pickup.h"
#include "soundent.h"
#include "game.h"
#include "npcevent.h"
#include "entitylist.h"
#include "activitylist.h"
#include "ai_basenpc.h"
#include "engine/IEngineSound.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=========================================================
// Private activities
//=========================================================
Activity ACT_TREX_CHARGE_CANCEL;
Activity ACT_TREX_CHARGE_CRASH;
Activity ACT_TREX_CHARGE_START;
Activity ACT_TREX_CHARGE_RUN;
Activity ACT_TREX_CHARGE_STOP;
Activity ACT_TREX_CHARGE_HIT;
Activity ACT_TREX_CHARGE_ANTICIPATION;
Activity ACT_TREX_ANGRY;
Activity ACT_TREX_ROAR;
Activity ACT_TREX_BITE_MOVING;
Activity ACT_TREX_FRUSTRATION;
Activity ACT_TREX_FLINCH_LIGHT;

//=========================================================
// Custom schedules
//=========================================================
enum
{
	SCHED_TREX_CHASE_ENEMY = LAST_SHARED_SCHEDULE,
	SCHED_TREX_MELEE_ATTACK1,
	SCHED_TREX_CHARGE,
	//SCHED_TREX_THROW_PHYSOBJ,
	SCHED_TREX_ANGRY,
	SCHED_TREX_90_LEFT,
	SCHED_TREX_90_RIGHT,
	SCHED_TREX_180_LEFT,
	SCHED_TREX_180_RIGHT,
	//SCHED_TREX_STOMP,
	SCHED_TREX_HUNT,
	SCHED_TREX_ROAR,
};

//=========================================================
// Custom tasks
//=========================================================
enum 
{
	TASK_TREX_CHARGE = LAST_SHARED_TASK,
	TASK_TREX_WAIT_FOR_MOVEMENT,
};


//=========================================================
// Custom Conditions
//=========================================================
enum 
{
	COND_TREX_CAN_CHARGE = LAST_SHARED_CONDITION,
	COND_ENEMY_BEHIND_LEFT,
	COND_ENEMY_BEHIND_RIGHT,
	COND_ENEMY_LEFT,
	COND_ENEMY_RIGHT,
	COND_GETTING_SHOT,
};

int AE_TREX_FOOTSTEP_HEAVY;
int AE_TREX_VOICE_BREATHE;
int AE_TREX_SHOVE;
int AE_TREX_BITE;
int AE_TREX_STOMP;
int AE_TREX_VOICE_GROWL;
int AE_TREX_VOICE_ROAR;
int AE_TREX_VOICE_PAIN;
int AE_TREX_CHARGE_HIT;

//Melee definitions
#define	TREX_CHARGE_RANGE		200.0f
#define TREX_STOMP_RANGE		75.0f
#define TREX_BITE_RANGE			200.0f

#define	TREX_MELEE1_CONE		0.7f
#define TREX_MAX_MELEE			100.0f
#define TREX_MIN_MELEE			50.0f

//Types of attacks to pass into Shove()
#define TREX_BITE	1
#define TREX_CHARGE 2
#define	TREX_STOMP	3

//Charge definitions
#define	TREX_CHARGE_MIN			256
#define	TREX_CHARGE_MAX			2048

ConVar	g_debug_trex( "g_debug_trex", "0" );
ConVar  sk_trex_bite_dmg( "sk_trex_bite_dmg", "0" );
ConVar  sk_trex_stomp_dmg( "sk_trex_stomp_dmg", "0" );
ConVar	sk_trex_charge_dmg( "sk_trex_charge_dmg", "0" );
ConVar  sk_trex_health( "sk_trex_health", "0" );

//=========================================================
//=========================================================
class CTrexNPC : public CAI_BaseNPC
{
	DECLARE_CLASS( CTrexNPC, CAI_BaseNPC );

public:
	void	Precache( void );
	void	Spawn( void );
	Class_T Classify( void );
	int		SelectSchedule( void );
	void	GatherConditions( void );
	int		TranslateSchedule( int scheduleType );
	void	HandleAnimEvent( animevent_t *pEvent );
	void	Shove( int iType );
	int		MeleeAttack1Conditions ( float flDot, float flDist );
	virtual void	PrescheduleThink( void );
	virtual float	MaxYawSpeed( void );
	void	StartTask( const Task_t *pTask );
	void	RunTask( const Task_t *pTask );
	int		OnTakeDamage_Alive( const CTakeDamageInfo &info );

private:
	EHANDLE			m_hShoveTarget;
	void	ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored = NULL );
	void	UpdateHead( void );
	bool	ShouldWatchEnemy( void );
	bool	ShouldCharge( const Vector &startPos, const Vector &endPos, bool useTime, bool bCheckForCancel );
	void	ChargeLookAhead( void );
	bool	ShouldBite( void );
	bool	ShouldTurn( void );
	float	ChargeSteer( void );
	bool	HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity );
	bool	EnemyIsRightInFrontOfMe( CBaseEntity **pEntity );
	void	ChargeDamage( CBaseEntity *pTarget );

	COutputEvent	m_StartCharge;
	COutputEvent	m_EndCharge;

	int				m_iChargeMisses;
	bool			m_bDecidedNotToStop;
	float			m_flChargeTime;
	float			m_flNextBite;
	bool			m_bMissedCharge;

protected:
	int m_poseHead_Yaw, m_poseHead_Pitch;
	virtual void	PopulatePoseParameters( void );

	DECLARE_DATADESC();

	DEFINE_CUSTOM_AI;

};

LINK_ENTITY_TO_CLASS( npc_trex, CTrexNPC );
//IMPLEMENT_CUSTOM_AI( npc_citizen,CNewNPC );


//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CTrexNPC )

	DEFINE_FIELD( m_hShoveTarget,				FIELD_EHANDLE ),
	DEFINE_FIELD( m_bDecidedNotToStop,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMissedCharge,				FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iChargeMisses,				FIELD_INTEGER ),
	DEFINE_FIELD( m_flChargeTime,				FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextBite,					FIELD_FLOAT ),
	DEFINE_OUTPUT( m_StartCharge,			"StartCharge" ),
	DEFINE_OUTPUT( m_EndCharge,			"EndCharge" ),

END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: 
//
//
//-----------------------------------------------------------------------------
void CTrexNPC::Precache( void )
{
	PrecacheModel( "models/Dinosaurs/trex.mdl" );

	PrecacheScriptSound( "Trex.FootstepHeavy" );
	PrecacheScriptSound( "Trex.Stomp" );
	PrecacheScriptSound( "Trex.BiteAttack" );
	PrecacheScriptSound( "Trex.Roar" );
	PrecacheScriptSound( "Trex.Pain" );
	PrecacheScriptSound( "NPC_AntlionGuard.Shove" );
	PrecacheScriptSound( "Trex.Growl" );

	BaseClass::Precache();
}


//-----------------------------------------------------------------------------
// Purpose: Spawn the trex
//
//
//-----------------------------------------------------------------------------
void CTrexNPC::Spawn( void )
{
	Precache();

	SetModel( "models/Dinosaurs/trex.mdl" );
	SetHullType(HULL_LARGE);
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	//AddSolidFlags( FSOLID_CUSTOMRAYTEST | FSOLID_CUSTOMBOXTEST );
	//CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	SetMoveType( MOVETYPE_STEP );
	SetBloodColor( DONT_BLEED );
	m_iHealth			= sk_trex_health.GetInt();
	m_flFieldOfView		= 0.2;
	m_NPCState			= NPC_STATE_NONE;

	m_hShoveTarget = NULL;
	m_bDecidedNotToStop = false;
	m_bMissedCharge = false;
	m_iChargeMisses = 0;
	m_flChargeTime = 0;
	m_flNextBite = 0;

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_SQUAD );

	NPCInit();
}

//-----------------------------------------------------------------------------
// Purpose: Process triggered events from the model animations
//
//
// Output : 
//-----------------------------------------------------------------------------

void CTrexNPC::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_TREX_SHOVE )
	{
		//EmitSound("NPC_AntlionGuard.StepLight", pEvent->eventtime );
		Shove( TREX_CHARGE );
		return;
	}

	if ( pEvent->event == AE_TREX_CHARGE_HIT )
	{
		EmitSound( "NPC_AntlionGuard.Shove" );
		return;
	}

	if ( pEvent->event == AE_TREX_VOICE_GROWL )
	{
		EmitSound( "Trex.Growl" );
		return;
	}

	if ( pEvent->event == AE_TREX_VOICE_ROAR )
	{
		EmitSound( "Trex.Roar" );
		return;
	}

	if ( pEvent->event == AE_TREX_VOICE_PAIN )
	{
		EmitSound( "Trex.Pain" );
		m_bMissedCharge = false; //When we miss a charge, we want to roar.  But if we've experienced pain we don't want to roar so much.
		return;
	}

	if ( pEvent->event == AE_TREX_BITE )
	{
		EmitSound( "Trex.BiteAttack" );
		Shove( TREX_BITE );
		return;
	}

	if ( pEvent->event == AE_TREX_STOMP )
	{
		EmitSound( "Trex.Stomp" );
		Shove( TREX_STOMP );
		return;
	}

	if ( pEvent->event == AE_TREX_FOOTSTEP_HEAVY )
	{
		EmitSound("Trex.FootstepHeavy", pEvent->eventtime );
		UTIL_ScreenShake( GetAbsOrigin(), 8.0f, 4.0f, 1.0f, 512, SHAKE_START );
		//Do other footstep stuff.
		//Shove( true ); // This denotes an old style shove, which only extends a little ways out from the legs
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTrexNPC::PrescheduleThink( void )
{
	BaseClass::PrescheduleThink();

	UpdateHead();
}

//-----------------------------------------------------------------------------
// Purpose: Called when AE_TREX_SHOVE is triggered.  Applies impulse to whatever
//		    is in front of me.
//-----------------------------------------------------------------------------
void CTrexNPC::Shove( int iType )
{
	if ( GetNextAttack() > gpGlobals->curtime )
		return;

	CBaseEntity *pHurt = NULL;
	CBaseEntity *pTarget;

	pTarget = ( m_hShoveTarget == NULL ) ? GetEnemy() : m_hShoveTarget.Get();

	if ( pTarget == NULL )
	{
		m_hShoveTarget = NULL;
		return;
	}

	//Always damage bullseyes if we're scripted to hit them
	if ( pTarget->Classify() == CLASS_BULLSEYE )
	{
		pTarget->TakeDamage( CTakeDamageInfo( this, this, 1.0f, DMG_CRUSH ) );
		m_hShoveTarget = NULL;
		return;
	}

	float range = 0.0f;
	float damage = 0.0f;
	if ( iType == TREX_BITE )
	{
		range = TREX_BITE_RANGE;
		damage = ( pTarget->IsPlayer() ) ? sk_trex_bite_dmg.GetFloat() : 250;
	}
	else if ( iType == TREX_CHARGE ) 
	{
		range = TREX_CHARGE_RANGE;
		damage = ( pTarget->IsPlayer() ) ? sk_trex_charge_dmg.GetFloat() : 250;
	}
	else if ( iType == TREX_STOMP ) 
	{
		range = TREX_STOMP_RANGE;
		damage = ( pTarget->IsPlayer() ) ? sk_trex_stomp_dmg.GetFloat() : 250;
	}

	//if ( bType ) range = TREX_MELEE1_RANGE;  //This is the original, antlionguard shove (close to legs)
	//else range = TREX_MAX_MELEE; //This is for use with the Trex's head hit attack

	// If the target's still inside the shove cone, ensure we hit him	
	Vector vecForward, vecEnd;
	AngleVectors( GetAbsAngles(), &vecForward );
  	float flDistSqr = ( pTarget->WorldSpaceCenter() - WorldSpaceCenter() ).LengthSqr();
  	Vector2D v2LOS = ( pTarget->WorldSpaceCenter() - WorldSpaceCenter() ).AsVector2D();
  	Vector2DNormalize(v2LOS);
  	float flDot	= DotProduct2D (v2LOS, vecForward.AsVector2D() );
	if ( flDistSqr < (range*range) && flDot >= TREX_MELEE1_CONE )
	{
		vecEnd = pTarget->WorldSpaceCenter();
	}
	else
	{
		vecEnd = WorldSpaceCenter() + ( BodyDirection3D() * range );
	}

	// Use the melee trace to ensure we hit everything there
	trace_t tr;
	CTakeDamageInfo	dmgInfo( this, this, damage, DMG_SLASH );
	CTraceFilterMelee traceFilter( this, COLLISION_GROUP_NONE, &dmgInfo, 1.0, true );
	Ray_t ray;
	ray.Init( WorldSpaceCenter(), vecEnd, Vector(-16,-16,-16), Vector(16,16,16) );
	enginetrace->TraceRay( ray, MASK_SHOT_HULL, &traceFilter, &tr );
	pHurt = tr.m_pEnt;

	// Knock things around
	ImpactShock( tr.endpos, 100.0f, 250.0f );

	if ( pHurt )
	{
		Vector	traceDir = ( tr.endpos - tr.startpos );
		VectorNormalize( traceDir );

		// Generate enough force to make a 75kg guy move away at 600 in/sec
		Vector vecForce = traceDir * ImpulseScale( 75, 600 );
		CTakeDamageInfo info( this, this, vecForce, tr.endpos, damage, DMG_CLUB );
		pHurt->TakeDamage( info );

		m_hShoveTarget = NULL;

		EmitSound( "NPC_AntlionGuard.Shove" );

		// If the player, throw him around
		if ( pHurt->IsPlayer() )
		{
			//Punch the view
			pHurt->ViewPunch( QAngle(20,0,-20) );
			
			//Shake the screen
			UTIL_ScreenShake( pHurt->GetAbsOrigin(), 100.0, 1.5, 1.0, 2, SHAKE_START );

			//Red damage indicator
			color32 red = {128,0,0,128};
			UTIL_ScreenFade( pHurt, red, 1.0f, 0.1f, FFADE_IN );

			if ( iType == TREX_BITE )
			{
				Vector forward, up;
				AngleVectors( GetLocalAngles(), &forward, NULL, &up );
				pHurt->ApplyAbsVelocityImpulse( forward * 25 + up * 400 ); //More up than out, as though trex is tossing the player
			}
			else if ( iType == TREX_CHARGE )
			{
				Vector forward, up;
				AngleVectors( GetLocalAngles(), &forward, NULL, &up );
				pHurt->ApplyAbsVelocityImpulse( forward * 400 + up * 150 );
			}
			//if we got stomped we don't throw the player around, just squished
		}	
		else
		{
			CBaseCombatCharacter *pVictim = ToBaseCombatCharacter( pHurt );
			
			if ( pVictim )
			{
				/*if ( NPC_Rollermine_IsRollermine( pVictim ) )
				{
					Pickup_OnPhysGunDrop( pVictim, NULL, LAUNCHED_BY_CANNON );
				}*/

				// FIXME: This causes NPCs that are not physically motivated to hop into the air strangely -- jdw
				// pVictim->ApplyAbsVelocityImpulse( BodyDirection2D() * 400 + Vector( 0, 0, 250 ) );
			}

			m_hShoveTarget = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &origin - 
//			radius - 
//			magnitude - 
//-----------------------------------------------------------------------------
void CTrexNPC::ImpactShock( const Vector &origin, float radius, float magnitude, CBaseEntity *pIgnored )
{
	// Also do a local physics explosion to push objects away
	float	adjustedDamage, flDist;
	Vector	vecSpot;
	float	falloff = 1.0f / 2.5f;

	CBaseEntity *pEntity = NULL;

	// Find anything within our radius
	while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, origin, radius ) ) != NULL )
	{
		// Don't affect the ignored target
		if ( pEntity == pIgnored )
			continue;
		if ( pEntity == this )
			continue;

		// UNDONE: Ask the object if it should get force if it's not MOVETYPE_VPHYSICS?
		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS || ( pEntity->VPhysicsGetObject() && pEntity->IsPlayer() == false ) )
		{
			vecSpot = pEntity->BodyTarget( GetAbsOrigin() );
			
			// decrease damage for an ent that's farther from the bomb.
			flDist = ( GetAbsOrigin() - vecSpot ).Length();

			if ( radius == 0 || flDist <= radius )
			{
				adjustedDamage = flDist * falloff;
				adjustedDamage = magnitude - adjustedDamage;
		
				if ( adjustedDamage < 1 )
				{
					adjustedDamage = 1;
				}

				CTakeDamageInfo info( this, this, adjustedDamage, DMG_BLAST );
				CalculateExplosiveDamageForce( &info, (vecSpot - GetAbsOrigin()), GetAbsOrigin() );

				pEntity->VPhysicsTakeDamage( info );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CTrexNPC::ShouldWatchEnemy( void )
{
	Activity nActivity = GetActivity();

	if ( ( nActivity == ACT_MELEE_ATTACK1 ) )
	{
		return false;
	}

	/*if ( ( nActivity == ACT_180_LEFT ) ||
		 ( nActivity == ACT_180_RIGHT ) ||
		 ( nActivity == ACT_90_LEFT ) ||
		 ( nActivity == ACT_90_RIGHT ) )
	{
		return false;
	}*/

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CTrexNPC::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	//I only take blast damage, grenades and such.
	if ( info.GetDamageType() == DMG_BLAST ) 
	{
		AddGesture( ACT_TREX_FRUSTRATION );
		EmitSound( "Trex.Pain" );
		return BaseClass::OnTakeDamage_Alive( info );
	}

	if ( info.GetDamageType() == DMG_BULLET )
	{
		//This gesture squashes the angry sound for some reason, hacked this in
		if ( GetActivity() != ACT_TREX_ANGRY ) AddGesture( ACT_TREX_FRUSTRATION );  //FIXFIX:  Do something more fun with this
		SetCondition( COND_GETTING_SHOT );  //Set the getting shot condition but don't do damage, bullets only piss him off
		return 0;
	}
	else return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTrexNPC::UpdateHead( void )
{
	float yaw = GetPoseParameter( m_poseHead_Yaw );
	float pitch = GetPoseParameter( m_poseHead_Pitch );

	// If we should be watching our enemy, turn our head
	if ( ShouldWatchEnemy() && ( GetEnemy() != NULL ) )
	{
		Vector	enemyDir = GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter();
		VectorNormalize( enemyDir );
		
		float angle = VecToYaw( BodyDirection3D() );
		float angleDiff = VecToYaw( enemyDir );
		angleDiff = UTIL_AngleDiff( angleDiff, angle + yaw );

		SetPoseParameter( m_poseHead_Yaw, UTIL_Approach( yaw + angleDiff, yaw, 30 ) );  //speed was 50

		Vector vHeadpitch = BodyDirection3D();
		vHeadpitch = vHeadpitch + Vector(0, 0, 0.5); //Account for the fact that the trex is tall

		angle = UTIL_VecToPitch( vHeadpitch );
		angleDiff = UTIL_VecToPitch( enemyDir );
		angleDiff = UTIL_AngleDiff( angleDiff, angle + pitch );

		SetPoseParameter( m_poseHead_Pitch, UTIL_Approach( pitch + angleDiff, pitch, 30 ) ); //speed was 50
	}
	else
	{
		// Otherwise turn the head back to its normal position
		SetPoseParameter( m_poseHead_Yaw,	UTIL_Approach( 0, yaw, 10 ) );
		SetPoseParameter( m_poseHead_Pitch, UTIL_Approach( 0, pitch, 10 ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Cache whatever pose parameters we intend to use
//-----------------------------------------------------------------------------
void	CTrexNPC::PopulatePoseParameters( void )
{
	//m_poseThrow = LookupPoseParameter("throw");
	m_poseHead_Pitch = LookupPoseParameter("head_pitch");
	m_poseHead_Yaw   = LookupPoseParameter("head_yaw" );

	BaseClass::PopulatePoseParameters();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CTrexNPC::MaxYawSpeed( void )
{
	Activity eActivity = GetActivity();
	// Stay still
	if (( eActivity == ACT_MELEE_ATTACK1 ) )
		return 0.0f;

	CBaseEntity *pEnemy = GetEnemy();

	if ( pEnemy != NULL && pEnemy->IsPlayer() == false )
		return 16.0f;

	// Turn slowly when you're charging
	if ( eActivity == ACT_TREX_CHARGE_START )
		return 4.0f;

	// Turn more slowly as we close in on our target
	if ( eActivity == ACT_TREX_CHARGE_RUN )
	{
		if ( pEnemy == NULL )
			return 2.0f;

		float dist = UTIL_DistApprox2D( GetEnemy()->WorldSpaceCenter(), WorldSpaceCenter() );

		if ( dist > 512 )
			return 16.0f;

		//FIXME: Alter by skill level
		float yawSpeed = RemapVal( dist, 0, 512, 1.0f, 2.0f );
		yawSpeed = clamp( yawSpeed, 1.0f, 2.0f );

		return yawSpeed;
	}

	if ( eActivity == ACT_TREX_CHARGE_STOP )
		return 8.0f;

	switch( eActivity )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		return 40.0f;
		break;
	
	case ACT_RUN:
	case ACT_WALK:
		return 8.0f;
	default:
		return 8.0f;
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Based on the trex's state this will determine what he should be doing.
//
//
// Output : 
//-----------------------------------------------------------------------------
int CTrexNPC::SelectSchedule( void )
{
	switch ( m_NPCState )
	{
	case NPC_STATE_NONE:
		return SCHED_IDLE_STAND; //schedule from base class

	case NPC_STATE_COMBAT:
		{
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) ) 
			{
				return SCHED_MELEE_ATTACK1;
			}

			if ( ShouldTurn() )
			{
				AddGesture( ACT_TREX_FRUSTRATION );
				//Took all of this out for now 'cause I'm hours away from shipping
				/*if ( HasCondition( COND_ENEMY_BEHIND_LEFT ) ) return SCHED_TREX_180_LEFT;
				else if ( HasCondition( COND_ENEMY_BEHIND_RIGHT ) ) return SCHED_TREX_180_RIGHT;
				else if ( HasCondition( COND_ENEMY_LEFT ) )return SCHED_TREX_90_LEFT;
				else if ( HasCondition( COND_ENEMY_RIGHT ) ) return SCHED_TREX_90_RIGHT;*/
			}

			if ( m_bMissedCharge == true )
			{
				m_bMissedCharge = false;
				return SCHED_TREX_ANGRY;
			}

			// Charging
			if ( HasCondition( COND_TREX_CAN_CHARGE ) )
			{
				// Don't let other squad members charge while we're doing it
				//OccupyStrategySlot( SQUAD_SLOT_ANTLIONGUARD_CHARGE );
				//1 in 5 chance of charging, unless I'm being shot at.
				if ( HasCondition( COND_GETTING_SHOT ) ) return SCHED_TREX_CHARGE;
				if ( random->RandomInt(1,5) == 3 ) return SCHED_TREX_CHARGE;
			}

			if ( HasCondition( COND_LOST_ENEMY ) ) return SCHED_TREX_HUNT;

			if ( HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_SEE_ENEMY ) )
				return SCHED_TREX_CHASE_ENEMY; 
		}
	}
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
// Purpose: Override baseclass schedules that I'll customize here
//
//
// Output : 
//-----------------------------------------------------------------------------
int CTrexNPC::TranslateSchedule( int scheduleType )
{

	switch( scheduleType ) 
	{
	case SCHED_CHASE_ENEMY:
		return SCHED_TREX_CHASE_ENEMY;

	//case SCHED_MELEE_ATTACK1:
		//return SCHED_TREX_MELEE_ATTACK1;

	}

	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
// Purpose: Calculate & apply damage & force for a charge to a target.
//			Done outside of the guard because we need to do this inside a trace filter.
//-----------------------------------------------------------------------------
void ApplyTrexChargeDamage( CBaseEntity *pTrex, CBaseEntity *pTarget, float flDamage )
{
	Vector attackDir = ( pTarget->WorldSpaceCenter() - pTrex->WorldSpaceCenter() );
	VectorNormalize( attackDir );
	Vector offset = RandomVector( -32, 32 ) + pTarget->WorldSpaceCenter();

	// Generate enough force to make a 75kg guy move away at 700 in/sec
	Vector vecForce = attackDir * ImpulseScale( 75, 700 );

	// Deal the damage
	CTakeDamageInfo	info( pTrex, pTrex, vecForce, offset, flDamage, DMG_CLUB );
	pTarget->TakeDamage( info );

}

//-----------------------------------------------------------------------------
// Purpose: A simple trace filter class to skip small moveable physics objects
//-----------------------------------------------------------------------------
class CTraceFilterSkipPhysics : public CTraceFilter
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS_NOBASE( CTraceFilterSkipPhysics );
	
	CTraceFilterSkipPhysics( const IHandleEntity *passentity, int collisionGroup, float minMass )
		: m_pPassEnt(passentity), m_collisionGroup(collisionGroup), m_minMass(minMass)
	{
	}
	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		if ( !StandardFilterRules( pHandleEntity, contentsMask ) )
			return false;

		if ( !PassServerEntityFilter( pHandleEntity, m_pPassEnt ) )
			return false;

		// Don't test if the game code tells us we should ignore this collision...
		CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
		if ( pEntity )
		{
			if ( !pEntity->ShouldCollide( m_collisionGroup, contentsMask ) )
				return false;
			
			if ( !g_pGameRules->ShouldCollide( m_collisionGroup, pEntity->GetCollisionGroup() ) )
				return false;

			// don't test small moveable physics objects (unless it's an NPC)
			if ( !pEntity->IsNPC() && pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
			{
				IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
				Assert(pPhysics);
				if ( pPhysics->IsMoveable() && pPhysics->GetMass() < m_minMass )
					return false;
			}

			// If we hit an antlion, don't stop, but kill it
			if ( pEntity->Classify() == CLASS_ANTLION )
			{
				CBaseEntity *pGuard = (CBaseEntity*)EntityFromEntityHandle( m_pPassEnt );
				ApplyTrexChargeDamage( pGuard, pEntity, pEntity->GetHealth() );
				return false;
			}
		}

		return true;
	}



private:
	const IHandleEntity *m_pPassEnt;
	int m_collisionGroup;
	float m_minMass;
};

inline void TraceHull_SkipPhysics( const Vector &vecAbsStart, const Vector &vecAbsEnd, const Vector &hullMin, 
					 const Vector &hullMax,	unsigned int mask, const CBaseEntity *ignore, 
					 int collisionGroup, trace_t *ptr, float minMass )
{
	Ray_t ray;
	ray.Init( vecAbsStart, vecAbsEnd, hullMin, hullMax );
	CTraceFilterSkipPhysics traceFilter( ignore, collisionGroup, minMass );
	enginetrace->TraceRay( ray, mask, &traceFilter, ptr );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTask - 
//-----------------------------------------------------------------------------
void CTrexNPC::StartTask( const Task_t *pTask )
{
	switch( pTask->iTask )
	{
		case TASK_TREX_CHARGE:
		{
			// HACK: Because the guard stops running his normal blended movement 
			//		 here, he also needs to remove his blended movement layers!
			GetMotor()->MoveStop();

			SetActivity( ACT_TREX_CHARGE_START );
			m_bDecidedNotToStop = false;

			m_StartCharge.FireOutput( this, this, 0 );
		}
		break;

		case TASK_TREX_WAIT_FOR_MOVEMENT:
			{
				if (GetNavigator()->GetGoalType() == GOALTYPE_NONE)
				{
					TaskComplete();
					GetNavigator()->ClearGoal();		// Clear residual state
				}
				else if (!GetNavigator()->IsGoalActive())
				{
					SetIdealActivity( GetStoppedActivity() );
				}
				else
				{
					// Check validity of goal type
					ValidateNavGoal();
				}
			}
			break;
			
		default:
			BaseClass::StartTask( pTask );
			break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTask - 
//-----------------------------------------------------------------------------
void CTrexNPC::RunTask( const Task_t *pTask )
{
	switch (pTask->iTask)
	{
		case TASK_TREX_CHARGE:
		{
			Activity eActivity = GetActivity();

			// See if we're trying to stop after hitting/missing our target
			if ( eActivity == ACT_TREX_CHARGE_STOP || eActivity == ACT_TREX_CHARGE_CRASH ) 
			{
				if ( IsActivityFinished() )
				{
					TaskComplete();
					m_EndCharge.FireOutput( this, this, 0 );
					return;
				}

				// Still in the process of slowing down. Run movement until it's done.
				AutoMovement();
				return;
			}

			// Check for manual transition
			if ( ( eActivity == ACT_TREX_CHARGE_START ) && ( IsActivityFinished() ) )
			{
				SetActivity( ACT_TREX_CHARGE_RUN );
			}

			// See if we're still running
			if ( eActivity == ACT_TREX_CHARGE_RUN || eActivity == ACT_TREX_CHARGE_START ) 
			{
				if ( HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_LOST_ENEMY ) || HasCondition( COND_ENEMY_DEAD ) )
				{
					SetActivity( ACT_TREX_CHARGE_STOP );
					return;
				}
				else 
				{
					if ( GetEnemy() != NULL )
					{
						Vector	goalDir = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
						VectorNormalize( goalDir );

						if ( DotProduct( BodyDirection2D(), goalDir ) < 0.25f )
						{
							if ( !m_bDecidedNotToStop )
							{
								// Pulled out Valve's randomizing of charge stop.
								// Trex's don't chase people around like an idiot.
								m_bDecidedNotToStop = true;
								SetActivity( ACT_TREX_CHARGE_STOP );
								m_bMissedCharge = true;
								/*if ( RandomFloat(0,1) > 0.3 )
								{
									m_iChargeMisses++;
									SetActivity( ACT_TREX_CHARGE_STOP );
								}*/
							}
						}
						else
						{
							m_bDecidedNotToStop = false;
						}
					}
				}
			}

			// Steer towards our target
			float idealYaw;
			if ( GetEnemy() == NULL )
			{
				idealYaw = GetMotor()->GetIdealYaw();
			}
			else
			{
				idealYaw = CalcIdealYaw( GetEnemy()->GetAbsOrigin() );
			}

			// Add in our steering offset
			idealYaw += ChargeSteer();
			
			// Turn to face
			GetMotor()->SetIdealYawAndUpdate( idealYaw );

			// See if we're going to run into anything soon
			ChargeLookAhead();

			// Let our animations simply move us forward. Keep the result
			// of the movement so we know whether we've hit our target.
			AIMoveTrace_t moveTrace;
			if ( AutoMovement( GetEnemy(), &moveTrace ) == false )
			{
				// Only stop if we hit the world
				if ( HandleChargeImpact( moveTrace.vEndPosition, moveTrace.pObstruction ) )
				{
					// If we're starting up, this is an error
					if ( eActivity == ACT_TREX_CHARGE_START )
					{
						TaskFail( "Unable to make initial movement of charge\n" );
						return;
					}

					// Crash unless we're trying to stop already
					if ( eActivity != ACT_TREX_CHARGE_STOP )
					{
						if ( moveTrace.fStatus == AIMR_BLOCKED_WORLD && moveTrace.vHitNormal == vec3_origin )
						{
							SetActivity( ACT_TREX_CHARGE_STOP );
						}
						else
						{
							SetActivity( ACT_TREX_CHARGE_CRASH );
						}
					}
				}
				else if ( moveTrace.pObstruction )
				{
					// If we hit an antlion, don't stop, but kill it
					if ( moveTrace.pObstruction->Classify() == CLASS_ANTLION )
					{
						if ( FClassnameIs( moveTrace.pObstruction, "npc_antlionguard" ) )
						{
							// Crash unless we're trying to stop already
							if ( eActivity != ACT_TREX_CHARGE_STOP )
							{
								SetActivity( ACT_TREX_CHARGE_STOP );
							}
						}
						else
						{
							ApplyTrexChargeDamage( this, moveTrace.pObstruction, moveTrace.pObstruction->GetHealth() );
						}
					}
				}
			}
		}
		break;

		case TASK_TREX_WAIT_FOR_MOVEMENT:
			{
				bool fTimeExpired = ( pTask->flTaskData != 0 && pTask->flTaskData < gpGlobals->curtime - GetTimeTaskStarted() );
			
				if (fTimeExpired || GetNavigator()->GetGoalType() == GOALTYPE_NONE)
				{
					TaskComplete();
					GetNavigator()->StopMoving();		// Stop moving
				}
				else if (!GetNavigator()->IsGoalActive())
				{
					SetIdealActivity( GetStoppedActivity() );
				}
				else
				{
					// Check validity of goal type
					ValidateNavGoal();
				}
				if ( ShouldBite() ) AddGesture( ACT_TREX_BITE_MOVING );
			}
			break;
				
	default:
		BaseClass::RunTask(pTask);
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: While charging, look ahead and see if we're going to run into anything.
//			If we are, start the gesture so it looks like we're anticipating the hit.
//-----------------------------------------------------------------------------
void CTrexNPC::ChargeLookAhead( void )
{
	trace_t	tr;
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );
	Vector vecTestPos = GetAbsOrigin() + ( vecForward * m_flGroundSpeed * 0.6 );
	Vector testHullMins = GetHullMins();
	testHullMins.z += StepHeight();
	TraceHull_SkipPhysics( GetAbsOrigin(), vecTestPos, testHullMins, GetHullMaxs(), MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5 );

	//NDebugOverlay::Box( tr.startpos, testHullMins, GetHullMaxs(), 0, 255, 0, true, 0.1f );
	//NDebugOverlay::Box( vecTestPos, testHullMins, GetHullMaxs(), 255, 0, 0, true, 0.1f );

	if ( tr.fraction != 1.0 )
	{
		// Start playing the hit animation
		AddGesture( ACT_TREX_CHARGE_ANTICIPATION );
	}
}

//-----------------------------------------------------------------------------
// Purpose: While walking (WAIT FOR MOVEMENT TASK), if there's something delicious
//          in front of us return true so we can try and eat it.
//-----------------------------------------------------------------------------
bool CTrexNPC::ShouldBite( void )
{
	trace_t	tr;
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );
	Vector vecTestPos = GetAbsOrigin() + ( vecForward * m_flGroundSpeed * 1.5 );
	Vector testHullMins = GetHullMins();
	testHullMins.z += StepHeight();
	TraceHull_SkipPhysics( GetAbsOrigin(), vecTestPos, testHullMins, GetHullMaxs(), MASK_SHOT_HULL, this, COLLISION_GROUP_PLAYER, &tr, VPhysicsGetObject()->GetMass() * 0.5 );

	//NDebugOverlay::Box( tr.startpos, testHullMins, GetHullMaxs(), 0, 255, 0, true, 0.1f );
	//NDebugOverlay::Box( vecTestPos, testHullMins, GetHullMaxs(), 255, 0, 0, true, 0.1f );

	if ( ( tr.fraction != 1.0 ) && (gpGlobals->curtime >= m_flNextBite ) )
	{
		m_flNextBite = gpGlobals->curtime + 4.0f;  //No bites for at least 4 seconds.
		return true;
	}
	else
	{
		return false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Determines if the enemy is sufficiently far away from us -- if so then
//          the Trex will use a turn animation to face the enemy so he doesn't
//          look like he's snapping into place.
// Output : bool
//-----------------------------------------------------------------------------
bool CTrexNPC::ShouldTurn( void )
{
	if ( GetEnemy() )
	{
		float enemyDist = (GetEnemy()->GetAbsOrigin() - GetAbsOrigin()).Length();
		if ( enemyDist > 256.0f )
		{
			//This quickly determines if my enemy is in front of me.  If he is then I don't
			//need to turn obviously.
			Vector enemyLOS = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
			VectorNormalize( enemyLOS );
			if ( DotProduct( enemyLOS, BodyDirection2D() ) > 0.7 ) return false;
			else return true;
		}
		else return false;
	}
	else return false;
}
		
//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CTrexNPC::ChargeSteer( void )
{
	trace_t	tr;
	Vector	testPos, steer, forward, right;
	QAngle	angles;
	const float	testLength = m_flGroundSpeed * 0.15f;

	//Get our facing
	GetVectors( &forward, &right, NULL );

	steer = forward;

	const float faceYaw	= UTIL_VecToYaw( forward );

	//Offset right
	VectorAngles( forward, angles );
	angles[YAW] += 45.0f;
	AngleVectors( angles, &forward );

	//Probe out
	testPos = GetAbsOrigin() + ( forward * testLength );

	//Offset by step height
	Vector testHullMins = GetHullMins();
	testHullMins.z += StepHeight();

	//Probe
	TraceHull_SkipPhysics( GetAbsOrigin(), testPos, testHullMins, GetHullMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5f );

	//Debug info
	if ( g_debug_trex.GetInt() == 1 )
	{
		if ( tr.fraction == 1.0f )
		{
  			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 0, 255, 0, 8, 0.1f );
   		}
   		else
   		{
  			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 255, 0, 0, 8, 0.1f );
		}
	}

	//Add in this component
	steer += right * ( 1.0f - tr.fraction );  //(right * 0.5f)

	//Offset left
	angles[YAW] -= 90.0f;
	AngleVectors( angles, &forward );

	//int head = 4; //This is the multiplier to use to simulate the HUGE head of a T-Rex

	//Probe out
	testPos = GetAbsOrigin() + ( forward * testLength );
	//testHullMins.x *= 4;
	//testHullMins.z += 100;

	// Probe
	TraceHull_SkipPhysics( GetAbsOrigin(), testPos, testHullMins, GetHullMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr, VPhysicsGetObject()->GetMass() * 0.5f );

	//Debug
	if ( g_debug_trex.GetInt() == 1 )
	{
		if ( tr.fraction == 1.0f )
		{
			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 0, 255, 0, 8, 0.1f );
		}
		else
		{
			NDebugOverlay::BoxDirection( GetAbsOrigin(), testHullMins, GetHullMaxs() + Vector(testLength,0,0), forward, 255, 0, 0, 8, 0.1f );
		}
	}

	//Add in this component
	steer -= right * ( 1.0f - tr.fraction ); //(right * 0.5f)

	//Debug
	if ( g_debug_trex.GetInt() == 1 )
	{
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + ( steer * 512.0f ), 255, 255, 0, true, 0.1f );
		NDebugOverlay::Cross3D( GetAbsOrigin() + ( steer * 512.0f ), Vector(2,2,2), -Vector(2,2,2), 255, 255, 0, true, 0.1f );

		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + ( BodyDirection3D() * 256.0f ), 255, 0, 255, true, 0.1f );
		NDebugOverlay::Cross3D( GetAbsOrigin() + ( BodyDirection3D() * 256.0f ), Vector(2,2,2), -Vector(2,2,2), 255, 0, 255, true, 0.1f );
	}

	return UTIL_AngleDiff( UTIL_VecToYaw( steer ), faceYaw );
}

//-----------------------------------------------------------------------------
// Purpose: Handles the guard charging into something. Returns true if it hit the world.
//-----------------------------------------------------------------------------
bool CTrexNPC::HandleChargeImpact( Vector vecImpact, CBaseEntity *pEntity )
{
	// Cause a shock wave from this point which will disrupt nearby physics objects
	ImpactShock( vecImpact, 128, 350 );

	// Did we hit anything interesting?
	if ( !pEntity || pEntity->IsWorld() )
	{
		// Robin: Due to some of the finicky details in the motor, the guard will hit
		//		  the world when it is blocked by our enemy when trying to step up 
		//		  during a moveprobe. To get around this, we see if the enemy's within
		//		  a volume in front of the guard when we hit the world, and if he is,
		//		  we hit him anyway.
		EnemyIsRightInFrontOfMe( &pEntity );

		// Did we manage to find him? If not, increment our charge miss count and abort.
		if ( pEntity->IsWorld() )
		{
			m_iChargeMisses++;
			return true;
		}
	}

	// Hit anything we don't like
	if ( IRelationType( pEntity ) == D_HT && ( GetNextAttack() < gpGlobals->curtime ) )
	{
		EmitSound( "NPC_AntlionGuard.Shove" );

		if ( !IsPlayingGesture( ACT_TREX_CHARGE_HIT ) )
		{
			RestartGesture( ACT_TREX_CHARGE_HIT );
		}
		
		ChargeDamage( pEntity );
		
		pEntity->ApplyAbsVelocityImpulse( ( BodyDirection2D() * 400 ) + Vector( 0, 0, 200 ) );

		if ( !pEntity->IsAlive() && GetEnemy() == pEntity )
		{
			SetEnemy( NULL );
		}

		SetNextAttack( gpGlobals->curtime + 2.0f );
		SetActivity( ACT_TREX_CHARGE_STOP );

		// We've hit something, so clear our miss count
		m_iChargeMisses = 0;
		return false;
	}

	// Hit something we don't hate. If it's not moveable, crash into it.
	if ( pEntity->GetMoveType() == MOVETYPE_NONE || pEntity->GetMoveType() == MOVETYPE_PUSH )
		return true;

	// If it's a vphysics object that's too heavy, crash into it too.
	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics )
		{
			// If the object is being held by the player, knock it out of his hands
			if ( pPhysics->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
			{
				Pickup_ForcePlayerToDropThisObject( pEntity );
				return false;
			}

			if ( (!pPhysics->IsMoveable() || pPhysics->GetMass() > VPhysicsGetObject()->GetMass() * 0.5f ) )
				return true;
		}
	}

	return false;

	/*
	
	ROBIN: Wrote & then removed this. If we want to have large rocks that the guard
		   should smack around, then we should enable it.

	else
	{
		// If we hit a physics prop, smack the crap out of it. (large rocks)
		// Factor the object mass into it, because we want to move it no matter how heavy it is.
		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			CTakeDamageInfo info( this, this, 250, DMG_BLAST );
			info.SetDamagePosition( vecImpact );
			float flForce = ImpulseScale( pEntity->VPhysicsGetObject()->GetMass(), 250 );
			flForce *= random->RandomFloat( 0.85, 1.15 );

			// Calculate the vector and stuff it into the takedamageinfo
			Vector vecForce = BodyDirection3D();
			VectorNormalize( vecForce );
			vecForce *= flForce;
			vecForce *= phys_pushscale.GetFloat();
			info.SetDamageForce( vecForce );

			pEntity->VPhysicsTakeDamage( info );
		}
	}
	*/
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pTarget - 
//-----------------------------------------------------------------------------
void CTrexNPC::ChargeDamage( CBaseEntity *pTarget )
{
	if ( pTarget == NULL )
		return;

	CBasePlayer *pPlayer = ToBasePlayer( pTarget );

	if ( pPlayer != NULL )
	{
		//Kick the player angles
		pPlayer->ViewPunch( QAngle( 20, 20, -30 ) );	

		Vector	dir = pPlayer->WorldSpaceCenter() - WorldSpaceCenter();
		VectorNormalize( dir );
		dir.z = 0.0f;
		
		Vector vecNewVelocity = dir * 250.0f;
		vecNewVelocity[2] += 128.0f;
		pPlayer->SetAbsVelocity( vecNewVelocity );

		color32 red = {128,0,0,128};
		UTIL_ScreenFade( pPlayer, red, 1.0f, 0.1f, FFADE_IN );
	}
	
	// Player takes less damage
	float flDamage = ( pPlayer == NULL ) ? 250 : sk_trex_charge_dmg.GetFloat();
	
	// If it's being held by the player, break that bond
	Pickup_ForcePlayerToDropThisObject( pTarget );

	// Calculate the physics force
	ApplyTrexChargeDamage( this, pTarget, flDamage );
}

//-----------------------------------------------------------------------------
// Purpose: Return true if our charge target is right in front of the guard
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CTrexNPC::EnemyIsRightInFrontOfMe( CBaseEntity **pEntity )
{
	if ( !GetEnemy() )
		return false;

	if ( (GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter()).LengthSqr() < (156*156) )
	{
		Vector vecLOS = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );
		vecLOS.z = 0;
		VectorNormalize( vecLOS );
		Vector vBodyDir = BodyDirection2D();
		if ( DotProduct( vecLOS, vBodyDir ) > 0.8 )
		{
			// He's in front of me, and close. Make sure he's not behind a wall.
			trace_t tr;
			UTIL_TraceLine( WorldSpaceCenter(), GetEnemy()->EyePosition(), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
			if ( tr.m_pEnt == GetEnemy() )
			{
				*pEntity = tr.m_pEnt;
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Override baseclass function to gather any special conditions unique to
//          the trex
//
// Output : 
//-----------------------------------------------------------------------------
void CTrexNPC::GatherConditions( void )
{

	BaseClass::GatherConditions();

	// See if we can charge the target
	if ( GetEnemy() )
	{
		if ( ShouldCharge( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), true, false ) )
		{
			SetCondition( COND_TREX_CAN_CHARGE );
		}
		else
		{
			ClearCondition( COND_TREX_CAN_CHARGE );
		}
	}

	if ( GetEnemy() )
	{
		//This is where the enemy is relative to me
		Vector vecLOS = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() );

		//This give me vectors corresponding to which direction I'm facing (forward, my right, and up).
		Vector vecForward, vecRight, vecUp;
		GetVectors( &vecForward, &vecRight, &vecUp );

		//NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + ( vecForward * 512.0f ), 255, 255, 0, true, 0.1f );
		//NDebugOverlay::Cross3D( GetAbsOrigin() + ( vecForward * 512.0f ), Vector(2,2,2), -Vector(2,2,2), 255, 255, 0, true, 0.1f );

		VectorNormalize( vecLOS ); //Make the Line of Sight to enemy a normalized vector
		VectorNormalize( vecForward ); //Make my forward facing vector a normalized vector
		VectorNormalize( vecRight ); //Make my right facing vector a normalized vector for later use

		//The enemy is behind me if the dot product is less that -0.65
		//This corresponds to a greater angle than the dot product used in the right facing vectors later on down
		//This ensures that there are no "holes" in the dot product calculations that prevent the t-rex from
		//one of these conditions from being set when, in fact, they should be set.
		//We have to do this since we have to use two different reference vectors to determine if the enemy is behind
		//the t-rex, and whether the enemy is to the right or left.

		if ( DotProduct( vecLOS, vecForward ) < -0.65 ) 
		{
			if ( DotProduct( vecLOS, vecRight ) > 0 )
			{
				SetCondition( COND_ENEMY_BEHIND_RIGHT );
				//DevMsg("Enemy is behind me and to the right.\n");
			}
			else
			{
				SetCondition( COND_ENEMY_BEHIND_LEFT );
				//DevMsg("Enemy is behind me and to the left.\n");
			}
		}
		else  //Only test this if the enemy isn't behind us.
		{
			//The enemy is to my right if the dot product between my right facing vector and the
			//LOS is greater than 0.7
			if ( DotProduct( vecLOS, vecRight ) > 0.7 ) 
			{
				SetCondition( COND_ENEMY_RIGHT );
				//DevMsg("Enemy is to my right.\n");
			}
			//The enemy is to my left if the dot product between my right facing vector and the
			//LOS is less than -0.7
			if ( DotProduct( vecLOS, vecRight ) < -0.7 ) 
			{
				SetCondition( COND_ENEMY_LEFT );
				//DevMsg("Enemy is to my left.\n");
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CTrexNPC::ShouldCharge( const Vector &startPos, const Vector &endPos, bool useTime, bool bCheckForCancel )
{

	// Must have a target
	if ( !GetEnemy() )
		return false;

	// No one else in the squad can be charging already
	/*if ( IsStrategySlotRangeOccupied( SQUAD_SLOT_ANTLIONGUARD_CHARGE, SQUAD_SLOT_ANTLIONGUARD_CHARGE ) )
		return false;*/

	// Don't check the distance once we start charging
	if ( !bCheckForCancel )
	{
		// Don't allow us to charge again if it's been too soon
		if ( useTime && ( m_flChargeTime > gpGlobals->curtime ) )
			return false;

		float distance = UTIL_DistApprox2D( startPos, endPos );

		// Must be within our tolerance range
		if ( ( distance < TREX_CHARGE_MIN ) || ( distance > TREX_CHARGE_MAX ) )
			return false;
	}

	//Squad not implemented yet for the trex.  Do trex's work as a squad???
	/*if ( GetSquad() )
	{
		// If someone in our squad is closer to the enemy, then don't charge (we end up hitting them more often than not!)
		float flOurDistToEnemySqr = ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr();
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadMember = GetSquad()->GetFirstMember( &iter ); pSquadMember; pSquadMember = GetSquad()->GetNextMember( &iter ) )
		{
			if ( pSquadMember->IsAlive() == false || pSquadMember == this )
				continue;

			if ( ( pSquadMember->GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr() < flOurDistToEnemySqr )
				return false;
		}
	}*/

	//FIXME: We'd like to exclude small physics objects from this check!

	// We only need to hit the endpos with the edge of our bounding box
	Vector vecDir = endPos - startPos;
	VectorNormalize( vecDir );
	float flWidth = WorldAlignSize().x * 0.5;
	Vector vecTargetPos = endPos - (vecDir * flWidth);

	// See if we can directly move there
	AIMoveTrace_t moveTrace;
	GetMoveProbe()->MoveLimit( NAV_GROUND, startPos, vecTargetPos, MASK_NPCSOLID_BRUSHONLY, GetEnemy(), &moveTrace );
	
	// Draw the probe
	if ( g_debug_trex.GetInt() == 1 )
	{
		Vector	enemyDir	= (vecTargetPos - startPos);
		float	enemyDist	= VectorNormalize( enemyDir );

		NDebugOverlay::BoxDirection( startPos, GetHullMins(), GetHullMaxs() + Vector(enemyDist,0,0), enemyDir, 0, 255, 0, 8, 1.0f );
	}

	// If we're not blocked, charge
	if ( IsMoveBlocked( moveTrace ) )
	{
		// Don't allow it if it's too close to us
		if ( UTIL_DistApprox( WorldSpaceCenter(), moveTrace.vEndPosition ) < TREX_CHARGE_MIN )
			return false;

		// Allow some special cases to not block us
		if ( moveTrace.pObstruction != NULL )
		{
			// If we've hit the world, see if it's a cliff
			if ( moveTrace.pObstruction == GetContainingEntity( INDEXENT(0) ) )
			{	
				// Can't be too far above/below the target
				if ( fabs( moveTrace.vEndPosition.z - vecTargetPos.z ) > StepHeight() )
					return false;

				// Allow it if we got pretty close
				if ( UTIL_DistApprox( moveTrace.vEndPosition, vecTargetPos ) < 64 )
					return true;
			}

			// Hit things that will take damage
			if ( moveTrace.pObstruction->m_takedamage != DAMAGE_NO )
				return true;

			// Hit things that will move
			if ( moveTrace.pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
				return true;
		}

		return false;
	}

	// Only update this if we've requested it
	if ( useTime )
	{
		m_flChargeTime = gpGlobals->curtime + 4.0f;
	}

	return true;
}

//=========================================================
// MeleeAttack1Conditions
//=========================================================
int CTrexNPC::MeleeAttack1Conditions ( float flDot, float flDist )
{

	if ( GetEnemy() == NULL )
	{
		return( COND_NONE ); //Don't melee attack if I don't have an enemy
	}

	if ( gpGlobals->curtime < m_flNextAttack )
	{
		return( COND_NONE );  //Don't melee attack if it's too soon to do so
	}

	float flZDist;
	flZDist = fabs( GetEnemy()->GetLocalOrigin().z - GetLocalOrigin().z );
	if( flZDist > 128 )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist > TREX_MAX_MELEE )
	{
		return COND_TOO_FAR_TO_ATTACK;
	}

	if( flDist < TREX_MIN_MELEE )
	{
		return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//
//
// Output : 
//-----------------------------------------------------------------------------
Class_T	CTrexNPC::Classify( void )
{
	return	CLASS_ZOMBIE;
}

AI_BEGIN_CUSTOM_NPC( npc_trex, CTrexNPC )

	DECLARE_ACTIVITY( ACT_TREX_CHARGE_CANCEL )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_START )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_RUN )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_STOP )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_HIT )
	DECLARE_ACTIVITY( ACT_TREX_CHARGE_ANTICIPATION )
	DECLARE_ACTIVITY( ACT_TREX_ANGRY )
	DECLARE_ACTIVITY( ACT_TREX_ROAR )
	DECLARE_ACTIVITY( ACT_TREX_BITE_MOVING )
	DECLARE_ACTIVITY( ACT_TREX_FRUSTRATION )
	DECLARE_ACTIVITY( ACT_TREX_FLINCH_LIGHT )

	DECLARE_TASK( TASK_TREX_CHARGE )
	DECLARE_TASK( TASK_TREX_WAIT_FOR_MOVEMENT )

	DECLARE_CONDITION( COND_TREX_CAN_CHARGE )
	DECLARE_CONDITION( COND_ENEMY_BEHIND_LEFT )
	DECLARE_CONDITION( COND_ENEMY_BEHIND_RIGHT )
	DECLARE_CONDITION( COND_ENEMY_LEFT )
	DECLARE_CONDITION( COND_ENEMY_RIGHT )
	DECLARE_CONDITION( COND_GETTING_SHOT )

	DECLARE_ANIMEVENT( AE_TREX_FOOTSTEP_HEAVY )
	DECLARE_ANIMEVENT( AE_TREX_VOICE_BREATHE )
	DECLARE_ANIMEVENT( AE_TREX_SHOVE )
	DECLARE_ANIMEVENT( AE_TREX_BITE )
	DECLARE_ANIMEVENT( AE_TREX_STOMP )
	DECLARE_ANIMEVENT( AE_TREX_VOICE_GROWL )
	DECLARE_ANIMEVENT( AE_TREX_VOICE_PAIN )
	DECLARE_ANIMEVENT( AE_TREX_VOICE_ROAR )
	DECLARE_ANIMEVENT( AE_TREX_CHARGE_HIT )

	DEFINE_SCHEDULE
	(
		SCHED_TREX_CHASE_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_TREX_ANGRY"
		"		TASK_SET_TOLERANCE_DISTANCE		300"
		"		TASK_GET_PATH_TO_ENEMY			0"
		"		TASK_WALK_PATH					0"
		"		TASK_TREX_WAIT_FOR_MOVEMENT		0"
		"		TASK_FACE_ENEMY					0"
		""
		"	Interrupts"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_TREX_CAN_CHARGE"
		//"		COND_ENEMY_COND_TOO_CLOSE_TO_ATTACK"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		//"		TASK_FACE_ENEMY					0"
		"		TASK_ANNOUNCE_ATTACK			1"
		"		TASK_MELEE_ATTACK1				0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_HUNT,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WANDER						480384"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT_PVS					0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_ANGRY,

		"	Tasks"
		"		TASK_FACE_ENEMY				0"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_TREX_ANGRY"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_ROAR,

		"	Tasks"
		"		TASK_FACE_ENEMY				0"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_TREX_ROAR"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_180_LEFT,

		"   Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_180_LEFT"
		"	Interrupts"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_180_RIGHT,

		"   Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_180_RIGHT"
		"	Interrupts"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_90_LEFT,

		"   Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_90_LEFT"
		"	Interrupts"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TREX_90_RIGHT,

		"   Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_90_RIGHT"
		"	Interrupts"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
	)

	//==================================================
	// SCHED_TREX_CHARGE
	//==================================================

	DEFINE_SCHEDULE
	(
		SCHED_TREX_CHARGE,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_TREX_CHASE_ENEMY"
		"		TASK_FACE_ENEMY						0"
		"		TASK_TREX_CHARGE			0"
		""
		"	Interrupts"
		"		COND_TASK_FAILED"

		// These are deliberately left out so they can be detected during the 
		// charge Task and correctly play the charge stop animation.
		//"		COND_NEW_ENEMY"
		//"		COND_ENEMY_DEAD"
		//"		COND_LOST_ENEMY"
	)

AI_END_CUSTOM_NPC()