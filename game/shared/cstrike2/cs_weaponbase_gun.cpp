//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Weapon Base Gun 
//
//=============================================================================

#include "cbase.h"
#include "cs_weaponbase_gun.h"
#include "fx_cs_shared.h"
#include "effect_dispatch_data.h"
#include "takedamageinfo.h"
//#include "cs_projectile_nail.h"
#include "in_buttons.h"

#if !defined( CLIENT_DLL )	// Server specific.

	#include "cs_gamestats.h"
	#include "cs_player.h"
	//#include "cs_fx.h"
	#include "te_effect_dispatch.h"

	//#include "cs_projectile_rocket.h"
	//#include "cs_weapon_grenade_pipebomb.h"
	#include "te.h"

#else	// Client specific.

	#include "c_cs_player.h"
	#include "c_te_effect_dispatch.h"

#endif

ConVar cs_weapon_debug_accuracy( "cs_weapon_debug_accuracy", "0", FCVAR_ARCHIVE );
ConVar cs_weapon_nogunangle( "cs_weapon_nogunangle", "0", FCVAR_ARCHIVE|FCVAR_REPLICATED|FCVAR_CHEAT, "Turn off the gun's shoot angle increasing with each shot" );
ConVar cs_weapon_noviewkick( "cs_weapon_noviewkick", "0", FCVAR_ARCHIVE|FCVAR_REPLICATED|FCVAR_CHEAT, "Turn off the weapon's punch angle" );

// CSTODO:
// this should be in the script file
#define	CS_WEAPON_ZOOM_FOV		72

//=============================================================================
//
// CSWeaponBase Gun tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( CSWeaponBaseGun, DT_CSWeaponBaseGun )

BEGIN_NETWORK_TABLE( CCSWeaponBaseGun, DT_CSWeaponBaseGun )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CCSWeaponBaseGun )
END_PREDICTION_DATA()

// Server specific.
#if !defined( CLIENT_DLL ) 
BEGIN_DATADESC( CCSWeaponBaseGun )
DEFINE_THINKFUNC( ZoomOutIn ),
DEFINE_THINKFUNC( ZoomOut ),
DEFINE_THINKFUNC( ZoomIn ),
END_DATADESC()
#endif

//=============================================================================
//
// CSWeaponBase Gun functions.
//

//-----------------------------------------------------------------------------
// Purpose: Constructor.
//-----------------------------------------------------------------------------
CCSWeaponBaseGun::CCSWeaponBaseGun()
{
	m_iWeaponMode = CS_WEAPON_PRIMARY_MODE;
	m_flSpreadApproach = 0.0f;
}

void CCSWeaponBaseGun::Precache()
{
	BaseClass::Precache();
	//UTIL_PrecacheOther( "cs_projectile_syringe" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::ItemPostFrame( void )
{
	// Get the owning player.
	CCSPlayer *pPlayer = ToCSPlayer( GetOwner() );
	if ( !pPlayer )
		return;

	// exclude the awp for now
	if ( !IsSniperRifle() )
	{
		if ( pPlayer->m_afButtonReleased & IN_ATTACK2 )
		{
			ZoomOut();
		}	
		else if ( pPlayer->m_afButtonPressed & IN_ATTACK2 )
		{
			ZoomIn();
		}
	}

	// Call the base item post frame.
	BaseClass::ItemPostFrame();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::PrimaryAttack( void )
{
	// Get the player owning the weapon.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	// Check for ammunition.
	if ( m_iClip1 <= 0 && m_iClip1 != -1 )
		return;

	// Are we capable of firing again?
	if ( m_flNextPrimaryAttack > gpGlobals->curtime )
		return;

	if ( !CanAttack() )
		return;

	// CS uses this to make the view kick more the longer you fire
	m_bDelayFire = true;

#ifdef CLIENT_DLL
	m_bBarrelSmokeSpawned = false;
#endif
	// pistols require the attack button pressed for each shot taken
	if ( IsPistol() && m_bInAttack )
		return;

	// increase the number of shots fired
	pPlayer->m_iShotsFired++;

	m_bInAttack = true;

	CalcIsAttackCritical();

	// Set the weapon mode.
	m_iWeaponMode = CS_WEAPON_PRIMARY_MODE;
	
	if ( pPlayer->m_bIsZoomed )
	{
		SendWeaponAnim( ACT_VM_IS_PRIMARYATTACK );
	}
	else
	{
		SendWeaponAnim( ACT_VM_PRIMARYATTACK );
	}

	pPlayer->SetAnimation( PLAYER_ATTACK1 );

	FireProjectile( pPlayer );

	// Set next attack times.
	float flFireDelay = m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flTimeFireDelay;
	CALL_ATTRIB_HOOK_FLOAT( flFireDelay, mod_firerate );
	m_flNextPrimaryAttack = gpGlobals->curtime + flFireDelay;

	// Don't push out secondary attack, because our secondary fire
	// systems are all separate from primary fire (sniper zooming, demoman pipebomb detonating, etc)
	//m_flNextSecondaryAttack = gpGlobals->curtime + m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flTimeFireDelay;

	// Set the idle animation times based on the sequence duration, so that we play full fire animations
	// that last longer than the refire rate may allow.
	if ( Clip1() > 0 )
	{
		SetWeaponIdleTime( gpGlobals->curtime + SequenceDuration() );
	}
	else
	{
		SetWeaponIdleTime( gpGlobals->curtime + SequenceDuration() );
	}

	// Check the reload mode and behave appropriately.
	if ( m_bReloadsSingly )
	{
		m_iReloadMode.Set( CS_RELOAD_START );
	}
}	

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::SecondaryAttack( void )
{
	CheckZoomedFire();

	// semi-auto behaviour
	if ( m_bInAttack2 )
		return;

	// Get the player owning the weapon.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	m_bInAttack2 = true;

	m_flNextSecondaryAttack = gpGlobals->curtime + 0.5;
}

//-----------------------------------------------------------------------------
// Purpose: Because the base weapon code won't let us press the primary fire when we have the secondary pressed,
//			we run through shared code so we can hold zoom and still fire.
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::CheckZoomedFire()
{
	// Get the player owning the weapon.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	// we're pressing the fire button while zoomed, FIRE WHILE ZOOMED!
	if ( pPlayer->m_nButtons & IN_ATTACK ) //pPlayer->m_nButtons & IN_ATTACK
	{
		PrimaryAttack();
	}
}

CBaseEntity *CCSWeaponBaseGun::FireProjectile( CCSPlayer *pPlayer )
{
	int iProjectile = m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_iProjectile;

	CBaseEntity *pProjectile = NULL;

	switch( iProjectile )
	{
	case CS_PROJECTILE_BULLET:
		FireBullet( pPlayer );
		break;
	case CS_PROJECTILE_NONE:
	default:
		// do nothing!
		DevMsg( "Weapon does not have a projectile type set\n" );
		break;
	}

	if ( m_iClip1 != -1 )
	{
		m_iClip1 -= m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_iAmmoPerShot;
	}
	else
	{
		if ( m_iWeaponMode == CS_WEAPON_PRIMARY_MODE )
		{
			pPlayer->RemoveAmmo( m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_iAmmoPerShot, m_iPrimaryAmmoType );
		}
		else
		{
			pPlayer->RemoveAmmo( m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_iAmmoPerShot, m_iSecondaryAmmoType );
		}
	}

	DoFireEffects();

	UpdatePunchAngles( pPlayer );

	return pProjectile;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::UpdatePunchAngles( CCSPlayer *pPlayer )
{
	if ( cs_weapon_noviewkick.GetBool() == true )
		return;

	// Update the player's punch angle.
	//QAngle angle = pPlayer->GetPunchAngle();
	float flKickAmt = m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flViewKickAmt;

	if ( flKickAmt > 0 )
	{
		// TF uses PunchAngle, CS uses ViewKickAmount
		//angle.x -= SharedRandomInt( "ShotgunPunchAngle", ( flPunchAngle - 1 ), ( flPunchAngle + 1 ) );
		//pPlayer->SetPunchAngle( angle );
		
		// this calls the CS KickBack code
		AddKickBack( flKickAmt );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Fire a bullet!
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::FireBullet( CCSPlayer *pPlayer )
{
	PlayWeaponShootSound();

	if ( cs_weapon_debug_accuracy.GetBool() == true )
		Msg( "Shots fired: %d\n", pPlayer->m_iShotsFired );

	QAngle angFire;
	GetBulletFireAngle( pPlayer, &angFire );

	// Need new fire bullets
	FX_FireBullets(
		pPlayer->entindex(),
		pPlayer->Weapon_ShootPosition(),
		angFire, //pPlayer->EyeAngles() + 2.0f * pPlayer->GetPunchAngle(), <-- old method
		GetWeaponID(),
		m_iWeaponMode,
		CBaseEntity::GetPredictionRandomSeed() & 255,
		GetWeaponSpread(),
		GetProjectileDamage(),
		IsCurrentAttackACrit() );
}

class CTraceFilterIgnoreTeammates : public CTraceFilterSimple
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS( CTraceFilterIgnoreTeammates, CTraceFilterSimple );

	CTraceFilterIgnoreTeammates( const IHandleEntity *passentity, int collisionGroup, int iIgnoreTeam )
		: CTraceFilterSimple( passentity, collisionGroup ), m_iIgnoreTeam( iIgnoreTeam )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		CBaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );

		if ( pEntity->IsPlayer() && pEntity->GetTeamNumber() == m_iIgnoreTeam )
		{
			return false;
		}

		return true;
	}

	int m_iIgnoreTeam;
};

//-----------------------------------------------------------------------------
// Purpose: Return the origin & angles for a projectile fired from the player's gun
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::GetBulletFireAngle( CCSPlayer *pPlayer, QAngle *angForward )
{
	// if the bool is set to text without an increased shoot angle, just use the regular method
	if ( cs_weapon_nogunangle.GetBool() == true )
	{
		*angForward = pPlayer->EyeAngles() + pPlayer->GetPunchAngle();
	}
	else
	{
		m_flGunKickUpAmt = -(1.5f * pPlayer->GetPunchAngle().x);

		*angForward = pPlayer->EyeAngles() + 2.0f * pPlayer->GetPunchAngle();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the origin & angles for a projectile fired from the player's gun
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::GetProjectileFireSetup( CCSPlayer *pPlayer, Vector vecOffset, Vector *vecSrc, QAngle *angForward, bool bHitTeammates /* = true */ )
{
	Vector vecForward, vecRight, vecUp;
	AngleVectors( pPlayer->EyeAngles(), &vecForward, &vecRight, &vecUp );

	Vector vecShootPos = pPlayer->Weapon_ShootPosition();

	// Estimate end point
	Vector endPos = vecShootPos + vecForward * 2000;	

	// Trace forward and find what's in front of us, and aim at that
	trace_t tr;

	if ( bHitTeammates )
	{
		CTraceFilterSimple filter( pPlayer, COLLISION_GROUP_NONE );
		UTIL_TraceLine( vecShootPos, endPos, MASK_SOLID, &filter, &tr );
	}
	else
	{
		CTraceFilterIgnoreTeammates filter( pPlayer, COLLISION_GROUP_NONE, pPlayer->GetTeamNumber() );
		UTIL_TraceLine( vecShootPos, endPos, MASK_SOLID, &filter, &tr );
	}

	// Offset actual start point
	*vecSrc = vecShootPos + (vecForward * vecOffset.x) + (vecRight * vecOffset.y) + (vecUp * vecOffset.z);

	// Find angles that will get us to our desired end point
	// Only use the trace end if it wasn't too close, which results
	// in visually bizarre forward angles
	if ( tr.fraction > 0.1 )
	{
		VectorAngles( tr.endpos - *vecSrc, *angForward );
	}
	else
	{
		VectorAngles( endPos - *vecSrc, *angForward );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Fire a rocket
//-----------------------------------------------------------------------------
CBaseEntity *CCSWeaponBaseGun::FireRocket( CCSPlayer *pPlayer )
{
	// TF specific
	/*
	PlayWeaponShootSound();

	// Server only - create the rocket.
#ifdef GAME_DLL

	Vector vecSrc;
	QAngle angForward;
	Vector vecOffset( 23.5f, 12.0f, -3.0f );
	if ( pPlayer->GetFlags() & FL_DUCKING )
	{
		vecOffset.z = 8.0f;
	}
	GetProjectileFireSetup( pPlayer, vecOffset, &vecSrc, &angForward, false );

	CCSProjectile_Rocket *pProjectile = CCSProjectile_Rocket::Create( vecSrc, angForward, pPlayer, pPlayer );
	if ( pProjectile )
	{
		pProjectile->SetLauncher( this );
		pProjectile->SetCritical( IsCurrentAttackACrit() );
		pProjectile->SetDamage( GetProjectileDamage() );
	}
	return pProjectile;

#endif
*/
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Fire a projectile nail
//-----------------------------------------------------------------------------
CBaseEntity *CCSWeaponBaseGun::FireNail( CCSPlayer *pPlayer, int iSpecificNail )
{
	// TF specific
	/*
	PlayWeaponShootSound();

	Vector vecSrc;
	QAngle angForward;
	GetProjectileFireSetup( pPlayer, Vector(16,6,-8), &vecSrc, &angForward );

	// Add some spread
	float flSpread = 1.5;
	angForward.x += RandomFloat( -flSpread, flSpread );
	angForward.y += RandomFloat( -flSpread, flSpread );

	CCSBaseProjectile *pProjectile = NULL;
	switch( iSpecificNail )
	{
	case CS_PROJECTILE_SYRINGE:
		pProjectile = CCSProjectile_Syringe::Create( vecSrc, angForward, pPlayer, pPlayer, IsCurrentAttackACrit() );
		break;

	default:
		Assert(0);
	}

	if ( pProjectile )
	{
		pProjectile->SetWeaponID( GetWeaponID() );
		pProjectile->SetCritical( IsCurrentAttackACrit() );
#ifdef GAME_DLL
		pProjectile->SetLauncher( this );
		pProjectile->SetDamage( GetProjectileDamage() );
#endif
	}
	
	return pProjectile;
	*/
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Fire a  pipe bomb
//-----------------------------------------------------------------------------
CBaseEntity *CCSWeaponBaseGun::FirePipeBomb( CCSPlayer *pPlayer, bool bRemoteDetonate )
{
	// TF specific
	/*
	PlayWeaponShootSound();

#ifdef GAME_DLL

	Vector vecForward, vecRight, vecUp;
	AngleVectors( pPlayer->EyeAngles(), &vecForward, &vecRight, &vecUp );

	// Create grenades here!!
	Vector vecSrc = pPlayer->Weapon_ShootPosition();
	vecSrc +=  vecForward * 16.0f + vecRight * 8.0f + vecUp * -6.0f;
	
	Vector vecVelocity = ( vecForward * GetProjectileSpeed() ) + ( vecUp * 200.0f ) + ( random->RandomFloat( -10.0f, 10.0f ) * vecRight ) +		
		( random->RandomFloat( -10.0f, 10.0f ) * vecUp );

	CCSGrenadePipebombProjectile *pProjectile = CCSGrenadePipebombProjectile::Create( vecSrc, pPlayer->EyeAngles(), vecVelocity, 
		AngularImpulse( 600, random->RandomInt( -1200, 1200 ), 0 ),
		pPlayer, GetCSWpnData(), bRemoteDetonate );


	if ( pProjectile )
	{
		pProjectile->SetCritical( IsCurrentAttackACrit() );
		pProjectile->SetLauncher( this );
	}
	return pProjectile;

#endif
*/
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::PlayWeaponShootSound( void )
{
	if ( IsCurrentAttackACrit() )
	{
		WeaponSound( BURST );
	}
	else
	{
		WeaponSound( SINGLE );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Accessor for damage, so sniper etc can modify damage
//-----------------------------------------------------------------------------
float CCSWeaponBaseGun::GetProjectileSpeed( void )
{
	// placeholder for now
	// grenade launcher and pipebomb launcher hook this to set variable pipebomb speed

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CCSWeaponBaseGun::GetWeaponSpread( void )
{
	const WeaponData_t &pCSInfo = m_pWeaponInfo->GetWeaponData( m_iWeaponMode );
	
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );

	float flSpread = pCSInfo.m_flSpread;

	// We should turn these into conditions that anything can get ahold of
	// we should add a condition for iron sights as well
	if ( !FBitSet( pPlayer->GetFlags(), FL_ONGROUND ) )
	{
		// if we're not on the ground...
		m_flSpreadApproach = Lerp( 0.25f, m_flSpreadApproach, flSpread	* 15.0f );
	}
	else if (pPlayer->GetAbsVelocity().Length2D() > 140)
	{	
		// multiply by the player's ground speed
		m_flSpreadApproach = Lerp( 0.25f, m_flSpreadApproach, flSpread * ( (pPlayer->GetAbsVelocity().Length2D() / 140 ) * 1.025f ) );
	}
	else if ( FBitSet( pPlayer->GetFlags(), FL_ONGROUND ) && ( pPlayer->m_Local.m_bDucking || FBitSet( pPlayer->GetFlags(), FL_DUCKING ) )  )
	{	
		// the player is ducking and we're on the ground
		m_flSpreadApproach = Lerp( 0.75f, m_flSpreadApproach, flSpread * 0.75f );
	}
	else
	{
		m_flSpreadApproach = Lerp( 0.95f, m_flSpreadApproach, flSpread );
	}

	float flAccuracy = 1.0f;
	int iShotsFired = pPlayer->m_iShotsFired;

	if ( pPlayer && pCSInfo.m_flAccuracyDivisor != -1 )
	{
		if ( pCSInfo.m_bAccuracyQuadratic )
			iShotsFired = iShotsFired * iShotsFired;
		else
			iShotsFired = iShotsFired * iShotsFired * iShotsFired;

		flAccuracy = ( iShotsFired / pCSInfo.m_flAccuracyDivisor) + pCSInfo.m_flAccuracyOffset;
		
		if (flAccuracy > pCSInfo.m_flMaxInaccuracy)
			flAccuracy = pCSInfo.m_flMaxInaccuracy;
	}

	if ( cs_weapon_debug_accuracy.GetBool() == true )
	{	
		Msg( "Accuracy Pre Spread: %f\n", flAccuracy );
		Msg( "m_flSpreadApproach = %f, flAccuracy = %f\n", m_flSpreadApproach, flAccuracy );
	}
	
	// if we're zoomed in, reduce the spread by half
	if ( pPlayer && pPlayer->m_bIsZoomed )
		m_flSpreadApproach *= 0.75f;

	flAccuracy *= m_flSpreadApproach;
	
	if ( cs_weapon_debug_accuracy.GetBool() == true )
	{
		Msg( "Accuracy Post Spread: %f\n", flAccuracy );
	}

	return flAccuracy;

	// Accuracy is defined by AccuracyQuadratic, AccuracyDivisor, AccuracyOffset, MaxInaccuracy
	// which is defined in the weapon script file
	// This is the old TF method
	//return m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flSpread;
}

//-----------------------------------------------------------------------------
// Purpose: Accessor for damage, so sniper etc can modify damage
//-----------------------------------------------------------------------------
float CCSWeaponBaseGun::GetProjectileDamage( void )
{
	float flDamage = (float)m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_nDamage;
	CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_damage_done );
	return flDamage;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CCSWeaponBaseGun::Holster( CBaseCombatWeapon *pSwitchingTo )
{
// Server specific.
#if !defined( CLIENT_DLL )

	// Make sure to zoom out before we holster the weapon.
	ZoomOut();
	SetContextThink( NULL, 0, ZOOM_CONTEXT );

#endif

	return BaseClass::Holster( pSwitchingTo );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CCSWeaponBaseGun::Reload( void )
{
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return false;

	if ( BaseClass::Reload() )
	{
		pPlayer->SetFOV( pPlayer, 0, 0.1 );		
		pPlayer->m_bIsZoomed = false;
	}

	return true;
}
//-----------------------------------------------------------------------------
// Purpose:
// NOTE: Should this be put into fire gun
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::DoFireEffects()
{
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;
	

	// Muzzle flash on weapon.
	bool bMuzzleFlash = true;
	// TF specific
	/*
	if ( pPlayer->IsPlayerClass( CS_CLASS_HEAVYWEAPONS ) )
	{
		CCSWeaponBase *pWeapon = pPlayer->GetActiveCSWeapon();
		if ( pWeapon && pWeapon->GetWeaponID() == CS_WEAPON_MINIGUN )
		{
			bMuzzleFlash = false;
		}
	}
*/
	if ( bMuzzleFlash )
	{
		pPlayer->DoMuzzleFlash();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::ToggleZoom( void )
{
	// Toggle the zoom.
	CBasePlayer *pPlayer = GetPlayerOwner();
	if ( pPlayer )
	{
		if( pPlayer->GetFOV() >= CS_WEAPON_ZOOM_FOV ) //check the default FOV
		{
			ZoomIn();
		}
		else
		{
			ZoomOut();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::ZoomIn( void )
{
	// The the owning player.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	if ( !pPlayer->m_bIsZoomed )
	{
		SendWeaponAnim( ACT_VM_IS_DRAW );

		float flSeqDur = MAX( SequenceDuration(), 0.05f );
		// If we don't have the anim, zoom quickly otherwise it checks the duration of the idle
		if ( SelectWeightedSequence( ACT_VM_IS_DRAW ) == ACTIVITY_NOT_AVAILABLE )
		{
			flSeqDur = 0.1f;
		}
		clamp( flSeqDur, 0.05f, 1.0f );
		// Set the weapon zoom.
		// CSTODO: The weapon fov should be gotten from the script file.
		pPlayer->SetFOV( pPlayer, CS_WEAPON_ZOOM_FOV, flSeqDur ); //CS_WEAPON_ZOOM_FOV
		// CSTODO: need to support conditions on CS players?
		pPlayer->m_bIsZoomed = true;
		//pPlayer->m_Shared.AddCond( CS_COND_ZOOMED );

		m_flNextPrimaryAttack = gpGlobals->curtime + flSeqDur;
		// Get the zoom animation time.
		m_flNextSecondaryAttack = gpGlobals->curtime + 0.01f;
	}
/*
// Depth of Field
	// Find or create our DOF controller to start with
	if ( m_hDOFController == NULL )
	{
		m_hDOFController = (CEnvDOFController *) gEntList.FindEntityByClassname( NULL, "env_dof_controller" );
		if ( m_hDOFController == NULL )
		{
			// Create it
			m_hDOFController = (CEnvDOFController *) CreateEntityByName( "env_dof_controller" );
			Assert( m_hDOFController != NULL );
		}
	}

	// Must have one to bother with this
	if ( m_hDOFController == NULL )
		return;

	if ( m_bInViewfinder == false )
	{
		m_flTargetBlur = 0.0f;
		m_flTargetDist = 0.0f;
		m_flTargetRadius = 0.0f;
	}
	else
	{
		CBaseEntity *pBestEntity = FindBestCaptureTarget( vecViewPos, vecViewDir );
		if ( pBestEntity == NULL  )
		{
			m_flTargetBlur = 4.0f;
			m_flTargetDist = 1.0f;
			m_flTargetRadius = 1.0f;
		}
		else
		{
			// Get the direction and distance
			m_flTargetDist = ( pBestEntity->WorldSpaceCenter() - vecViewPos ).Length();
			m_flTargetBlur = 10.0f;
			m_flTargetRadius = pBestEntity->CollisionProp()->BoundingRadius2D();
		}
	}

	// Bleh
	m_flDOFBlur = ( m_flDOFBlur * 0.9f ) + ( m_flTargetBlur * 0.1f );
	m_flDOFDist = ( m_flDOFDist * 0.9f ) + ( m_flTargetDist * 0.1f );
	m_flDOFRadius = ( m_flDOFRadius * 0.9f ) + ( m_flTargetRadius * 0.1f );

	DOFControlSettings_t settings;
	settings.flFarBlurRadius = m_flDOFBlur;
	settings.flNearBlurRadius = m_flDOFBlur * 0.75f;
	
	// Create a ramped focus around the object in question
	settings.flNearBlurDepth = m_flDOFDist - m_flDOFRadius * 8.0f;
	settings.flNearFocusDistance = m_flDOFDist;// - m_flDOFRadius;

	settings.flFarBlurDepth = m_flDOFDist + m_flDOFRadius * 8.0f;
	settings.flFarFocusDistance = m_flDOFDist;// + m_flDOFRadius;

	// Set it!
	m_hDOFController->SetControllerState( settings );
	*/
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::ZoomOut( void )
{
	// The the owning player.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	// CSTODO: need to support conditions on CS players
	if ( pPlayer->m_bIsZoomed )
	{
		if( pPlayer->GetFOV() > CS_WEAPON_ZOOM_FOV ) //check the default FOV
		{
			SendWeaponAnim( ACT_VM_IDLE );
		}
		else
		{
			SendWeaponAnim( ACT_VM_IS_HOLSTER );
		}
		// Set the FOV to 0 set the default FOV.
		pPlayer->SetFOV( pPlayer, 0, 0.1f );		
		pPlayer->m_bIsZoomed = false;
	}

	m_flNextPrimaryAttack = gpGlobals->curtime + 0.1f;
	m_flNextSecondaryAttack = gpGlobals->curtime + 0.01f;

	//if ( pPlayer->m_Shared.InCond( CS_COND_ZOOMED ) )
	//{
		// Set the FOV to 0 set the default FOV.
		//pPlayer->SetFOV( pPlayer, 0, 0.1f );
	//	pPlayer->m_Shared.RemoveCond( CS_COND_ZOOMED );
	//}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponBaseGun::ZoomOutIn( void )
{
	//Zoom out, set think to zoom back in.
	ZoomOut();
	SetContextThink( &CCSWeaponBaseGun::ZoomIn, gpGlobals->curtime + ZOOM_REZOOM_TIME, ZOOM_CONTEXT );
}

void CCSWeaponBaseGun::AddKickBack( float flKickAmt )
{
	//const WeaponData_t &pCSInfo = m_pWeaponInfo->GetWeaponData( m_iWeaponMode );

	CCSPlayer *pPlayer = GetCSPlayerOwner();

	// CSBaseGunFire can kill us, forcing us to drop our weapon, if we shoot something that explodes
	if ( !pPlayer )
		return;
	
	float flZoomMod = 1.0f;

	// no benefit for zooming for now
	//if ( pPlayer->m_bIsZoomed )
	//{
	//	if ( !IsPistol() )
	//		flZoomMod = 0.1;
	//}

	// this is really not ideal.  
	// we need to think about how we want to represent accuracy and weapon kick back
	// and how this information is modified per weapon
	// these numbers roughly match the way the old CS weapons work
	//0.275, 0.2, 0.15, 0.0225, 2.5, 1.5, 10
	//float flAmt					= m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flViewKickAmt; // ump: 0.275,	ak47: 1.0
	float flMod					= m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flViewKickMod; // ump: 0.8,		ak47: 0.35
	
	float up_base				= flKickAmt			*	flZoomMod;
	float lateral_base			= up_base			*	flMod;
	float up_modifier			= up_base			*	(flMod * 0.5);
	float lateral_modifier		= up_modifier		*	(flMod * 0.5);
	float up_max				= up_base			*	(flMod* 10);
	float lateral_max			= up_base			*	(flMod* 4);
	// this is an arbitrary number for now because in CS it was too.......
	int		direction_change	= 8					*	flZoomMod;

	// We should turn these into conditions that anything can get ahold of
	// we should add a condition for iron sights as well
	// Kick the gun based on the state of the player.
	if ( !FBitSet( pPlayer->GetFlags(), FL_ONGROUND ) )
	{
		// if we're not on the ground...
		up_base					*= 2.0f;
		lateral_base			*= 3.0f;
		up_modifier				*= 4.0f;
		lateral_modifier		*= 2.0f;
		up_max					*= 1.75f;
		lateral_max				*= 1.75f;
		//pPlayer->KickBack (0.125, 0.65, 0.55, 0.0475, 5.5, 4, 10);
	}
	else if (pPlayer->GetAbsVelocity().Length2D() > 140)
	{	
		up_base					*= 1.5f;
		lateral_base			*= 1.25f;
		up_modifier				*= 1.75f;
		lateral_modifier		*= 1.25f;
		up_max					*= 1.25f;
		lateral_max				*= 1.5f;
		//pPlayer->KickBack (0.55, 0.3, 0.225, 0.03, 3.5, 2.5, 10);
	}
	else if ( FBitSet( pPlayer->GetFlags(), FL_DUCKING ) )
	{	
		up_base					*= 0.75f;
		lateral_base			*= 0.75f;
		up_modifier				*= 0.75f;
		lateral_modifier		*= 0.75f;
		up_max					*= 0.75f;
		lateral_max				*= 0.75f;
		//default:				0.275, 0.2, 0.15, 0.0225, 2.5, 1.5, 10
		//pPlayer->KickBack (	0.25, 0.175, 0.125, 0.02, 2.25, 1.25, 10);
	}

	pPlayer->KickBack(up_base, lateral_base, up_modifier, lateral_modifier, up_max, lateral_max, direction_change);
}

