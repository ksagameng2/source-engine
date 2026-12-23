#include "cbase.h"
#include "asw_weapon_grenades.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#include "prediction.h"
#include "c_te_effect_dispatch.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_grenade_cluster.h"
#include "asw_marine_speech.h"
#include "asw_gamerules.h"
#endif
#include "asw_marine_skills.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_FLARES_FASTEST_REFIRE_TIME		0.1f

// weapon_grenades has turned into a grenade launcher
// until we make a real grenade launcher class, make the delay be nothing so it fires immediately
ConVar asw_grenade_throw_delay("asw_grenade_throw_delay", "0.0", FCVAR_REPLICATED | FCVAR_CHEAT, "Delay before grenade entity is spawned when throwing");

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Grenades, DT_ASW_Weapon_Grenades )

BEGIN_NETWORK_TABLE( CASW_Weapon_Grenades, DT_ASW_Weapon_Grenades )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Grenades )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_grenades, CASW_Weapon_Grenades );
PRECACHE_WEAPON_REGISTER(asw_weapon_grenades);

#ifndef CLIENT_DLL
extern ConVar asw_debug_marine_damage;
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Grenades )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),	
END_DATADESC()

#endif /* not client */

CASW_Weapon_Grenades::CASW_Weapon_Grenades()
{
	m_flLastFireTime = 0;
	m_flSoonestPrimaryAttack = gpGlobals->curtime;
}


CASW_Weapon_Grenades::~CASW_Weapon_Grenades()
{

}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Activity
//-----------------------------------------------------------------------------
/*
Activity CASW_Weapon_Grenades::GetPrimaryAttackActivity( void )
{
	return ACT_VM_PRIMARYATTACK;
}
*/

bool CASW_Weapon_Grenades::OffhandActivate()
{
	if (!GetMarine() || GetMarine()->GetFlags() & FL_FROZEN)	// don't allow this if the marine is frozen
		return false;
	PrimaryAttack();

	return true;
}

#define FLARE_PROJECTILE_AIR_VELOCITY	400


const float CASW_Weapon_Grenades::sm_fGrenadeDamage = 80.0f;
const float CASW_Weapon_Grenades::sm_fGrenadeRadius = 280.0f;

void CASW_Weapon_Grenades::PrimaryAttack( void )
{	
	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	// NOTE: this class is now a grenade launcher, do we want to rename it at some point?
	CASW_Marine *pMarine = GetMarine();
	//bool bThisActive = (pMarine && pMarine->GetActiveWeapon() == this);

	if (pMarine)		// firing from a marine
	{
#ifndef CLIENT_DLL
		pMarine->GetMarineSpeech()->Chatter(CHATTER_GRENADE);
	
		Vector	vecSrc		= pMarine->Weapon_ShootPosition( );
		QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
		//float dist = tan(DEG2RAD(90 - angAiming.z)) * 32.0f;
		float dist = pPlayer->GetCrosshairTracePos().DistTo( vecSrc );
		Vector	vecAiming	= pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187

		AngularImpulse rotSpeed(0,0,720);
		Vector newVel = vecAiming * dist;// * 2.5f;
		newVel.z = 250;

		if (dist < 128)	// don't throw so high if it's a short throw
		{
			newVel = vecAiming * dist;// * 3.0f;
			newVel.z = 170;
		}

		if ( pMarine->GetWaterLevel() != 3 )
		{
			const float &fGrenadeDamage = sm_fGrenadeDamage; //MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_GRENADES, ASW_MARINE_SUBSKILL_GRENADE_CLUSTER_DMG);
			const float &fGrenadeRadius = sm_fGrenadeRadius; //MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_GRENADES, ASW_MARINE_SUBSKILL_GRENADE_RADIUS);
			int iClusters = 0; //MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_GRENADES, ASW_MARINE_SUBSKILL_GRENADE_CLUSTERS);
			if (asw_debug_marine_damage.GetBool())
			{
				Msg("Grenade damage = %f radius = %f clusters = %d\n", fGrenadeDamage, fGrenadeRadius, iClusters);
			}

			// check the grenade fits where we want to spawn it
			Ray_t ray;
			trace_t pm;
			ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
			UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
			if (pm.fraction < 1.0f)
				vecSrc = pm.endpos;

			if (ASWGameRules())
				ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;

			if ( pMarine )
			{
				pMarine->InitDamageAttributeEffects( this );
			}
			CASW_Grenade_Cluster *pGrenade = CASW_Grenade_Cluster::Cluster_Grenade_Create(
				fGrenadeDamage,
				fGrenadeRadius,
				iClusters,
				vecSrc, pMarine->EyeAngles(), newVel, AngularImpulse(0,0,0), pMarine );
			if ( pMarine )
			{
				pGrenade->m_iAttributeEffects = pMarine->m_iDamageAttributeEffects;
			}
		}
#else
		DispatchParticleEffect( "muzzleflash_grenadelauncher_main", PATTACH_POINT_FOLLOW, this, "muzzle" );
#endif

		WeaponSound(SINGLE);
		//pMarine->DoMuzzleFlash();
		// sets the animation on the weapon model iteself
		SendWeaponAnim( GetPrimaryAttackActivity() );

		pMarine->DoAnimationEvent( PLAYERANIMEVENT_FIRE_GUN_PRIMARY );

		// decrement ammo
		m_iClip1 -= 1;

		m_flNextPrimaryAttack = m_flNextSecondaryAttack = gpGlobals->curtime + GetFireRate();

		m_flLastFireTime = gpGlobals->curtime;
	}
}


void CASW_Weapon_Grenades::Precache()
{	
	BaseClass::Precache();	

#ifndef CLIENT_DLL
	//UTIL_PrecacheOther( "asw_flare_projectile" );
#endif
}

// flares don't reload
bool CASW_Weapon_Grenades::Reload()
{
	return BaseClass::Reload();
}

void CASW_Weapon_Grenades::ItemPostFrame( void )
{	
	BaseClass::ItemPostFrame();
}

/*
int CASW_Weapon_Grenades::ASW_SelectWeaponActivity(int idealActivity)
{
	// we just use the normal 'no weapon' anims for this
	return idealActivity;
}
*/