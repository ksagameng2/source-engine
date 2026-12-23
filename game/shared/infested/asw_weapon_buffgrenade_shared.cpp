#include "cbase.h"

#include "asw_weapon_buffgrenade_shared.h"
#include "asw_marine_skills.h"
#ifdef CLIENT_DLL
	#include "prediction.h"
#else
	#include "asw_buffgrenade_projectile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_BuffGrenade, DT_ASW_Weapon_BuffGrenade )

BEGIN_NETWORK_TABLE( CASW_Weapon_BuffGrenade, DT_ASW_Weapon_BuffGrenade )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_BuffGrenade )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_buffgrenade, CASW_Weapon_BuffGrenade );
PRECACHE_WEAPON_REGISTER(asw_weapon_buffgrenade);

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_BuffGrenade )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

ConVar asw_buffgrenade_throw_speed( "asw_buffgrenade_throw_speed", "0.0f", FCVAR_CHEAT, "Velocity of thrown buffgrenade" );

#endif /* not client */

ConVar asw_buffgrenade_refire_time( "asw_buffgrenade_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new buffgrenade throw" );


void CASW_Weapon_BuffGrenade::Precache()
{
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_buffgrenade_projectile" );
#endif
}


#ifndef CLIENT_DLL
CASW_AOEGrenade_Projectile* CASW_Weapon_BuffGrenade::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return NULL;

	CASW_BuffGrenade_Projectile *pGrenade = CASW_BuffGrenade_Projectile::Grenade_Projectile_Create( vecSrc, angles, vecVel, rotSpeed, pOwner,
		pSkill->m_pKV->GetString( "BuffName" ),		// TODO: some stat to set the level of the attributes inside the buff
		pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );

	// tell the grenade about our skill details, so it can adjust buffs and suchlike
	if ( pGrenade )
	{
		pGrenade->SetSkill( pSkill, GetSkillPoints() );
	}

	return pGrenade;
}

float CASW_Weapon_BuffGrenade::GetThrowSpeed( void )
{
	return asw_buffgrenade_throw_speed.GetFloat();
}
#endif


float CASW_Weapon_BuffGrenade::GetRefireTime( void )
{
	return asw_buffgrenade_refire_time.GetFloat();
}