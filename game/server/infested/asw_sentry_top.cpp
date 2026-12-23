#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_marine_skills.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"
#include "asw_trace_filter_shot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top, CASW_Sentry_Top );
PRECACHE_REGISTER( asw_sentry_top );

IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top, DT_ASW_Sentry_Top)
	SendPropEHandle( SENDINFO( m_hSentryBase ) ),
	SendPropInt( SENDINFO( m_iSentryAngle ) ),	
END_SEND_TABLE()

ConVar asw_sentry_ff("asw_sentry_ff", "0", FCVAR_CHEAT, "Whether the sentry shoots friendlies or not");
extern ConVar asw_difficulty_alien_health_step;

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Sentry_Top )
	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_FIELD( m_fDeployYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_fCurrentYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTurnRate, FIELD_FLOAT ),
	DEFINE_FIELD( m_fLastThinkTime, FIELD_TIME ),
	DEFINE_FIELD( m_fNextFireTime, FIELD_TIME ),
	DEFINE_FIELD( m_fLastTurnSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_bPlayedEndFireSound, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hSentryBase, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hEnemy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iEnemySkip, FIELD_INTEGER ),
	DEFINE_FIELD( m_iCanSeeError, FIELD_INTEGER ),
	DEFINE_FIELD( m_iBaseTurnRate, FIELD_INTEGER ),	
	DEFINE_FIELD( m_iSentryAngle, FIELD_INTEGER ),	
	DEFINE_FIELD( m_bPlayingTurnSound, FIELD_BOOLEAN ),
END_DATADESC()


#define ASW_SENTRY_TURNRATE	180		// angles per second
#define ASW_SENTRY_ANGLE 60			// spread on each side
#define ASW_SENTRY_RANGE 525
#define ASW_SENTRY_FIRING_HEIGHT 37
#define ASW_SENTRY_FIRE_ANGLE_THRESHOLD 3

CASW_Sentry_Top::CASW_Sentry_Top()
{
	m_iEnemySkip = 0;
	m_fDeployYaw = 0;
	m_fGoalYaw = 0;
	m_fTurnRate = 0;
	m_fCurrentYaw = 0;
	m_hEnemy = NULL;
	m_iAmmoType = GetAmmoDef()->Index("ASW_R");
	m_flShootRange = ASW_SENTRY_RANGE;

	m_iBaseTurnRate = ASW_SENTRY_TURNRATE;
	m_iSentryAngle = ASW_SENTRY_ANGLE;
	m_fLastTurnSoundTime = 0;
	m_bPlayedEndFireSound = true;
	//m_flTimeNextScanPing = 0.0f;
}
#undef ASW_SENTRY_RANGE 

CASW_Sentry_Top::~CASW_Sentry_Top()
{

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Sentry_Top::Spawn( void )
{
	SetSolid( SOLID_NONE );
	SetSolidFlags( 0 );
	SetMoveCollide( MOVECOLLIDE_DEFAULT );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NPC );
	SetModelScale( ASW_SENTRY_MODEL_SCALE );

	Precache();
	SetModel(SENTRY_TOP_MODEL);

	BaseClass::Spawn();

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );	

	m_fCurrentYaw = GetAbsAngles().y;

	SetThink( &CASW_Sentry_Top::AnimThink );
	SetNextThink( gpGlobals->curtime + 0.01f );
}

void CASW_Sentry_Top::Precache()
{
	PrecacheModel(SENTRY_TOP_MODEL);
	PrecacheScriptSound("ASW_Sentry.Fire");
	PrecacheScriptSound("ASW_Sentry.StopFire");
	PrecacheScriptSound("ASW_Sentry.Turn");
	PrecacheScriptSound("ASW_Sentry.TurnStop");	
	PrecacheScriptSound("ASW_Sentry.AmmoWarning");
	PrecacheScriptSound("ASW_Sentry.OutOfAmmo");
	PrecacheScriptSound("ASW_Sentry.Ambient");
	PrecacheScriptSound("ASW_Sentry.Deploy");	
	BaseClass::Precache();
}


int CASW_Sentry_Top::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Sentry_Top::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

void CASW_Sentry_Top::AnimThink( void )
{	
	float deltatime = gpGlobals->curtime - m_fLastThinkTime;
	m_fLastThinkTime = gpGlobals->curtime;
	SetNextThink( gpGlobals->curtime + 0.01f );
		
	m_iEnemySkip++;
	if (m_iEnemySkip >= 5)
	{
		m_iEnemySkip = 0;
		FindEnemy();
	}
	UpdateGoal();
	TurnToGoal(deltatime);
	CheckFiring();
	StudioFrameAdvance();
}

void CASW_Sentry_Top::SetSentryBase(CASW_Sentry_Base* pSentryBase)
{
	m_hSentryBase = pSentryBase;
	SetParent(pSentryBase);
	SetLocalOrigin(vec3_origin);
}

void CASW_Sentry_Top::UpdateGoal()
{
	if (!m_hEnemy.IsValid() || !m_hEnemy.Get())
	{
		m_fGoalYaw = m_fDeployYaw;
	}
	else
	{
		// set our goal yaw to point at the enemy
		m_fGoalYaw = GetYawTo(m_hEnemy);
	}
}

void CASW_Sentry_Top::TurnToGoal(float deltatime)
{
	if (m_fCurrentYaw != m_fGoalYaw)
	{
		PlayTurnSound();
		float flDir = m_fGoalYaw > m_fCurrentYaw ? 1 : -1 ;
		float flDist = fabs(m_fGoalYaw - m_fCurrentYaw);
			
		if (flDist > 180)
		{
			flDist = 360 - flDist;
			flDir = -flDir;
		}

		// set our turn rate depending on if we have an enemy or not
		float fTurnRate = ASW_SENTRY_TURNRATE * 0.5f;
		if (m_hEnemy.IsValid() && m_hEnemy.Get())
			fTurnRate = ASW_SENTRY_TURNRATE;

		if (fabs(flDist) < deltatime * fTurnRate)
		{
			m_fCurrentYaw = m_fGoalYaw;
		}
		else
		{
			// turn it		
			m_fCurrentYaw += deltatime * fTurnRate * flDir;
		}
	
		if (m_fCurrentYaw < 0)
			m_fCurrentYaw += 360;
		else if (m_fCurrentYaw >= 360)
			m_fCurrentYaw -= 360;
	}
	else
	{
		StopTurnSound();
	}
	QAngle ang = GetAbsAngles();
	ang.y = m_fCurrentYaw;
	SetAbsAngles(ang);
}

void CASW_Sentry_Top::FindEnemy()
{
	bool bFindNewEnemy = true;
	bool bHadEnemy = (m_hEnemy.IsValid() && m_hEnemy.Get());
	// if have an enemy and it is alive
	if (m_hEnemy.IsValid() && m_hEnemy.Get() && m_hEnemy->GetHealth() > 0 )
	{		
		// check for LOS to enemy
		if (CanSee(m_hEnemy))
			bFindNewEnemy = false;
		// reject if enemy is somehow invalid now
		CAI_BaseNPC *pNPC = dynamic_cast<CAI_BaseNPC *>(m_hEnemy.Get());
		if ( pNPC && !IsValidEnemy(pNPC) )
			bFindNewEnemy = true;
	}

	if (bFindNewEnemy)
	{
		if (m_hEnemy)
		{
			m_hEnemy = NULL;
		}

		// search through all npcs, any that are in LOS and have health
		CAI_BaseNPC **ppAIs = g_AI_Manager.AccessAIs();
			
		for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
		{
			if (ppAIs[i]->GetHealth() > 0 && CanSee(ppAIs[i]))
			{
				// don't shoot marines
				if ( !asw_sentry_ff.GetBool() && ppAIs[i]->Classify() == CLASS_ASW_MARINE )
					continue;

				if ( ppAIs[i]->Classify() == CLASS_ASW_TECH_FLYING_PET )
					continue;

				if ( ppAIs[i]->Classify() == CLASS_BULLSEYE )
					continue;

				if ( !IsValidEnemy( ppAIs[i] ) )
					continue;

				m_hEnemy = ppAIs[i];
				break;
			}
		}
		// todo: should evaluate valid targets and pick the best one?
		//   (didn't do this for ASv1 and it was fine...)
	}
	// acquired a new enemy
	if (!bHadEnemy && m_hEnemy.IsValid() && m_hEnemy.Get())
	{
		PlayTurnSound();
	}
}

void CASW_Sentry_Top::PlayTurnSound()
{
	if (!m_bPlayingTurnSound)
	{
		EmitSound("ASW_Sentry.Turn");
		m_bPlayingTurnSound = true;
	}
}

void CASW_Sentry_Top::StopTurnSound()
{
	if (m_bPlayingTurnSound)
	{
		StopSound( "ASW_Sentry.Turn" );
		EmitSound( "ASW_Sentry.TurnStop" );
		m_bPlayingTurnSound = false;
	}
}

ITraceFilter *CASW_Sentry_Top::GetVisibilityTraceFilter()
{
	return new CASWTraceFilterShot( GetSentryBase(), NULL, COLLISION_GROUP_NONE );
}

bool CASW_Sentry_Top::CanSee(CBaseEntity* pEnt)
{
	if (!pEnt)
		return false;
	// check if it's a valid target
	// check if its in range
	Vector diff = pEnt->GetAbsOrigin() - GetAbsOrigin();
	float distance = diff.Length();
	if (distance > GetRange())
	{
		m_iCanSeeError = 0;
		return false;
	}
	// check the z angle is within X degrees of horizontal, if the z diff is significant
	if (fabs(diff.z) > 50)
	{
		float fPitchDiff = fabs(UTIL_AngleDiff(GetPitchTo(pEnt), 0));
		if (fPitchDiff > 360.0f)
			fPitchDiff -= 360.0f;
		if (fabs(fPitchDiff) > 30)
		{
			m_iCanSeeError = 1;
			return false;
		}
	}
	// check if the angle is within X degrees of our deploy radius
	float fYawDiff = fabs(UTIL_AngleDiff(GetYawTo(pEnt), m_fDeployYaw));
	if (fYawDiff > 360.0f)
		fYawDiff -= 360.0f;

	if (fabs(fYawDiff) > ASW_SENTRY_ANGLE)
	{
		m_iCanSeeError = 1;
		return false;
	}
	// do a trace from our shoot position to the enemy
	trace_t		tr;
	{
		ITraceFilter *pFilter = GetVisibilityTraceFilter();
		UTIL_TraceLine(GetFiringPosition() , pEnt->GetAbsOrigin()+Vector(0,0,ASW_SENTRY_FIRING_HEIGHT), MASK_OPAQUE_AND_NPCS,	// MASK_SHOT
			pFilter, &tr);
		delete pFilter;
	}
	m_iCanSeeError = 2;
	bool bClear = tr.fraction == 1.0;
	if (!bClear)
	{
		if (tr.m_pEnt == pEnt)
			return true;
	}
	return bClear;
}

float CASW_Sentry_Top::GetYawTo(CBaseEntity* pEnt)
{
	if (!pEnt)
		return m_fDeployYaw;
	Vector diff = pEnt->GetAbsOrigin() - GetAbsOrigin();
	if (diff.x == 0 && diff.y == 0 && diff.z == 0)
		return m_fDeployYaw;

	return UTIL_VecToYaw(diff);
}

float CASW_Sentry_Top::GetPitchTo(CBaseEntity* pEnt)
{
	if (!pEnt)
		return 0;
	Vector diff = pEnt->GetAbsOrigin() - GetAbsOrigin();
	if (diff.x == 0 && diff.y == 0 && diff.z == 0)
		return 0;

	return UTIL_VecToPitch(diff);	
}

void CASW_Sentry_Top::CheckFiring()
{
	Assert( GetSentryBase() && GetSentryBase()->GetAmmo() >= 0 );

	if (gpGlobals->curtime > m_fNextFireTime)
	{
		if (m_hEnemy.IsValid() && m_hEnemy.Get())
		{
			float flDist = fabs(m_fGoalYaw - m_fCurrentYaw);
			if (flDist > 180)
				flDist = 360 - flDist;			
			if (flDist < ASW_SENTRY_FIRE_ANGLE_THRESHOLD)
			{
				Fire();
			}
		}
	}
	if (gpGlobals->curtime > m_fNextFireTime && !m_bPlayedEndFireSound)
	{
		m_bPlayedEndFireSound = true;
		EmitSound("ASW_Sentry.StopFire");
	}
}

Vector CASW_Sentry_Top::GetFiringPosition()
{
	return GetAbsOrigin() + Vector(0,0,ASW_SENTRY_FIRING_HEIGHT);
}

CASW_Sentry_Base* CASW_Sentry_Top::GetSentryBase()
{	
	return dynamic_cast<CASW_Sentry_Base*>(m_hSentryBase.Get());
}

float CASW_Sentry_Top::GetSentryDamage()
{
	if ( !GetSentryBase() )
		return 0.0f;

	// if this sentry was created by a marine, base the damage on his skills
	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	if ( pSkill )
	{
		float flDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSentryBase()->GetSkillPoints() );
		return flDamage * GetSentryBase()->m_fDamageScale;
	}
	
	// otherwise use difficulty scaling damage
	float flDamage = 6.0f;
	float flMultiplier = 1.0f;
	if ( ASWGameRules() )
	{
		float fDiff = ASWGameRules()->GetMissionDifficulty() - 1;
		flMultiplier = 1.0 + fDiff * asw_difficulty_alien_health_step.GetFloat();
	}

	//Msg ( "Damage = %f\n", flDamage );
	return (flDamage * flMultiplier) * GetSentryBase()->m_fDamageScale;
}

bool CASW_Sentry_Top::HasAmmo()
{
	return (GetSentryBase() && GetSentryBase()->GetAmmo() > 0);
}

int CASW_Sentry_Top::GetAmmo()
{
	return (GetSentryBase() ? GetSentryBase()->GetAmmo() : 0);
}

void CASW_Sentry_Top::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	CBroadcastRecipientFilter filter;
	
	UserMessageBegin( filter, "ASWSentryTracer" );
	WRITE_SHORT( entindex() );
	WRITE_FLOAT( tr.endpos.x );
	WRITE_FLOAT( tr.endpos.y );
	WRITE_FLOAT( tr.endpos.z );
	MessageEnd();
}