#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top_cannon.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"
#include "asw_rifle_grenade.h"
#include "asw_weapon_grenades.h"
#include "asw_util_shared.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "world.h"
#include "asw_marine_skills.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top_cannon, CASW_Sentry_Top_Cannon );
PRECACHE_REGISTER( asw_sentry_top_cannon );

/*
IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top_Cannon, DT_ASW_Sentry_Top_cannon )
END_SEND_TABLE()
*/

BEGIN_DATADESC( CASW_Sentry_Top_Cannon )
END_DATADESC()

////////////////////////////////////////////////////////////


class CASW_Sentry_Projectile_Cannon : public CASW_Rifle_Grenade
{
public:
	DECLARE_CLASS( CASW_Sentry_Projectile_Cannon, CASW_Rifle_Grenade );
	DECLARE_DATADESC();

	virtual void Detonate();


	static CASW_Sentry_Projectile_Cannon *Create( int iDamage, float fRadius, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner );

};

BEGIN_DATADESC( CASW_Sentry_Projectile_Cannon )
END_DATADESC()
LINK_ENTITY_TO_CLASS( asw_sentry_projectile_cannon, CASW_Sentry_Projectile_Cannon );


CASW_Sentry_Projectile_Cannon * CASW_Sentry_Projectile_Cannon::Create( int iDamage, float fRadius, const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseEntity *pOwner )
{
	return static_cast<CASW_Sentry_Projectile_Cannon *>(Rifle_Grenade_Create( iDamage, fRadius, position, angles, velocity, angVelocity, pOwner, "asw_sentry_projectile_cannon" ));
}


extern int g_sModelIndexFireball;
void CASW_Sentry_Projectile_Cannon::Detonate()
{
	m_takedamage	= DAMAGE_NO;	

	CPASFilter filter( GetAbsOrigin() );

	DispatchParticleEffect( "explosion_air_small", GetAbsOrigin(), vec3_angle );

	EmitSound( "ASW_Sentry.CannonExplode" );

	Vector vecForward = GetAbsVelocity();
	VectorNormalize(vecForward);
	trace_t		tr;
	UTIL_TraceLine ( GetAbsOrigin(), GetAbsOrigin() + 60*vecForward, MASK_SHOT, 
		this, COLLISION_GROUP_NONE, &tr);


	if ((tr.m_pEnt != GetWorldEntity()) || (tr.hitbox != 0))
	{
		// non-world needs smaller decals
		if( tr.m_pEnt && !tr.m_pEnt->IsNPC() )
		{
			UTIL_DecalTrace( &tr, "SmallScorch" );
		}
	}
	else
	{
		UTIL_DecalTrace( &tr, "Scorch" );
	}

	UTIL_ASW_ScreenShake( GetAbsOrigin(), 25.0, 150.0, 1.0, 750, SHAKE_START );

	int iPreExplosionKills = 0;
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(GetOwnerEntity());
	if (pMarine && pMarine->GetMarineResource())
		iPreExplosionKills = pMarine->GetMarineResource()->m_iAliensKilled;

	RadiusDamage ( CTakeDamageInfo( this, GetOwnerEntity(), m_flDamage, DMG_BLAST ), GetAbsOrigin(), m_DmgRadius, CLASS_NONE, NULL );

	if (pMarine && pMarine->GetMarineResource())
	{
		int iKilledByExplosion = pMarine->GetMarineResource()->m_iAliensKilled - iPreExplosionKills;
		if (iKilledByExplosion > pMarine->GetMarineResource()->m_iSingleGrenadeKills)
			pMarine->GetMarineResource()->m_iSingleGrenadeKills = iKilledByExplosion;

		// count as a shot fired
		pMarine->GetMarineResource()->UsedWeapon(NULL, 1);
	}

	UTIL_Remove( this );
}

////////////////////////////////////////////////////////////

CASW_Sentry_Top_Cannon::CASW_Sentry_Top_Cannon() 
{
	m_flShootRange = 1000;
}



void CASW_Sentry_Top_Cannon::Precache()
{
	PrecacheScriptSound( "ASW_Sentry.OutOfAmmo" );
	PrecacheScriptSound( "ASW_Sentry.CannonFire" );
	PrecacheScriptSound( "ASW_Sentry.CannonExplode" );
}

/// @TODO: lead target
void CASW_Sentry_Top_Cannon::Fire()
{
	if (!m_hEnemy.IsValid() || !m_hEnemy.Get() || !HasAmmo())
		return;

	Vector diff = m_hEnemy->WorldSpaceCenter() - GetFiringPosition();
	diff.NormalizeInPlace();
	//FireBulletsInfo_t( int nShots, const Vector &vecSrc, const Vector &vecDir, const Vector &vecSpread, float flDistance, int nAmmoType, bool bPrimaryAttack = true )

	Vector launchVector = diff * 1000.0f;

	CASW_Marine * RESTRICT pMarineDeployer = GetSentryBase()->m_hDeployer.Get();
	Assert( pMarineDeployer );

	float fGrenadeDamage = GetSentryDamage();
	float fGrenadeRadius = CASW_Weapon_Grenades::sm_fGrenadeRadius * 0.5f;

	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	if ( pSkill )
	{
		fGrenadeRadius = pSkill->GetValue( CASW_Skill_Details::Radius, GetSentryBase()->GetSkillPoints() );
	}

	CASW_Sentry_Projectile_Cannon::Create( 
		fGrenadeDamage,	fGrenadeRadius,
		GetFiringPosition() + (diff * ( WorldAlignSize().Length() * 0.5f ) ), GetAbsAngles(), launchVector, AngularImpulse(0,0,0), 
		pMarineDeployer );

	EmitSound("ASW_Sentry.CannonFire");

	float flInterval = 1.75f;
	if ( pSkill )
	{
		flInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSentryBase()->GetSkillPoints() );
	}

	m_fNextFireTime = gpGlobals->curtime + flInterval;
	if (GetAmmo() == 1)
		EmitSound("ASW_Sentry.OutOfAmmo");

	// use ammo
	if (GetSentryBase())
		GetSentryBase()->OnFiredShot();
}

float CASW_Sentry_Top_Cannon::GetSentryDamage()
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

	return CASW_Weapon_Grenades::sm_fGrenadeDamage * 0.5f;
}