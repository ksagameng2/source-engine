#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top_rocket.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"
#include "asw_rocket.h"
#include "asw_weapon_grenades.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top_rocket, CASW_Sentry_Top_Rocket );
PRECACHE_REGISTER( asw_sentry_top_rocket );
/*
IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top_rocket, DT_ASW_Sentry_Top_rocket )
END_SEND_TABLE()
*/
BEGIN_DATADESC( CASW_Sentry_Top_Rocket )
END_DATADESC()


/************************************************************************/
/* The projectile fired by the rocket sentry                            */
/************************************************************************/

class CASW_Sentry_Projectile_Rocket : public CASW_Rocket
{
	DECLARE_CLASS( CASW_Sentry_Projectile_Rocket, CASW_Rocket );
	DECLARE_DATADESC();
public:
	CASW_Sentry_Projectile_Rocket();
};

CASW_Sentry_Projectile_Rocket::CASW_Sentry_Projectile_Rocket() 
{
	m_szFlightSound = "ASW_Sentry.RocketFire";
	m_szDetonationSound = "ASW_Sentry.RocketExplode";
}


BEGIN_DATADESC( CASW_Sentry_Projectile_Rocket )
END_DATADESC()
LINK_ENTITY_TO_CLASS( asw_sentry_projectile_rocket, CASW_Sentry_Projectile_Rocket );

/************************************************************************/
/* The sentry top itself                                                */
/************************************************************************/

void CASW_Sentry_Top_Rocket::Precache()
{
	PrecacheScriptSound("ASW_Sentry.RocketFire");
	PrecacheScriptSound("ASW_Sentry.RocketExplode");
}

/// @TODO: lead target
void CASW_Sentry_Top_Rocket::Fire()
{
	if (!m_hEnemy.IsValid() || !m_hEnemy.Get() || !HasAmmo() || !GetSentryBase())
		return;

	Vector vecSrc = GetFiringPosition();
	float collisionRadius = ( WorldAlignSize().Length() * 0.5f );
	Vector directionToTarget = m_hEnemy->WorldSpaceCenter() - vecSrc;
	directionToTarget.NormalizeInPlace();

	////////////////////////////
	CASW_Marine * RESTRICT pMarineDeployer = GetSentryBase()->m_hDeployer.Get();
	Assert( pMarineDeployer );


	QAngle vecRocketAngle;
	VectorAngles( directionToTarget, vecRocketAngle );
	vecRocketAngle[YAW] += random->RandomFloat(-10, 10);
	const float fGrenadeDamage = GetSentryDamage();
	
	// CASW_Rocket *pRocket = 
	CASW_Rocket::Create( fGrenadeDamage, 
		(vecSrc + directionToTarget * collisionRadius), 
		vecRocketAngle, 
		pMarineDeployer,
		"asw_sentry_projectile_rocket"
		);

	EmitSound( "ASW_Sentry.RocketFire" );

	float flInterval = 0.21f;
	if ( GetSentryBase()->GetSkillDetails() )
	{
		flInterval = GetSentryBase()->GetSkillDetails()->GetValue( CASW_Skill_Details::Interval, GetSentryBase()->GetSkillPoints() );
	}

	m_fNextFireTime = gpGlobals->curtime + flInterval;
	if (GetAmmo() == 1)
		EmitSound("ASW_Sentry.OutOfAmmo");
	else if (GetAmmo() == 30)
		EmitSound("ASW_Sentry.AmmoWarning");

	// use ammo
	if (GetSentryBase())
		GetSentryBase()->OnFiredShot();
}

float CASW_Sentry_Top_Rocket::GetSentryDamage()
{
	if ( !GetSentryBase() )
		return 0;

	// if this sentry was created by a marine, base the damage on his skills
	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	if ( pSkill )
	{
		float flDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSentryBase()->GetSkillPoints() );
		return flDamage * GetSentryBase()->m_fDamageScale;
	}

	return CASW_Weapon_Grenades::sm_fGrenadeDamage;
}