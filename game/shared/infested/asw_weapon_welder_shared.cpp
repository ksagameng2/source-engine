#include "cbase.h"
#include "in_buttons.h"
#include "soundenvelope.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#include "c_asw_door_area.h"
#include "c_asw_door.h"
#include "FX.h"

#define CASW_Door_Area C_ASW_Door_Area
#define CASW_Door C_ASW_Door
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "asw_door_area.h"
#include "asw_door.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_gamerules.h"
#include "asw_marine_resource.h"
#endif
#include "asw_marine_skills.h"
#include "asw_weapon_welder_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Welder, DT_ASW_Weapon_Welder )

BEGIN_NETWORK_TABLE( CASW_Weapon_Welder, DT_ASW_Weapon_Welder )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CASW_Weapon_Welder )
	DEFINE_FIELD( m_flAmmoUseTime, FIELD_FLOAT )	
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_welder, CASW_Weapon_Welder );
PRECACHE_WEAPON_REGISTER(asw_weapon_welder);

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Welder )
	DEFINE_FIELD( m_iAutomaticWeldDirection, FIELD_INTEGER ),
END_DATADESC()

#endif /* not client */

CASW_Weapon_Welder::CASW_Weapon_Welder()
{
	m_flAmmoUseTime = 0;
	m_fWeldTime = 0;
	m_bWeldSeal = false;
	m_pWeldDoor = NULL;
	m_pWeldingSound = NULL;
	m_bPlayingWelderSound = false;
	m_flFireRate = 0.07f;
}


CASW_Weapon_Welder::~CASW_Weapon_Welder()
{
	if (m_pWeldingSound)
		CSoundEnvelopeController::GetController().Shutdown(m_pWeldingSound);
}

void CASW_Weapon_Welder::Precache()
{
	// precache the weapon model here?
	PrecacheScriptSound("ASW_Welder.WeldLoop");
	BaseClass::Precache();
}

void CASW_Weapon_Welder::PrimaryAttack( void )
{
	//CASW_Marine *pMarine = GetMarine();
	// welder now has ammo and goes away when it is "out"
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{		
#ifndef CLIENT_DLL
		DestroyHeldItem();
#endif
		return;
	}

	WeldDoor(true);		// seal
}

void CASW_Weapon_Welder::SecondaryAttack( void )
{
	//CASW_Marine *pMarine = GetMarine();
	//bool bThisActive = (pMarine && pMarine->GetActiveWeapon() == this);
	// welder now has ammo and goes away when it is "out"
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{		
#ifndef CLIENT_DLL
		DestroyHeldItem();
#endif
		return;
	}

	WeldDoor(false);	// cut
}

void CASW_Weapon_Welder::WeldDoor(bool bSeal)
{
	CASW_Marine *pMarine = GetMarine();
	if (!pMarine || !pMarine->IsInhabited() || !pMarine->GetCommander())
		return;	

	CASW_Player *pPlayer = pMarine->GetCommander();
	// find our door area
	for (int i=0;i<pPlayer->GetNumUseEntities();i++)
	{
		CBaseEntity* pEnt = pPlayer->GetUseEntity(i);
		CASW_Door_Area* pDoorArea = dynamic_cast<CASW_Door_Area*>(pEnt);
		if (pDoorArea)
		{
			CASW_Door* pDoor = pDoorArea->GetASWDoor();
			if (pDoor)
			{
				Vector vecFacingPoint = pDoor->GetWeldFacingPoint(pMarine);
				Vector diff = vecFacingPoint - pMarine->GetAbsOrigin();
				diff.z = 0;
				VectorNormalize(diff);
				QAngle angCurrentFacing = pMarine->ASWEyeAngles();
				Vector vecCurrentFacing = vec3_origin;
				AngleVectors(angCurrentFacing, &vecCurrentFacing);
				vecCurrentFacing.z = 0;
				VectorNormalize(vecCurrentFacing);
				bool bFacing = DotProduct(diff, vecCurrentFacing) > 0.6f;
				if (bFacing && !pDoor->IsOpen())
				{
					// do our muzzle flash, if we're going to alter the weld some
					if (bSeal && pDoor->GetSealAmount() < 1.0f)
					{
						pMarine->DoMuzzleFlash();
						StartWelderSound();
						m_bIsFiring = true;
					}
					else if (!bSeal && pDoor->GetSealAmount() > 0)
					{
						pMarine->DoMuzzleFlash();
						StartWelderSound();
						m_bIsFiring = true;
					}					
				}
#ifdef CLIENT_DLL
				pMarine->SetFacingPoint(vecFacingPoint, GetFireRate()*2.0f);
#else
				if (!ASWGameRules()->IsMultiplayer())
				{
					pMarine->SetFacingPoint(vecFacingPoint, GetFireRate()*2.0f);
				}
#endif
				if (bFacing)
				{
					if (pDoor->IsOpen())
					{
#ifndef CLIENT_DLL
						if (bSeal)
							pDoor->CloseForWeld(pMarine);	// shut the door first, so we can start welding it
#endif
					}
					else
					{
						// tell the weapon to weld over the next fire rate interval
						m_fWeldTime = GetFireRate() + 0.004f;
						m_bWeldSeal = bSeal;
#ifndef CLIENT_DLL
						m_pWeldDoor = pDoor;
						// network door which door we're working on so all players can see progress
						if (pMarine->GetMarineResource())
							pMarine->GetMarineResource()->m_hWeldingDoor = pDoor;
#endif
					}
				}
					// uses 2 ammo/second
				if ( m_bIsFiring && gpGlobals->curtime >= m_flAmmoUseTime )
				{
					// decrement ammo
					m_iClip1 -= 1;
					m_flAmmoUseTime = gpGlobals->curtime + 0.5;
				}
			}
		}
	}

	if (bSeal && m_iClip1 > 0)
		m_flNextPrimaryAttack = m_flNextPrimaryAttack + GetFireRate();
	else
		m_flNextSecondaryAttack = m_flNextSecondaryAttack + GetFireRate();
}

// make the weapon weld if needed

void CASW_Weapon_Welder::ItemPostFrame()
{
	CASW_Marine *pMarine = GetMarine();
#ifndef CLIENT_DLL
	if (!pMarine || !pMarine->IsInhabited() || !pMarine->GetCommander())
	{
		if (m_bPlayingWelderSound)
		{
			StopWelderSound();
			m_bIsFiring = false;
			if (pMarine->GetMarineResource())
				pMarine->GetMarineResource()->m_hWeldingDoor = NULL;
			m_pWeldDoor = NULL;
		}
		return BaseItemPostFrame();
	}

	if (m_fWeldTime > 0 && m_pWeldDoor)
	{
		m_fWeldTime -= gpGlobals->frametime;		
		if (m_fWeldTime <= 0)
		{
			StopWelderSound();
			m_bIsFiring = false;
			if (pMarine->GetMarineResource())
				pMarine->GetMarineResource()->m_hWeldingDoor = NULL;
		}		
		float fSkillScale = 1.0f; //MarineSkills()->GetHighestSkillValueNearby(pMarine->GetAbsOrigin(), ENGINEERING_AURA_RADIUS,
				//false, false, false, true, ASW_MARINE_SKILL_ENGINEERING, ASW_MARINE_SUBSKILL_ENGINEERING_WELDING);
		if (fSkillScale < 1.0)
			fSkillScale = 0.6f;
		CASW_Marine *pSkillMarine = NULL;//MarineSkills()->GetLastSkillMarine();		
		if (pSkillMarine && pSkillMarine->GetMarineResource())
		{
			pSkillMarine->m_fUsingEngineeringAura = gpGlobals->curtime;
			m_pWeldDoor->m_fSkillMarineHelping = gpGlobals->curtime;
		}
		else
		{
			m_pWeldDoor->m_fSkillMarineHelping = 0;
		}
		float fSealAmount = gpGlobals->frametime * fSkillScale;
		m_pWeldDoor->WeldDoor(m_bWeldSeal, fSealAmount, pMarine);		// if the door is shut, we can weld
	}
#else
	if (m_fWeldTime > 0)
	{
		m_fWeldTime -= gpGlobals->frametime;
		if (m_fWeldTime <= 0)
		{
			StopWelderSound();			
			m_bIsFiring = false;
		}
	}
#endif

	// check for ending automatic welding
	if ( m_bShotDelayed )
	{
		if ( m_pWeldDoor )
		{
			if ( ( m_iAutomaticWeldDirection > 0 && m_pWeldDoor->GetSealAmount() >= 1.0f ) ||
				 ( m_iAutomaticWeldDirection < 0 && m_pWeldDoor->GetSealAmount() <= 0.0f ) )
			{
				m_bShotDelayed = false;
			}
		}
		else
		{
			bool bHasDoorArea = false;
			CASW_Player *pPlayer = pMarine->GetCommander();
			if ( pMarine->IsInhabited() && pPlayer )
			{
				// find our door area
				for (int i=0;i<pPlayer->GetNumUseEntities();i++)
				{
					CBaseEntity* pEnt = pPlayer->GetUseEntity(i);
					CASW_Door_Area* pDoorArea = dynamic_cast<CASW_Door_Area*>(pEnt);
					if (pDoorArea)
					{
						bHasDoorArea = true;
						break;
					}
				}
			}
			if ( !bHasDoorArea )
			{
				m_bShotDelayed = false;
			}
		}
	}

	BaseItemPostFrame();
}

// simplified version of the one in CASW_Weapon, don't worry about ammo or clips for the welder
void CASW_Weapon_Welder::BaseItemPostFrame()
{
	//CBasePlayer *pOwner = GetCommander();
	CASW_Marine* pOwner = GetMarine();
	
	if (!pOwner)
		return;

	bool bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload;
	GetButtons(bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload );

	// check for automatic welding
	if ( m_bShotDelayed )
	{
		if ( m_iAutomaticWeldDirection > 0 )
		{
			bAttack1 = true;
		}
		else
		{
			bAttack2 = true;
		}
	}

	//Track the duration of the fire
	//FIXME: Check for IN_ATTACK2 as well?
	//FIXME: What if we're calling ItemBusyFrame?
	m_fFireDuration = bAttack1 ? ( m_fFireDuration + gpGlobals->frametime ) : 0.0f;

	if ( UsesClipsForAmmo1() )
	{
		CheckReload();
	}

	bool bFired = false;

	if (bAttack2 && (m_flNextSecondaryAttack <= gpGlobals->curtime))
	{
		bFired = true;
		SecondaryAttack();
	}
	
	if ( !bFired && bAttack1 && (m_flNextPrimaryAttack <= gpGlobals->curtime))
	{				
		// If the firing button was just pressed, reset the firing time
		if ( pOwner && bAttack1 )
		{
				m_flNextPrimaryAttack = gpGlobals->curtime;
		}

		PrimaryAttack();
	}

	if (!bAttack1 && !bAttack2)
		m_bIsFiring = false;

	// -----------------------
	//  No buttons down
	// -----------------------
	if (!(bAttack1 || bAttack2 || bReload))
	{
		// no fire buttons down or reloading
		if ( !ReloadOrSwitchWeapons() && ( m_bInReload == false ) )
		{
			WeaponIdle();
		}
	}
}

#ifdef CLIENT_DLL
void CASW_Weapon_Welder::ProcessMuzzleFlashEvent()
{
	// attach muzzle flash particle system effect
	int iAttachment = GetMuzzleAttachment();		
	if ( iAttachment > 0 )
	{		
		Vector sparkOrigin, sparkNormal;
		QAngle sparkAngles;

		if ( GetAttachment( iAttachment, sparkOrigin, sparkAngles ) )
		{
			AngleVectors(sparkAngles, &sparkNormal);
			FX_Sparks( sparkOrigin, 1, 1, sparkNormal, 3, 32, 128 );	// disabled for now
		}
	}
	C_BaseCombatWeapon::ProcessMuzzleFlashEvent();
	OnMuzzleFlashed();
}
#endif		// not client

// get the continuous welding sound for this weapon
//   in multiplayer, server doesn't send the sound to the owning player as he'll make the sound himself clientside
CSoundPatch *CASW_Weapon_Welder::GetWelderSound( void )
{
	if ( m_pWeldingSound == NULL )
	{
#ifdef CLIENT_DLL
		CPASAttenuationFilter filter( this );
#else
		CPASAttenuationFilter filter( this );
		if (ASWGameRules()->IsMultiplayer())
		{
			CASW_Marine *pMarine = GetMarine();
			if (pMarine)
			{
				CASW_Player *pPlayer = pMarine->GetCommander();
				if (pPlayer)
					filter.RemoveRecipient(pPlayer);
			}			
		}
#endif
		m_pWeldingSound = (CSoundEnvelopeController::GetController()).SoundCreate( filter, entindex(), CHAN_STATIC, "ASW_Welder.WeldLoop", ATTN_NORM );
	}

	return m_pWeldingSound;
}

void CASW_Weapon_Welder::StartWelderSound()
{
	if ( GetWelderSound() )
	{
		m_bPlayingWelderSound = true;
		(CSoundEnvelopeController::GetController()).Play( GetWelderSound(), 1.0f, 100 );		
	}
}

void CASW_Weapon_Welder::StopWelderSound()
{
	if ( GetWelderSound())
	{
		m_bPlayingWelderSound = false;
		(CSoundEnvelopeController::GetController()).SoundChangeVolume( GetWelderSound(), 0.0f, 0.1f );
	}
}

bool CASW_Weapon_Welder::OffhandActivate()
{
	CASW_Marine *pMarine = GetMarine();
	if (!pMarine || !pMarine->IsInhabited() || !pMarine->GetCommander())
		return false;	

	float fSealAmount = 0;
	CASW_Player *pPlayer = pMarine->GetCommander();
	// find our door area
	for (int i=0;i<pPlayer->GetNumUseEntities();i++)
	{
		CBaseEntity* pEnt = pPlayer->GetUseEntity(i);
		CASW_Door_Area* pDoorArea = dynamic_cast<CASW_Door_Area*>(pEnt);
		if (pDoorArea)
		{
			CASW_Door* pDoor = pDoorArea->GetASWDoor();
			if (pDoor)
			{
				fSealAmount = pDoor->GetSealAmount();
			}
		}
	}

	// start automatic welding
	if ( !m_bShotDelayed )
	{
		m_bShotDelayed = true;
		if ( fSealAmount < 1.0f )		// default to sealing if door isn't fully sealed
		{
			m_iAutomaticWeldDirection = 1;
		}
		else
		{
			m_iAutomaticWeldDirection = -1;
		}
	}	
	else
	{
		// already welding, just flip direction
		m_iAutomaticWeldDirection = -m_iAutomaticWeldDirection;
	}

	return true;
}

