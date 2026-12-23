#include "cbase.h"
#include "in_buttons.h"
#include "asw_persistent_items.h"

#ifdef CLIENT_DLL			
	#include "c_asw_weapon.h"
	#include "c_asw_marine.h"
	#include "c_asw_player.h"
	#include "c_asw_marine_resource.h"
	#include "c_basecombatcharacter.h"
	#include "c_baseplayer.h"	
	#include "c_asw_fx.h"
	#include "prediction.h"
	#include "c_asw_ammo.h"
	#include "igameevents.h"
	
	#define CBasePlayer C_BasePlayer
	#define CRecipientFilter C_RecipientFilter
#else
	#include "asw_lag_compensation.h"
	#include "asw_weapon.h"
	#include "asw_marine.h"
	#include "asw_marine_resource.h"
	#include "asw_player.h"
	#include "asw_marine_speech.h"
	#include "asw_gamestats.h"
	#include "asw_ammo.h"
	#include "cvisibilitymonitor.h"
#endif
#include "particle_parse.h"
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "asw_marine_skills.h"
#include "asw_weapon_ammo_bag_shared.h"
#include "asw_gamerules.h"
#include "asw_weapon_ability_shared.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define WEAPON_VISIBILITY_RANGE 500.0f

BEGIN_DEFINE_LOGGING_CHANNEL( LOG_ASW_Weapons, "ASWWeapons", 0, LS_MESSAGE );
ADD_LOGGING_CHANNEL_TAG( "AlienSwarm" );
ADD_LOGGING_CHANNEL_TAG( "Weapons" );
END_DEFINE_LOGGING_CHANNEL();

#ifdef ASW_VERBOSE_MESSAGES
BEGIN_DEFINE_LOGGING_CHANNEL( LOG_ASW_WeaponDeveloper, "ASWVerboseWeapons", 0, LS_ERROR );
ADD_LOGGING_CHANNEL_TAG( "AlienSwarmVerbose" );
ADD_LOGGING_CHANNEL_TAG( "Weapons" );
END_DEFINE_LOGGING_CHANNEL();
#endif // #ifdef ASW_VERBOSE_MESSAGES

BEGIN_DEFINE_LOGGING_CHANNEL( LOG_ASW_Damage, "ASWDamage", 0, LS_MESSAGE );
ADD_LOGGING_CHANNEL_TAG( "AlienSwarm" );
ADD_LOGGING_CHANNEL_TAG( "Damage" );
END_DEFINE_LOGGING_CHANNEL();

ConVar asw_weapon_max_shooting_distance( "asw_weapon_max_shooting_distance", "1500", FCVAR_REPLICATED, "Maximum distance of the hitscan weapons." );
ConVar asw_weapon_force_scale("asw_weapon_force_scale", "1.0f", FCVAR_REPLICATED, "Force of weapon shots");
ConVar asw_debug_providers("asw_debug_providers", "0", FCVAR_REPLICATED, "Prints debug info when an item adds or removes itself as an attribute provider" );
ConVar asw_burst_cooldown("asw_burst_cooldown", "0", FCVAR_REPLICATED, "Cooldown time between each burst");
ConVar asw_burst_amount("asw_burst_amount", "0", FCVAR_REPLICATED, "Cooldown time between each burst");
ConVar asw_always_fast_reload( "asw_always_fast_reload", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Always fast reload" );
ConVar asw_active_reload_enabled( "asw_active_reload_enabled", "1", FCVAR_CHEAT | FCVAR_REPLICATED, "Use active reload mechanic?" );
ConVar asw_assigned_item_deny_pickup( "asw_assigned_item_deny_pickup", "2", FCVAR_CHEAT | FCVAR_REPLICATED, "Are classes denied from picking up an item for a time if its not for them?" );
ConVar asw_assigned_item_deny_pickup_timer( "asw_assigned_item_deny_pickup_timer", "60.0f", FCVAR_CHEAT | FCVAR_REPLICATED, "if asw_assigned_item_deny_pickup is set, how long before a class can pickup the item if its not for them" );

//ConVar asw_use_item_identification("asw_use_item_identification", "1", FCVAR_REPLICATED, "Whether to use the item identification method or not during a mission");
extern ConVar asw_use_item_identification;
extern ConVar asw_weapon_crit_chance;

#ifndef CLIENT_DLL
extern ConVar asw_debug_marine_damage;
extern ConVar asw_DebugAutoAim;
ConVar asw_spew_wasted_ammo( "asw_spew_wasted_ammo", "0", FCVAR_NONE, "Spew shells when reloading with bullets left in the gun" );
#endif

bool WeaponCanBeEquip( CBaseEntity *pVisibleEntity, CBasePlayer *pViewingPlayer )
{
	CASW_Weapon *pWeapon = dynamic_cast<CASW_Weapon *>( pVisibleEntity );
	if ( !pWeapon || pWeapon->IsBeingCarried() )
	{
		return false;
	}

	CASW_Player *pPlayer = ToASW_Player( pViewingPlayer );
	if ( !pPlayer )
		return false;

	// if marine's can use this item, make the glow bigger (FOR JIM)
	CASW_Marine *pMarine = pPlayer->GetMarine();
	if ( !pMarine )
	{
		return false;
	}

	bool bIsItem = false;

	CASWScriptCreatedItem *pItem = NULL;
	CAttributeContainer *pAttributeContainer = pWeapon->GetAttributeContainer();
	if ( pAttributeContainer )
	{
		pItem = static_cast<CASWScriptCreatedItem*>( pAttributeContainer->GetItem() );
		if ( pItem )
		{
			bIsItem = pItem->IsAmmo();
		}
	}

	if ( bIsItem )
	{
		// now check if we are carrying a weapon that uses this ammo
		bool bUseableAmmo = false;

		CASW_Ammo *pClip = dynamic_cast<CASW_Ammo*>( pVisibleEntity );
		int nAmmoType = pClip->GetAmmoType();

		for ( int i = GetStartInventoryEquipSlot(); i <= GetEndInventoryEquipSlot(); i++ )
		{
			CASW_Weapon *pWeapon = pMarine->GetASWWeapon( i );
			if ( pWeapon && nAmmoType == pWeapon->GetPrimaryAmmoType() )
			{
				bUseableAmmo = true;
				break;
			}
		}

		// if we don't have a weapon that uses this ammo, it's no good
		return bUseableAmmo;
	}

	if ( pMarine && ( !pItem || pItem->IsUsableByMarineClass( pMarine ) ) )
	{
		return true;
	}

	return false;
}


void CASW_Weapon::Spawn()
{
	SetAutoGenerateAttributes( false );
	InitializeAttributes();

#ifndef CLIENT_DLL
	InitWeaponData();
#endif

	BaseClass::Spawn();

	// This gets called in the baseclass as well, but our base ammo numbers 
	// aren't set up properly yet so we do it again here
	GiveDefaultAmmo();

	// we don't want the weapons in the world to be physically simulated anymore
	// this allows us to control the movement, velocity and rotation for when the item spawns from something (FLIP!)
	SetMoveType( MOVETYPE_NOCLIP );

#ifndef CLIENT_DLL	
	VisibilityMonitor_AddEntity( this, WEAPON_VISIBILITY_RANGE, NULL, &WeaponCanBeEquip );
#endif

	m_takedamage = DAMAGE_NO;

	if ( asw_assigned_item_deny_pickup.GetInt() >= 1 )
	{
		m_fAssignedPickupDenyTime = gpGlobals->curtime + asw_assigned_item_deny_pickup_timer.GetFloat();
#ifdef GAME_DLL
		if ( asw_assigned_item_deny_pickup.GetInt() == 2 )
		{
			m_iAssignedToPlayer = ASWGameRules()->GetAssignmentForDroppedItem( this );
			if ( m_iAssignedToPlayer <= 0 )
				m_fAssignedPickupDenyTime = gpGlobals->curtime;
		}
#endif // GAME_DLL
	}
	else
		m_fAssignedPickupDenyTime = gpGlobals->curtime;

#ifdef CLIENT_DLL
	SetNextClientThink( CLIENT_THINK_ALWAYS );
#endif
}

void CASW_Weapon::InitWeaponData()
{
	// see if we have a script created item to get our data from
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>(GetAttributeContainer()->GetItem());
	if ( pItem && pItem->IsValid() )
	{	
		m_flDamage				= pItem->GetBaseDamage();
		m_flFireRate			= pItem->GetBaseFireRate();
		m_iNumPellets			= pItem->GetBaseNumPellets();
		m_iMaxClip1				= pItem->GetBaseMaxClip1();
		m_flReloadTime			= pItem->GetBaseReloadTime();

		m_flBurnDamage			= pItem->GetBaseBurnDamage();
		m_flBurnDuration		= pItem->GetBaseBurnDuration();

		m_pPlayerWeaponModel	= pItem->GetPlayerDisplayModel();
		m_pWorldWeaponModel		= pItem->GetInventoryModel();

		if ( GetOwner() )
		{
			m_nSkin					= pItem->GetPlayerModelSkin();
		}
		else
		{
			m_nSkin					= pItem->GetInventoryModelSkin();
		}
	}
	else //if we don't for some reason, fall back to the weapon script
	{
		m_flDamage		= GetWeaponInfo()->m_flBaseDamage;
		m_flFireRate	= GetWeaponInfo()->m_flFireRate;
		m_iNumPellets	= MAX( 1, GetWeaponInfo()->m_iNumPellets );
		m_iMaxClip1		= GetWeaponInfo()->iMaxClip1;
		m_flReloadTime	= GetWeaponInfo()->flReloadTime;

		m_pPlayerWeaponModel	= GetWeaponInfo()->szViewModel;
		m_pWorldWeaponModel		= GetWeaponInfo()->szWorldModel;
		m_nSkin					= GetWeaponInfo()->m_iWorldModelSkin;
	}
}

bool CASW_Weapon::ASWCanBeSelected( void )
{
	if ( GetWeaponInfo()->m_bOffhandActivate )
		return false;

	return true;
}

// get the player owner of this weapon (either the marine's commander if the weapon is
//  being held by marine, or the player directly if a player is holding this weapon)
CASW_Player* CASW_Weapon::GetCommander()
{
	CASW_Player *pOwner = NULL;
	CASW_Marine *pMarine = NULL;

	pMarine = dynamic_cast<CASW_Marine*>( GetOwner() );
	if ( pMarine )
	{
		if ( pMarine->GetCommander() && pMarine->IsInhabited() )
			pOwner = pMarine->GetCommander();
	}
	else
	{
		pOwner = ToASW_Player( dynamic_cast<CBasePlayer*>( GetOwner() ) );
	}

	return pOwner;
}

CASW_Marine* CASW_Weapon::GetMarine()
{
	return dynamic_cast<CASW_Marine*>(GetOwner());
}

#if PREDICTION_ERROR_CHECK_LEVEL > 0
extern void DiffPrint( bool bServer, int nCommandNumber, char const *fmt, ... );
void CASW_Weapon::DiffPrint(  char const *fmt, ... )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	va_list		argptr;
	char		string[1024];
	va_start (argptr,fmt);
	Q_vsnprintf(string, sizeof( string ), fmt,argptr);
	va_end (argptr);

	::DiffPrint( CBaseEntity::IsServer(), pPlayer->CurrentCommandNumber(), "%s", string );
}
#else
void CASW_Weapon::DiffPrint(char const *fmt, ...)
{
	// nothing
}
#endif

void CASW_Weapon::ItemBusyFrame( void )
{
	CASW_Marine* pMarine = GetMarine();
	if ( !pMarine )
		return;

	bool bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload;
	GetButtons(bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload );

	// check for clearing our firing bool from reloading
	if (m_bInReload && gpGlobals->curtime > m_fReloadClearFiringTime)
	{
		ClearIsFiring();
	}

	if ( (bReload && !bOldReload) && UsesClipsForAmmo1() && asw_active_reload_enabled.GetBool() )	
	{
		if ( m_bInReload ) 
		{
			// check for a fast reload
			//Msg("%f Check for fast reload while busy\n", gpGlobals->curtime);
			if (gpGlobals->curtime >= m_fFastReloadStart && gpGlobals->curtime <= m_fFastReloadEnd)
			{
				// todo: reduce next attack time
				m_fFastReloadEnd = 0;
				m_fFastReloadStart = 0;

				CBaseCombatCharacter *pOwner = GetOwner();
				if ( pOwner )
				{
					float flSucceedDelay = gpGlobals->curtime + 0.5f;
					pOwner->SetNextAttack( flSucceedDelay );
					m_flNextPrimaryAttack = m_flNextSecondaryAttack = flSucceedDelay;
				}

				pMarine->DoAnimationEvent( PLAYERANIMEVENT_RELOAD_SUCCEED );

				DispatchParticleEffect( "fast_reload", PATTACH_POINT_FOLLOW, this, "muzzle" );

				int iCrit = 0;
				CALL_ATTRIB_HOOK_INT( iCrit, mod_crit_reload_normal );
				if ( iCrit )
					AddStoredCrit( ASW_ATT_DMG_CRIT );

				iCrit = 0;
				CALL_ATTRIB_HOOK_INT( iCrit, mod_crit_reload_fire );
				if ( iCrit )
					AddStoredCrit( ASW_ATT_DMG_FIRE );

				iCrit = 0;
				CALL_ATTRIB_HOOK_INT( iCrit, mod_crit_reload_chem );
				if ( iCrit )
					AddStoredCrit( ASW_ATT_DMG_CHEM );

				iCrit = 0;
				CALL_ATTRIB_HOOK_INT( iCrit, mod_crit_reload_shock );
				if ( iCrit )
					AddStoredCrit( ASW_ATT_DMG_ELECTRIC );

				iCrit = 0;
				CALL_ATTRIB_HOOK_INT( iCrit, mod_crit_reload_freeze );
				if ( iCrit )
					AddStoredCrit( ASW_ATT_DMG_FREEZE );

				EmitSound( "ActiveReload.Success" );	
				//Msg("%f RELOAD SUCCESS! - bAttack1 = %d, bOldAttack1 = %d\n", gpGlobals->curtime, bAttack1, bOldAttack1 );
				//Msg( "S: %f - %f - %f RELOAD SUCCESS! -- Progress = %f\n", gpGlobals->curtime, fFastStart, fFastEnd, flProgress );
#ifdef GAME_DLL				
				pMarine->GetMarineSpeech()->PersonalChatter(CHATTER_SELECTION);
#else
				m_bActiveReloadSuccess = true;
				m_bActiveReloadFailure = false;
#endif
			}
			else if (m_fFastReloadStart != 0)
			{
				// todo: gun jam anim
				// todo: push next attack time forward to account for gun jamming
				EmitSound( "ActiveReload.Miss" );	
				//Msg("%f RELOAD MISSED! - bAttack1 = %d, bOldAttack1 = %d\n", gpGlobals->curtime, bAttack1, bOldAttack1 );
				//Msg( "S: %f - %f - %f RELOAD MISSED! -- Progress = %f\n", gpGlobals->curtime, fFastStart, fFastEnd, flProgress );
				m_fFastReloadEnd = 0;
				m_fFastReloadStart = 0;

				CBaseCombatCharacter *pOwner = GetOwner();
				if ( pOwner )
				{
					float flMissDelay = MAX( gpGlobals->curtime + 2.0f, m_flNextPrimaryAttack + 1.0f );
					pOwner->SetNextAttack( flMissDelay );
					m_flNextPrimaryAttack = m_flNextSecondaryAttack = flMissDelay;
					m_flReloadFailTime = m_flNextPrimaryAttack - gpGlobals->curtime;
				}

				pMarine->DoAnimationEvent( PLAYERANIMEVENT_RELOAD_FAIL );

				DispatchParticleEffect( "reload_fail", PATTACH_POINT_FOLLOW, this, "muzzle" );

#ifdef GAME_DLL	
				pMarine->GetMarineSpeech()->PersonalChatter(CHATTER_PAIN_SMALL);
#else
				m_bActiveReloadSuccess = false;
				m_bActiveReloadFailure = true;
#endif
			}
		}
	}

#ifdef CLIENT_DLL	
	if ( m_bInReload ) 
	{
		float fStart = m_fReloadStart;
		float fNext = MAX( m_flNextPrimaryAttack, GetOwner() ? GetOwner()->GetNextAttack() : 0 );
		float fTotalTime = fNext - fStart;
		if (fTotalTime <= 0)
			fTotalTime = 0.1f;

		m_fReloadProgress = (gpGlobals->curtime - fStart) / fTotalTime;
	}
	else
	{
		m_fReloadProgress = 0;
	}
	//Msg( "S: %f Reload Progress = %f\n", gpGlobals->curtime, m_fReloadProgress );
#endif //CLIENT_DLL
}

// check player or marine commander's buttons for firing/reload/etc
void CASW_Weapon::ItemPostFrame( void )
{
	//CBasePlayer *pOwner = GetCommander();
	CASW_Marine* pOwner = GetMarine();
	
	if (!pOwner)
		return;

#ifndef CLIENT_DLL
	// if an item is consumable and is set to destroy when the player releases his fire key,
	// this is where we want to remove it from his inventory (when they've run out of ammo)
	bool bUsesClips = UsesClipsForAmmo1();
	bool bHasAmmo = HasAmmo();
	if ( IsConsumable() && DestroyOnButtonRelease() && bUsesClips && !bHasAmmo )
	{
		CBasePlayer *pPlayer = GetCommander();
		if (!pPlayer)
			return;

		// don't remove the item/weapon until the user has relased the fire button
		// this keeps players from firing at things with their newly selected weapon when they dont wish to
		if ( pPlayer->m_afButtonReleased & IN_ATTACK || pPlayer->m_afButtonReleased & IN_ATTACK2  ) 
		{		
			DestroyHeldItem();
			return;
		}
	}
#endif

	bool bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload;
	GetButtons( bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload );

	// check for clearing our firing bool from reloading
	if (m_bInReload && gpGlobals->curtime > m_fReloadClearFiringTime)
	{
		ClearIsFiring();
	}

	if ( m_bShotDelayed && gpGlobals->curtime > m_flDelayedFire )
	{
		DelayedAttack();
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

	if ( bAttack2 && m_flNextSecondaryAttack <= gpGlobals->curtime && gpGlobals->curtime > pOwner->m_fFFGuardTime)
	{
		if ( ((m_fReloadClearFiringTime + GetReloadTime() + 0.02f) >= gpGlobals->curtime || !bOldAttack2) && GetStoredCrit(0) > 0 )
		{
			if ( !IsMeleeWeapon() &&  
				(( UsesClipsForAmmo1() && m_iClip1 <= 0) || ( !UsesClipsForAmmo1() && pOwner->GetAmmoCount(m_iPrimaryAmmoType)<=0 )) )
			{
				HandleFireOnEmpty();
			}
			else if (pOwner->GetWaterLevel() == 3 && m_bFiresUnderwater == false)
			{
				// This weapon doesn't fire underwater
				WeaponSound(EMPTY);
				m_flNextPrimaryAttack = gpGlobals->curtime + 0.2;
				return;
			}
			else
			{				
				m_flNextPrimaryAttack = gpGlobals->curtime;				 
				FireStoredCrit();
				PrimaryAttack();			
				bFired = true;
				m_flNextSecondaryAttack = m_flNextPrimaryAttack;
			}
		}
	}

	/*
	if (bAttack2 && (m_flNextSecondaryAttack <= gpGlobals->curtime) && gpGlobals->curtime > pOwner->m_fFFGuardTime)
	{
		if ( UsesSecondaryAmmo() &&  
			(   ( UsesClipsForAmmo2() && m_iClip2 <= 0) ||
			    ( !UsesClipsForAmmo2() && pOwner->GetAmmoCount(m_iSecondaryAmmoType)<=0 )
				) )
		//if (UsesSecondaryAmmo() && pOwner->GetAmmoCount(m_iSecondaryAmmoType)<=0 )		// this is returning 0 even tho we have some grenades, because our m_iAmmo[3] slot is 0
		{
			if (m_flNextEmptySoundTime < gpGlobals->curtime)
			{
				WeaponSound(EMPTY);
				m_flNextSecondaryAttack = m_flNextEmptySoundTime = gpGlobals->curtime + 0.5;
			}
		}		
		else
		{
			bFired = true;
			SecondaryAttack();

			// Secondary ammo doesn't have a reload animation
			// this code makes secondary ammo come from nowhere!
			
// 			if ( UsesClipsForAmmo2() )
// 			{
// 				// reload clip2 if empty
// 				if (m_iClip2 < 1)
// 				{
// 					pOwner->RemoveAmmo( 1, m_iSecondaryAmmoType );
// 					m_iClip2 = m_iClip2 + 1;
// 				}
// 			}
		}
	}
	*/
	
	if ( !bFired && ( bAttack1 || m_iBurstShotsRemaining > 0 ) && (m_flNextPrimaryAttack <= gpGlobals->curtime) && gpGlobals->curtime > pOwner->m_fFFGuardTime)
	{
		// Clip empty? Or out of ammo on a no-clip weapon?
		if ( !IsMeleeWeapon() &&  
			(( UsesClipsForAmmo1() && m_iClip1 <= 0) || ( !UsesClipsForAmmo1() && pOwner->GetAmmoCount(m_iPrimaryAmmoType)<=0 )) )
		{
			HandleFireOnEmpty();
		}
		else if (pOwner->GetWaterLevel() == 3 && m_bFiresUnderwater == false)
		{
			// This weapon doesn't fire underwater
			WeaponSound(EMPTY);
			m_flNextPrimaryAttack = gpGlobals->curtime + 0.2;
			return;
		}
		else
		{
			//NOTENOTE: There is a bug with this code with regards to the way machine guns catch the leading edge trigger
			//			on the player hitting the attack key.  It relies on the gun catching that case in the same frame.
			//			However, because the player can also be doing a secondary attack, the edge trigger may be missed.
			//			We really need to hold onto the edge trigger and only clear the condition when the gun has fired its
			//			first shot.  Right now that's too much of an architecture change -- jdw
			
			// If the firing button was just pressed, reset the firing time
			if ( pOwner && bAttack1 )
			{
#ifdef CLIENT_DLL
				//Msg("[Client] setting nextprimaryattack to now %f\n", gpGlobals->curtime);
#else
				//Msg("[Server] setting nextprimaryattack to now %f\n", gpGlobals->curtime);
#endif
				 m_flNextPrimaryAttack = gpGlobals->curtime;
				 if ( m_iBurstShotsRemaining == 0 )
				 {
					 m_iBurstShotsRemaining = asw_burst_amount.GetInt();
				 }
			}

			PrimaryAttack();

		}
	}

	if ( m_bIsFiring && !bAttack1 )	// clear our firing var if we don't have the attack button held down (not totally accurate since firing could continue for some time after pulling the trigger, but it's good enough for our purposes)
	{
		m_bIsFiring = false;		// NOTE: Only want to clear primary fire IsFiring bool here (i.e. don't call ClearIsFiring as that'll clear secondary fire too, in subclasses that have it)
		CBasePlayer *pPlayer = GetCommander();
		if ( pPlayer && pPlayer->m_afButtonReleased & IN_ATTACK )
		{
			OnStoppedFiring();
		}
	}

	// -----------------------
	//  Reload pressed / Clip Empty
	// -----------------------
	if ( bReload && UsesClipsForAmmo1())	
	{
		if ( m_bInReload ) 
		{
			// todo: check for a fast reload
			//Msg("Check for fast reload\n");
		}
		else
		{
			// reload when reload is pressed, or if no buttons are down and weapon is empty.
			Reload();
			m_fFireDuration = 0.0f;
		}
	}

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

// just dry fire by default
void CASW_Weapon::SecondaryAttack( void )
{
	// Only the player fires this way so we can cast
	CASW_Player *pPlayer = GetCommander();
	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	if (!pMarine)
		return;

	SendWeaponAnim( ACT_VM_DRYFIRE );
	BaseClass::WeaponSound( EMPTY );
	m_flNextSecondaryAttack = gpGlobals->curtime + 0.5f;
}

//-----------------------------------------------------------------------------
// Purpose: If the current weapon has more ammo, reload it. Otherwise, switch 
//			to the next best weapon we've got. Returns true if it took any action.
//-----------------------------------------------------------------------------
bool CASW_Weapon::ReloadOrSwitchWeapons( void )
{
	//CBasePlayer *pOwner = GetCommander();
	
//	Assert( pOwner );
	CASW_Player *pPlayer = NULL;
	CASW_Marine *pMarine = NULL;
	bool bAutoReload = true;

	pMarine = dynamic_cast<CASW_Marine*>(GetOwner());
	if (pMarine)
	{
		if (pMarine->GetCommander() && pMarine->IsInhabited())
		{
			pPlayer = pMarine->GetCommander();
			bAutoReload = pPlayer->ShouldAutoReload();
		}
	}

	// if (HasAnyAmmo())    // asw add later!
	m_bFireOnEmpty = false;
	if ( UsesClipsForAmmo1() && 
			 (m_iClip1 == 0) && 
			 (GetWeaponFlags() & ITEM_FLAG_NOAUTORELOAD) == false && 
			 bAutoReload && 
			 m_flNextPrimaryAttack < gpGlobals->curtime && 			 
			 m_flNextSecondaryAttack < gpGlobals->curtime && !m_bInReload)
	{
		// if we're successfully reloading, we're done
		if ( Reload() )
		{
			return true;
		}
		else
		{
			ClearIsFiring();
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if this weapon has some ammo
//-----------------------------------------------------------------------------
bool CASW_Weapon::HasAmmo( void )
{
	// Weapons with no ammo types can always be selected
	if ( m_iPrimaryAmmoType == -1 && m_iSecondaryAmmoType == -1  )
		return true;
	if ( GetWeaponFlags() & ITEM_FLAG_SELECTONEMPTY )
		return true;

	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return false;
	return ( m_iClip1 > 0 || pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) || m_iClip2 > 0 || pPlayer->GetAmmoCount( m_iSecondaryAmmoType ) );
}

void CASW_Weapon::PrimaryAttack( void )
{
	// If my clip is empty (and I use clips) start reload
	if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	{		
		Reload();
		return;
	}

	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();

	if (pMarine)		// firing from a marine
	{
		m_bIsFiring = true;
		// MUST call sound before removing a round from the clip of a CMachineGun
		WeaponSound(SINGLE);

		if (m_iClip1 <= AmmoClickPoint())
			BaseClass::WeaponSound( EMPTY );

		// tell the marine to tell its weapon to draw the muzzle flash
		pMarine->DoMuzzleFlash();

		// sets the animation on the weapon model itself
		SendWeaponAnim( GetPrimaryAttackActivity() );

		// sets the animation on the marine holding this weapon
		//pMarine->SetAnimation( PLAYER_ATTACK1 );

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
			info.m_flDamage *= 2.0f;
			if (asw_debug_marine_damage.GetBool())
				Msg("  doubled from nearby leadership to %f\n", info.m_flDamage);
		}
		if (asw_DebugAutoAim.GetBool())
		{
			NDebugOverlay::Line(info.m_vecSrc, info.m_vecSrc + info.m_vecDirShooting * info.m_flDistance, 64, 0, 64, true, 1.0);
		}
#endif

		pMarine->InitDamageAttributeEffects( this );
		pMarine->FireBullets( info );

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
}

bool CASW_Weapon::IsPredicted(void) const
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CASW_Weapon::GetMaxClip1( void ) const
{
	float flMaxClip = float(m_iMaxClip1);
	
	CALL_ATTRIB_HOOK_FLOAT( flMaxClip, mod_clip_size );

	// round up so we don't get 11% increase on a weapon with 100 ammo and only give you 10 extra bullets.
	int iMaxClip = ceil( flMaxClip );

	return iMaxClip;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CASW_Weapon::GetDefaultClip1( void ) const
{
	return GetMaxClip1();
}

float CASW_Weapon::GetFireRate()
{
	float flRate = m_flFireRate;

	CALL_ATTRIB_HOOK_FLOAT( flRate, mod_fire_rate );

	CASW_Marine * pMarine = GetMarine();
	if ( pMarine )
	{
		flRate *= pMarine->GetFireRateModifier() ;
	}

	return flRate;
}

float CASW_Weapon::GetBurnDamage()
{
	return m_flBurnDamage;
}

float CASW_Weapon::GetBurnDuration()
{
	return m_flBurnDuration;
}

// ========================
// reloading
// ========================

float CASW_Weapon::GetReloadTime()
{
	// can adjust for marine's weapon skill here
	float flReloadTime = m_flReloadTime;
	if (GetMarine())
	{
		float fSpeedScale = 1.4f; //MarineSkills()->GetSkillBasedValueByMarine(GetMarine(), ASW_MARINE_SKILL_RELOADING, ASW_MARINE_SUBSKILL_RELOADING_SPEED_SCALE);
		flReloadTime *= fSpeedScale;
	}

	CALL_ATTRIB_HOOK_FLOAT( flReloadTime, mod_reload_time );	

	return flReloadTime;
}

float CASW_Weapon::GetReloadFailTime()
{
	return m_flReloadFailTime;
}

bool CASW_Weapon::Reload( void )
{
	bool bReloaded = ASWReload( GetMaxClip1(), GetMaxClip2(), ACT_VM_RELOAD );

	if (bReloaded)
	{
#ifdef GAME_DLL
		CASW_Marine *pMarine = GetMarine();
		if (pMarine)
		{
			if (pMarine->IsAlienNear())
			{
				pMarine->GetMarineSpeech()->Chatter(CHATTER_RELOADING);
			}
		}
#endif
	}
	return bReloaded;
}

bool CASW_Weapon::ASWReload( int iClipSize1, int iClipSize2, int iActivity )
{
	if (m_bInReload)	// we're already reloading!
	{
		Msg("ASWReload already reloading\n");
		Assert(false);
		return true;
	}

	if ( m_iClip1 >= iClipSize1 )
		return false;

	CBaseCombatCharacter *pOwner = GetOwner();
	if (!pOwner)
		return false;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return false;

	// check marine abilities allow reloading
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		CASW_Weapon_Ability *pAbility = pMarine->GetAbility( i );
		if ( pAbility && !pAbility->AllowedToReload( this ) )
			return false;
	}
	
	// OLD AMMO
	// If I don't have any spare ammo, I can't reload
	if ( pOwner->GetAmmoCount(m_iPrimaryAmmoType) <= 0 )
		return false;	

	bool bReload = false;

	if ( m_bIsFiring )
	{
		OnStoppedFiring();
	}

	// If you don't have clips, then don't try to reload them.
	if ( UsesClipsForAmmo1() )
	{
		// need to reload primary clip?
		// this should always return false as we should never have any ammo that is not in our gun
		// we get clips exclusively from the clips contained in our inventory now - matt
		int primary	= MIN(iClipSize1 - m_iClip1, pOwner->GetAmmoCount(m_iPrimaryAmmoType));
		if ( primary != 0 )
		{
			bReload = true;
		}
		else
		{
			// check if we have clips in our inventory that this gun uses
			CASW_Ammo* pClip = pMarine->GetASWEquippedAmmo(0);
			for ( int i=GetStartInventoryEquipSlot() ; i <= GetEndInventoryBeltSlot(); i++ )
			{
				pClip = pMarine->GetASWEquippedAmmo(i);
				if ( pClip && pClip->CanGiveClipToWeapon(this))
				{
#ifdef CLIENT_DLL
					bReload = true;
#else
					pClip->GiveClipTo( pMarine, this, true );

					// now we've given a clip, check if we can reload
					primary	= MIN(iClipSize1 - m_iClip1, pOwner->GetAmmoCount(m_iPrimaryAmmoType));
					if ( primary != 0 )
					{
						bReload = true;
					}
#endif						
					break;
				}
			}
		}
	}

	if ( UsesClipsForAmmo2() )
	{
		// need to reload secondary clip?
		int secondary = MIN(iClipSize2 - m_iClip2, pOwner->GetAmmoCount(m_iSecondaryAmmoType));
		if ( secondary != 0 )
		{
			bReload = true;
		}
	}

	if ( !bReload )
		return false;

#ifdef GAME_DLL
	if ( GetMarine() && asw_spew_wasted_ammo.GetBool() )		// spew ammo for wasted bullets
	{
		CRecipientFilter filter;
		filter.AddAllPlayers();

		UserMessageBegin( filter, "ASWSpewWastedAmmo" );
			WRITE_SHORT( GetMarine()->entindex() );
			WRITE_SHORT( MIN( m_iClip1, 255 ) );
		MessageEnd();
	}
#endif

#ifdef CLIENT_DLL
	// Fire clientside event when a player changes weapons
	IGameEvent * event = gameeventmanager->CreateEvent( "weapon_reload" );
	if ( event )
	{		
		CASW_Player *pPlayer = NULL;
		pPlayer = pMarine->GetCommander();

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "lost", 0 ); // used to send the amount in the clip (m_iClip1), but we don't lose ammo anymore so I'm sending down 0 - MTW 11/16/09
		event->SetInt( "clipsize", GetMaxClip1() );

		gameeventmanager->FireEventClientSide( event );
	}

	m_bActiveReloadSuccess = false;
	m_bActiveReloadFailure = false;
#endif

	m_fReloadClearFiringTime = gpGlobals->curtime + GetFireRate();

	float flReloadTime = GetReloadTime();
	Msg( "ASWReload reload time: %f\n", flReloadTime );

	// check for fast reload
	float flChance = 0;
	float fDiceRoll = 0;
	if ( CBaseEntity::GetPredictionRandomSeed() != -1 )
	{
		// if we're predicting, use a shared float
		fDiceRoll = SharedRandomFloat("FastReload", 0.0f, 1.0f);
	}
	else
	{
		fDiceRoll = RandomFloat( 0.0f, 1.0f );
	}
	CALL_ATTRIB_HOOK_FLOAT( flChance, mod_critical_fast_reload );
	if ( asw_always_fast_reload.GetInt() == 1 )
	{
		flChance = 1.0f;
	}
	if ( fDiceRoll < flChance )
	{
		flReloadTime = 0.3f;
		// do fast reload effect
#ifdef CLIENT_DLL
		if ( prediction->InPrediction() && prediction->IsFirstTimePredicted() )
		{
#endif
			DispatchParticleEffect( "fast_reload", PATTACH_POINT_FOLLOW, pMarine, "melee_right_hand" );
			EmitSound( "ASW_Weapon.FastReload" );		
#ifdef CLIENT_DLL
		}
#endif
	}
	if ( asw_always_fast_reload.GetBool() )
	{
		Msg( "%s:%d:%f reloadtime is %f diceroll %f flChance = %f\n", IsServerDll() ? "S" : "C", gpGlobals->tickcount, gpGlobals->curtime, flReloadTime, fDiceRoll, flChance );
	}

	float flSequenceEndTime = gpGlobals->curtime + flReloadTime;
	pOwner->SetNextAttack( flSequenceEndTime );
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = flSequenceEndTime;
	//Msg("  Setting nextprimary attack time to %f from aswreload\n", m_flNextPrimaryAttack);

	m_bInReload = true;	

	// old style fast reload timings (not used currently)
	//  assuming 2.8 base reload time
	//    ~0.29 
	RandomSeed( CBaseEntity::GetPredictionRandomSeed() & 255 );	
	m_fReloadStart = gpGlobals->curtime;
	m_fFastReloadStart = gpGlobals->curtime + (random->RandomFloat(0.45f, 0.60f) * flReloadTime);
	m_fFastReloadEnd = m_fFastReloadStart + (random->RandomFloat(0.1f, 0.15f) * flReloadTime);

	SendReloadEvents();
	return true;
}


void CASW_Weapon::SendReloadEvents()
{
	CASW_Marine *marine = dynamic_cast<CASW_Marine*>(GetOwner());
	if (!marine)
		return;
	
#ifdef CLIENT_DLL
	if (marine->IsAnimatingReload())	// don't play the anim twice
		return;
#else
	//CASW_GameStats.Event_MarineReloading( marine, GetClassname() );
#endif

	// Make the player play his reload animation. (and send to clients)
	marine->DoAnimationEvent( PLAYERANIMEVENT_RELOAD );
}

// function unused (done by CASW_Marine::Weapon_Switch instead?)
void CASW_Weapon::SendWeaponSwitchEvents()
{
	CASW_Marine *marine = dynamic_cast<CASW_Marine*>(GetOwner());
	if (!marine)
		return;

	// Make the player play his reload animation. (and send to clients)
	marine->DoAnimationEvent( PLAYERANIMEVENT_WEAPON_SWITCH );
}

bool CASW_Weapon::IsReloading() const
{
	return m_bInReload;
}

// fixme: technically this returns if we're firing or anything else that stops firing (except reloading, which is checked for)
bool CASW_Weapon::IsFiring()// const
{
	return m_bIsFiring;
}

void CASW_Weapon::GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool &bOldAttack2, bool& bReload, bool& bOldReload )
{
	CASW_Marine *pMarine = GetMarine();
	if (!pMarine)
		return;

	if (pMarine->IsControllingTurret() || (pMarine->GetFlags() & FL_FROZEN)
			|| (gpGlobals->curtime < pMarine->GetStopTime()) )	// don't allow firing when frozen/stopped from a pickup/kick
	{
		bAttack1 = false;
		bOldAttack1 = false;
		bAttack2 = false;
		bOldAttack2 = false;
		bReload = false;
		bOldReload = false;
	}
	else if (pMarine->IsInhabited() && pMarine->GetCommander())
	{
		bAttack1 = !!(pMarine->GetCommander()->m_nButtons & IN_ATTACK);
		bOldAttack1 = !!(pMarine->m_nOldButtons & IN_ATTACK);
		bAttack2 = !!(pMarine->GetCommander()->m_nButtons & IN_ATTACK2);
		bOldAttack2 = !!(pMarine->m_nOldButtons & IN_ATTACK2);
		bReload = !!(pMarine->GetCommander()->m_nButtons & IN_RELOAD);
		bOldReload = !!(pMarine->m_nOldButtons & IN_RELOAD);

		if ( pMarine->GetCurrentMeleeAttack() )
		{
			bAttack1 = bAttack2 = false;
		}
	}
	else
	{
		// does our uninhabited marine want to fire?
#ifdef GAME_DLL
		bAttack1 = pMarine->AIWantsToFire();
		bOldAttack1 = false;
		bAttack2 = pMarine->AIWantsToFire2();
		bOldAttack2 = false;
		bReload = pMarine->AIWantsToReload();
		bOldReload = false;
#else
		bAttack1 = false;
		bOldAttack1 = false;
		bAttack2 = false;
		bOldAttack2 = false;
		bReload = false;
		bOldReload = false;
#endif
	}

	// inhibit left clicks when player is casting an ability
	if ( pMarine->IsFiringInhibited() )
	{
		bAttack1 = false;
	}
}

bool CASW_Weapon::IsConsumable( void )
{ 
	CASW_WeaponInfo* pWepData = ASWEquipmentList()->GetWeaponDataFor( GetClassname() );
	if ( !pWepData )
		return false;
	
	return pWepData->m_bIsConsumable;
}  

bool CASW_Weapon::ShouldMarineMoveSlow()
{
	return (IsReloading() || IsFiring());
}

void CASW_Weapon::ClearIsFiring()
{
	m_bIsFiring = false;
}


bool CASW_Weapon::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	if ( m_bIsFiring )
	{
		OnStoppedFiring();
	}

	ClearIsFiring();

	CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(GetOwner());

	// check if our offhand item is doing an offhand delayed attack, cancel it if so
	if (pMarine && pMarine->GetASWWeapon(2) && pMarine->GetASWWeapon(2)->m_bShotDelayed)	// cancel throwing if we're switching out
	{
		pMarine->GetASWWeapon(2)->m_bShotDelayed = false;
	}

	// show our right hand when we put weapons away
	if ( pMarine )
	{
		int iRightHand = pMarine->FindBodygroupByName( "right_hand" );
		pMarine->SetBodygroup( iRightHand, 0 );
	}

#ifdef CLIENT_DLL
	m_bActiveReloadSuccess = false;
	m_bActiveReloadFailure = false;
#endif

	return BaseClass::Holster( pSwitchingTo );	
}

void CASW_Weapon::FinishReload( void )
{
	CBaseCombatCharacter *pOwner = GetOwner();

	if (pOwner)
	{
		// If I use primary clips, reload primary
		if ( UsesClipsForAmmo1() )
		{
			// asw: throw away what's in the clip currently
			// OLD AMMO
			// we treat the ammo on the marine as "clips" each clip fills up the gun to it's max 
			// and we only remove one "clip" from the marine
			//m_iClip1 = 0;
			//int primary	= MIN( GetMaxClip1() - m_iClip1, pOwner->GetAmmoCount(m_iPrimaryAmmoType));	
			//m_iClip1 += primary;

			// OLD METHOD: 1 "clip" = full clip in the gun
			// this method is no longer used - MTW 11/16/09
			//m_iClip1 = GetMaxClip1();
			//pOwner->RemoveAmmo( 1, m_iPrimaryAmmoType );

			// we're testing with the standard method of displaying the total bullet count that can be reloaded anytime with no penalty
			int primary	= MIN( GetMaxClip1() - m_iClip1, pOwner->GetAmmoCount(m_iPrimaryAmmoType));	
			m_iClip1 += primary;
			pOwner->RemoveAmmo( primary, m_iPrimaryAmmoType );
		}

		// If I use secondary clips, reload secondary
		if ( UsesClipsForAmmo2() )
		{
			int secondary = MIN( GetMaxClip2() - m_iClip2, pOwner->GetAmmoCount(m_iSecondaryAmmoType));
			m_iClip2 += secondary;
			pOwner->RemoveAmmo( secondary, m_iSecondaryAmmoType );
		}

		if ( m_bReloadsSingly )
		{
			m_bInReload = false;
		}
#ifdef CLIENT_DLL
		m_bActiveReloadSuccess = false;
		m_bActiveReloadFailure = false;
#endif
	}
}

void CASW_Weapon::SetWeaponVisible( bool visible )
{
#ifdef CLIENT_DLL
	//Msg("[C] %s SetWeaponVisible %d\n", GetClassname(), visible);
#else
	//Msg("[S] %s SetWeaponVisible %d\n", GetClassname(), visible);
#endif
	BaseClass::SetWeaponVisible(visible);
}

#define ASW_WEAPON_SWITCH_TIME 0.25
void CASW_Weapon::ApplyWeaponSwitchTime()
{
	// play weaponswitch sound
	if (ASWGameRules() && ASWGameRules()->GetGameState() >= ASW_GS_INGAME)
	{
		WeaponSound(SPECIAL3);	
	}
	float flSequenceEndTime = gpGlobals->curtime + ASW_WEAPON_SWITCH_TIME;
	CBaseCombatCharacter *pOwner = GetOwner();
	if (pOwner)
		pOwner->SetNextAttack( flSequenceEndTime );
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = flSequenceEndTime;
}

const float CASW_Weapon::GetAutoAimAmount()
{
	return AUTOAIM_2DEGREES;
}

// dot has to be lower than this to count
const float CASW_Weapon::GetVerticalAdjustOnlyAutoAimAmount()
{
	return 0.66f;
}

void CASW_Weapon::Precache()
{
	BaseClass::Precache();	

	PrecacheModel( "models/swarm/Bayonet/bayonet.mdl" );
	PrecacheScriptSound("ASW_Rifle.ReloadA");
	PrecacheScriptSound("ASW_Rifle.ReloadB");
	PrecacheScriptSound("ASW_Rifle.ReloadC");
	PrecacheScriptSound("ActiveReload.Success");
	PrecacheScriptSound("ActiveReload.Miss");
	//

	// find equipment list index
	if (ASWEquipmentList())
	{
		if (GetWeaponInfo()->m_bExtra)
			m_iEquipmentListIndex = ASWEquipmentList()->GetExtraIndex(GetClassname());	
		else
			m_iEquipmentListIndex = ASWEquipmentList()->GetRegularIndex(GetClassname());
	}

	// see if we have a script created item to get our data from
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>(GetAttributeContainer()->GetItem());
	if ( pItem && pItem->IsValid() )
	{
		PrecacheModel( pItem->GetPlayerDisplayModel() );
		PrecacheModel( pItem->GetInventoryModel() );

		if ( Q_stricmp( pItem->GetMuzzleEffectName(), "" ) )
			PrecacheParticleSystem( pItem->GetMuzzleEffectName() );
		if ( Q_stricmp( pItem->GetTracerEffectName(), "" ) )
			PrecacheParticleSystem( pItem->GetTracerEffectName() );

		PrecacheParticleSystem( "muzzle_charged_crit" );
	}

	if ( GetWeaponInfo() )
	{
		if ( GetWeaponInfo()->m_szPickupSound && GetWeaponInfo()->m_szPickupSound[0] )
		{
			PrecacheScriptSound( GetWeaponInfo()->m_szPickupSound );
		}
		if ( GetWeaponInfo()->m_szLootDropSound && GetWeaponInfo()->m_szLootDropSound[0] )
		{
			PrecacheScriptSound( GetWeaponInfo()->m_szLootDropSound );
		}
	}
	PrecacheScriptSound( "Drop.Fly" );		// weapon start drop sound

}

const CASW_WeaponInfo* CASW_Weapon::GetWeaponInfo() const
{
	return dynamic_cast<const CASW_WeaponInfo*>(&GetWpnData());
}

bool CASW_Weapon::SendWeaponAnim(int iActivity)
{
	// no animations in 3rd person unless subclasses decide to have them
	return BaseClass::SendWeaponAnim( iActivity );
}

void CASW_Weapon::Equip(CBaseCombatCharacter *pOwner)
{
	BaseClass::Equip(pOwner);

	SetModel( GetViewModel() );
	m_nSkin = GetPlayerModelSkin();	
	CheckProvideAttributes();
}

void CASW_Weapon::CheckProvideAttributes()
{
	if ( WeaponShouldProvideAttributes() )
	{
		IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
		if ( pOwnerAttribInterface )
		{
			pOwnerAttribInterface->GetAttributeManager()->AddProvider( this );
			if ( asw_debug_providers.GetBool() )
			{
				Msg( "AddProvider %d %s\n", entindex(), GetClassname() );
			}
		}
	}
}

void CASW_Weapon::CheckRemoveAttributes()
{
	if ( WeaponShouldProvideAttributes() )
	{
		IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
		if ( pOwnerAttribInterface )
		{
			pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
			if ( asw_debug_providers.GetBool() )
			{
				Msg( "RemoveProvider %d %s\n", entindex(), GetClassname() );
			}
		}
	}
}


float CASW_Weapon::GetTurnRateModifier()
{
	if (IsFiring())
		return 0.5f;

	return 1.0f;
}

int CASW_Weapon::ASW_SelectWeaponActivity(int idealActivity)
{
	switch( idealActivity )
	{
		case ACT_WALK:			idealActivity = ACT_WALK_AIM_RIFLE; break;
		case ACT_RUN:			idealActivity = ACT_RUN_AIM_RIFLE; break;
		case ACT_IDLE:			idealActivity = ACT_IDLE_RIFLE; break;
		case ACT_IDLE_AGITATED:	idealActivity = ACT_IDLE_AIM_RIFLE; break;
		case ACT_RELOAD:		idealActivity = ACT_RELOAD_RIFLE; break;
		case ACT_RANGE_ATTACK1:	idealActivity = ACT_RANGE_ATTACK_RIFLE; break;
		case ACT_CROUCHIDLE:	idealActivity = ACT_CROUCH_IDLE_RIFLE; break;			
		case ACT_JUMP:			idealActivity = ACT_JUMP_RIFLE; break;
	}
	return idealActivity;
}

bool CASW_Weapon::SupportsBayonet()
{
	return false;
}

void CASW_Weapon::AdjustMovementScale( float &flMovementScale )
{
	flMovementScale *= ( ShouldMarineMoveSlow() ? 0.5f : 1.0f );
}

float CASW_Weapon::GetWeaponDamage( CBaseEntity *pTarget )
{
	// we're passing in a target for when we support resistances so we can skip damage of a certain type
	float flDamage = m_flDamage;
	//if (GetMarine())
		//flDamage = MarineSkills()->GetSkillBasedValueByMarine(GetMarine(), ASW_MARINE_SKILL_ACCURACY, ASW_MARINE_SUBSKILL_ACCURACY_RIFLE_DMG);
	
	//CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_damage );
	//ApplyExtraWeaponDamage( flDamage, pTarget );

	// NOTE: this call incorporates what used to be ApplyExtraWeaponDamage to get the total damagwe deal including our attribute modifiers
	// it has been moved to ASWGameRules so we can call the same function from the hud for the tooltips (and potentially other things)
	flDamage = ASWGameRules()->GetTotalWeaponDamage( flDamage, this );

	return flDamage;
}

/*
void CASW_Weapon::ApplyExtraWeaponDamage( float &flDamage, CBaseEntity *pTarget )
{
	// we're passing in a target for when we support resistances so we can skip damage of a certain type

	// this is the default damage that we want to save off
	float flStartDamage = flDamage;
	
	// this is the number that we want to mod
	float flModdedDamage = flDamage;
	// TODO: check if the target is resistant to this type of damage
	CALL_ATTRIB_HOOK_FLOAT( flModdedDamage, mod_fire_damage );
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;

	flModdedDamage = flStartDamage;
	CALL_ATTRIB_HOOK_FLOAT( flModdedDamage, mod_electric_damage );
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;

	flModdedDamage = flStartDamage;
	CALL_ATTRIB_HOOK_FLOAT( flModdedDamage, mod_freeze_damage );
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;

	flModdedDamage = flStartDamage;
	CALL_ATTRIB_HOOK_FLOAT( flModdedDamage, mod_chem_damage );
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;
}
*/

void CASW_Weapon::FireStoredCrit( void )
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
		return;

	CASW_Marine *pMarine = pPlayer->GetMarine();
	if ( pMarine )
	{
		pMarine->m_bFiringStoredCrit = true;
	}
}

void CASW_Weapon::AddStoredCrit( int iType )
{
	// if we stored a crit recently, don't store another one if the last one happened a very short time ago
	// this specifically is here to keep shot guns from storing crits for every bullet it fired in the burst
	if ( m_fLastStoredCrit + 0.05f >= gpGlobals->curtime )
		return;

	for ( int i = 0; i < ASW_MAX_STORED_CRITS; i++ )
	{
		if ( m_iCrits[i] == 0 )
		{
			m_iCrits.Set( i, iType );
			m_fLastStoredCrit = gpGlobals->curtime;
			break;
		}	
	}

#ifndef CLIENT_DLL
	IGameEvent * event = gameeventmanager->CreateEvent( "crit_earned" );
	if ( event )
	{
		CASW_Marine *pMarine = dynamic_cast< CASW_Marine * >( GetOwner() );
		CASW_Player *pPlayer = ( pMarine ? pMarine->GetCommander() : NULL );
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		gameeventmanager->FireEvent( event );
	}
#endif
}

int CASW_Weapon::GetStoredCrit( int nIndex )
{
	if ( nIndex < 0 || nIndex >= ASW_MAX_STORED_CRITS )
		return 0;

	return m_iCrits.Get(nIndex);
}

void CASW_Weapon::UseStoredCrit( void )
{
	for ( int i = 1; i < ASW_MAX_STORED_CRITS; i++ )
	{
		m_iCrits.Set( i-1, m_iCrits.Get(i) );
		m_iCrits.Set( i, 0 );
	}

	// push the next attack out a bit to make the crit more special
	m_flNextPrimaryAttack = MAX( m_flNextPrimaryAttack + 0.25f, m_flNextPrimaryAttack );

#ifndef CLIENT_DLL
	IGameEvent * event = gameeventmanager->CreateEvent( "crit_used" );
	if ( event )
	{
		CASW_Marine *pMarine = dynamic_cast< CASW_Marine * >( GetOwner() );
		CASW_Player *pPlayer = ( pMarine ? pMarine->GetCommander() : NULL );
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		gameeventmanager->FireEvent( event );
	}
#endif
}

bool CASW_Weapon::HasStoredCrits( void )
{
	return false;
}

const char *CASW_Weapon::GetASWShootSound( int iIndex, int &iPitch )
{
	if ( iIndex == SINGLE || iIndex == SINGLE_NPC )
	{
		iIndex = IsCarriedByLocalPlayer() ? SINGLE : SINGLE_NPC;
	}

	if ( iIndex == WPN_DOUBLE || iIndex == DOUBLE_NPC )
	{
		iIndex = IsCarriedByLocalPlayer() ? WPN_DOUBLE : DOUBLE_NPC;
	}

	if ( iIndex == RELOAD || iIndex == RELOAD_NPC )
	{
		iIndex = IsCarriedByLocalPlayer() ? RELOAD : RELOAD_NPC;

		// play the weapon sound according to marine skill
		int iSkill = 0; //MarineSkills()->GetSkillBasedValueByMarine(GetMarine(), ASW_MARINE_SKILL_RELOADING, ASW_MARINE_SUBSKILL_RELOADING_SOUND);
		switch (iSkill)
		{
		case 5: return GetWpnData().aShootSounds[ FAST_RELOAD ]; break;
		case 4: iPitch = 120; return GetWpnData().aShootSounds[ iIndex ]; break;
		case 3: iPitch = 115; return GetWpnData().aShootSounds[ iIndex ]; break;
		case 2: iPitch = 110; return GetWpnData().aShootSounds[ iIndex ]; break;
		case 1: iPitch = 105; return GetWpnData().aShootSounds[ iIndex ]; break;
		default: return GetWpnData().aShootSounds[ iIndex ]; break;
		};
	}
	return GetShootSound( iIndex );
}

void CASW_Weapon::WeaponSound( WeaponSound_t sound_type, float soundtime /* = 0.0f */ )
{
	//asw hack - don't allow normal reloading sounds to be triggered, since we fire them from the marine's reloading animation anim event
	if (sound_type == RELOAD)
		return;

	if (sound_type == SPECIAL2)
		sound_type = RELOAD;
	// If we have some sounds from the weapon classname.txt file, play a random one of them
	int iPitch = 100;
	const char *shootsound = GetASWShootSound( sound_type, iPitch );
	//Msg("%s:%f WeaponSound %d %s\n", IsServer() ? "S" : "C", gpGlobals->curtime, sound_type, shootsound);
	if ( !shootsound || !shootsound[0] )
		return;	

	CSoundParameters params;
	if ( !GetParametersForSound( shootsound, params, NULL ) )
		return;

	EmitSound_t playparams(params);
	if (soundtime != 0)
		playparams.m_flSoundTime = soundtime;
	playparams.m_nPitch = iPitch;

	CASW_Player *pPlayer = GetCommander();

	if ( params.play_to_owner_only )
	{
		// Am I only to play to my owner?
		if ( GetOwner() && pPlayer && pPlayer->GetMarine() == GetOwner() )
		{
			CSingleUserRecipientFilter filter( pPlayer );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound(filter, GetOwner()->entindex(), playparams);
			//EmitSound( filter, GetOwner()->entindex(), shootsound, NULL, soundtime );
		}
	}
	else
	{
		// Play weapon sound from the owner
		if ( GetOwner() )
		{
			CPASAttenuationFilter filter( GetOwner(), params.soundlevel );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound(filter, GetOwner()->entindex(), playparams);

#if !defined( CLIENT_DLL )
			if( sound_type == EMPTY )
			{
				CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), SOUNDENT_VOLUME_EMPTY, 0.2, GetOwner() );
			}
#endif
		}
		// If no owner play from the weapon (this is used for thrown items)
		else
		{
			CPASAttenuationFilter filter( this, params.soundlevel );
			if ( IsPredicted() && CBaseEntity::GetPredictionPlayer() )
			{
				filter.UsePredictionRules();
			}
			EmitSound( filter, entindex(), shootsound, NULL, soundtime ); 
		}
	}
}

// no autoswitching our weapons
bool CASW_Weapon::AllowsAutoSwitchFrom( void ) const
{
	return false;
}

int CASW_Weapon::AmmoClickPoint()
{
	return 6;
}

// user message based tracer type
const char* CASW_Weapon::GetUTracerType()
{
	return "ASWUTracer";
}

void CASW_Weapon::UpdateOnRemove( void )
{
#ifdef CLIENT_DLL
	if (m_hLaserSight.Get())
	{
		UTIL_Remove( m_hLaserSight );
	}
#endif
	CheckRemoveAttributes();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Dropped weapon functions
//-----------------------------------------------------------------------------

bool CASW_Weapon::AllowedToPickup( CASW_Marine *pMarine )
{
	if (!pMarine || !ASWGameRules() || !pMarine->GetMarineResource())
		return false;

	// check if we're swapping for an existing item
	//int index = pMarine->GetWeaponPositionForPickup(GetClassname());
	//CASW_Weapon* pWeapon = pMarine->GetASWWeapon(index);
	//const char* szSwappingClass = pWeapon ? pWeapon->GetClassname() : "";

	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem )
	{
		if ( m_fAssignedPickupDenyTime > gpGlobals->curtime )
		{
			if ( asw_assigned_item_deny_pickup.GetInt() == 1 && !pItem->IsUsableByMarineClass( pMarine ) )
				return false;
			else if ( asw_assigned_item_deny_pickup.GetInt() == 2 )
			{
				CASW_Player *pPlayer = pMarine->GetCommander();
				if ( pPlayer && m_iAssignedToPlayer != pPlayer->entindex() )
					return false;
			}
		}
	}

	return true;
}

bool CASW_Weapon::IsUsable(CBaseEntity *pUser)
{
	return (!IsBeingCarried() && pUser && pUser->GetAbsOrigin().DistTo(GetAbsOrigin()) < ASW_MARINE_USE_RADIUS);	// near enough?
}

void CASW_Weapon::OnStoppedFiring()
{
	
}

int CASW_Weapon::LookupAttachment( const char *pAttachmentName )
{
	// skip over the special basecombatweapon lookup that always uses the world model instead of the current model
	return BaseClass::BaseClass::LookupAttachment( pAttachmentName );
}

// This is called when a weapon is equipped and when a weapon is dropped
//  It should return the same result for both of these cases.
bool CASW_Weapon::WeaponShouldProvideAttributes()
{
	return true;
}

#if !defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: Draw any debug text overlays
//-----------------------------------------------------------------------------
int CASW_Weapon::DrawDebugTextOverlays( void )
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if ( m_debugOverlays & OVERLAY_TEXT_BIT )
	{
		NDebugOverlay::EntityText( entindex(), text_offset, UTIL_VarArgs( "Skin: %d\n", m_nSkin ), 0 );
		text_offset++;
	}
	return text_offset;
}
#endif // !CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CASW_Weapon::GetViewModel( int /*viewmodelindex = 0 -- this is ignored in the base class here*/ ) const
{
	if ( m_pPlayerWeaponModel != NULL )
		return m_pPlayerWeaponModel;

	return GetWpnData().szViewModel;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CASW_Weapon::GetWorldModel( void ) const
{
	if ( m_pWorldWeaponModel != NULL )
		return m_pWorldWeaponModel;

	return GetWpnData().szWorldModel;
}

int CASW_Weapon::GetPlayerModelSkin( void )
{
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem && pItem->IsValid() )
	{	
		return pItem->GetPlayerModelSkin();
	}

	return GetWeaponInfo()->m_iPlayerModelSkin;
}

int CASW_Weapon::GetWorldModelSkin( void )
{
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem && pItem->IsValid() )
	{	
		return pItem->GetInventoryModelSkin();
	}

	return GetWeaponInfo()->m_iWorldModelSkin;
}

bool CASW_Weapon::IsIdentified( void )
{
	if ( asw_use_item_identification.GetBool() == false )
		return true;

	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem && (pItem->IsAmmo() || pItem->IsSuitAbility()) )
		return true;

	if ( GetWeaponInfo()->m_bIsConsumable )
		return true;

	return m_bIsIdentified;
}

// TODO: Return the name from our script item?
const char *CASW_Weapon::GetPrintName( void ) const
{
	return "TODO: Return the name from our script item";
}

const char *CASW_Weapon::GetEquipIconName()
{
	const CASW_WeaponInfo* pInfo = GetWeaponInfo();
	if (pInfo)
	{
		return pInfo->szEquipIcon;
	}

	return NULL;
}


void CASW_Weapon::StudioFrameAdvance()
{
	// if weapon is being animated by the marine, then don't do anything here
	if ( GetWeaponInfo() && GetWeaponInfo()->m_bAnimationFromMarine )
		return;

	BaseClass::StudioFrameAdvance();
}
