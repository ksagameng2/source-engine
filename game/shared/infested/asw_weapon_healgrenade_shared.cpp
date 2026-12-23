#include "cbase.h"

#include "asw_weapon_healgrenade_shared.h"
#include "asw_marine_skills.h"
#ifdef CLIENT_DLL
	#include "prediction.h"
	#include "c_asw_aoegrenade_projectile.h"
#else
	#include "asw_marine.h"
	#include "asw_gamerules.h"
	#include "asw_triggers.h"
	#include "asw_aoegrenade_projectile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



//////////////////////////
// HEAL GRENADE PROJECTILE
//////////////////////////

#ifdef CLIENT_DLL

class C_ASW_HealGrenade_Projectile : public C_ASW_AOEGrenade_Projectile
{
public:
	DECLARE_CLASS( C_ASW_HealGrenade_Projectile, C_ASW_AOEGrenade_Projectile );
	DECLARE_CLIENTCLASS();

	virtual Color GetGrenadeColor( void );
	virtual const char* GetLoopSoundName( void ) { return "ASW_MedGrenade.BuffLoop"; }
	virtual const char* GetStartSoundName( void ) { return "ASW_MedGrenade.StartBuff"; }
	virtual const char* GetActivateSoundName( void ) { return "ASW_MedGrenade.GrenadeActivate"; }
	virtual const char* GetPingEffectName( void ) { return "medgrenade_pulse"; }
	virtual const char* GetArcEffectName( void ) { return "medgrenade_attach_arc"; }
	virtual const char* GetArcAttachmentName( void ) { return "zipline"; }
};


//Precahce the effects
PRECACHE_REGISTER_BEGIN( GLOBAL, ASWPrecacheEffectHealGrenades )
	PRECACHE( MATERIAL, "swarm/effects/blueflare" )
	PRECACHE( MATERIAL, "effects/yellowflare" )
	PRECACHE( MATERIAL, "effects/yellowflare_noz" )
PRECACHE_REGISTER_END()

IMPLEMENT_CLIENTCLASS_DT( C_ASW_HealGrenade_Projectile, DT_ASW_HealGrenade_Projectile, CASW_HealGrenade_Projectile )
END_RECV_TABLE()


ConVar asw_healgrenade( "asw_healgrenade", "16 80 16", 0, "Color of grenades" );


Color C_ASW_HealGrenade_Projectile::GetGrenadeColor( void )
{
	return asw_healgrenade.GetColor();
}

#else

#define HEALGREN_MODEL "models/weapons/buffgrenade/buffgrenade.mdl"

class CASW_HealGrenade_Projectile : public CASW_AOEGrenade_Projectile
{
	DECLARE_CLASS( CASW_HealGrenade_Projectile, CASW_AOEGrenade_Projectile );

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:

	CASW_HealGrenade_Projectile();

	void Precache( void );

	static CASW_AOEGrenade_Projectile* Grenade_Projectile_Create( const Vector &position, const QAngle &angles, const Vector &velocity,
		const AngularImpulse &angVelocity, CBaseEntity *pOwner,
		float flHealPerSecond, float flRadius, float flDuration );

	virtual float GetGrenadeGravity( void );

	virtual bool ShouldTouchEntity( CBaseEntity *pEntity );

	virtual void DoAOE( CBaseEntity *pEntity );

	virtual float GetDoAOEDelayTime( void ) { return 1.0f; }

	float m_flHealPerSecond;
};


LINK_ENTITY_TO_CLASS( asw_healgrenade_projectile, CASW_HealGrenade_Projectile );

BEGIN_DATADESC( CASW_HealGrenade_Projectile )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_HealGrenade_Projectile, DT_ASW_HealGrenade_Projectile )
END_SEND_TABLE()


ConVar asw_healgrenade_gravity( "asw_healgrenade_gravity", "1000", FCVAR_CHEAT, "Gravity of healgrenades" );


CASW_HealGrenade_Projectile::CASW_HealGrenade_Projectile()
{
	SetModelName( MAKE_STRING( HEALGREN_MODEL ) );

	m_flHealPerSecond = 5.0f;
}

void CASW_HealGrenade_Projectile::Precache( void )
{
	PrecacheScriptSound( "ASW_BuffGrenade.IgniteBuffGrenade" );
	PrecacheScriptSound( "ASW_BuffGrenade.BuffGrenadeLoop" );
	PrecacheScriptSound( "ASW_BuffGrenade.Touch" );

	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();
}

float CASW_HealGrenade_Projectile::GetGrenadeGravity( void )
{
	return asw_healgrenade_gravity.GetFloat();
}

bool CASW_HealGrenade_Projectile::ShouldTouchEntity( CBaseEntity *pEntity )
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( pMarine )
	{
		return true;
	}

	return false;
}

void CASW_HealGrenade_Projectile::DoAOE( CBaseEntity *pEntity )
{
	CASW_Marine *pTargetMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( !pTargetMarine )
		return;

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwnerEntity() );
	if ( !pMarine )
		return;

	// medkits store their heal amount in the damage field of the weapon script
	float flHealAmount = m_flHealPerSecond * ( gpGlobals->curtime - m_flLastDoAOE );
	//CALL_ATTRIB_HOOK_FLOAT( flHealAmount, mod_heal_bonus );

	float flHealRateScale = 1.0f;
	//CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flHealRateScale, mod_heal_speed );
	pTargetMarine->AddSlowHeal( flHealAmount, flHealRateScale, pMarine );

	if ( ASWGameRules()->GetInfoHeal() )
	{
		ASWGameRules()->GetInfoHeal()->OnMarineHealed( pMarine, pTargetMarine, NULL );
	}
}

CASW_AOEGrenade_Projectile* CASW_HealGrenade_Projectile::Grenade_Projectile_Create( const Vector &position, const QAngle &angles, const Vector &velocity,
																							const AngularImpulse &angVelocity, CBaseEntity *pOwner,
																							float flHealPerSecond, float flRadius, float flDuration )
{
	CASW_HealGrenade_Projectile *pGrenade = (CASW_HealGrenade_Projectile *)CreateEntityByName( "asw_healgrenade_projectile" );
	pGrenade->m_flHealPerSecond = flHealPerSecond;
	pGrenade->m_flRadius = flRadius;
	pGrenade->m_flDuration = flDuration;
	pGrenade->SetAbsAngles( angles );
	pGrenade->Spawn();
	pGrenade->SetOwnerEntity( pOwner );
	//Msg("making pBuffGrenade with velocity %f,%f,%f\n", velocity.x, velocity.y, velocity.z);
	UTIL_SetOrigin( pGrenade, position );
	pGrenade->SetAbsVelocity( velocity );

	return pGrenade;
}

#endif


//////////////////////
// HEAL GRENADE WEAPON
//////////////////////

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_HealGrenade, DT_ASW_Weapon_HealGrenade )

BEGIN_NETWORK_TABLE( CASW_Weapon_HealGrenade, DT_ASW_Weapon_HealGrenade )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_HealGrenade )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_healgrenade, CASW_Weapon_HealGrenade );
PRECACHE_WEAPON_REGISTER( asw_weapon_healgrenade );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_HealGrenade )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

#endif /* not client */

ConVar asw_healgrenade_refire_time( "asw_healgrenade_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new healgrenade throw" );


void CASW_Weapon_HealGrenade::Precache()
{
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_healgrenade_projectile" );
#endif
}


#ifndef CLIENT_DLL
CASW_AOEGrenade_Projectile* CASW_Weapon_HealGrenade::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( !pSkill )
		return NULL;

	return CASW_HealGrenade_Projectile::Grenade_Projectile_Create( vecSrc, angles, vecVel, rotSpeed, pOwner,
		pSkill->GetValue( CASW_Skill_Details::Health, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() ),
		pSkill->GetValue( CASW_Skill_Details::Duration, GetSkillPoints() ) );
}
#endif


float CASW_Weapon_HealGrenade::GetRefireTime( void )
{
	return asw_healgrenade_refire_time.GetFloat();
}