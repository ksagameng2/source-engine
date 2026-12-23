#include "cbase.h"
#include "asw_shieldbug.h"
#include "asw_marine.h"
#include "asw_shareddefs.h"
#include "npc_bullseye.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "soundenvelope.h"
#include "te_effect_dispatch.h"
#include "asw_fx_shared.h"
#include "asw_util_shared.h"
#include "IEffects.h"
#include "asw_marine_speech.h"
#include "asw_gamerules.h"
#include "asw_weapon_assault_shotgun_shared.h"
#include "te.h"
#include "asw_announcer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// asw todo: push any blocking sparks out to the claws/head, even if the damage hits inside

#define ASW_SHIELDBUG_MELEE1_RANGE 120.0f
#define ASW_SHIELDBUG_FLINCH_INTERVAL 2.0f

// activities
int ACT_SHIELDBUG_PRE_LEAP;

// sb anim events
int AE_SHIELDBUG_WALK_FOOTSTEP;
int AE_SHIELDBUG_FOOTSTEP_SOFT;
int AE_SHIELDBUG_FOOTSTEP_HEAVY;
int AE_SHIELDBUG_MELEE_HIT1;
int AE_SHIELDBUG_MELEE_HIT2;
int AE_SHIELDBUG_MELEE1_SOUND;
int AE_SHIELDBUG_MELEE2_SOUND;
int AE_SHIELDBUG_MOUTH_BLEED;
int AE_SHIELDBUG_ALERT_SOUND;
int AE_SHIELDBUG_SCREENSHAKE;


ConVar asw_shieldbug_melee_range("asw_shieldbug_melee_range", "120.0", FCVAR_CHEAT, "Range of melee attack");
ConVar asw_shieldbug_transition_speed("asw_shieldbug_transition_speed", "2200.0", FCVAR_CHEAT, "Speed of regular vs defensive transition");
ConVar sk_asw_shieldbug_damage( "sk_asw_shieldbug_damage", "15.0", FCVAR_CHEAT, "Damage per swipe from the shieldbug");
ConVar asw_shieldbug_speedboost( "asw_shieldbug_speedboost", "1.0",FCVAR_CHEAT , "boost speed for the shieldbug" );
ConVar asw_shieldbug_defending_speedboost( "asw_shieldbug_defending_speedboost", "1.0", FCVAR_CHEAT, "Boost speed for the shieldbug when defending");
ConVar asw_debug_shieldbug("asw_debug_shieldbug", "0", FCVAR_CHEAT, "Display shieldbug debug messages");
ConVar asw_shieldbug_screen_shake("asw_shieldbug_screen_shake", "1", FCVAR_CHEAT, "Should the shieldbug cause screen shake?");
ConVar asw_shieldbug_melee_force("asw_shieldbug_melee_force", "2.0", FCVAR_CHEAT, "Melee force of the shieldbug");
ConVar asw_sb_gallop_min_range("asw_sb_gallop_min_range", "50.0", FCVAR_CHEAT, "Min range to do ram attack");
ConVar asw_sb_gallop_max_range("asw_sb_gallop_max_range", "130.0", FCVAR_CHEAT, "Max range to do ram attack");
ConVar asw_sb_max_health("asw_sb_max_health", "1500.0", FCVAR_CHEAT, "Max health for shield bug before modification by difficulty level");
extern ConVar sv_gravity;
extern ConVar asw_debug_marine_chatter;

float CASW_Shieldbug::s_fNextSpottedChatterTime = 0;

CASW_Shieldbug::CASW_Shieldbug( void )
{
	m_fMarineBlockCounter = 0;
	m_fLastMarineBlockTime = 0;
}

LINK_ENTITY_TO_CLASS( asw_shieldbug, CASW_Shieldbug );

IMPLEMENT_SERVERCLASS_ST( CASW_Shieldbug, DT_ASW_Shieldbug )
	SendPropBool( SENDINFO( m_bMeleeAttacking ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Shieldbug )
	DEFINE_FIELD(m_bDefending, FIELD_BOOLEAN),
	DEFINE_FIELD(m_fNextFlinchTime, FIELD_FLOAT),
	DEFINE_FIELD(m_fLastHurtTime, FIELD_TIME),
	DEFINE_FIELD(m_fNextHeadhitAttack, FIELD_TIME)
END_DATADESC()

void CASW_Shieldbug::Spawn( void )
{
	BaseClass::Spawn();
	
	SetHullSizeNormal();
	SetViewOffset( Vector(6, 0, 11) ) ;		// Position of the eyes relative to NPC's origin.

	m_bDefending = false;

	NPCInit();
	m_flDistTooFar = 9999999.0f;
	m_nDeathStyle = kDIE_INSTAGIB;

	m_takedamage = DAMAGE_NO;	// alien is invulnerable until she finds her first enemy
}

CASW_Shieldbug::~CASW_Shieldbug()
{
	
}

void CASW_Shieldbug::Precache( void )
{
	PrecacheScriptSound("ASW_Drone.Alert");
	PrecacheScriptSound("ASW_Drone.Attack");	
	PrecacheScriptSound("ASW_Parasite.Death");
	PrecacheScriptSound("ASW_Parasite.Idle");
	PrecacheScriptSound("ASW_Parasite.Attack");
	
	PrecacheScriptSound("ASW_ShieldBug.StepLight");
	PrecacheScriptSound( "ASW_ShieldBug.Pain" );
	PrecacheScriptSound( "ASW_ShieldBug.Alert" );
	PrecacheScriptSound( "ASW_ShieldBug.Death" );
	PrecacheScriptSound( "ASW_ShieldBug.Attack" );
	PrecacheScriptSound( "ASW_ShieldBug.Circle" );
	PrecacheScriptSound( "ASW_ShieldBug.Idle" );
	
	
	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
// Purpose: A scalar to apply to base (walk/run) speeds.
//-----------------------------------------------------------------------------
float CASW_Shieldbug::GetMovementSpeedModifier()
{
	// If defending slow down a little.
	// TODO: Make this a script define!!
	if ( m_bDefending )
	{
		return ASW_CONCAT_SPEED_ADD( ( (float) ( m_nSpeedWalk ) )/ m_nSpeedRun );			// since shieldbugs never ACT_WALK, we can use the walk script parameter for calculating defensive speed scale
	}

	return BaseClass::GetMovementSpeedModifier();
}

float CASW_Shieldbug::GetSequenceGroundSpeed( int iSequence )
{
	float t = SequenceDuration( iSequence );

	if (t > 0)
	{
		float move_dist = GetSequenceMoveDist( iSequence );
		if (move_dist == 0)
		{
//			return 200;
			/*
			if (iSequence == 2)
				return 150;
			else if (iSequence == 3)
				return 300;
			else if (iSequence == 6)
				return 300;
			else if (iSequence == 7)
				return 300;*/
		}
		return move_dist / t;
	}
	return 0;
}


float CASW_Shieldbug::GetIdealAccel( ) const
{
	return GetIdealSpeed() * 1.5f;
}

float CASW_Shieldbug::MaxYawSpeed( void )
{
	float flYawSpeed = 0.0f;

	Activity eActivity = GetActivity();
	switch( eActivity )
	{
		// Stay still while attacking
		case ACT_MELEE_ATTACK1:
		{
			flYawSpeed = 0.0f;
			break;
		}

		case ACT_TURN_LEFT:
		case ACT_TURN_RIGHT:
		{
			flYawSpeed = 20.0;
			break;
		}
		
		case ACT_RUN:
		default:
		{
			flYawSpeed = 20.0f;
			break;
		}
	}
	return flYawSpeed * GetMovementSpeedModifier();
}

void CASW_Shieldbug::AlertSound()
{
	EmitSound("ASW_ShieldBug.Alert");
}

void CASW_Shieldbug::PainSound( const CTakeDamageInfo &info )
{
	if (gpGlobals->curtime > m_fNextPainSound)
	{
		EmitSound("ASW_ShieldBug.Pain");
		m_fNextPainSound = gpGlobals->curtime + 0.5f;
	}
}

void CASW_Shieldbug::AttackSound()
{
	EmitSound("ASW_ShieldBug.Attack");
}

void CASW_Shieldbug::IdleSound()
{
	EmitSound("ASW_ShieldBug.Idle");
}

void CASW_Shieldbug::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "ASW_ShieldBug.Death" );
}


void CASW_Shieldbug::PrescheduleThink( void )
{
	BaseClass::PrescheduleThink();
	
	if (( m_NPCState == NPC_STATE_COMBAT ) && ( random->RandomFloat( 0, 5 ) < 0.1 ))
	{
		IdleSound();
	}

	// check for leaving defensive mode
	if (m_bDefending && ShouldLeaveDefending())
	{
		m_bDefending = false;
	}
}

bool CASW_Shieldbug::ShouldLeaveDefending()
{
	if ( !GetEnemy() )	// no enemy
		return true;

	float fEnemyDist = GetAbsOrigin().DistTo( GetEnemy()->GetAbsOrigin() );
	if ( fEnemyDist > 800.0f )		// enemy is too far away
		return true;

	// if enemy is reasonably far away and we haven't been hurt recently
	if (fEnemyDist > 300.0f && gpGlobals->curtime - m_fLastHurtTime > 8.0f && random->RandomFloat() > 0.5f)
		return true;

	// randomly leave defending to surprise people if we haven't done a headhit attack in a while
	//if (gpGlobals->curtime > m_fNextHeadhitAttack && random->RandomFloat() > 0.8f)
		//return true;

	return false;
}


void CASW_Shieldbug::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->event == AE_SHIELDBUG_MELEE_HIT1 )
	{
		MeleeAttack( asw_shieldbug_melee_range.GetFloat(), ModifyDamageByLevel( sk_asw_shieldbug_damage.GetFloat() ), QAngle( 20.0f, 0.0f, -12.0f ), Vector( -250.0f, 1.0f, 1.0f ) );
		return;
	}

	if (pEvent->event == AE_SHIELDBUG_SCREENSHAKE )
	{
		if (asw_shieldbug_screen_shake.GetBool())
		{
			// if we're running forwards, do a screen rumble
			float my = GetPoseParameter("move_yaw");
			float speed = GetAbsVelocity().Length2D();
			if (abs(my) < 30 && speed > 200)
				UTIL_ASW_ScreenShake( GetAbsOrigin(), 4.0, 1.0, 0.5, 1500, SHAKE_START, false );
		}
		return;
	}

	if ( pEvent->event == AE_SHIELDBUG_MELEE_HIT2 )
	{
		MeleeAttack( asw_shieldbug_melee_range.GetFloat(), ModifyDamageByLevel( sk_asw_shieldbug_damage.GetFloat() ), QAngle( 20.0f, 0.0f, 0.0f ), Vector( -350.0f, 1.0f, 1.0f ) );
		return;
	}	
	
	if ( pEvent->event == AE_SHIELDBUG_MELEE1_SOUND )
	{
		EmitSound( "ASW_ShieldBug.Attack" );
		return;
	}
	
	if ( pEvent->event == AE_SHIELDBUG_MELEE2_SOUND )
	{
		EmitSound( "ASW_ShieldBug.Attack" );
		return;
	}
	BaseClass::HandleAnimEvent( pEvent );
}

/*
// NOTE: This function doesn't currently get used (shieldbug always ragdolls, ragdoll is gibbed with UTIL_ASW_ClientsideGib)
bool CASW_Shieldbug::CorpseGib( const CTakeDamageInfo &info )
{
	CEffectData	data;

	data.m_vOrigin = WorldSpaceCenter();
	data.m_vNormal = Vector(0,0,1);
	
	data.m_flScale = RemapVal( m_iHealth, 0, -500, 1, 3 );
	data.m_flScale = clamp( data.m_flScale, 1, 3 );
	data.m_nColor = 1;

	Msg("Dispatching harvester gibs, colour %d\n", data.m_nColor);
	DispatchEffect( "HarvesterGib", data );

	UTIL_ASW_BloodDrips( GetAbsOrigin(), Vector(0,0,1), BLOOD_COLOR_GREEN, 4 );

	//EmitSound( "ASW_ShieldBug.Death" );

	//CSoundEnt::InsertSound( SOUND_PHYSICS_DANGER, GetAbsOrigin(), 256, 0.5f, this );

	return true;
}
*/

void CASW_Shieldbug::BuildScheduleTestBits( void )
{
	//Don't allow any modifications when scripted
	if ( m_NPCState == NPC_STATE_SCRIPT )
		return;

	//Make sure we interrupt a run schedule if we can jump
	if ( IsCurSchedule(SCHED_CHASE_ENEMY) )
	{
		SetCustomInterruptCondition( COND_ENEMY_UNREACHABLE );
	}

	//Interrupt any schedule unless already fleeing, burrowing, burrowed, or unburrowing.
	if( GetFlags() & FL_ONGROUND )
	{
		if ( GetEnemy() == NULL )
		{
			SetCustomInterruptCondition( COND_HEAR_PHYSICS_DANGER );
		}					
	}
}

void CASW_Shieldbug::GatherEnemyConditions( CBaseEntity *pEnemy )
{
	// Do the base class
	BaseClass::GatherEnemyConditions( pEnemy );

	// If we're not already too far away, check again
	//TODO: Check to make sure we don't already have a condition set that removes the need for this
	if ( HasCondition( COND_ENEMY_UNREACHABLE ) == false )
	{
		Vector	predPosition;
		UTIL_PredictedPosition( GetEnemy(), 1.0f, &predPosition );

		Vector	predDir = ( predPosition - GetAbsOrigin() );
		float	predLength = VectorNormalize( predDir );

		// See if we'll be outside our effective target range
		if ( predLength > 2000 ) // m_flEludeDistance
		{
			Vector	predVelDir = ( predPosition - GetEnemy()->GetAbsOrigin() );
			float	predSpeed  = VectorNormalize( predVelDir );

			// See if the enemy is moving mostly away from us
			if ( ( predSpeed > 512.0f ) && ( DotProduct( predVelDir, predDir ) > 0.0f ) )
			{
				// Mark the enemy as eluded and burrow away
				ClearEnemyMemory();
				SetEnemy( NULL );
				SetIdealState( NPC_STATE_ALERT );
				SetCondition( COND_ENEMY_UNREACHABLE );
			}
		}
	}
}

void CASW_Shieldbug::StartTask(const Task_t *pTask)
{
	switch (pTask->iTask)
	{
		case TASK_MELEE_ATTACK1:
		{
			//RemoveAllGestures();
			BaseClass::StartTask(pTask);
			break;
		}
		
		default:
		{
			BaseClass::StartTask( pTask );
		}
	}
}

void CASW_Shieldbug::RunTask( const Task_t *pTask )
{
	if (GetActivity() == ACT_RUN) //  || GetActivity() == ACT_MELEE_ATTACK2
	{
		if (!m_bDefending)
			m_flPlaybackRate = asw_shieldbug_speedboost.GetFloat();
		else
			m_flPlaybackRate = asw_shieldbug_defending_speedboost.GetFloat();
	}

	m_bMeleeAttacking = IsMeleeAttacking();

	BaseClass::RunTask( pTask );
}

int CASW_Shieldbug::TranslateSchedule( int scheduleType )
{	
	if ( scheduleType == SCHED_ASW_ALIEN_MELEE_ATTACK1 )	//  || scheduleType == SCHED_MELEE_ATTACK2
	{
		//RemoveAllGestures();
		return SCHED_ASW_SHIELDBUG_MELEE_ATTACK1;
	}
	else if ( scheduleType == SCHED_MELEE_ATTACK2 )
	{
		// this var is used to leave attacking mode (so we'll do a charge if we haven't done one for a while)
		m_fNextHeadhitAttack = gpGlobals->curtime + random->RandomFloat(7.0f, 15.0f);
	
		return SCHED_ASW_SHIELDBUG_MELEE_ATTACK2;
	}
		
	return BaseClass::TranslateSchedule( scheduleType );
}

int CASW_Shieldbug::SelectSchedule()
{
	if ( HasCondition( COND_NEW_ENEMY ) && GetHealth() > 0 )
	{
		m_takedamage = DAMAGE_YES;
	}

	return BaseClass::SelectSchedule();
}

Activity CASW_Shieldbug::TranslateActivity( Activity baseAct, Activity *pIdealWeaponActivity )
{
	Activity translated = BaseClass::TranslateActivity(baseAct, pIdealWeaponActivity);

	return translated;
}

int CASW_Shieldbug::MeleeAttack1Conditions( float flDot, float flDist )
{
#if 1 //NOTENOTE: Use predicted position melee attacks

	float		flPrDist, flPrDot;
	Vector		vecPrPos;
	Vector2D	vec2DPrDir;

	//Get our likely position in one half second
	UTIL_PredictedPosition( GetEnemy(), 0.5f, &vecPrPos );

	//Get the predicted distance and direction
	flPrDist	= ( vecPrPos - GetAbsOrigin() ).Length();
	vec2DPrDir	= ( vecPrPos - GetAbsOrigin() ).AsVector2D();

	Vector vecBodyDir = BodyDirection2D();

	Vector2D vec2DBodyDir = vecBodyDir.AsVector2D();
	
	flPrDot	= DotProduct2D ( vec2DPrDir, vec2DBodyDir );

	if ( flPrDist > asw_shieldbug_melee_range.GetFloat() )
		return COND_TOO_FAR_TO_ATTACK;

	//if ( flPrDot < 0.5f )
	if ( flPrDot < 0 )	// try generous way
		return COND_NOT_FACING_ATTACK;

#else

	if ( flDot < 0.5f )
		return COND_NOT_FACING_ATTACK;

	float flAdjustedDist = asw_shieldbug_melee_range.GetFloat();

	if ( GetEnemy() )
	{
		CBasePlayer *pPlayer = ToBasePlayer( GetEnemy() );

		if ( pPlayer && pPlayer->IsInAVehicle() )
		{
			flAdjustedDist *= 2.0f;
		}
	}

	if ( flDist > flAdjustedDist )
		return COND_TOO_FAR_TO_ATTACK;

	trace_t	tr;
	AI_TraceHull( WorldSpaceCenter(), GetEnemy()->WorldSpaceCenter(), -Vector(8,8,8), Vector(8,8,8), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
		return 0;

#endif

	return COND_CAN_MELEE_ATTACK1;
}

void CASW_Shieldbug::MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove )
{
	Vector vecForceDir;

	// Always hurt bullseyes for now
	if ( ( GetEnemy() != NULL ) && ( GetEnemy()->Classify() == CLASS_BULLSEYE ) )
	{
		vecForceDir = (GetEnemy()->GetAbsOrigin() - GetAbsOrigin());
		CTakeDamageInfo info( this, this, damage, DMG_SLASH );
		CalculateMeleeDamageForce( &info, vecForceDir, GetEnemy()->GetAbsOrigin() );
		GetEnemy()->TakeDamage( info );
		return;
	}

	CBaseEntity *pHurt = CheckTraceHullAttack( distance, -Vector(16,16,32), Vector(16,16,32), damage, DMG_SLASH, asw_shieldbug_melee_force.GetFloat() );

	if ( pHurt )
	{
		vecForceDir = ( pHurt->WorldSpaceCenter() - WorldSpaceCenter() );

		CBasePlayer *pPlayer = ToBasePlayer( pHurt );

		if ( pPlayer != NULL )
		{
			//Kick the player angles
			pPlayer->ViewPunch( viewPunch );

			Vector	dir = pHurt->GetAbsOrigin() - GetAbsOrigin();
			VectorNormalize(dir);

			QAngle angles;
			VectorAngles( dir, angles );
			Vector forward, right;
			AngleVectors( angles, &forward, &right, NULL );

			//Push the target back
			pHurt->ApplyAbsVelocityImpulse( - right * shove[1] - forward * shove[0] );
		}

		// Play a random attack hit sound
		EmitSound( "ASW_ShieldBug.Attack" );
	}
}

void CASW_Shieldbug::StudioFrameAdvance()
{
	// blend in and out the defending pose
	int iPose = LookupPoseParameter("move_defend");
	if (iPose != -1)
	{
		float f = GetPoseParameter(iPose);
		if (m_bDefending)
		{		
			if (f < 100.0f)
			{
				if (asw_debug_shieldbug.GetBool())
					Msg("Transitioning to defend %f\n", f);
				SetPoseParameter(iPose, MIN(f + gpGlobals->frametime * asw_shieldbug_transition_speed.GetFloat(), 100.0f));
			}
		}
		else
		{
			if (f > 0)
			{
				if (asw_debug_shieldbug.GetBool())
					Msg("Transitioning to normal %f\n", f);
				SetPoseParameter(iPose, MAX(f - gpGlobals->frametime * asw_shieldbug_transition_speed.GetFloat(), 0.0f));
			}
		}
	}
	BaseClass::StudioFrameAdvance();
}

void CASW_Shieldbug::CheckForShieldbugHint( const CTakeDamageInfo &info )
{
	if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
	{
		// reduce our block counter by the number of seconds that have passed since a marine last shot us in the front
		if (m_fLastMarineBlockTime != 0 && m_fMarineBlockCounter > 0)
		{
			if (asw_debug_marine_chatter.GetBool())
				Msg("Reducing block counter by %f\n", (gpGlobals->curtime - m_fLastMarineBlockTime) * 20.0f);
			m_fMarineBlockCounter -= (gpGlobals->curtime - m_fLastMarineBlockTime) * 20.0f;	// counter ticks completely down after 30 seconds
			if (m_fMarineBlockCounter < 0)
				m_fMarineBlockCounter = 0;
		}
		m_fMarineBlockCounter += info.GetDamage();
		if (asw_debug_marine_chatter.GetBool())
			Msg("m_fMarineBlockCounter = %f\n", m_fMarineBlockCounter);
		if (m_fMarineBlockCounter > 600)		// 686 = burning a whole rifle clip no normal difficulty
		{
			if (asw_debug_marine_chatter.GetBool())
				Msg("Doing shieldbug hint\n");
			// try to find a nearby marine to shout out a shieldbug hint
			if ( ASWGameResource() )
			{
				CASW_Game_Resource *pGameResource = ASWGameResource();
				// count how many are nearby
				int iNearby = 0;						
				for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					CASW_Marine *pMarine = pMR ? pMR->GetMarineEntity() : NULL;
					if (pMarine && (GetAbsOrigin().DistTo(pMarine->GetAbsOrigin()) < 600)
								&& pMarine->GetHealth() > 0)
								iNearby++;
				}
				int iChatter = random->RandomInt(0, iNearby-1);
				for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					CASW_Marine *pMarine = pMR ? pMR->GetMarineEntity() : NULL;
					if (pMarine && (GetAbsOrigin().DistTo(pMarine->GetAbsOrigin()) < 600)
								&& pMarine->GetHealth() > 0)
					{
						if (iChatter <= 0)
						{
							pMarine->GetMarineSpeech()->QueueChatter(CHATTER_SHIELDBUG_HINT, gpGlobals->curtime + 1.0f, gpGlobals->curtime + 3.0f);
							break;
						}
						iChatter--;
					}
				}						
			}
			m_fMarineBlockCounter = -1200;	// set the block counter way below so we don't shout about shooting from behind again so soon
		}
		m_fLastMarineBlockTime = gpGlobals->curtime;
	}
}

void CASW_Shieldbug::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	Vector sparkNormal;
	Vector damagePos = info.GetDamagePosition();
	if (info.GetAttacker() && damagePos != vec3_origin)
		damagePos = info.GetAttacker()->GetAbsOrigin();	// use the attacker's position when determining block, to stop marines shooting through gaps and hurting the sbug from any angle
	if (m_bDefending && info.GetDamageType() != DMG_BLAST && BlockedDamage(damagePos, sparkNormal))
	{
		m_fLastHurtTime = gpGlobals->curtime;
		CheckForShieldbugHint(info);

		Vector position = info.GetDamagePosition() + m_LagCompensation.GetLagCompensationOffset();		
		// make sure the position is actually at our edge
		Vector vecPosDir = position - GetAbsOrigin();
		vecPosDir.NormalizeInPlace();
		position = GetAbsOrigin() + vecPosDir * 40.0f;
		CPVSFilter filter( position );
		filter.SetIgnorePredictionCull(true);		
		te->Sparks( filter, 0.0, &position, 1, 1, &sparkNormal );

		return;
	}

	BaseClass::TraceAttack(info, vecDir, ptr);
}

int CASW_Shieldbug::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	m_fLastHurtTime = gpGlobals->curtime;

	int result = 0;

	CTakeDamageInfo newInfo(info);
	float damage = info.GetDamage();

	// reduce damage from shotguns and mining laser
	if (info.GetDamageType() & DMG_ENERGYBEAM)
	{
		damage *= 0.4f;
	}
	if (info.GetDamageType() & DMG_BUCKSHOT)
	{
		// hack to reduce vindicator damage (not reducing normal shotty as much as it's not too strong)
		if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
		{
			CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
			if (pMarine)
			{
				CASW_Weapon_Assault_Shotgun *pVindicator = dynamic_cast<CASW_Weapon_Assault_Shotgun*>(pMarine->GetActiveASWWeapon());
				if (pVindicator)
					damage *= 0.45f;
				else
					damage *= 0.6f;
			}
		}		
	}

	newInfo.SetDamage(damage);
	
	if (m_bDefending)
	{
		if (asw_debug_shieldbug.GetBool())
			Msg("Defending, check damage for block\n");
		// is the attack in front
		Vector sparkNormal;
		Vector damagePos = newInfo.GetDamagePosition();
		if (newInfo.GetAttacker() && damagePos != vec3_origin)
			damagePos = newInfo.GetAttacker()->GetAbsOrigin();	// use the attacker's position when determining block, to stop marines shooting through gaps and hurting the sbug from any angle
		if (newInfo.GetDamageType() != DMG_BLAST &&	// doesn't block blast damage
				newInfo.GetDamageType() != DMG_SHOCK &&		// stun grenades get through always
				!((newInfo.GetDamageType() & DMG_BURN) && (newInfo.GetDamageType() & DMG_DIRECT)) &&		// burning DoT doesn't get blocked
				BlockedDamage(damagePos, sparkNormal))
		{
			m_fLastHurtTime = gpGlobals->curtime;
			CheckForShieldbugHint(newInfo);
			Vector vecSparkPos = newInfo.GetDamagePosition() - GetAbsOrigin();
			vecSparkPos.NormalizeInPlace();
			vecSparkPos = WorldSpaceCenter() + vecSparkPos * 4.0f;
			g_pEffects->Sparks( vecSparkPos, 1, 1, &sparkNormal );
			return 0;
		}
	}
	result = BaseClass::OnTakeDamage_Alive(newInfo);
	
	if (result > 0)
	{

		if (!m_bDefending && 
			(GetHealth() < 0.9f * GetMaxHealth() || (GetMotor() && GetMotor()->GetCurSpeed() < 100)) )
		{
			if (asw_debug_shieldbug.GetBool())
				Msg("Shieldbug turning to defensive mode\n");
			m_bDefending = true;
		}
		else if (gpGlobals->curtime > m_fNextFlinchTime)
		{
			// was the attacker on the left or the right?
			Vector damageNormal;
			Vector vecDamagePos = newInfo.GetDamagePosition();
			if (newInfo.GetAttacker() && vecDamagePos != vec3_origin)
				vecDamagePos = newInfo.GetAttacker()->GetAbsOrigin();	// use the attacker's position when determining block, to stop marines shooting through gaps and hurting the sbug from any angle
			bool bLeft = true;			
			if (vecDamagePos != vec3_origin && m_hCine == NULL)		// non-locational damage doesn't cause flinch + don't flinch if scripting
			{
				damageNormal = vecDamagePos - GetAbsOrigin();	// should be head pos
				damageNormal.z = 0;				
				VectorNormalize(damageNormal);
				Vector vecFacing;
				QAngle angFacing = GetAbsAngles();
				
				// never flinch if we're being shot from the front
				AngleVectors(angFacing, &vecFacing);
				vecFacing.z = 0;
				VectorNormalize(vecFacing);
				float fForwardDot = vecFacing.Dot(damageNormal);
				if (fForwardDot < 0.66f)
				{
					angFacing = GetAbsAngles();
					angFacing[YAW] += 90;
					AngleVectors(angFacing, &vecFacing);
					vecFacing.z = 0;
					VectorNormalize(vecFacing);
					bLeft = vecFacing.Dot(damageNormal) > 0;

					if (bLeft)
						SetSchedule(SCHED_SHIELDBUG_FLINCH_LEFT);
					else
						SetSchedule(SCHED_SHIELDBUG_FLINCH_RIGHT);

					if (asw_debug_shieldbug.GetBool())
						Msg("Flinching! %f forwarddot=%f\n", gpGlobals->curtime, fForwardDot);

					m_fNextFlinchTime = gpGlobals->curtime + ASW_SHIELDBUG_FLINCH_INTERVAL;
				}
			}			
		}		

		// Dispatch a response to the voice of god
		{
			AI_CriteriaSet criteria;
			criteria.AppendCriteria( "BossType", "ShieldBug" );
			criteria.AppendCriteria( "DamageAmount", result );
			criteria.AppendCriteria( "healthfrac", (static_cast<float>(GetHealth()) / static_cast<float>(GetMaxHealth())) * 100.0f );
			criteria.AppendCriteria( "BugIsDefending", m_bDefending ? "1" : "0" );
			CASW_VoiceOfGod::AnnouncerSpeak( "BossDamaged", criteria );
		}
	}

	return result;
}

bool CASW_Shieldbug::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
  	Vector		vecFacePosition = vec3_origin;
	CBaseEntity	*pFaceTarget = NULL;
	bool		bFaceTarget = false;

	if ( GetEnemy() && GetNavigator()->GetMovementActivity() == ACT_RUN )
  	{
		Vector vecEnemyLKP = GetEnemyLKP();
		
		// Only start facing when we're close enough
		if ( ( UTIL_DistApprox( vecEnemyLKP, GetAbsOrigin() ) < 512 ) )
		{
			vecFacePosition = vecEnemyLKP;
			pFaceTarget = GetEnemy();
			bFaceTarget = true;
		}
	}

	// Face
	if ( bFaceTarget )
	{
		AddFacingTarget( pFaceTarget, vecFacePosition, 1.0, 0.2 );
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

void CASW_Shieldbug::SetTurnActivity ( void )
{	
	if ( asw_debug_shieldbug.GetBool() )
		Msg("Shieldbug set turn activity\n");

	//RemoveAllGestures();
	BaseClass::SetTurnActivity();	

	return;
}

// don't use the HL2 method of starting flinches, we only want them to occur when the player is shooting the 'weak spots'
bool CASW_Shieldbug::CanFlinch( void )
{
	return false;
}

bool CASW_Shieldbug::CanIgnite( CBaseEntity *pAttacker, const Vector &vecBurnDamagePos )
{
	Vector vecSparkNormal;
	if ( BlockedDamage( vecBurnDamagePos, vecSparkNormal ) )
	{
		return false;
	}
	return true;
}

void CASW_Shieldbug::NPCThink()
{
	BaseClass::NPCThink();

	if ( GetEfficiency() < AIE_DORMANT && GetSleepState() == AISS_AWAKE 
		&& gpGlobals->curtime > s_fNextSpottedChatterTime && GetEnemy())
	{
		CASW_Marine *pMarine = UTIL_ASW_Marine_Can_Chatter_Spot(this);
		if (pMarine)
		{
			pMarine->GetMarineSpeech()->Chatter(CHATTER_SHIELDBUG);
			s_fNextSpottedChatterTime = gpGlobals->curtime + 30.0f;
		}
		else
			s_fNextSpottedChatterTime = gpGlobals->curtime + 1.0f;
	}		
}

// is the enemy near enough to left slash at?
int CASW_Shieldbug::MeleeAttack2Conditions ( float flDot, float flDist )
{
	if ( flDist > asw_sb_gallop_max_range.GetFloat())
	{
		return COND_TOO_FAR_TO_ATTACK;
	}
	else if (flDist < asw_sb_gallop_min_range.GetFloat())
	{
		return COND_TOO_CLOSE_TO_ATTACK;
	}

	if (m_bDefending)
		return false;
	
	return COND_CAN_MELEE_ATTACK2;
}

int	CASW_Shieldbug::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT)
	{
		char buffer[256];
		Q_snprintf( buffer, sizeof( buffer ), "Defending: %d\n", m_bDefending );
		NDebugOverlay::EntityText( entindex(), text_offset++, buffer, 0 );		
		
		Q_snprintf( buffer, sizeof( buffer ), "Next flinch: %f\n", m_fNextFlinchTime );
		NDebugOverlay::EntityText( entindex(), text_offset++, buffer, 0 );		
	}

	return text_offset;
}

AI_BEGIN_CUSTOM_NPC( asw_shieldbug, CASW_Shieldbug )
	// Activities
	DECLARE_ACTIVITY( ACT_SHIELDBUG_PRE_LEAP )

	// Events
	DECLARE_ANIMEVENT( AE_SHIELDBUG_WALK_FOOTSTEP )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_FOOTSTEP_SOFT )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_FOOTSTEP_HEAVY )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_MELEE_HIT1 )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_MELEE_HIT2 )	
	DECLARE_ANIMEVENT( AE_SHIELDBUG_MELEE1_SOUND )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_MELEE2_SOUND )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_MOUTH_BLEED )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_ALERT_SOUND )
	DECLARE_ANIMEVENT( AE_SHIELDBUG_SCREENSHAKE )

	DEFINE_SCHEDULE
	(
		SCHED_SHIELDBUG_FLINCH_LEFT,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_FLINCH_LEFTARM"
		"	"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SHIELDBUG_FLINCH_RIGHT,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_FLINCH_RIGHTARM"
		"	"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_SHIELDBUG_MELEE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING		0"	// asw comment test
	//	"		TASK_STOP_MOVING		1"	// asw 1 = just clear goal
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		"		TASK_MELEE_ATTACK1		0"
		""
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_SHIELDBUG_MELEE_ATTACK2,

		"	Tasks"
		"		TASK_STOP_MOVING		0"	// asw comment test
		"		TASK_FACE_ENEMY			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		//"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_SHIELDBUG_PRE_LEAP"
		"		TASK_MELEE_ATTACK2		0"
		""
		"	Interrupts"
	)
AI_END_CUSTOM_NPC()