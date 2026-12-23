#include "cbase.h"
#include "asw_weapon_autogun_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#include "c_asw_marine_resource.h"
#include "c_te_legacytempents.h"
#include "c_asw_gun_smoke_emitter.h"

#else
#include "asw_lag_compensation.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_marine_resource.h"
#endif
#include "asw_marine_skills.h"
#include "asw_plasmaprojectile.h"
#include "asw_weapon_ammo_bag_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_SECONDARY_BURST_SHOT_INTERVAL GetFireRate()*0.5f
#define ASW_SECONDARY_BURST_DURATION 3.0f

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Autogun, DT_ASW_Weapon_Autogun )

BEGIN_NETWORK_TABLE( CASW_Weapon_Autogun, DT_ASW_Weapon_Autogun )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),	
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),	
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude( "DT_BaseAnimating", "m_nNewSequenceParity" ),
	SendPropExclude( "DT_BaseAnimating", "m_nResetEventsParity" ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CASW_Weapon_Autogun )
	DEFINE_PRED_FIELD( m_flCycle, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nSequence, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),	
	DEFINE_PRED_FIELD( m_nNewSequenceParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nResetEventsParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_autogun, CASW_Weapon_Autogun );
PRECACHE_WEAPON_REGISTER(asw_weapon_autogun);

ConVar asw_autogun_plasma( "asw_autogun_plasma", "0", FCVAR_REPLICATED | FCVAR_CHEAT, "Makes autogun fire plasma projectiles" );
extern ConVar asw_weapon_max_shooting_distance;
extern ConVar asw_weapon_force_scale;
extern ConVar asw_burst_cooldown;
extern ConVar asw_DebugAutoAim;

#ifndef CLIENT_DLL
extern ConVar asw_debug_marine_damage;
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Autogun )
	
END_DATADESC()

void CASW_Weapon_Autogun::Spawn()
{
	BaseClass::Spawn();

	UseClientSideAnimation();
}

void CASW_Weapon_Autogun::SecondaryAttack( void )
{
	CASW_Player *pPlayer = GetCommander();
	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	if (!pMarine)
		return;

	// dry fire
	SendWeaponAnim( ACT_VM_DRYFIRE );
	BaseClass::WeaponSound( EMPTY );
	m_flNextSecondaryAttack = gpGlobals->curtime + 0.5f;
}

#endif /* not client */

CASW_Weapon_Autogun::CASW_Weapon_Autogun()
{
#ifdef CLIENT_DLL
	m_flLastMuzzleFlashTime = 0;
#endif
}


CASW_Weapon_Autogun::~CASW_Weapon_Autogun()
{

}

void CASW_Weapon_Autogun::Precache()
{
	// precache the weapon model here?
	PrecacheScriptSound( "ASW_Autogun.ReloadA" );
	PrecacheScriptSound( "ASW_Autogun.ReloadB" );
	PrecacheScriptSound( "ASW_Autogun.ReloadC" );
	PrecacheScriptSound( "ASW_Weapon_Autogun.SpinDown" );

	BaseClass::Precache();
}

void CASW_Weapon_Autogun::OnStoppedFiring()
{
	BaseClass::OnStoppedFiring();

	EmitSound( "ASW_Weapon_Autogun.SpinDown" );
}

#ifdef CLIENT_DLL

void CASW_Weapon_Autogun::OnMuzzleFlashed()
{
	BaseClass::OnMuzzleFlashed();
	if (GetSequenceActivity(GetSequence()) != ACT_VM_PRIMARYATTACK)
	{
		SetActivity(ACT_VM_PRIMARYATTACK, 0);
	}
	m_flPlaybackRate = 1.0f;
	m_flLastMuzzleFlashTime = gpGlobals->curtime;

	Vector attachOrigin;
	QAngle attachAngles;
	
	int iAttachment = LookupAttachment( "eject1" );
	if( iAttachment != -1 )
	{				
//		tempents->EjectBrass( attachOrigin, attachAngles, GetAbsAngles(), 1 );		// 0 = brass shells, 2 = grey shells, 3 = plastic shotgun shell casing
		EjectParticleBrass( "weapon_shell_casing_rifle", iAttachment );
	}
	if ( m_hGunSmoke.IsValid() )
	{
		m_hGunSmoke->OnFired();
	}
}


void CASW_Weapon_Autogun::ReachedEndOfSequence()
{
	BaseClass::ReachedEndOfSequence();
	if (gpGlobals->curtime - m_flLastMuzzleFlashTime > 1.0)	// 0.3 is the real firing time, but spin for a bit longer
	{
		if (GetSequenceActivity(GetSequence()) != ACT_VM_IDLE)
			SetActivity(ACT_VM_IDLE, 0);
	}
}

float CASW_Weapon_Autogun::GetMuzzleFlashScale( void )
{
	C_ASW_Marine *pMarine = GetMarine();
	// if we haven't calculated the muzzle scale based on the carrying marine's skill yet, then do so
	if ( pMarine && pMarine->BuffManager()->GetActiveBuff( "Damage Amp" ) )
	{
		return 2.0f * 1.2f;
	}
	else if (m_fMuzzleFlashScale == -1)
	{
		//if (pMarine)
		//{
			//m_fMuzzleFlashScale = 2.0f * MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_ACCURACY, ASW_MARINE_SUBSKILL_ACCURACY_MUZZLE);
		//}
		//else
		return 2.0f;
	}
	return m_fMuzzleFlashScale;
}

bool CASW_Weapon_Autogun::GetMuzzleFlashRed()
{
	return ((GetMuzzleFlashScale() / 2.0f) >= 1.15f);	// red if our muzzle flash is the biggest size based on our skill
}

#endif

bool CASW_Weapon_Autogun::SupportsBayonet()
{
	return false;
}

void CASW_Weapon_Autogun::AdjustMovementScale( float &flMovementScale )
{
	flMovementScale *= (ShouldMarineMoveSlow() ? 0.6f : 0.85f );
}

const Vector& CASW_Weapon_Autogun::GetBulletSpread( void )
{
	static Vector cone = VECTOR_CONE_3DEGREES; // changed from VECTOR_CONE_7DEGREES - 11/06/09 - mtw
	return cone;
}

#ifdef CLIENT_DLL
const char* CASW_Weapon_Autogun::GetPartialReloadSound(int iPart)
{
	switch (iPart)
	{
		case 1: return "ASW_Autogun.ReloadB"; break;
		case 2: return "ASW_Autogun.ReloadC"; break;
		default: break;
	};
	return "ASW_Autogun.ReloadA";
}

void CASW_Weapon_Autogun::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		CreateGunSmoke();
	}
}

RenderableTranslucencyType_t CASW_Weapon_Autogun::ComputeTranslucencyType()
{
	return RENDERABLE_IS_TRANSLUCENT;
}

void CASW_Weapon_Autogun::CreateGunSmoke()
{	
	int iAttachment = LookupAttachment( "muzzle" );
	if ( iAttachment <= 0 )
	{
		Msg("error, couldn't find muzzle attachment for flamer tip\n");
		return;
	}

	C_ASW_Gun_Smoke_Emitter *pEnt = new C_ASW_Gun_Smoke_Emitter;
	if (!pEnt)
	{
		Msg("Error, couldn't create new C_ASW_Gun_Smoke_Emitter for autogun smoke\n");
		return;
	}
	if (!pEnt->InitializeAsClientEntity( NULL, false ))
	{
		Msg("Error, couldn't InitializeAsClientEntity for autogun smoke\n");
		UTIL_Remove( pEnt );
		return;
	}
	
	Vector vecMuzzle;
	QAngle angMuzzle;
	GetAttachment( iAttachment, vecMuzzle, angMuzzle );

	Q_snprintf(pEnt->m_szTemplateName, sizeof(pEnt->m_szTemplateName), "autogunsmoke");
	pEnt->m_fScale = 1.0f;
	pEnt->m_bEmit = false;
	pEnt->SetAbsOrigin(vecMuzzle);
	pEnt->CreateEmitter();
	pEnt->SetAbsOrigin(vecMuzzle);
	pEnt->SetAbsAngles(angMuzzle);

	pEnt->ClientAttach(this, "muzzle");

	m_hGunSmoke = pEnt;
}

void CASW_Weapon_Autogun::UpdateOnRemove()
{
	if ( m_hGunSmoke.IsValid() )
	{			
		UTIL_Remove( m_hGunSmoke );
	}

	BaseClass::UpdateOnRemove();
}
#endif

int CASW_Weapon_Autogun::ASW_SelectWeaponActivity(int idealActivity)
{
	switch( idealActivity )
	{
	case ACT_WALK:			idealActivity = ACT_WALK_AIM_AUTOGUN; break;
	case ACT_RUN:			idealActivity = ACT_RUN_AIM_AUTOGUN; break;
	case ACT_IDLE:			idealActivity = ACT_IDLE_AUTOGUN; break;
	case ACT_IDLE_AGITATED:	idealActivity = ACT_IDLE_AIM_AUTOGUN; break;
	case ACT_RELOAD:		idealActivity = ACT_RELOAD_AUTOGUN; break;
	case ACT_RANGE_ATTACK1:	idealActivity = ACT_RANGE_ATTACK_AUTOGUN; break;
	case ACT_CROUCHIDLE:	idealActivity = ACT_CROUCH_IDLE_AUTOGUN; break;			
	case ACT_JUMP:			idealActivity = ACT_JUMP_AUTOGUN; break;
	default:
		return BaseClass::ASW_SelectWeaponActivity(idealActivity);
	}
	return idealActivity;
}

void CASW_Weapon_Autogun::PrimaryAttack( void )
{
	// If my clip is empty (and I use clips) start reload
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{		
		Reload();
		return;
	}

	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine || !pPlayer )
		return;

	m_bIsFiring = true;
	// MUST call sound before removing a round from the clip of a CMachineGun
	WeaponSound(SINGLE);

	if (m_iClip1 <= AmmoClickPoint())
		BaseClass::WeaponSound( EMPTY );

	// tell the marine to tell its weapon to draw the muzzle flash
	pMarine->DoMuzzleFlash();

	// sets the animation on the weapon model itself
	SendWeaponAnim( GetPrimaryAttackActivity() );

#ifdef GAME_DLL	// check for turning on lag compensation
	if (pPlayer && pMarine->IsInhabited())
	{
		CASW_Lag_Compensation::RequestLagCompensation( pPlayer, pPlayer->GetCurrentUserCommand() );
	}
#endif

	FireBulletsInfo_t info;
	info.m_vecSrc	 = pMarine->Weapon_ShootPosition( );
	if (pPlayer && pMarine->IsInhabited())
		info.m_vecDirShooting = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187
	else
	{
#ifdef CLIENT_DLL
		Msg("Error, clientside firing of a weapon that's being controlled by an AI marine\n");
#else
		info.m_vecDirShooting = pMarine->GetActualShootTrajectory( info.m_vecSrc );
#endif
	}

	// To make the firing framerate independent, we may have to fire more than one bullet here on low-framerate systems, 
	// especially if the weapon we're firing has a really fast rate of fire.
	info.m_iShots = 0;
	float fireRate = GetFireRate();
	while ( m_flNextPrimaryAttack <= gpGlobals->curtime )
	{
		m_flNextPrimaryAttack = m_flNextPrimaryAttack + fireRate;
		info.m_iShots++;
		if ( !fireRate )
			break;
	}

	// Make sure we don't fire more than the amount in the clip
	if ( UsesClipsForAmmo1() )
	{
		info.m_iShots = MIN( info.m_iShots, m_iClip1 );
		m_iClip1 -= info.m_iShots;

#ifdef GAME_DLL
		CASW_Marine *pMarine = GetMarine();
		if (pMarine && m_iClip1 <= 0 && pMarine->GetAmmoCount(m_iPrimaryAmmoType) <= 0 )
		{
			// check he doesn't have ammo in an ammo bay
			CASW_Weapon_Ammo_Bag* pAmmoBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetASWWeapon(0));
			if (!pAmmoBag)
				pAmmoBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetASWWeapon(1));
			if (!pAmmoBag || !pAmmoBag->CanGiveAmmoToWeapon(this))
				pMarine->OnOutOfAmmo(true);
		}
#endif
	}
	else
	{
		info.m_iShots = MIN( info.m_iShots, pMarine->GetAmmoCount( m_iPrimaryAmmoType ) );
		pMarine->RemoveAmmo( info.m_iShots, m_iPrimaryAmmoType );
	}

	info.m_flDistance = asw_weapon_max_shooting_distance.GetFloat();
	info.m_iAmmoType = m_iPrimaryAmmoType;
	info.m_iTracerFreq = 1;  // asw tracer test everytime
	info.m_flDamageForceScale = asw_weapon_force_scale.GetFloat();

	info.m_vecSpread = pMarine->GetActiveWeapon()->GetBulletSpread();
	info.m_flDamage = GetWeaponDamage();
#ifndef CLIENT_DLL
	if (asw_debug_marine_damage.GetBool())
		Msg("Weapon dmg = %f\n", info.m_flDamage);
	if (pMarine->GetMarineResource()->OnLeadershipEffect())	// boost damage because of leadership?
	{
		info.m_flDamage *= 2;
		if (asw_debug_marine_damage.GetBool())
			Msg("  doubled from nearby leadership to %d\n", info.m_flDamage);
	}
	if (asw_DebugAutoAim.GetBool())
	{
		NDebugOverlay::Line(info.m_vecSrc, info.m_vecSrc + info.m_vecDirShooting * info.m_flDistance, 64, 0, 64, true, 1.0);
	}
#endif

	pMarine->InitDamageAttributeEffects( this );
	
	if ( asw_autogun_plasma.GetBool() )
	{
		Vector gunOffset = vec3_origin; //Vector(0,0,-8) + right * 12 + forward * 16;
		CPowerPlasmaProjectile *pPlasma = CPowerPlasmaProjectile::CreatePredicted( info.m_vecSrc, info.m_vecDirShooting, gunOffset, DMG_ENERGYBEAM, pPlayer, pMarine );
		if ( pPlasma )
		{
	#ifdef GAME_DLL
			//pPlasma->m_debugOverlays |= OVERLAY_BBOX_BIT;
	#endif
			pPlasma->SetDamage( info.m_flDamage );
			pPlasma->m_hOwner = pMarine;
			pPlasma->SetPower( 3.0f );
			// Calculate range based upon charge power
			float flRange = asw_weapon_max_shooting_distance.GetFloat();
			pPlasma->SetMaxRange( flRange );
			pPlasma->Activate();
		}
	}
	else
	{
		pMarine->FireBullets( info );
	}

	m_iBurstShotsRemaining--;
	if ( m_iBurstShotsRemaining <= 0 )
	{
		// apply cooldown
		m_flNextPrimaryAttack += asw_burst_cooldown.GetFloat();
	}		

	// increment shooting stats
#ifndef CLIENT_DLL
	if (pMarine && pMarine->GetMarineResource())
	{
		pMarine->GetMarineResource()->UsedWeapon(this, info.m_iShots);
	}
#endif

	if (!m_iClip1 && pMarine->GetAmmoCount(m_iPrimaryAmmoType) <= 0)
	{
		// HEV suit - indicate out of ammo condition
		if (pPlayer)
			pPlayer->SetSuitUpdate("!HEV_AMO0", FALSE, 0); 
	}
}


