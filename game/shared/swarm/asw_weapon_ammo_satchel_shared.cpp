#include "cbase.h"
#include "asw_weapon_ammo_satchel_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
//#include "prediction.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "asw_ammo_drop.h"
#include "func_movelinear.h"
//#include "shot_manipulator.h"
#endif
#include "asw_util_shared.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ammo_Satchel, DT_ASW_Weapon_Ammo_Satchel )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ammo_Satchel, DT_ASW_Weapon_Ammo_Satchel )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ammo_Satchel )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ammo_satchel, CASW_Weapon_Ammo_Satchel );
PRECACHE_WEAPON_REGISTER( asw_weapon_ammo_satchel );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ammo_Satchel )
	
END_DATADESC()
#endif /* not client */

CASW_Weapon_Ammo_Satchel::CASW_Weapon_Ammo_Satchel()
{
	m_fLastAmmoDropTime = FLT_MIN;

	m_nAmmoDrops = AMMO_SATCHEL_DEFAULT_DROP_COUNT;
}


CASW_Weapon_Ammo_Satchel::~CASW_Weapon_Ammo_Satchel()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Activity
//-----------------------------------------------------------------------------
Activity CASW_Weapon_Ammo_Satchel::GetPrimaryAttackActivity( void )
{
	return ACT_VM_PRIMARYATTACK;
}

void CASW_Weapon_Ammo_Satchel::PrimaryAttack( void )
{
	DeployAmmoDrop();
}

bool CASW_Weapon_Ammo_Satchel::OffhandActivate()
{
	if (!GetMarine() || GetMarine()->GetFlags() & FL_FROZEN)	// don't allow this if the marine is frozen
		return false;
	PrimaryAttack();

	return true;
}

void CASW_Weapon_Ammo_Satchel::DeployAmmoDrop()
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	if ( gpGlobals->curtime <= m_fLastAmmoDropTime + 1.0f )
	{
		return;
	}
	m_fLastAmmoDropTime = gpGlobals->curtime;

	if( m_nAmmoDrops <= 0 )
	{
		Assert( false );
		return;
	}

	CASW_Marine *pMarine = GetMarine();

	if (pMarine)		// firing from a marine
	{
		WeaponSound(SINGLE);

#ifndef CLIENT_DLL
		Vector	vecAiming	= pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187
		Vector	vecSrc		= pMarine->Weapon_ShootPosition( ) + (vecAiming * 8);

		Vector newVel = GetBulletSpread();
		if ( pMarine->GetWaterLevel() != 3 )
		{
			Vector vecSatchelMins = Vector(-26,-26,0);
			Vector vecSatchelMaxs = Vector(26,26,60);
			trace_t tr;

			UTIL_TraceHull( vecSrc + Vector(0, 0, 30),
						vecSrc - Vector( 0, 0, 30 ),
						vecSatchelMins,
						vecSatchelMaxs,
						MASK_SOLID,
						pMarine,
						COLLISION_GROUP_NONE,
						&tr );

			if ( tr.startsolid || tr.allsolid || ( tr.DidHit() && tr.fraction <= 0 ) || tr.fraction > 1.0f ) // if there's something in the way, or no floor, don't deploy
				return;

			CASW_Ammo_Drop* pAmmoDrop = (CASW_Ammo_Drop *)CreateEntityByName( "asw_ammo_drop" );	

			UTIL_TraceLine( vecSrc, vecSrc + Vector(0, 0, -60), 
				MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr);

			UTIL_SetOrigin( pAmmoDrop, tr.endpos );
			pAmmoDrop->Spawn();
			pAmmoDrop->PlayDeploySound();

			DispatchParticleEffect( "ammo_satchel_take_med", pAmmoDrop->GetAbsOrigin() + Vector( 0, 0, 4 ), vec3_angle );
		}

#endif				

		m_nAmmoDrops -= 1;
		if ( m_nAmmoDrops <= 0 )
		{
#ifndef CLIENT_DLL
			pMarine->Weapon_Detach(this);
			Kill();
#endif
			pMarine->SwitchToNextBestWeapon( NULL );
		}
	}
}

void CASW_Weapon_Ammo_Satchel::Precache()
{
	BaseClass::Precache();
}

