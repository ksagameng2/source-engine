//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// TF Nail
//
//=============================================================================
#include "cbase.h"
#include "tf_projectile_flare.h"
#include "soundent.h"
#include "tf_fx.h"

//=============================================================================
//
// TF Flare Projectile functions (Server specific).
//
#define FLARE_MODEL					"models/weapons/w_models/w_flaregun_shell.mdl"
#define FLARE_GRAVITY				0.3f
#define FLARE_SPEED					2000.0f

#define FLARE_THINK_CONTEXT			"CTFProjectile_FlareThink"

LINK_ENTITY_TO_CLASS( tf_projectile_flare, CTFProjectile_Flare );
PRECACHE_WEAPON_REGISTER( tf_projectile_flare );

IMPLEMENT_NETWORKCLASS_ALIASED( TFProjectile_Flare, DT_TFProjectile_Flare )

BEGIN_NETWORK_TABLE( CTFProjectile_Flare, DT_TFProjectile_Flare )
SendPropBool( SENDINFO( m_bCritical ) ),
END_NETWORK_TABLE()

BEGIN_DATADESC( CTFProjectile_Flare )
DEFINE_THINKFUNC( ImpactThink ),
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFProjectile_Flare::CTFProjectile_Flare()
{
	m_bCritical = false;
	m_bImpact = false;
	m_flImpactTime = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFProjectile_Flare::~CTFProjectile_Flare()
{

}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFProjectile_Flare *CTFProjectile_Flare::Create( const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner, CBaseEntity *pScorer )
{
	CTFProjectile_Flare *pFlare = static_cast<CTFProjectile_Flare*>( CBaseEntity::Create( "tf_projectile_flare", vecOrigin, vecAngles, pOwner ) );
	if ( !pFlare )
		return NULL;

	// Initialize the owner.
	pFlare->SetOwnerEntity( pOwner );

	// Set team.
	pFlare->ChangeTeam( pOwner->GetTeamNumber() );

	// Spawn.
	pFlare->Spawn();

	// Setup the initial velocity.
	Vector vecForward, vecRight, vecUp;
	AngleVectors( vecAngles, &vecForward, &vecRight, &vecUp );

	Vector vecVelocity = vecForward * FLARE_SPEED;
	pFlare->SetAbsVelocity( vecVelocity );	
	pFlare->SetupInitialTransmittedGrenadeVelocity( vecVelocity );

	// Setup the initial angles.
	QAngle angles;
	VectorAngles( vecVelocity, angles );
	pFlare->SetAbsAngles( angles );

	// Save the scoring player.
	pFlare->SetScorer( pScorer );

	return pFlare;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFProjectile_Flare::Spawn()
{
	SetModel( FLARE_MODEL );
	BaseClass::Spawn();

	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_CUSTOM );
	SetGravity( FLARE_GRAVITY );

	// Set team.
	m_nSkin = ( GetTeamNumber() == TF_TEAM_BLUE ) ? 1 : 0;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFProjectile_Flare::Precache()
{
	PrecacheModel( FLARE_MODEL );
	PrecacheParticleSystem( "flaregun_trail_red" );
	PrecacheParticleSystem( "flaregun_trail_crit_red" );
	PrecacheParticleSystem( "flaregun_trail_blue" );
	PrecacheParticleSystem( "flaregun_trail_crit_blue" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFProjectile_Flare::SetScorer( CBaseEntity *pScorer )
{
	m_Scorer = pScorer;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CBasePlayer *CTFProjectile_Flare::GetScorer( void )
{
	return dynamic_cast<CBasePlayer *>( m_Scorer.Get() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CTFProjectile_Flare::GetDamageType() 
{ 
	int iDmgType = BaseClass::GetDamageType();
	if ( m_bCritical )
	{
		iDmgType |= DMG_CRITICAL;
	}

	return iDmgType;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFProjectile_Flare::Explode( trace_t *pTrace, CBaseEntity *pOther )
{
	// If we've already got an impact time, don't impact again.
	if ( m_flImpactTime > 0.0 )
		return;

	// Save this entity as enemy, they will take 100% damage.
	m_hEnemy = pOther;

	if ( !pOther->IsPlayer() )
	{
		m_bImpact = true;
	}

	// Invisible.
	AddSolidFlags( FSOLID_NOT_SOLID );
	m_takedamage = DAMAGE_NO;

	// Play explosion sound and effect.
	Vector vecOrigin = GetAbsOrigin();

	// Damage.
	CBaseEntity *pAttacker = GetOwnerEntity();
	IScorer *pScorerInterface = dynamic_cast<IScorer*>( pAttacker );
	if ( pScorerInterface )
	{
		pAttacker = pScorerInterface->GetScorer();
	}

	CTakeDamageInfo info( this, pAttacker, m_hLauncher, vec3_origin, vecOrigin, GetDamage(), GetDamageType(), TF_DMG_CUSTOM_BURNING_FLARE );
	pOther->TakeDamage( info );

	// Remove the flare.
	if ( m_bImpact )
	{
		SetMoveType( MOVETYPE_FLY );
		SetAbsVelocity( vec3_origin );

		m_vecImpactNormal = pTrace->plane.normal;
		m_flImpactTime = gpGlobals->curtime + 0.1f;

		// Stick into and object and fizzle a little while.
		SetContextThink( &CTFProjectile_Flare::ImpactThink, gpGlobals->curtime, FLARE_THINK_CONTEXT );
	}
	else
	{
		// Impact player sound.
		CPVSFilter filter( vecOrigin );
		EmitSound( filter, pOther->entindex(), "TFPlayer.FlareImpact" );

		// Remove if we hit a player or world.
		UTIL_Remove( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFProjectile_Flare::ImpactThink( void )
{
	if ( gpGlobals->curtime > m_flImpactTime )
	{
		// If we hit anything other than the player create an impact - effect, sound, etc.
		if ( m_hEnemy.Get() )
		{
			Vector vecOrigin = GetAbsOrigin();
			CPVSFilter filter( vecOrigin );
			TE_TFExplosion( filter, 0.0f, vecOrigin, m_vecImpactNormal, GetWeaponID(), m_hEnemy.Get()->entindex() );
		}

		UTIL_Remove( this );
		SetContextThink( NULL, 0, FLARE_THINK_CONTEXT );
	}
	else
	{
		SetContextThink( &CTFProjectile_Flare::ImpactThink, gpGlobals->curtime + 0.1f, FLARE_THINK_CONTEXT );
	}
}
