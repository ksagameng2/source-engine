#include "cbase.h"
#include "npcevent.h"
#include "ai_basenpc_physicsflyer.h"
#include "asw_pet.h"
#include "IEffects.h"
#include "explode.h"
#include "ai_route.h"
#include "ai_senses.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_alien.h"
#include "asw_weapon.h"
#include "ammodef.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_pet, CASW_Pet );

IMPLEMENT_SERVERCLASS_ST( CASW_Pet, DT_ASW_Pet )
	SendPropEHandle	( SENDINFO( m_hPaintTarget ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pet )
	DEFINE_FIELD( m_hLastEnemyMarineAttacked, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flLastEnemyAttackedTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecLastMarineShootPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_flLastMarineShootTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flFireCopyTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPetAttackEndTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nAttackType, FIELD_INTEGER ),
	DEFINE_FIELD( m_flSelfDestructRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_iSelfDestructDamage, FIELD_INTEGER ),
	DEFINE_FIELD( m_iLevel, FIELD_INTEGER ),
END_DATADESC()

static const char *s_pFireThinkContext = "FireThinkContext";

ConVar asw_pet_max_distance( "asw_pet_max_distance", "700", FCVAR_CHEAT, "Max distance before pet will return to marine" );
ConVar asw_pet_max_emergency_distance( "asw_pet_max_emergency_distance", "1024", FCVAR_CHEAT, "Max distance before pet will teleport to marine" );
ConVar asw_new_pet_model( "asw_new_pet_model", "0", FCVAR_NONE, "Use the new model for the tech pet" );

extern ConVar asw_flying_bot_debug;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CASW_Pet::CASW_Pet()
{
	m_flFireInterval = 0.1f;
	m_flFocusFireInterval = 0.1f;
	m_iFocusFireShots = 3;
	m_flTargetPaintDamageScale = 1.5f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Pet::Spawn(void)
{
	Precache();
	if ( asw_new_pet_model.GetBool() )
	{
		SetModel( "models/items/techdrone/techdrone_ref01.mdl" );
	}
	else
	{
		SetModel( "models/combine_scanner.mdl" );
	}

	m_iHealth				= 100;
	m_iMaxHealth = m_iHealth;
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 );

	BaseClass::Spawn();

	SetContextThink( &CASW_Pet::FireThink, gpGlobals->curtime + GetFireInterval(), s_pFireThinkContext );

	SetShadowCastDistance( 512 );
}

void CASW_Pet::Precache(void)
{
	PrecacheModel("models/combine_scanner.mdl");
	PrecacheModel("models/items/techdrone/techdrone_ref01.mdl");

	PrecacheModel("models/gibs/scanner_gib01.mdl" );
	PrecacheModel("models/gibs/scanner_gib02.mdl" );	
	PrecacheModel("models/gibs/scanner_gib02.mdl" );
	PrecacheModel("models/gibs/scanner_gib04.mdl" );
	PrecacheModel("models/gibs/scanner_gib05.mdl" );

	PrecacheScriptSound( "ASW_Flying_Bot.Shoot");
	PrecacheScriptSound( "ASW_Flying_Bot.Alert" );
	PrecacheScriptSound( "ASW_Flying_Bot.Die" );
	PrecacheScriptSound( "ASW_Flying_Bot.Combat" );
	PrecacheScriptSound( "ASW_Flying_Bot.Idle" );
	PrecacheScriptSound( "ASW_Flying_Bot.Pain" );
	PrecacheScriptSound( "ASW_Flying_Bot.DiveBombFlyby" );
	PrecacheScriptSound( "ASW_Flying_Bot.DiveBomb" );

	PrecacheScriptSound( "ASW_Flying_Bot.FlyLoop" );

	PrecacheScriptSound( "ASW_Flying_Bot.Single" );
	PrecacheScriptSound( "ASW_Flying_Bot.PaintTargetLoop" );
	PrecacheScriptSound( "ASW_Flying_Bot.PetCommand" );

	PrecacheParticleSystem( "target_paint" );

	BaseClass::Precache();
}

CASW_Marine* CASW_Pet::GetMarine()
{
	return dynamic_cast<CASW_Marine*>( GetOwnerEntity() );
}

CASW_Player* CASW_Pet::GetCommander()
{
	CASW_Marine *pMarine = GetMarine();
	return pMarine ? pMarine->GetCommander() : NULL;
}

int CASW_Pet::SelectSchedule(void)
{
	// ----------------------------------------------------
	//  If I'm dead or my marine is dead, go into a dive bomb
	// ----------------------------------------------------
	if ( m_iHealth <= 0 || !GetMarine() || m_nAttackType == PET_ATTACK_SELF_DESTRUCT )
	{
		m_flSpeed = SCANNER_MAX_DIVE_BOMB_SPEED;
		return SCHED_SCANNER_ATTACK_DIVEBOMB;
	}

	// -------------------------------
	// If I'm in a script sequence
	// -------------------------------
	if ( m_NPCState == NPC_STATE_SCRIPT )
		return(BaseClass::SelectSchedule());

	// -------------------------------
	// Flinch
	// -------------------------------
	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	// If I'm too far from my marine, then move back into range
	if ( HasCondition( COND_WAY_TOO_FAR_FROM_MARINE ) )
	{
		ClearPetAttacks();
		return SCHED_SCANNER_FOLLOW_EMERGENCY_REGROUP;
	}

	if ( HasCondition( COND_TOO_FAR_FROM_MARINE ) )
	{
		ClearPetAttacks();
		return SCHED_PET_FOLLOW_MARINE;
	}

	if ( m_nAttackType == PET_ATTACK_TARGET_PAINT ||
		 m_nAttackType == PET_ATTACK_FOCUS_FIRE )
	{
		nSched = SelectCombatSchedule();
		if ( nSched != SCHED_NONE )
			return nSched;
	}

	// If my marine is shooting at a group of aliens, help him
	//nSched = SelectCombatSchedule();
	//if ( nSched != SCHED_NONE )
		//return nSched;

	// Otherwise idle alongside my marine
	return SCHED_PET_FOLLOW_MARINE;
}

int CASW_Pet::SelectCombatSchedule()
{
	// ----------------------------------------------------------
	//  If I have an enemy
	// ----------------------------------------------------------
	if ( GetEnemy() == NULL || !GetEnemy()->IsAlive() )
		return SCHED_NONE;
	
	if ( HasCondition( COND_LOST_ENEMY ) )
		return SCHED_NONE;

	// Chase via route if we're directly blocked
	if ( HasCondition( COND_SCANNER_FLY_BLOCKED ) )
		return SCHED_SCANNER_CHASE_ENEMY;

	// Attack if it's time
	//if ( gpGlobals->curtime >= m_flNextAttack )
	{
		if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			return SCHED_PET_ATTACK;
	}

	// Otherwise fly in low for attack
	return SCHED_SCANNER_ATTACK_HOVER;
}

void CASW_Pet::GatherConditions( void )
{
	BaseClass::GatherConditions();

	CASW_Marine *pMarine = GetMarine();
	float flDistToMarine = pMarine ? GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() ) : 0;

	if ( flDistToMarine > asw_pet_max_distance.GetFloat() )
	{
		SetCondition( COND_TOO_FAR_FROM_MARINE );
	}
	else
	{
		ClearCondition( COND_TOO_FAR_FROM_MARINE );
	}

	if ( flDistToMarine > asw_pet_max_emergency_distance.GetFloat() )
	{
		SetCondition( COND_WAY_TOO_FAR_FROM_MARINE );
	}
	else
	{
		ClearCondition( COND_WAY_TOO_FAR_FROM_MARINE );
	}
}

void CASW_Pet::StartTask( const Task_t *pTask )
{
	switch (pTask->iTask)
	{
	case TASK_PET_SET_FOLLOW_MARINE:
		{
			m_nFlyMode = SCANNER_FLY_FOLLOW;
			SetFollowTarget( GetMarine() );
			TaskComplete();
			break;
		}
		/*
	case TASK_SCANNER_SET_FLY_DIVE:
		{
			// Pick a direction to divebomb.
			m_vecDiveBombDirection = m_vecDivebombPos - GetAbsOrigin();
			VectorNormalize( m_vecDiveBombDirection );

			// Calculate a roll force.
			m_flDiveBombRollForce = random->RandomFloat( 20.0, 420.0 );
			if ( random->RandomInt( 0, 1 ) )
			{
				m_flDiveBombRollForce *= -1;
			}

			DiveBombSoundThink();

			m_nFlyMode = SCANNER_FLY_DIVE;
			TaskComplete();
			break;
		}
		*/

	default:
		BaseClass::StartTask(pTask);
		break;
	}
}

CBaseEntity *CASW_Pet::BestEnemy()
{
	if ( m_nAttackType == PET_ATTACK_TARGET_PAINT )
	{
		return m_hDesiredPaintTarget.Get();
	}
	else if ( m_nAttackType == PET_ATTACK_FOCUS_FIRE )
	{
		return m_hDesiredFocusFireTarget.Get();
	}

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return NULL;

	CBaseEntity *pEnemy = m_hLastEnemyMarineAttacked.Get();
	if ( !pEnemy )
		return NULL;

	if ( pMarine->GetAbsOrigin().DistTo( pEnemy->GetAbsOrigin() ) > asw_pet_max_distance.GetFloat() )
		return NULL;

	return pEnemy;
}

bool CASW_Pet::ShouldChooseNewEnemy()
{
	if ( !GetEnemy() )
		return true;

	return GetEnemy() != BestEnemy();
}

void CASW_Pet::ClearPetAttacks()
{
	m_nAttackType = PET_ATTACK_NONE;
	m_flPetAttackEndTime = 0;
	m_hDesiredPaintTarget = NULL;
	SetPaintTarget( NULL );
	m_hDesiredFocusFireTarget = NULL;
}

void CASW_Pet::FireThink()
{
	if ( !GetSenses() )
		return;

	if ( m_flPetAttackEndTime > 0 && m_flPetAttackEndTime <= gpGlobals->curtime )
	{
		ClearPetAttacks();
	}

	if ( m_nAttackType != PET_ATTACK_TARGET_PAINT )
	{
		SetPaintTarget( NULL );
	}
	else if ( !m_hPaintTarget.Get() || m_hPaintTarget->GetHealth() <= 0 )
	{
		SetPaintTarget( NULL );
	}

	if ( IsCurSchedule( SCHED_PET_ATTACK ) && GetEnemy() )
	{
		if ( m_nAttackType == PET_ATTACK_TARGET_PAINT )
		{
			if ( GetEnemy() == m_hDesiredPaintTarget.Get() )
			{
				SetPaintTarget( GetEnemy() );
			}
		}
		else if ( m_nAttackType == PET_ATTACK_FOCUS_FIRE )
		{
			float flEnemyRadius = GetEnemy()->CollisionProp()->BoundingRadius2D();
			Vector forward = GetEnemy()->WorldSpaceCenter() - GetFiringPosition();
			forward.Normalized();
			QAngle angFacing;
			VectorAngles( forward, angFacing );
			angFacing[ YAW ] += 90;
			AngleVectors( angFacing, &forward );

			Vector vecLeft = GetEnemy()->WorldSpaceCenter() - forward * flEnemyRadius * 0.9f;
			Vector vecRight = GetEnemy()->WorldSpaceCenter() + forward * flEnemyRadius * 0.9f;
			Vector vecDiff = vecRight - vecLeft;

			// fire additional rounds across the enemy
			for ( int i = 0; i < m_iFocusFireShots; i++ )
			{
				float flFraction = float( i ) / float( m_iFocusFireShots );
				FireAt( vecLeft + vecDiff * flFraction );
			}
		}
		else
		{
			
			FireAt( GetEnemy()->WorldSpaceCenter() );
		}		
	}
	else if ( IsCurSchedule( SCHED_PET_FOLLOW_MARINE ) )
	{
		if ( m_flLastEnemyAttackedTime > gpGlobals->curtime - m_flFireCopyTime 
				&& m_hLastEnemyMarineAttacked.Get() && GetSenses()->CanSeeEntity( m_hLastEnemyMarineAttacked.Get() ) )
		{
			FireAt( m_hLastEnemyMarineAttacked->WorldSpaceCenter() );
		}
		else if ( m_flLastMarineShootTime > gpGlobals->curtime - m_flFireCopyTime || 
					( GetMarine() && GetMarine()->GetActiveASWWeapon() && GetMarine()->GetActiveASWWeapon()->IsReloading() ) )
		{
			trace_t tr;
			AI_TraceLine( GetFiringPosition(), m_vecLastMarineShootPos, MASK_BLOCKLOS, this, COLLISION_GROUP_NONE, &tr );
			bool bCanFire = true;
			if ( tr.DidHit() )
			{
				Vector diff = tr.endpos - m_vecLastMarineShootPos;
				if ( diff.Length() > 64 )
				{
					bCanFire = false;
				}
			}
			if ( bCanFire )
			{
				FireAt( m_vecLastMarineShootPos );
			}
		}
	}
	SetContextThink( &CASW_Pet::FireThink, gpGlobals->curtime + GetFireInterval(), s_pFireThinkContext );
}

bool CASW_Pet::FireAt( const Vector& vecPos )
{
	Vector diff = vecPos - GetFiringPosition();
	Vector dir = diff.Normalized();

	Vector vecForward;
	AngleVectors( GetAbsAngles(), &vecForward );
	float flDot = vecForward.Dot( dir );
	if ( flDot < 0.7f )
		return false;

	FireBulletsInfo_t info( 1, GetFiringPosition(), diff, GetBulletSpread(),
		m_flAttackFarDist, GetAmmoDef()->Index("ASW_R") );
	info.m_pAttacker = this;
	info.m_iTracerFreq = 1;
	info.m_flDamage = GetFireDamage();
	FireBullets( info );
	EmitSound( "ASW_Flying_Bot.Single" );
	return true;
}

// TODO: Fix bug here if two pets target paint the same thing, then one stops (probably want to move target painting over to a short duration buff reapplied regularly)
void CASW_Pet::SetPaintTarget( CBaseEntity *pEnt )
{
	if ( m_hPaintTarget.Get() != pEnt )
	{
		if ( m_hPaintTarget.Get() )
		{
			CASW_Alien *pOldAlien = dynamic_cast< CASW_Alien* >( m_hPaintTarget.Get() );
			if ( pOldAlien )
			{
				pOldAlien->SetTargetPainted( false );
			}
		}
		CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEnt );
		if ( pAlien )
		{
			pAlien->SetTargetPainted( true, m_flTargetPaintDamageScale );
		}

		m_hPaintTarget = pEnt;
	}
}

void CASW_Pet::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	CBroadcastRecipientFilter filter;

	UserMessageBegin( filter, "ASWPetTracer" );
	WRITE_SHORT( entindex() );
	WRITE_FLOAT( tr.endpos.x );
	WRITE_FLOAT( tr.endpos.y );
	WRITE_FLOAT( tr.endpos.z );
	MessageEnd();
}

const Vector& CASW_Pet::GetFiringPosition()
{
	//Vector forward, side, up;
	//AngleVectors( GetAbsAngles(), &forward, &side, &up );
	static Vector vecFirePos = vec3_origin;
	QAngle facing;
	//vecFirePos = GetAbsOrigin() + forward * 30 + side * 5 + up * 10;
	if ( !GetAttachment( "muzzle", vecFirePos, facing ) )
	{
		GetAttachment( "eyes", vecFirePos, facing );
	}
	return vecFirePos;
}

bool CASW_Pet::PetCommand( const char *pszCommand, const char *pszOptions, CASW_Skill_Details *pSkill, int iSkillPoints, CBaseEntity *pTargetEnt, const Vector &vecTargetPos )
{
	if ( m_nAttackType == PET_ATTACK_SELF_DESTRUCT )
		return false;

	if ( !Q_stricmp( pszCommand, "SelfDestruct" ) )
	{
		if ( pTargetEnt && pTargetEnt->IsNPC() )
		{
			m_vecDivebombPos = pTargetEnt->GetAbsOrigin();			
		}
		else
		{
			m_vecDivebombPos = vecTargetPos;
		}
		float flCollisionHeight = CollisionProp()->OBBMaxs().z - CollisionProp()->OBBMins().z;
		m_vecDivebombPos.z += flCollisionHeight * 0.5f;
		AttackDivebomb();
		m_nAttackType = PET_ATTACK_SELF_DESTRUCT;
		m_flPetAttackEndTime = 0;
		
		m_flDiveBombDmgRadius = pSkill->GetValue( CASW_Skill_Details::Radius, iSkillPoints );
		m_iDiveBombDamage = pSkill->GetValue( CASW_Skill_Details::Damage, iSkillPoints );
		return true;
	}

	if ( !Q_stricmp( pszCommand, "PaintTarget" ) )
	{
		if ( !pTargetEnt || !pTargetEnt->IsNPC() )
			return false;

		float flDuration = pSkill->GetValue( CASW_Skill_Details::Duration, iSkillPoints );
		m_flTargetPaintDamageScale = pSkill->GetValue( CASW_Skill_Details::Damage, iSkillPoints );

		m_hDesiredPaintTarget = pTargetEnt;
		m_nAttackType = PET_ATTACK_TARGET_PAINT;
		m_flPetAttackEndTime = gpGlobals->curtime + flDuration;
		EmitSound( "ASW_Flying_Bot.PetCommand" );
		return true;
	}

	if ( !Q_stricmp( pszCommand, "FocusFire" ) )
	{
		if ( !pTargetEnt || !pTargetEnt->IsNPC() )
			return false;

		float flDuration = pSkill->GetValue( CASW_Skill_Details::Duration, iSkillPoints );
		m_flFocusFireInterval = pSkill->GetValue( CASW_Skill_Details::Interval, iSkillPoints );
		m_iFocusFireShots = pSkill->GetValue( CASW_Skill_Details::Amount, iSkillPoints );

		m_hDesiredFocusFireTarget = pTargetEnt;
		m_nAttackType = PET_ATTACK_FOCUS_FIRE;
		m_flPetAttackEndTime = gpGlobals->curtime + flDuration;
		EmitSound( "ASW_Flying_Bot.PetCommand" );
		return true;
	}

	return false;
}

void CASW_Pet::MoveToDivebomb( float flInterval )
{
	float myAccel = 1600;
	float myDecay = 0.05f; // decay current velocity to 10% in 1 second

	Vector vFlyDirection  = m_vecDivebombPos - GetLocalOrigin();
	VectorNormalize( vFlyDirection );

	// Set net velocity 
	MoveInDirection( flInterval, vFlyDirection, myAccel, myAccel, myDecay);

	// Spin out of control.
	/*
	Vector forward;
	VPhysicsGetObject()->LocalToWorldVector( &forward, Vector( 1.0, 0.0, 0.0 ) );
	AngularImpulse torque = forward * m_flDiveBombRollForce;
	VPhysicsGetObject()->ApplyTorqueCenter( torque );
	*/

	// BUGBUG: why Y axis and not Z?
	//Vector up;
	//VPhysicsGetObject()->LocalToWorldVector( &up, Vector( 0.0, 1.0, 0.0 ) );
	if ( VPhysicsGetObject() )
	{
		VPhysicsGetObject()->ApplyForceCenter( vFlyDirection * 2000 );
	}

	if ( asw_flying_bot_debug.GetBool() )
	{
		NDebugOverlay::Line(GetLocalOrigin(), m_vecDivebombPos, 0,255,0, true, 10);
		NDebugOverlay::Cross3D( m_vecDivebombPos,Vector(-5,-5,-5),Vector(5,5,5),0,255,0,true,10);
	}
}

int CASW_Pet::DrawDebugTextOverlays(void)
{
	int nOffset = BaseClass::DrawDebugTextOverlays();

	if ( m_debugOverlays & OVERLAY_TEXT_BIT ) 
	{
		if ( m_hPaintTarget.Get() )
		{
			NDebugOverlay::Line( GetLocalOrigin(), m_hPaintTarget->GetAbsOrigin(), 255, 0, 0, true, 0.1 );
		}
		if ( m_hDesiredPaintTarget.Get() )
		{
			NDebugOverlay::Line( GetLocalOrigin(), m_hDesiredPaintTarget->GetAbsOrigin(), 255, 255, 0, true, 0.1 );
		}
	}

	return nOffset;
}

void CASW_Pet::StopLoopingSounds()
{
	BaseClass::StopLoopingSounds();

	StopSound( "ASW_Flying_Bot.Combat" );
	StopSound( "ASW_Flying_Bot.Idle" );
	StopSound( "ASW_Flying_Bot.Pain" );
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------

AI_BEGIN_CUSTOM_NPC( asw_pet, CASW_Pet )

	DECLARE_TASK( TASK_PET_SET_FOLLOW_MARINE )

	DECLARE_CONDITION( COND_TOO_FAR_FROM_MARINE )
	DECLARE_CONDITION( COND_WAY_TOO_FAR_FROM_MARINE )

	DEFINE_SCHEDULE
	(
		SCHED_PET_FOLLOW_MARINE,

		"	Tasks"
		"		TASK_PET_SET_FOLLOW_MARINE			0"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE"
		"		TASK_WAIT							0.1"
		""
		"	Interrupts"
		"		COND_SCANNER_FLY_BLOCKED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PET_ATTACK,

		"	Tasks"
		"		TASK_SCANNER_SET_FLY_ATTACK			0"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE"
		"		TASK_WAIT							0.1"
		""
		"	Interrupts"
		"		COND_TOO_FAR_TO_ATTACK"
		"		COND_SCANNER_FLY_BLOCKED"
		"		COND_NEW_ENEMY"
	)
	
AI_END_CUSTOM_NPC()