#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top_shotgun.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top_shotgun, CASW_Sentry_Top_Shotgun );
PRECACHE_REGISTER( asw_sentry_top_shotgun );

/*
IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top_Shotgun, DT_ASW_Sentry_Top_Shotgun )
END_SEND_TABLE()
*/

BEGIN_DATADESC( CASW_Sentry_Top_Shotgun )
END_DATADESC()

ConVar asw_sentry_shotgun_pellets( "asw_sentry_shotgun_pellets", "8", FCVAR_CHEAT, "Number of pellets in each shotgun-sentry blast." );
extern ConVar asw_weapon_max_shooting_distance;
extern ConVar asw_weapon_force_scale;
extern ConVar asw_difficulty_alien_health_step;

CASW_Sentry_Top_Shotgun::CASW_Sentry_Top_Shotgun()
{
	m_flShootRange = 400;
}

void CASW_Sentry_Top_Shotgun::Precache()
{
	BaseClass::Precache();
	PrecacheScriptSound( "ASW_Sentry.ShotgunFire" );
}

float CASW_Sentry_Top_Shotgun::GetSentryDamage()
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

	float flDamage = 15.0f;
	float flMultiplier = 1.0f;
	if ( ASWGameRules() )
	{
		float fDiff = ASWGameRules()->GetMissionDifficulty() - 1;
		flMultiplier = 1.0 + fDiff * asw_difficulty_alien_health_step.GetFloat();
	}

	//Msg ( "Damage = %f\n", flDamage );
	return (flDamage * flMultiplier) * GetSentryBase()->m_fDamageScale;
}

void CASW_Sentry_Top_Shotgun::Fire()
{
	if ( !m_hEnemy.IsValid() || !m_hEnemy.Get() || !HasAmmo() || !GetSentryBase() )
		return;
	Vector diff = m_hEnemy->WorldSpaceCenter() - GetFiringPosition();
	const Vector vecAiming = diff.Normalized();
	const Vector vecSrc = GetFiringPosition();
	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	// const static Vector vBulletSpread(22,22,22);

	CASW_Marine * RESTRICT pMarineDeployer = GetSentryBase()->m_hDeployer.Get();
	Assert( pMarineDeployer );

	int iPellets = asw_sentry_shotgun_pellets.GetInt();
	if ( pSkill )
	{
		iPellets = pSkill->GetValue( CASW_Skill_Details::Amount, GetSentryBase()->GetSkillPoints() );
	}
	Assert( iPellets > 0 );
	for ( int i=0; i<iPellets ; i++ )
	{
		FireBulletsInfo_t info( 1, vecSrc, vecAiming, VECTOR_CONE_20DEGREES, asw_weapon_max_shooting_distance.GetFloat(), m_iAmmoType );
		info.m_pAttacker = pMarineDeployer ;
		info.m_pAdditionalIgnoreEnt = GetSentryBase();	
		info.m_iTracerFreq = 1;
		info.m_nFlags = FIRE_BULLETS_NO_PIERCING_SPARK | FIRE_BULLETS_HULL | FIRE_BULLETS_ANGULAR_SPREAD;
		info.m_flDamage = GetSentryDamage();
		info.m_flDamageForceScale = asw_weapon_force_scale.GetFloat();
		FireBullets(info);

		// pMarineDeployer->InitDamageAttributeEffects( this );
	}

	EmitSound( "ASW_Sentry.ShotgunFire" );

	float flInterval = 1.15f;
	if ( pSkill )
	{
		flInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSentryBase()->GetSkillPoints() );
	}

	m_fNextFireTime = gpGlobals->curtime + flInterval;
	if (GetAmmo() == 1)
		EmitSound("ASW_Sentry.OutOfAmmo");
	else if (GetAmmo() == 4)
		EmitSound("ASW_Sentry.AmmoWarning");
	// use ammo
	if (GetSentryBase())
		GetSentryBase()->OnFiredShot();
}
