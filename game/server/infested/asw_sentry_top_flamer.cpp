#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top_flamer.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"
#include "asw_weapon_flamer_shared.h"
#include "asw_flamer_projectile.h"
#include "shot_manipulator.h"
#include "asw_marine_skills.h"
#include "asw_trace_filter_shot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top_flamer, CASW_Sentry_Top_Flamer );
PRECACHE_REGISTER( asw_sentry_top_flamer );


IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top_Flamer, DT_ASW_Sentry_Top_Flamer )
	SendPropBool( SENDINFO( m_bFiring ) ),	
	SendPropFloat( SENDINFO( m_flPitchHack ) ),	
END_SEND_TABLE()


BEGIN_DATADESC( CASW_Sentry_Top_Flamer )
END_DATADESC()

extern ConVar asw_weapon_max_shooting_distance;
extern ConVar asw_weapon_force_scale;
extern ConVar asw_difficulty_alien_health_step;

#define ASW_SENTRY_FIRE_ANGLE_THRESHOLD 3

CASW_Sentry_Top_Flamer::CASW_Sentry_Top_Flamer() : m_bFiring(false), m_flPitchHack(false)
{
	m_flShootRange = 400;
}


void CASW_Sentry_Top_Flamer::Precache()
{
	PrecacheScriptSound( "ASW_Sentry.FlameLoop" );
	PrecacheScriptSound( "ASW_Sentry.FlameStop" );
}

/// @TODO attrib hooks
float CASW_Sentry_Top_Flamer::GetSentryDamage()
{
	return 1.0f; // copied from flamer? i guess it doesn't come from script??
}


void CASW_Sentry_Top_Flamer::CheckFiring()
{
	bool bShouldFire = false;

	if ( HasAmmo() && m_hEnemy.IsValid() && m_hEnemy.Get())
	{
		float flDist = fabs(m_fGoalYaw - m_fCurrentYaw);
		if (flDist > 180)
			flDist = 360 - flDist;	
		// use some hysteriesis
		if (flDist < (IsFiring() ? ASW_SENTRY_FIRE_ANGLE_THRESHOLD * 1.1f : ASW_SENTRY_FIRE_ANGLE_THRESHOLD) )
		{
			bShouldFire = true;
		}
	}
	
	// turn firing on or off as appropriate
	if ( IsFiring() != bShouldFire )
	{
		if ( bShouldFire )
			StartFiring();
		else
			StopFiring();
	}
	Assert( IsFiring() == bShouldFire );

	if ( bShouldFire )
	{
		Fire();
	}
}


ITraceFilter *CASW_Sentry_Top_Flamer::GetVisibilityTraceFilter()
{
	return new CASWTraceFilterShot( GetSentryBase(), NULL, COLLISION_GROUP_NONE );
}

void CASW_Sentry_Top_Flamer::Fire() RESTRICT
{
	// determine the number of projectiles to be fired this frame.
	// it's best to do this early by divsion and turn it into an int, 
	// rather than use eg 
	//   for ( float shotTime = m_flLastShot; shotTime <= curTime - shotInterval ; shotTime+= shotInterval )
	// because a branch on float comparison is really bad on 360.
	// division and int conversion are slow too, but we're starting it
	// early enough that hopefully the scheduler can hide latencies.

	float flInterval = 0.1f;
	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	if ( pSkill )
	{
		flInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSentryBase()->GetSkillPoints() );
	}

	// hang on to the float original to avoid a LHS when doing the conversion in the other direction below
	const float flNumShotsToFire = floor( (gpGlobals->curtime - m_flLastFireTime) / flInterval );
	const int numShotsToFire =  flNumShotsToFire ;

	const Vector vecSrc = GetFiringPosition();
	const QAngle &curAngles = GetAbsAngles();
	Vector vecAiming;
	AngleVectors( curAngles, &vecAiming );
	Vector videalToEnemy = m_hEnemy->WorldSpaceCenter() - vecSrc;

	Vector vecAiming2DNormalized( vecAiming.x , vecAiming.y, 0 ) ;
	vecAiming2DNormalized.NormalizeInPlace();
	Vector vIdealToEnemyNormalized = videalToEnemy.Normalized();
	float flIdeal2DLength = vIdealToEnemyNormalized.Length2D();

	vecAiming.x = vecAiming2DNormalized.x * flIdeal2DLength;
	vecAiming.y = vecAiming2DNormalized.y * flIdeal2DLength;
	vecAiming.z = vIdealToEnemyNormalized.z  ;

	m_flPitchHack = -RAD2DEG(sin(vecAiming.z));

	CShotManipulator Manipulator( vecAiming );
	const AngularImpulse rotSpeed(0,0,720);

	CASW_Marine * RESTRICT const pMarineDeployer = GetSentryBase()->m_hDeployer.Get();
	Assert( pMarineDeployer );

	for ( int i = 0 ; i < numShotsToFire ; i++ )
	{
		// create a pellet at some random spread direction		
		Vector projectileVel = Manipulator.GetShotDirection(); // Manipulator.ApplySpread(GetBulletSpread());

		projectileVel *= CASW_Weapon_Flamer::FLAMER_PROJECTILE_AIR_VELOCITY;
		projectileVel *= (1.0 + (0.1 * random->RandomFloat(-1,1)));
		CASW_Flamer_Projectile::Flamer_Projectile_Create( GetSentryDamage(), 
			vecSrc + (projectileVel.Normalized() * BoundingRadius()), QAngle(0,0,0),	projectileVel, rotSpeed, 
			this, 5.0f, 10.0f, pMarineDeployer );
	}

	// if we actually fired shots, roll the timers forward.
	// leave the "cents" in place. 
	if ( numShotsToFire > 0 )
	{
		float flMillisecondsFired = m_flLastFireTime;

		m_flLastFireTime += flNumShotsToFire * flInterval;
		if (ASWGameRules())
			ASWGameRules()->m_fLastFireTime = m_flLastFireTime;

		flMillisecondsFired = (m_flLastFireTime - flMillisecondsFired) * 1000.0f;
		Assert( flMillisecondsFired > 0 );
		// subtract from ammo.
		CASW_Sentry_Base* RESTRICT pSentryBase = GetSentryBase();
		Assert( pSentryBase );
		pSentryBase->SetAmmo( pSentryBase->GetAmmo() - (int)floor(flMillisecondsFired) );
	}
	
	if ( GetAmmo() <= flInterval )
	{
		EmitSound("ASW_Sentry.OutOfAmmo");
		if ( GetSentryBase() )
		{
			GetSentryBase()->Suicide();
		}
	}
}

void CASW_Sentry_Top_Flamer::StartFiring()
{
	m_bFiring = true;
	m_flLastFireTime = gpGlobals->curtime;
}

void CASW_Sentry_Top_Flamer::StopFiring()
{
	m_bFiring = false;
}