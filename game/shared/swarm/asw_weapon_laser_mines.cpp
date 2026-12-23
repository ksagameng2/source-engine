#include "cbase.h"
#include "asw_weapon_laser_mines.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_laser_mine.h"
#include "asw_marine_skills.h"
#include "asw_marine_speech.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_FLARES_FASTEST_REFIRE_TIME		0.1f

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Laser_Mines, DT_ASW_Weapon_Laser_Mines )

BEGIN_NETWORK_TABLE( CASW_Weapon_Laser_Mines, DT_ASW_Weapon_Laser_Mines )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Laser_Mines )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_laser_mines, CASW_Weapon_Laser_Mines );
PRECACHE_WEAPON_REGISTER( asw_weapon_laser_mines );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Laser_Mines )
	DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

#endif /* not client */

CASW_Weapon_Laser_Mines::CASW_Weapon_Laser_Mines()
{
	m_fMinRange1	= 0;
	m_fMaxRange1	= 2048;

	m_fMinRange2	= 256;
	m_fMaxRange2	= 1024;

	m_flSoonestPrimaryAttack = gpGlobals->curtime;
}


CASW_Weapon_Laser_Mines::~CASW_Weapon_Laser_Mines()
{

}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Activity
//-----------------------------------------------------------------------------
Activity CASW_Weapon_Laser_Mines::GetPrimaryAttackActivity( void )
{
	return ACT_VM_PRIMARYATTACK;
}

bool CASW_Weapon_Laser_Mines::OffhandActivate()
{
	if (!GetMarine() || GetMarine()->GetFlags() & FL_FROZEN)	// don't allow this if the marine is frozen
		return false;
	PrimaryAttack();

	return true;
}

#define ASW_MINE_VELOCITY	140

void CASW_Weapon_Laser_Mines::PrimaryAttack( void )
{	
	// Only the player fires this way so we can cast
	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
#ifndef CLIENT_DLL
	bool bThisActive = (pMarine && pMarine->GetActiveWeapon() == this);
#endif

	// mine weapon is lost when all mines are gone
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{
		//Reload();
#ifndef CLIENT_DLL
		if (pMarine)
		{
			pMarine->Weapon_Detach(this);
			if (bThisActive)
				pMarine->SwitchToNextBestWeapon(NULL);
		}
		Kill();
#endif
		return;
	}

	if (pMarine)		// firing from a marine
	{
		// MUST call sound before removing a round from the clip of a CMachineGun
		//WeaponSound(SINGLE);

		// tell the marine to tell its weapon to draw the muzzle flash
		//pMarine->DoMuzzleFlash();		

		//pMarine->DoAnimationEvent(PLAYERANIMEVENT_HEAL);

		// sets the animation on the marine holding this weapon
		//pMarine->SetAnimation( PLAYER_ATTACK1 );

		Vector	vecSrc		= pMarine->Weapon_ShootPosition();
		vecSrc.z -= 20.0f;	// place lower to catch shorter aliens
		Vector	vecAiming	= pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187
		vecAiming.z = 0;
		vecAiming.NormalizeInPlace();
		
		// trace for a wall in front of the marine
		const float ASW_DEPLOY_DISTANCE = 64.0f;
		trace_t tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecAiming * ASW_DEPLOY_DISTANCE, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &tr );

		if ( tr.startsolid )		// if we started in solid, trace again from the marine's center
		{
			vecSrc.x = pMarine->WorldSpaceCenter().x;
			vecSrc.y = pMarine->WorldSpaceCenter().y;
			UTIL_TraceLine( vecSrc, vecSrc + vecAiming * ASW_DEPLOY_DISTANCE, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &tr );
			if ( tr.startsolid )
				return;
		}

		if ( !tr.DidHit() )
			return;					// TODO: If we fail to attach to another, do a hull trace instead, or some traces to the left+right, to increase reliability

#ifndef CLIENT_DLL
		CBaseEntity *pParent = NULL;
		if ( tr.m_pEnt && !tr.m_pEnt->IsWorld() )
		{
			pParent = tr.m_pEnt;
		}
		// no attaching to alien noses
		if ( pParent && ( pParent->IsNPC() || pParent->Classify() == CLASS_ASW_STATUE ) )
			return;
		
		// calculate the laser aim offset relative to the mine facing
		QAngle angFacing, angLaser, angLaserOffset;
		VectorAngles( tr.plane.normal, angFacing );
		VectorAngles( -vecAiming, angLaser );
		RotationDelta( angFacing, angLaser, &angLaserOffset );

		CASW_Laser_Mine::ASW_Laser_Mine_Create( tr.endpos, angFacing, angLaserOffset, pMarine, pParent, true, this );

		pMarine->GetMarineSpeech()->Chatter(CHATTER_MINE_DEPLOYED);
#endif
		// sets the animation on the weapon model itself
		SendWeaponAnim( GetPrimaryAttackActivity() );

		// decrement ammo
		m_iClip1 -= 1;

#ifndef CLIENT_DLL
		DestroyIfEmpty( true );
#endif
	
	}

	m_flSoonestPrimaryAttack = gpGlobals->curtime + ASW_FLARES_FASTEST_REFIRE_TIME;
	if (m_iClip1 > 0)		// only force the fire wait time if we have ammo for another shot
		m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
	else
		m_flNextPrimaryAttack = gpGlobals->curtime;
}

void CASW_Weapon_Laser_Mines::Precache()
{
	BaseClass::Precache();	
#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_laser_mine" );
#endif
}

// mines don't reload
bool CASW_Weapon_Laser_Mines::Reload()
{
	return false;
}

void CASW_Weapon_Laser_Mines::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();

	if ( m_bInReload )
		return;
	
	CBasePlayer *pOwner = GetCommander();

	if ( pOwner == NULL )
		return;

	//Allow a refire as fast as the player can click
	if ( ( ( pOwner->m_nButtons & IN_ATTACK ) == false ) && ( m_flSoonestPrimaryAttack < gpGlobals->curtime ) )
	{
		m_flNextPrimaryAttack = gpGlobals->curtime - 0.1f;
	}
}

void CASW_Weapon_Laser_Mines::UpdateOnRemove()
{
	Msg( "Removing laser mine weapon\n" );

	BaseClass::UpdateOnRemove();
}