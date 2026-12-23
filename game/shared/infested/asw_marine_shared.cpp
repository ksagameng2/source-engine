#include "cbase.h"

#ifdef CLIENT_DLL
	#include "c_asw_marine.h"
	#include "c_asw_weapon.h"
	#include "c_asw_player.h"
	#include "c_asw_marine_resource.h"	
	#include "iasw_client_vehicle.h"
	#include "c_te_effect_dispatch.h"
	#include "c_asw_fx.h"
	#include "c_asw_pickup_weapon.h"
	#include "c_asw_shield_bug.h"
	#include "c_asw_ammo.h"
	#include "c_asw_door.h"
	#include "igameevents.h"
	#define CASW_Simple_Alien C_ASW_Simple_Alien
	#define CASW_Pickup_Weapon C_ASW_Pickup_Weapon
	#define CAI_BaseNPC C_AI_BaseNPC
	#define CASW_Door C_ASW_Door
#else
	#include "te_effect_dispatch.h"
	#include "asw_marine.h"
	#include "asw_weapon.h"
	#include "asw_player.h"
	#include "asw_marine_resource.h"
	#include "iasw_vehicle.h"
	#include "iservervehicle.h"
	#include "asw_pickup_weapon.h"
	#include "asw_ammo.h"
	#include "asw_generic_emitter_entity.h"
	#include "soundenvelope.h"
	#include "particle_parse.h"
	#include "asw_door.h"
	#include "asw_pet.h"
#endif
#include "game_timescale_shared.h"
#include "asw_marine_gamemovement.h"
#include "asw_trace_filter_melee.h"
#include "asw_gamerules.h"
#include "ai_debug_shared.h"
#include "takedamageinfo.h"
#include "decals.h"
#include "shot_manipulator.h"
#include "effect_dispatch_data.h"
#include "asw_marine_profile.h"
#include "asw_remote_turret_shared.h"
#include "obstacle_pushaway.h"
#include "bone_setup.h"
#include "ammodef.h" 
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "fmtstr.h"
#include "collisionutils.h"
#include "coordsize.h"
#include "asw_melee_system.h"
#include "eventlist.h"
#include "asw_weapon_ability_buff.h"
#include "asw_util_shared.h"
#include "asw_weapon_effectvolume_shared.h"	
#include "asw_weapon_melee_shared.h"
#include "asw_weapon_shared.h"
#include "asw_takedamage.h"
#include "asw_trace_filter_shot.h"
#include "shake.h"
//#include "asw_item_ammoclip_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// the amount of damage required to make an alien always gib
#define ASW_GIB_DAMAGE_LIMIT 200

#ifdef GAME_DLL
extern int	g_sModelIndexFireball;			// (in combatweapon.cpp) holds the index for the smoke cloud
extern ConVar ai_show_hull_attacks;
ConVar asw_melee_knockback_up_force( "asw_melee_knockback_up_force", "1.0", FCVAR_CHEAT );
#endif
extern ConVar ai_debug_shoot_positions;
extern ConVar asw_melee_debug;
extern ConVar asw_debug_marine_damage;
extern ConVar asw_marine_ff;
ConVar asw_leadership_radius("asw_leadership_radius", "600", FCVAR_REPLICATED, "Radius of the leadership field around NCOs with the leadership skill");
ConVar asw_marine_speed_scale_easy("asw_marine_speed_scale_easy", "0.96", FCVAR_REPLICATED);
ConVar asw_marine_speed_scale_normal("asw_marine_speed_scale_normal", "1.0", FCVAR_REPLICATED);
ConVar asw_marine_speed_scale_melee("asw_marine_speed_scale_melee", "1.1", FCVAR_REPLICATED);
ConVar asw_marine_speed_scale_hard("asw_marine_speed_scale_hard", "1.0", FCVAR_REPLICATED);
ConVar asw_marine_speed_scale_insane("asw_marine_speed_scale_insane", "1.0", FCVAR_REPLICATED);
ConVar asw_marine_box_collision("asw_marine_box_collision", "1", FCVAR_REPLICATED);
ConVar asw_allow_hull_shots("asw_allow_hull_shots", "1", FCVAR_REPLICATED);
ConVar asw_marine_fear_camera_factor("asw_marine_fear_camera_factor", "0.4", FCVAR_CHEAT | FCVAR_REPLICATED, "The camera moves to the factor of the normal distance when at maximum fear.");
ConVar asw_item_hotbar_hud("asw_item_hotbar_hud", "1", FCVAR_REPLICATED, "Draw the HUD in hotbar mode or not");
ConVar asw_sentry_gun_autobuild( "asw_sentry_gun_autobuild", "1", FCVAR_REPLICATED | FCVAR_CHEAT, "Sentry will build itself" );
ConVar asw_marine_death_parasite( "asw_marine_death_parasite", "25", FCVAR_CHEAT | FCVAR_REPLICATED, "Use parasite mechanic for marine death (instead of dying outright). Specifies number of seconds it takes to die." );
ConVar asw_instant_power_recharge( "asw_instant_power_recharge", "1", FCVAR_CHEAT | FCVAR_REPLICATED, "Refill suit power instantly when the recharge timer is up, as opposed to one point at a time." );
ConVar asw_power_recharge_percentage( "asw_power_recharge_percentage", "1.0", FCVAR_CHEAT | FCVAR_REPLICATED, "Refill suit power up to this percentage over time. Less that 1 means players need to collect orange crystals reach max." );
ConVar asw_new_melee_model ( "asw_new_melee_model", "1", FCVAR_REPLICATED | FCVAR_CHEAT, "turn on the new melee model");
ConVar asw_scanner_range( "asw_scanner_range", "1600", FCVAR_CHEAT | FCVAR_REPLICATED, "Range of scanner on minimap" );
ConVar asw_weapon_crit_chance( "asw_weapon_crit_chance", "0.01", FCVAR_CHEAT | FCVAR_REPLICATED, "Base chance weapons will crit" );
ConVar asw_health_recharge_enabled( "asw_health_recharge_enabled", "0", FCVAR_CHEAT, "Should health recharge automatically after a time?" );
ConVar asw_health_recharge_delay( "asw_health_recharge_delay", "15.0", FCVAR_CHEAT, "How long after last taking damage does the marine's health recharge?" );
extern ConVar asw_stim_time_scale;

static const float ASW_MARINE_MELEE_HULL_TRACE_Z = 32.0f;

int CASW_Marine::Weapon_GetSlot( const char *pszWeapon, int iSubType ) const
{
	int iLeastSlot = -1;

	for ( int i = 0; i < MAX_WEAPONS; i++ ) 
	{
		CASW_Weapon *pWeapon = dynamic_cast<CASW_Weapon*>( GetWeapon( i ) );
		if ( pWeapon && FClassnameIs( pWeapon, pszWeapon ) )
		{
			// Make sure it matches the subtype
			if ( pWeapon->GetSubType() == iSubType )
			{
				// Get the belt slot
				int iSlot = GetWeaponIndex( pWeapon );

				if ( iLeastSlot == -1 || iSlot < iLeastSlot )
				{
					// Use the least one just in case we have duplicates in a weird order
					iLeastSlot = iSlot;
				}
			}
		}
	}

	return iLeastSlot;
}

bool CASW_Marine::Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex /*=0*/ ) 
{
	if ( GetHealth() <= 0 )
		return false;

	// check we're actually carrying this weapon in one of our 3 marine slots
	bool bFound = false;
	for ( int i = 0 ; i < GetInventoryEquipSlots() ; i++ )
	{
		if ( pWeapon == GetWeapon( i ) )
		{
			bFound = true;
			break;
		}
	}
	if ( !bFound )
		return false;

	if (BaseClass::Weapon_Switch( pWeapon, viewmodelindex ))
	{
		if (pWeapon != GetLastWeaponSwitchedTo() && ASWGameRules() && ASWGameRules()->GetGameState() >= ASW_GS_INGAME )
		{
			m_hLastWeaponSwitchedTo = pWeapon;
			DoAnimationEvent( PLAYERANIMEVENT_WEAPON_SWITCH );
		}

		// hide our right hand if the new weapons wants it
		CASW_Weapon *pASWWeapon = dynamic_cast<CASW_Weapon*>( pWeapon );
		if ( pASWWeapon && pASWWeapon->GetWeaponInfo() && pASWWeapon->GetWeaponInfo()->m_bHideRightHand )
		{
			int iRightHand = FindBodygroupByName( "right_hand" );
			SetBodygroup( iRightHand, 1 );
		}

		if (pASWWeapon)
		{
			pASWWeapon->ApplyWeaponSwitchTime();
		}

#ifdef CLIENT_DLL
		// Fire clientside event when a player changes weapons
		IGameEvent * event = gameeventmanager->CreateEvent( "item_select" );
		if ( event )
		{
			CASW_Player *pPlayer = GetCommander();

			event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
			event->SetInt( "entindex", pWeapon->entindex() );
			event->SetString( "classname", pWeapon->GetName() );

			gameeventmanager->FireEventClientSide( event );
		}
#endif

		return true;
	}
	
	return false;
}

// allow switching to weapons with no ammo
bool CASW_Marine::Weapon_CanSwitchTo( CBaseCombatWeapon *pWeapon )
{
	//if ( !pWeapon->HasAnyAmmo() && !GetAmmoCount( pWeapon->m_iPrimaryAmmoType ) )
		//return false;
	CASW_Weapon* pASWWeapon = dynamic_cast<CASW_Weapon*>(pWeapon);
	if (pASWWeapon && !pASWWeapon->ASWCanBeSelected())
		return false;

	if ( !pWeapon->CanDeploy() )
		return false;
	
	if ( GetActiveWeapon() )
	{
		if ( !GetActiveWeapon()->CanHolster() )
			return false;
	}

	// check our abilities
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		CASW_Weapon_Ability *pAbility = GetAbility( i );
		if ( pAbility && !pAbility->CanSwitchToWeapons( GetActiveWeapon(), pWeapon ) )
			return false;
	}

	return true;
}

const QAngle& CASW_Marine::ASWEyeAngles( void )
{
	if ( GetCommander() && IsInhabited() )
		return GetCommander()->EyeAngles();

#ifdef CLIENT_DLL
	m_AIEyeAngles = EyeAngles();
	m_AIEyeAngles[PITCH] = m_fAIPitch;
	return m_AIEyeAngles;
#endif

	return EyeAngles();
}

CASW_Weapon* CASW_Marine::GetASWWeapon(int index) const
{
	CASW_Weapon* pWeapon = assert_cast<CASW_Weapon*>(GetWeapon(index));
	return pWeapon;
}

CASW_Weapon_Ability* CASW_Marine::GetAbility(int iInventoryIndex) const
{
	CASW_Weapon_Ability* pWeapon = assert_cast<CASW_Weapon_Ability*>(GetWeapon(iInventoryIndex));
	return pWeapon;
}

CASW_Ammo* CASW_Marine::GetASWEquippedAmmo(int index)
{
	CASW_Ammo* pAmmo = dynamic_cast<CASW_Ammo*>(GetWeapon(index));
	return pAmmo;
}

CASW_Weapon_Ability* CASW_Marine::GetSelectedSuitAbility( void )
{
	return assert_cast<CASW_Weapon_Ability*>(m_hSelectedSuitAbility.Get());
}

void CASW_Marine::BeginCastSelectedSuitAbility()
{
	CASW_Weapon_Ability *pAbility = m_hSelectedSuitAbility.Get();
	if ( pAbility != NULL )
	{
		AbilityDeny_t activate = pAbility->CanActivateAbility();
		if ( activate == ABILITY_ALLOWED )
		{
			m_bCastingSuitAbility = true;
			pAbility->OnAbilityCast();
			// For targeted skills, inhibit firing until the player releases and re-presses the attack button
			if ( !pAbility->IsInstantUse() ) 
			{
				InhibitFiring( true );
			}
		}
		else
		{
			if ( pAbility->m_flNextEmptySoundTime < gpGlobals->curtime )
			{
				pAbility->DenyAbilitySound( activate );
				pAbility->m_flNextEmptySoundTime = gpGlobals->curtime + 0.5;
			}
		}
	}
}

void CASW_Marine::EndCastSelectedSuitAbility()
{
	m_bCastingSuitAbility = false;

#ifdef CLIENT_DLL
	IGameEvent * event = gameeventmanager->CreateEvent( "ability_deactivated" );
	if ( event )
	{
		CASW_Player *pPlayer = GetCommander();
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		gameeventmanager->FireEventClientSide( event );
	}
#endif
}

bool CASW_Marine::HasSuitAbility( int nSuitAbilitySlot )
{
	int nWeaponSlot = nSuitAbilitySlot + GetStartAbilitySlot();
	// check we have a suit ability in that slot
	CASW_Weapon_Ability* pAbility = dynamic_cast<CASW_Weapon_Ability*>( GetWeapon( nWeaponSlot ) );
	return pAbility != NULL;
}

void CASW_Marine::SelectSuitAbility( int nSuitAbilitySlot )
{
	if ( GetFlags() & FL_FROZEN )	// don't allow this if the marine is frozen
		return;

	int nWeaponSlot = nSuitAbilitySlot + GetStartAbilitySlot();
	// check we have a suit ability in that slot
	CASW_Weapon_Ability* pAbility = dynamic_cast<CASW_Weapon_Ability*>( GetWeapon( nWeaponSlot ) );
	if ( !pAbility )
		return;

	if ( pAbility != GetSelectedSuitAbility() )
	{
		if ( IsCastingSuitAbility() )
		{
			EndCastSelectedSuitAbility();
		}

		m_hSelectedSuitAbility = pAbility;
	}
}

void CASW_Marine::SelectNextSuitAbility( int nDelta )
{
	if ( GetFlags() & FL_FROZEN )	// don't allow this if the marine is frozen
		return;

	Assert( nDelta == -1 || nDelta == 1 );
	int nCurrentSlot = -1;
	CASW_Weapon_Ability *pOldAbility = GetSelectedSuitAbility();
	if ( pOldAbility )
	{
		nCurrentSlot = GetWeaponIndex( pOldAbility ) - GetStartAbilitySlot();
	}

	CASW_Weapon_Ability *pNewAbility = NULL;
	for ( int i = 0; i < GetAbilitySlots(); ++ i )
	{
		nCurrentSlot = ( nCurrentSlot + nDelta + GetAbilitySlots() ) % GetAbilitySlots();
		pNewAbility = dynamic_cast<CASW_Weapon_Ability*>( GetWeapon( nCurrentSlot + GetStartAbilitySlot() ) );
		if ( pNewAbility )
		{
			break;
		}
	}

	if ( pNewAbility )
	{
		if ( pOldAbility && IsCastingSuitAbility() )
		{
			EndCastSelectedSuitAbility();
		}
		m_hSelectedSuitAbility = pNewAbility;
	}
}

#ifdef CLIENT_DLL 
#define CONST_EXCEPT_ON_CLIENT 
#else
#define CONST_EXCEPT_ON_CLIENT const
#endif

bool CASW_Marine::IsInfested() CONST_EXCEPT_ON_CLIENT // not const on client
{
	if (!GetMarineResource())
		return false;

	return GetMarineResource()->IsInfested();
}


bool CASW_Marine::IsIncap() CONST_EXCEPT_ON_CLIENT
{
#ifdef CLIENT_DLL
	static ConVarRef asw_marine_death_parasite("asw_marine_death_parasite");
#endif
	return ( (  asw_marine_death_parasite.GetBool() && IsInfested( ) ) );
}

// forces marine to look towards a certain point
void CASW_Marine::SetFacingPoint(const Vector &vec, float fDuration)
{
#ifdef CLIENT_DLL
	m_vecFacingPoint = vec;
#else
	m_vecFacingPointFromServer = vec;
#endif
	m_fStopFacingPointTime = gpGlobals->curtime + fDuration;
}

// tick emotes, if server sets any emote bool to true, it causes the emote timer
//   to go to 2.0 on all machines and tick down to zero (whereupon it gets set to false again)
void CASW_Marine::TickEmotes(float d)
{
	bEmoteMedic = TickEmote(d, bEmoteMedic, bClientEmoteMedic, fEmoteMedicTime);
	bEmoteAmmo = TickEmote(d, bEmoteAmmo, bClientEmoteAmmo, fEmoteAmmoTime);
	bEmoteSmile = TickEmote(d, bEmoteSmile, bClientEmoteSmile, fEmoteSmileTime);
	bEmoteStop = TickEmote(d, bEmoteStop, bClientEmoteStop, fEmoteStopTime);
	bEmoteGo = TickEmote(d, bEmoteGo, bClientEmoteGo, fEmoteGoTime);
	bEmoteExclaim = TickEmote(d, bEmoteExclaim, bClientEmoteExclaim, fEmoteExclaimTime);
	bEmoteAnimeSmile = TickEmote(d, bEmoteAnimeSmile, bClientEmoteAnimeSmile, fEmoteAnimeSmileTime);
	bEmoteQuestion = TickEmote(d, bEmoteQuestion, bClientEmoteQuestion, fEmoteQuestionTime);	
}

bool CASW_Marine::TickEmote(float d, bool bEmote, bool& bClientEmote, float& fEmoteTime)
{
	if (bEmote != bClientEmote)
	{
		bClientEmote = bEmote;
		if (bEmote)	// started an emote
			fEmoteTime = 2.0;
	}

	if (bEmote)		// if we're doing an emote, tick down the emote timer
	{
		fEmoteTime -= d * 2;
		if (fEmoteTime <= 0)
			bEmote = false;	
	}
	return bEmote;
}

// asw fixme to be + eye height (crouch/no)
Vector CASW_Marine::EyePosition( void ) 
{
	// if we're driving, return the position of our vehicle
	if (IsInVehicle())
	{
#ifdef CLIENT_DLL
		if (GetClientsideVehicle() && GetClientsideVehicle()->GetEntity())
			return GetClientsideVehicle()->GetEntity()->GetAbsOrigin();
#endif
		if (GetASWVehicle() && GetASWVehicle()->GetEntity())
			return GetASWVehicle()->GetEntity()->GetAbsOrigin();
	}
	//if (IsControllingTurret())
	//{
		//return GetRemoteTurret()->GetTurretCamPosition();
	//}
#ifdef CLIENT_DLL
	if (m_bUseLastRenderedEyePosition)
		return m_vecLastRenderedPos + GetViewOffset();
	return GetRenderOrigin() + GetViewOffset();
#else
	return GetAbsOrigin() + GetViewOffset();
#endif
}

void CASW_Marine::AvoidPhysicsProps( CUserCmd *pCmd )
{
	// Don't avoid if noclipping or in movetype none
	switch ( GetMoveType() )
	{
	case MOVETYPE_NOCLIP:
	case MOVETYPE_NONE:
	case MOVETYPE_OBSERVER:
		return;
	default:
		break;
	}

	AvoidPushawayProps( this, pCmd );
}

Vector CASW_Marine::Weapon_ShootPosition()
{
	Vector forward, right, up, v;

	v = GetAbsOrigin();

	if (IsInVehicle() && GetASWVehicle() && GetASWVehicle()->GetEntity())
	{
		v = GetASWVehicle()->GetEntity()->GetAbsOrigin();
#ifdef CLIENT_DLL
		if (gpGlobals->maxClients>1 && GetClientsideVehicle() && GetClientsideVehicle()->GetEntity())
			v = GetClientsideVehicle()->GetEntity()->GetAbsOrigin();		
#endif
	}

	//QAngle ang = ASWEyeAngles();
	//ang.x = 0;	// clear out pitch, so we're matching the fixed point of our autoaim calcs
	//AngleVectors( ang, &forward, &right, &up );
	//v = v + up * ASW_MARINE_GUN_OFFSET_Z;
	v = v + Vector( 0, 0, 1 ) * ASW_MARINE_GUN_OFFSET_Z;
// 	Vector vecSrc = v
// 					+ forward * ASW_MARINE_GUN_OFFSET_X
// 					+ right * ASW_MARINE_GUN_OFFSET_Y;

// 	trace_t tr;
// 	UTIL_TraceLine(v, vecSrc, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr);
// 	if (tr.fraction < 1.0f)
// 		return tr.endpos;

	return v;
}


float CASW_Marine::GetFireRateModifier()
{
#ifdef CLIENT_DLL
	static ConVarRef asw_marine_death_parasite("asw_marine_death_parasite");
	static ConVarRef asw_marine_death_parasite_slowby("asw_marine_death_parasite_slowby");
#endif
	if ( asw_marine_death_parasite.GetBool() && IsInfested() )
	{
		return 1.0f / asw_marine_death_parasite_slowby.GetFloat() ;
	}

	return 1.0f;
}





float CASW_Marine::MaxSpeed()
{
#ifdef CLIENT_DLL
	static ConVarRef asw_marine_death_parasite("asw_marine_death_parasite");
	static ConVarRef asw_marine_death_parasite_slowby("asw_marine_death_parasite_slowby");
#endif

	bool bSlowWhenFiring = true;
	static float s_flBaseSpeed = 220.0f;
	float speed = s_flBaseSpeed;
	//if (GetMarineResource())
	//{
		//speed = MarineSkills()->GetSkillBasedValueByMarine(this, ASW_MARINE_SKILL_AGILITY);
	//}
	CALL_ATTRIB_HOOK_FLOAT( speed, mod_agility );
	float speedscale = 1.0f;

	if ( speed > s_flBaseSpeed && BuffManager()->GetActiveBuff( "Sprint" ) )
	{
		bSlowWhenFiring = false;
	}

	// half speed if we're firing or reloading
	if ( GetActiveASWWeapon() && bSlowWhenFiring )
	{
		GetActiveASWWeapon()->AdjustMovementScale( speedscale );
	}

	// let abilities slow marine down
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		CASW_Weapon_Ability *pAbility = GetAbility( i );
		if ( pAbility )
		{
			pAbility->AdjustMovementScale( speedscale );
		}
	}

	// slower still if incapped
	if ( asw_marine_death_parasite.GetBool() && IsInfested() )
	{
		speedscale *= asw_marine_death_parasite_slowby.GetFloat();
	}

	// adjust the speed by difficulty level
	switch (ASWGameRules()->GetSkillLevel())
	{
		case 4: speedscale *= asw_marine_speed_scale_insane.GetFloat(); break;
		case 3: speedscale *= asw_marine_speed_scale_hard.GetFloat(); break;
		case 2: speedscale *= asw_marine_speed_scale_normal.GetFloat(); break;
		default: speedscale *= asw_marine_speed_scale_easy.GetFloat(); break;
	}

	if ( GetMarineProfile() && GetMarineProfile()->GetMarineClass() == MARINE_CLASS_NCO )
	{
		speedscale *= asw_marine_speed_scale_melee.GetFloat();
	}

	// if we're an AI following someone, boost our speed as we get far away
	if (!IsInhabited() && m_hMarineFollowTarget.Get())
	{
		float dist = GetAbsOrigin().DistTo(m_hMarineFollowTarget->GetAbsOrigin());
		dist -= 600;
		float fBoost = clamp<float>(dist / 1200.0f, -0.6f, 1.0f);	// maximum speed boost at 1800 units away
		speedscale *= (1.0f + fBoost * 0.3);	// maximum of + 30% speed
	}

	// speed up as time slows down
	float flTimeDifference = 0.0f;
	
	if ( gpGlobals->curtime > ASWGameRules()->GetStimEndTime() )
	{
		flTimeDifference = 1.0f - MAX( asw_stim_time_scale.GetFloat(), GameTimescale()->GetCurrentTimescale() );
	}

	if ( flTimeDifference > 0.0f )
	{
		speedscale *= 1.0f + flTimeDifference * 0.75f;
	}

	if ( m_iJumpJetting.Get() == JJ_HOVER )
	{
		speedscale *= m_flHoverSpeedScale;
	}
	
	return speed * speedscale;
}

// ammo in weapons this marine is carrying
int CASW_Marine::GetWeaponAmmoCount( int iAmmoIndex )
{
	// find how much is in guns we're carrying
	int iWeapons = WeaponCount();
	int iWeaponAmmo = 0;
	for (int i=0;i<iWeapons;i++)
	{
		CASW_Weapon* pWeapon = GetASWWeapon(i);
		if (pWeapon && pWeapon->GetPrimaryAmmoType() == iAmmoIndex)
			iWeaponAmmo += pWeapon->Clip1();
		if (pWeapon && pWeapon->GetSecondaryAmmoType() == iAmmoIndex)
			iWeaponAmmo += pWeapon->Clip2();
	}

	return iWeaponAmmo;
}

// include ammo in weapons this marine is carrying
int	CASW_Marine::GetWeaponAmmoCount( char *szName )
{
	return GetWeaponAmmoCount( GetAmmoDef()->Index(szName) );
}

// include ammo in weapons this marine is carrying
int CASW_Marine::GetTotalAmmoCount( int iAmmoIndex )
{
	// find how much is in held ammo
	int iSpareAmmo = GetAmmoCount(iAmmoIndex);
	
	// find how much is in guns we're carrying
	int iWeaponAmmo = GetWeaponAmmoCount(iAmmoIndex);;
	
	return iSpareAmmo + iWeaponAmmo;
}

// include ammo in weapons this marine is carrying
int	CASW_Marine::GetTotalAmmoCount( char *szName )
{
	return GetTotalAmmoCount( GetAmmoDef()->Index(szName) );
}

// controlling a turret
bool CASW_Marine::IsControllingTurret()
{
	return (m_hRemoteTurret.Get()!=NULL);
}

CASW_Remote_Turret* CASW_Marine::GetRemoteTurret()
{
	return m_hRemoteTurret.Get();
}

float CASW_Marine::GetFearCameraFraction()
{
	if ( IsIncap() ) // incapcitation hijacks the fear logic to pull in the camera on incapped marines
	{
		return asw_marine_fear_camera_factor.GetFloat();		
	}
	else
	{
		return 1.0f - ( m_flFear * asw_marine_fear_camera_factor.GetFloat() );
	}
}

const char *CASW_Marine::GetPlayerName() const
{
	CASW_Player *pPlayer = GetCommander();
	if ( !pPlayer )
	{
		return BaseClass::GetPlayerName();
	}

	return pPlayer->GetPlayerName();
}

CASW_Player* CASW_Marine::GetCommander() const
{
	return dynamic_cast<CASW_Player*>(m_Commander.Get());
}

bool CASW_Marine::IsInhabited()
{
	if (!GetMarineResource())
		return false;
	return GetMarineResource()->IsInhabited();
}

void CASW_Marine::InitDamageAttributeEffects( CASW_Weapon *pWeapon, int iSeedPlus )
{
	if ( !pWeapon )
		return;

	int iSeed = (CBaseEntity::GetPredictionRandomSeed() + iSeedPlus );// & 255;
	RandomSeed( iSeed );	// init random system with this seed

	m_iDamageAttributeEffects = 0;

	float flDamage = 1;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flDamage, mod_fire_damage );
	if ( flDamage > 1 )
	{
		m_iDamageAttributeEffects |= BULLET_ATT_FIRE;
	}

	flDamage = 1;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flDamage, mod_electric_damage );
	if ( flDamage > 1 )
	{
		m_iDamageAttributeEffects |= BULLET_ATT_ELECTRIC;
	}

	flDamage = 1;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flDamage, mod_chem_damage );
	if ( flDamage > 1 )
	{
		m_iDamageAttributeEffects |= BULLET_ATT_CHEMICAL;
	}

	flDamage = 1;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flDamage, mod_freeze_damage );
	if ( flDamage > 1 )
	{
		m_iDamageAttributeEffects |= BULLET_ATT_FREEZE;
	}

	float flChance = 0;
	float flExplosionRoll = random->RandomFloat();
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flChance, mod_explosive );
	if ( flExplosionRoll < flChance )
	{
		m_iDamageAttributeEffects |= BULLET_ATT_EXPLODE;
	}

	float flCriticalHitChance = asw_weapon_crit_chance.GetFloat();
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flCriticalHitChance, mod_critical_hit );
	if ( random->RandomFloat() < flCriticalHitChance )
	{
		//m_iDamageAttributeEffects |= BULLET_ATT_CRITICAL_HIT;
		int iIncludedAttributes = m_iDamageAttributeEffects & ( BULLET_ATT_FIRE | BULLET_ATT_FREEZE | BULLET_ATT_ELECTRIC | BULLET_ATT_CHEMICAL );

		int iChosenAttribute = 0;
		int iNumAttributes = 0;

		// find out how many supported attributes are on this weapon
		for ( int iBitMask = 1; iBitMask <= BULLET_ATT_MAX; iBitMask <<= 1 )
		{
			if ( iIncludedAttributes & iBitMask )
			{
				++ iNumAttributes;
			}
		}

		if ( iNumAttributes > 0 )
		{
			int iChosen = random->RandomInt( 0, iNumAttributes - 1 );

			int iPresentAttribute = 0;
			for ( int iBitMask = 1; iBitMask <= BULLET_ATT_MAX; iBitMask <<= 1 )
			{
				if ( iIncludedAttributes & iBitMask )
				{
					if ( iPresentAttribute == iChosen )
					{
						// found it
						iChosenAttribute = iBitMask;
						break;
					}
					iPresentAttribute ++;
				}
			}

			if ( iChosenAttribute & BULLET_ATT_FIRE )
			{
				pWeapon->AddStoredCrit( ASW_ATT_DMG_FIRE );
			}			
			else if ( iChosenAttribute & BULLET_ATT_FREEZE )
			{
				pWeapon->AddStoredCrit( ASW_ATT_DMG_FREEZE );
			}
			else if ( iChosenAttribute & BULLET_ATT_ELECTRIC )
			{
				pWeapon->AddStoredCrit( ASW_ATT_DMG_ELECTRIC );
			}
			else if ( iChosenAttribute & BULLET_ATT_CHEMICAL )
			{
				pWeapon->AddStoredCrit( ASW_ATT_DMG_CHEM );
			}
		}
		else
		{
			pWeapon->AddStoredCrit( ASW_ATT_DMG_CRIT );
		}
	}
}

// we've just shot an enemy, check bullet effects
//  NOTE: Grenades currently use this too, for applying elemental effects on things within their RadiusDamage
void CASW_Marine::DoDamageAttributeEffects( CBaseEntity *pTarget, CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
	if ( (!m_bFiringStoredCrit && m_iDamageAttributeEffects <= 0) || !GetMarineProfile() )
		return;

#ifdef GAME_DLL

	if ( m_iDamageAttributeEffects & BULLET_ATT_EXPLODE )
	{
		CBaseEntity *pHelpHelpImBeingSupressed = (CBaseEntity*) te->GetSuppressHost();
		te->SetSuppressHost( NULL );		

		int iExplosionDamage = 20;
		float flExplosionRadius = 50;
		Vector vecExplosionPos = info.GetDamagePosition();
		CPASFilter filter( vecExplosionPos );
		int iFlags = TE_EXPLFLAG_SCALEPARTICLES;
		iFlags |= TE_EXPLFLAG_NOSOUND;

		if ( gpGlobals->curtime < m_flLastAttributeExplosionSound + 0.5f )
		{
			// no sound	
		}
		else
		{
			m_flLastAttributeExplosionSound = gpGlobals->curtime;
			CBaseEntity::EmitSound( filter, 0, "ASWGrenadeAmmo.Explode", &vecExplosionPos );
		}
	
		DispatchParticleEffect( "explosion_air_small", vecExplosionPos, vec3_angle );

		RadiusDamage( CTakeDamageInfo( this, this, iExplosionDamage, DMG_BLAST ), vecExplosionPos, flExplosionRadius, CLASS_NONE, NULL );

		te->SetSuppressHost( pHelpHelpImBeingSupressed );
	}

#endif

	if ( m_bFiringStoredCrit )
	{
		m_bFiringStoredCrit = false;

		CASW_Weapon *pWeapon = GetActiveASWWeapon();
		if ( !pWeapon )
			return;

		int iCritType = pWeapon->GetStoredCrit( 0 );
		if ( iCritType == ASW_ATT_DMG_NONE )
			return;  // no crits availible


		int iDamCustom = info.GetDamageCustom();
		iDamCustom |= DAMAGE_FLAG_CRITICAL;
		info.SetDamageCustom( iDamCustom );

		info.ScaleDamage( 4.0f );
		pWeapon->UseStoredCrit();

#ifdef CLIENT_DLL
		ASW_TransmitShakeEvent( GetCommander(), 7.0f, 0.55f, 0.24f, SHAKE_START, vecDir );
#endif

		switch ( iCritType )
		{
		case ASW_ATT_DMG_CRIT:
			m_iDamageAttributeEffects |= BULLET_ATT_CRITICAL_HIT;
			EmitSound( "ASW_Weapon_Crit.Normal" );
			break;
		case ASW_ATT_DMG_FIRE:
			m_iDamageAttributeEffects |= BULLET_ATT_FIRE_CRIT;
			EmitSound( "ASW_Weapon_Crit.Flame" );
			break;
		case ASW_ATT_DMG_CHEM:
			m_iDamageAttributeEffects |= BULLET_ATT_CHEMICAL_CRIT;
			EmitSound( "ASW_Weapon_Crit.Normal" );
			break;
		case ASW_ATT_DMG_ELECTRIC:
			m_iDamageAttributeEffects |= BULLET_ATT_ELECTRIC_CRIT;
			EmitSound( "ASW_Weapon_Crit.Electric" );
			break;
		case ASW_ATT_DMG_FREEZE:
			m_iDamageAttributeEffects |= BULLET_ATT_FREEZE_CRIT;
			EmitSound( "ASW_Weapon_Crit.Freeze" );
			break;
		default:
			break;
		}
	}

	if ( m_iDamageAttributeEffects & BULLET_ATT_FIRE_CRIT )
	{
#ifdef GAME_DLL
		IASW_Spawnable_NPC *pSpawnableNPC = dynamic_cast<IASW_Spawnable_NPC*>( pTarget );
		if ( pSpawnableNPC )
		{
			if ( pSpawnableNPC->CanIgnite( this, info.GetDamagePosition() ) )
			{
				CASW_Weapon *pWeapon = GetActiveASWWeapon();
				int iLevel = GetMarineProfile()->GetLevel();
				if ( pWeapon && pWeapon->GetAttributeContainer() && pWeapon->GetAttributeContainer()->GetItem() )
				{
					iLevel = pWeapon->GetAttributeContainer()->GetItem()->GetItemLevel();
				}
				static float flBaseFireDamage = 20.0f;
				static float flDamageChangePerLevel = 0.15f;
				static float flFireDuration = 5.0f;
				float flDamagePerSecond = ( ( iLevel - 1 ) * flDamageChangePerLevel * flBaseFireDamage + flBaseFireDamage ) / flFireDuration;

				pSpawnableNPC->ASW_Ignite( flFireDuration, flDamagePerSecond, info.GetAttacker() );
			}
		}
#endif //GAME_DLL
	}

	if ( m_iDamageAttributeEffects & BULLET_ATT_FREEZE_CRIT )
	{
#ifdef GAME_DLL
		//float flFreeze = 0;
		//CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( GetActiveWeapon(), flFreeze, mod_freeze );
		//if ( flFreeze > 0 )
		//{
			CAI_BaseNPC *pNPC = dynamic_cast<CAI_BaseNPC*>( pTarget );
			if ( pNPC )
			{
				pNPC->Freeze( 100.0f, this );
			}
		//}
#endif //GAME_DLL
	}

	if ( m_iDamageAttributeEffects & BULLET_ATT_CHEMICAL_CRIT )
	{
#ifdef GAME_DLL
		CASW_Weapon_EffectVolume *pRad = (CASW_Weapon_EffectVolume*) CreateEntityByName("asw_weapon_effect_volume");
		if (pRad)
		{
			pRad->SetAbsOrigin( info.GetDamagePosition() );
			pRad->SetOwnerEntity( this );
			pRad->SetOwnerWeapon( GetActiveASWWeapon() );
			pRad->SetEffectFlag( ASW_WEV_RADIATION );
			pRad->SetDuration( 3.0f );
			pRad->Spawn();

			// also spawn our big cloud marking out the area of radiation
			CASW_Emitter *pEmitter = (CASW_Emitter*) CreateEntityByName("asw_emitter");
			if ( pEmitter )
			{
				pEmitter->UseTemplate("radcloud1");
				pEmitter->SetAbsOrigin( info.GetDamagePosition() );
				pEmitter->Spawn();
				pEmitter->SetDieTime( gpGlobals->curtime + 3.0f );
			}

			// play the geiger sound for 10 seconds
			const char *pszSound = "Misc.Geiger";
			float fRadPitch = random->RandomInt( 95, 105 );
			CPASAttenuationFilter filter( this );
			CSoundPatch *pPatch = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), CHAN_STATIC, pszSound, ATTN_NORM );
			CSoundEnvelopeController::GetController().Play( pPatch, 1.0, fRadPitch );
			CSoundEnvelopeController::GetController().CommandAdd( pPatch, 2.0f, SOUNDCTRL_CHANGE_VOLUME, 1.0f, 0.0f );
			CSoundEnvelopeController::GetController().CommandAdd( pPatch, 3.0f, SOUNDCTRL_DESTROY, 0.0f, 0.0f );
		}
#endif //GAME_DLL
	}

	if ( m_iDamageAttributeEffects & BULLET_ATT_ELECTRIC_CRIT )
	{
#ifdef GAME_DLL
		// search other enemies near this one
		int iMaxArcs = 5;	// TODO: max arc should be attribute of the weapon? if we can combine two attribs into one somehow
		CUtlVector<CBaseEntity*> shocked;
		int iNumShocked = 0; // TODO: Use size of shocked vector for this?
		shocked.AddToTail( pTarget );
		float flArcDistSqr = 300.0f * 300.0f;
		float flShockDamage = info.GetDamage();	// TODO: base on attribute?
		float flDamageReduction = flShockDamage / (float)iMaxArcs; // how much damage each arc loses
		Vector vecShockSrc = info.GetDamagePosition();

		CBaseEntity *pLastShocked = pTarget;
		pLastShocked->EmitSound( "Electricity.Zap" );

		CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( pTarget );
		if ( pAlien )
			pAlien->ElectroShockSmall();

		for ( int k = 0; k < iMaxArcs; k++ )
		{
			CAI_BaseNPC **	ppAIs 	= g_AI_Manager.AccessAIs();
			int 			nAIs 	= g_AI_Manager.NumAIs();
			bool			bShocked = false;

			for ( int i = 0; i < nAIs; i++ )
			{
				if ( shocked.Find( ppAIs[i] ) != shocked.InvalidIndex() )	// already shocked this guy
					continue;

				if ( IRelationType( ppAIs[i] ) >= D_LI )	// friendly
					continue;

				if ( ppAIs[i]->GetAbsOrigin().DistToSqr( vecShockSrc ) > flArcDistSqr )	// too far away
					continue;

				// trace from the last shock position to this guy
				trace_t shockTR;
				Vector vecAIPos = ppAIs[i]->WorldSpaceCenter();
				CASWTraceFilterShot traceFilter( this, pLastShocked, COLLISION_GROUP_NONE );
				AI_TraceLine( vecShockSrc, vecAIPos, MASK_SHOT, &traceFilter, &shockTR );

				if ( shockTR.fraction != 1.0 && shockTR.m_pEnt )
				{
					if ( IRelationType( shockTR.m_pEnt ) >= D_LI )	// friendly
						continue;

					// shock this thing
					vecAIPos = shockTR.endpos;
					CTakeDamageInfo shockDmgInfo( this, this, flShockDamage, DMG_SHOCK );					
					Vector vecDir = vecAIPos - vecShockSrc;
					VectorNormalize( vecDir );
					shockDmgInfo.SetDamagePosition( shockTR.endpos );
					shockDmgInfo.SetDamageForce( vecDir );
					shockDmgInfo.ScaleDamageForce( 1.0 );
					shockDmgInfo.SetAmmoType( info.GetAmmoType() );								

					shockTR.m_pEnt->DispatchTraceAttack( shockDmgInfo, vecDir, &shockTR );
					CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( shockTR.m_pEnt );
					if ( pAlien )
						pAlien->ElectroShockSmall();

					// spawn a shock effect
					CBaseEntity *pHelpHelpImBeingSupressed = (CBaseEntity*) te->GetSuppressHost();
					te->SetSuppressHost( NULL );
					DispatchParticleEffect( "tracer_electricity", vecShockSrc, vecAIPos, vec3_angle );
					te->SetSuppressHost( pHelpHelpImBeingSupressed );
					//NDebugOverlay::Line( vecShockSrc, shockTR.endpos, 128, 128, 255, false, 5 );
					//MakeUnattachedTracer( vecShockSrc, shockTR, GetAmmoDef()->TracerType( info.GetAmmoType() ) );

					vecShockSrc = vecAIPos;
					pLastShocked = shockTR.m_pEnt;
					bShocked = true;
					iNumShocked++;

					// reduce shock damage as energy arcs
					flShockDamage = MAX( flShockDamage - flDamageReduction, 0.0f );

					break;
				}
			}
			if ( !bShocked )
				break;
		}
		if ( iNumShocked > 0 )
		{
			// Return reduced shock damage if we arced
			info.SetDamage( flShockDamage );
		}

		// UNDONE: this is a bit annoying right now
		//if( pTarget && iNumShocked > 0 )
		//{
		//	float fMaxShakeAmplitude = 10.0;
		//	float fMaxShakeDuration = 0.75;
		//	float fMaxShakeRadius = 250.0;
		//	float fShakeIntensity = (float)iNumShocked / (float)iMaxArcs;
		//	UTIL_ASW_ScreenShake( pTarget->GetAbsOrigin(), fShakeIntensity * fMaxShakeAmplitude, 150.0, fShakeIntensity * fMaxShakeDuration, fShakeIntensity * fMaxShakeRadius, SHAKE_START );
		//}
#endif //GAME_DLL
	}
}

void CASW_Marine::FireBullets( const FireBulletsInfo_t &info )
{
	int iPierceTimes = 0;
	//if (GetMarineResource() && GetMarineProfile() && GetMarineProfile()->m_bSpecialWeapons)
		//fPiercingChance = MarineSkills()->GetSkillBasedValueByMarine(this, ASW_MARINE_SKILL_PIERCING);

	if ( GetActiveWeapon() )
	{
		CALL_ATTRIB_HOOK_INT_ON_OTHER( GetActiveWeapon(), iPierceTimes, mod_piercing );
	}

	if (iPierceTimes > 0)
	{
		FirePenetratingBullets(info, iPierceTimes, 100.0f, 0);
		m_iDamageAttributeEffects |= BULLET_ATT_PIERCING;
	}
	else
	{
		FireRegularBullets(info);
	}	
}

void CASW_Marine::FireRegularBullets( const FireBulletsInfo_t &info )
{
	static int	tracerCount;
	trace_t		tr;
	CAmmoDef*	pAmmoDef	= GetAmmoDef();
	int			nDamageType	= pAmmoDef->DamageType(info.m_iAmmoType);
	int			nAmmoFlags	= pAmmoDef->Flags(info.m_iAmmoType);

#ifdef GAME_DLL
	if (ASWGameRules())
		ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;
#endif

	bool bDoServerEffects = true;

	float flPlayerDamage = info.m_flPlayerDamage;
	if ( flPlayerDamage == 0 )
	{
		if ( nAmmoFlags & AMMO_INTERPRET_PLRDAMAGE_AS_DAMAGE_TO_PLAYER )
		{
			flPlayerDamage = pAmmoDef->PlrDamage( info.m_iAmmoType );
		}
	}

	// the default attacker is ourselves
	CBaseEntity *pAttacker = info.m_pAttacker ? info.m_pAttacker : this;

	// Make sure we don't have a dangling damage target from a recursive call
	if ( g_MultiDamage.GetTarget() != NULL )
	{
		ApplyMultiDamage();
	}
	  
	ClearMultiDamage();
	g_MultiDamage.SetDamageType( nDamageType | DMG_NEVERGIB );

	Vector vecDir;
	Vector vecEnd;
	Vector vecFinalDir;	// bullet's final direction can be changed by passing through a portal
	
	CASWTraceFilterShot traceFilter( this, info.m_pAdditionalIgnoreEnt, COLLISION_GROUP_NONE );

	int iSeed = CBaseEntity::GetPredictionRandomSeed();// & 255;

	CShotManipulator Manipulator( info.m_vecDirShooting );

	bool bDoImpacts = false;
	bool bDoTracers = false;
	
	for (int iShot = 0; iShot < info.m_iShots; iShot++)
	{
		bool bHitWater = false;
		bool bHitGlass = false;

		// Prediction is only usable on players
		RandomSeed( iSeed + iShot );	// init random system with this seed

		if (info.m_vecSpread[0] < 0)	// weapon wants simple random spread, not gaussian
		{
			QAngle angChange(info.m_vecSpread[0] * random->RandomFloat(-0.5f, 0.5f),
							info.m_vecSpread[1] * random->RandomFloat(-0.5f, 0.5f),
							info.m_vecSpread[2] * random->RandomFloat(-0.5f, 0.5f));
			matrix3x4_t matrix;
			AngleMatrix( angChange, matrix );
			VectorTransform(info.m_vecDirShooting, matrix, vecDir);
		}
		else
		{
			// If we're firing multiple shots, and the first shot has to be bang on target, ignore spread
			if ( iShot == 0 && info.m_iShots > 1 && (info.m_nFlags & FIRE_BULLETS_FIRST_SHOT_ACCURATE) )
			{
				vecDir = Manipulator.GetShotDirection();
			}
			else
			{
				if (info.m_nFlags & FIRE_BULLETS_ANGULAR_SPREAD)
					vecDir = Manipulator.ApplyAngularSpread( info.m_vecSpread );
				else
					vecDir = Manipulator.ApplySpread( info.m_vecSpread );
			}
		}

		vecEnd = info.m_vecSrc + vecDir * info.m_flDistance;

		if( (info.m_nFlags & FIRE_BULLETS_HULL) != 0 && asw_allow_hull_shots.GetBool())
		{
			// hulls that make it easier to hit targets with the shotgun.
			AI_TraceHull( info.m_vecSrc, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), MASK_SHOT, &traceFilter, &tr );
		}
		else
		{
			AI_TraceLine(info.m_vecSrc, vecEnd, MASK_SHOT, &traceFilter, &tr);
		}		

		vecFinalDir = tr.endpos - tr.startpos;
		if (vecFinalDir == vec3_origin)
		{
			vecFinalDir = info.m_vecDirShooting;
		}
		VectorNormalize( vecFinalDir );

#ifdef GAME_DLL
		if ( ai_debug_shoot_positions.GetBool() )
			NDebugOverlay::Line(info.m_vecSrc, vecEnd, 255, 255, 255, false, .1 );
#endif

		// Now hit all triggers along the ray that respond to shots...
		// Clip the ray to the first collided solid returned from traceline
		CTakeDamageInfo triggerInfo( pAttacker, pAttacker, info.m_flDamage, nDamageType );
		CalculateBulletDamageForce( &triggerInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
		triggerInfo.ScaleDamageForce( info.m_flDamageForceScale );
		triggerInfo.SetAmmoType( info.m_iAmmoType );
#ifdef GAME_DLL
		TraceAttackToTriggers( triggerInfo, tr.startpos, tr.endpos, vecFinalDir );
#endif

		// Make sure given a valid bullet type
		if (info.m_iAmmoType == -1)
		{
			DevMsg("ERROR: Undefined ammo type!\n");
			return;
		}

		Vector vecTracerDest = tr.endpos;

		// do damage, paint decals
		if (tr.fraction != 1.0)
		{
#ifdef GAME_DLL
			// For shots that don't need persistance
			int soundEntChannel = ( info.m_nFlags&FIRE_BULLETS_TEMPORARY_DANGER_SOUND ) ? SOUNDENT_CHANNEL_BULLET_IMPACT : SOUNDENT_CHANNEL_UNSPECIFIED;

			CSoundEnt::InsertSound( SOUND_BULLET_IMPACT, tr.endpos, 200, 0.5, this, soundEntChannel );
#endif

			// See if the bullet ended up underwater + started out of the water
			if ( !bHitWater && ( enginetrace->GetPointContents( tr.endpos ) & (CONTENTS_WATER|CONTENTS_SLIME) ) )
			{
				bHitWater = HandleShotImpactingWater( info, vecEnd, &traceFilter, &vecTracerDest );
			}

			float flActualDamage = info.m_flDamage;

			// If we hit a player, and we have player damage specified, use that instead
			// Adrian: Make sure to use the currect value if we hit a vehicle the player is currently driving.
			if ( flPlayerDamage != 0.0f )
			{
				if ( tr.m_pEnt->IsPlayer() )
				{
					flActualDamage = flPlayerDamage;
				}
#ifdef GAME_DLL
				else if ( tr.m_pEnt->GetServerVehicle() )
				{
					if ( tr.m_pEnt->GetServerVehicle()->GetPassenger() && tr.m_pEnt->GetServerVehicle()->GetPassenger()->IsPlayer() )
					{
						flActualDamage = flPlayerDamage;
					}
				}
#endif
			}

			int nActualDamageType = nDamageType;
			if ( flActualDamage == 0.0 )
			{
				flActualDamage = g_pGameRules->GetAmmoDamage( pAttacker, tr.m_pEnt, info.m_iAmmoType );
			}
			else
			{
				nActualDamageType = nDamageType | ((flActualDamage > ASW_GIB_DAMAGE_LIMIT) ? DMG_ALWAYSGIB : DMG_NEVERGIB );
			}

			if ( !bHitWater || ((info.m_nFlags & FIRE_BULLETS_DONT_HIT_UNDERWATER) == 0) )
			{
				// Damage specified by function parameter
				CTakeDamageInfo dmgInfo( this, pAttacker, flActualDamage, nActualDamageType );
				CalculateBulletDamageForce( &dmgInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
				dmgInfo.ScaleDamageForce( info.m_flDamageForceScale );
				dmgInfo.SetAmmoType( info.m_iAmmoType );
				DoDamageAttributeEffects( tr.m_pEnt, dmgInfo, vecFinalDir, &tr );
				tr.m_pEnt->DispatchTraceAttack( dmgInfo, vecFinalDir, &tr );	
			
				if ( !bHitWater || (info.m_nFlags & FIRE_BULLETS_ALLOW_WATER_SURFACE_IMPACTS) )
				{
					if ( bDoServerEffects == true )
					{
						DoImpactEffect( tr, nDamageType );
					}
					else
					{
						bDoImpacts = true;
					}
				}
				else
				{
					// We may not impact, but we DO need to affect ragdolls on the client
					CEffectData data;
					data.m_vStart = tr.startpos;
					data.m_vOrigin = tr.endpos;
					data.m_nDamageType = nDamageType;
					
					DispatchEffect( "RagdollImpact", data );
				}
	
#ifdef GAME_DLL
				if ( nAmmoFlags & AMMO_FORCE_DROP_IF_CARRIED )
				{
					// Make sure if the player is holding this, he drops it
					Pickup_ForcePlayerToDropThisObject( tr.m_pEnt );		
				}
#endif
			}
		}

		// See if we hit glass
		if ( tr.m_pEnt != NULL )
		{
#ifdef GAME_DLL
			surfacedata_t *psurf = physprops->GetSurfaceData( tr.surface.surfaceProps );
			if ( ( psurf != NULL ) && ( psurf->game.material == CHAR_TEX_GLASS ) && ( tr.m_pEnt->ClassMatches( "func_breakable" ) ) )
			{
				bHitGlass = true;
			}
#endif
		}

		if ( ( info.m_iTracerFreq != 0 ) && ( tracerCount++ % info.m_iTracerFreq ) == 0 && ( bHitGlass == false ) )
		{
			if ( bDoServerEffects == true )
			{
				Vector vecTracerSrc = vec3_origin;
				ComputeTracerStartPosition( info.m_vecSrc, &vecTracerSrc );

				trace_t Tracer;
				Tracer = tr;
				Tracer.endpos = vecTracerDest;

				MakeTracer( vecTracerSrc, Tracer, pAmmoDef->TracerType(info.m_iAmmoType) );
			}
			else
			{
				bDoTracers = true;
			}
		}
		// See if we should pass through glass
#ifdef GAME_DLL
		if ( bHitGlass )
		{
			HandleShotImpactingGlass( info, tr, vecFinalDir, &traceFilter );
		}
#endif

		//iSeed++;
	}

//#ifdef GAME_DLL
	ApplyMultiDamage();
//#endif
}

// fire bullets that will pass through NPCs, potentially hurting a whole bunch in a row
void CASW_Marine::FirePenetratingBullets( const FireBulletsInfo_t &info, int iMaxPenetrate, float fPenetrateChance, int iSeedPlus, bool bAllowChange, Vector *pPiercingTracerEnd )
{
	if (iMaxPenetrate < 0)
		return;

#ifdef GAME_DLL
	if (ASWGameRules())
		ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;
#endif

	static int	tracerCount;
	trace_t		tr;
	CAmmoDef*	pAmmoDef	= GetAmmoDef();
	int			nDamageType	= pAmmoDef->DamageType(info.m_iAmmoType);
	int			nAmmoFlags	= pAmmoDef->Flags(info.m_iAmmoType);
	
	Vector vecPiercingTracerEnd(0,0,0);

	bool bDoServerEffects = true;

#if defined( HL2MP ) && defined( GAME_DLL )
	bDoServerEffects = false;
#endif

	float flPlayerDamage = info.m_flPlayerDamage;
	if ( flPlayerDamage == 0 )
	{
		if ( nAmmoFlags & AMMO_INTERPRET_PLRDAMAGE_AS_DAMAGE_TO_PLAYER )
		{
			flPlayerDamage = pAmmoDef->PlrDamage( info.m_iAmmoType );
		}
	}

	// the default attacker is ourselves
	CBaseEntity *pAttacker = info.m_pAttacker ? info.m_pAttacker : this;

	// Make sure we don't have a dangling damage target from a recursive call
	if ( g_MultiDamage.GetTarget() != NULL )
	{
		ApplyMultiDamage();
	}
	  
	ClearMultiDamage();
	g_MultiDamage.SetDamageType( nDamageType | DMG_NEVERGIB );

	Vector vecDir;
	Vector vecEnd;
	Vector vecFinalDir;	// bullet's final direction can be changed by passing through a portal
	
	CASWTraceFilterShot traceFilter( this, info.m_pAdditionalIgnoreEnt, COLLISION_GROUP_NONE );

	// Prediction is only usable on players
	int iSeed = (CBaseEntity::GetPredictionRandomSeed() + iSeedPlus );// & 255;

#if defined( HL2MP ) && defined( GAME_DLL )
	int iEffectSeed = iSeed;
#endif
	CShotManipulator Manipulator( info.m_vecDirShooting );

	bool bDoImpacts = false;
	
	for (int iShot = 0; iShot < info.m_iShots; iShot++)
	{
		bool bHitWater = false;
		bool bHitGlass = false;

		// Prediction is only usable on players		
		RandomSeed( iSeed + iShot );	// init random system with this seed

		if (pPiercingTracerEnd != NULL)	// if this is a refire, don't alter trajectory randomly again
		{
			vecDir = Manipulator.GetShotDirection();
		}
		else
		{
			// If we're firing multiple shots, and the first shot has to be bang on target, ignore spread
			if ( iShot == 0 && info.m_iShots > 1 && (info.m_nFlags & FIRE_BULLETS_FIRST_SHOT_ACCURATE) )
			{
				vecDir = Manipulator.GetShotDirection();
			}
			else
			{
				if (info.m_nFlags & FIRE_BULLETS_ANGULAR_SPREAD)
					vecDir = Manipulator.ApplyAngularSpread( info.m_vecSpread );
				else
					vecDir = Manipulator.ApplySpread( info.m_vecSpread );
			}
		}

		vecEnd = info.m_vecSrc + vecDir * info.m_flDistance;

		if( (info.m_nFlags & FIRE_BULLETS_HULL) != 0 && asw_allow_hull_shots.GetBool())
		{
			if (pPiercingTracerEnd == NULL)	// if this is the first trace from a shotgun, do a short wide hull search first, to catch those annoying cases where an alien is just sitting underneath our gun
			{
				AI_TraceHull( info.m_vecSrc, info.m_vecSrc + vecDir * 30, Vector( -10, -10, -10 ), Vector( 10, 10, 10 ), MASK_SHOT, &traceFilter, &tr );
#ifdef GAME_DLL
				if ( ai_debug_shoot_positions.GetBool() )
				{
					NDebugOverlay::SweptBox(info.m_vecSrc, info.m_vecSrc + vecDir * 30, Vector( -10, -10, -10 ), Vector( 10, 10, 10 ), QAngle(0,0,0), 255, 255, 0, 255, 10);
				}
#endif

				// if we didn't hit anything, then do a normal thin trace
				if (!tr.DidHit() || tr.DidHitWorld())
				{
					// hulls that make it easier to hit targets with the shotgun.
					AI_TraceHull( info.m_vecSrc, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), MASK_SHOT, &traceFilter, &tr );
				}
			}
			else
			{
				// hulls that make it easier to hit targets with the shotgun.
				AI_TraceHull( info.m_vecSrc, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), MASK_SHOT, &traceFilter, &tr );
			}
		}
		else
		{
			AI_TraceLine(info.m_vecSrc, vecEnd, MASK_SHOT, &traceFilter, &tr);
		}

		vecFinalDir = tr.endpos - tr.startpos;
		if (vecFinalDir == vec3_origin)
		{
			vecFinalDir = info.m_vecDirShooting;
		}
		VectorNormalize( vecFinalDir );

#ifdef GAME_DLL
		if ( ai_debug_shoot_positions.GetBool() )
		{
			if( (info.m_nFlags & FIRE_BULLETS_HULL) != 0 && asw_allow_hull_shots.GetBool())
			{
				NDebugOverlay::SweptBox(info.m_vecSrc, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), QAngle(0,0,0), 255, 255, 0, 255, 10);
			}
			else
			{
				NDebugOverlay::Line(info.m_vecSrc, vecEnd, 255, 255, 255, false, .1 );
			}
		}
#endif

		// Now hit all triggers along the ray that respond to shots...
		// Clip the ray to the first collided solid returned from traceline
		CTakeDamageInfo triggerInfo( pAttacker, pAttacker, info.m_flDamage, nDamageType );
		CalculateBulletDamageForce( &triggerInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
		triggerInfo.ScaleDamageForce( info.m_flDamageForceScale );
		triggerInfo.SetAmmoType( info.m_iAmmoType );
#ifdef GAME_DLL
		TraceAttackToTriggers( triggerInfo, tr.startpos, tr.endpos, vecFinalDir );
#endif

		// Make sure given a valid bullet type
		if (info.m_iAmmoType == -1)
		{
			DevMsg("ERROR: Undefined ammo type!\n");
			return;
		}

		Vector vecTracerDest = tr.endpos;

		vecPiercingTracerEnd = vecTracerDest;	// set to the end point of our trace.  If we recurse, then this gets filled in by a child call

		// do damage, paint decals
		if (tr.fraction != 1.0)
		{
#ifdef GAME_DLL
		
			// For shots that don't need persistance
			int soundEntChannel = ( info.m_nFlags&FIRE_BULLETS_TEMPORARY_DANGER_SOUND ) ? SOUNDENT_CHANNEL_BULLET_IMPACT : SOUNDENT_CHANNEL_UNSPECIFIED;

			CSoundEnt::InsertSound( SOUND_BULLET_IMPACT, tr.endpos, 200, 0.5, this, soundEntChannel );
#endif

			// See if the bullet ended up underwater + started out of the water
			if ( !bHitWater && ( enginetrace->GetPointContents( tr.endpos ) & (CONTENTS_WATER|CONTENTS_SLIME) ) )
			{
				bHitWater = HandleShotImpactingWater( info, vecEnd, &traceFilter, &vecTracerDest );
			}

			float flActualDamage = info.m_flDamage;

			// If we hit a player, and we have player damage specified, use that instead
			// Adrian: Make sure to use the currect value if we hit a vehicle the player is currently driving.
			if ( flPlayerDamage != 0.0f )
			{
				if ( tr.m_pEnt->IsPlayer() )
				{
					flActualDamage = flPlayerDamage;
				}
#ifdef GAME_DLL
				else if ( tr.m_pEnt->GetServerVehicle() )
				{
					if ( tr.m_pEnt->GetServerVehicle()->GetPassenger() && tr.m_pEnt->GetServerVehicle()->GetPassenger()->IsPlayer() )
					{
						flActualDamage = flPlayerDamage;
					}
				}
#endif
			}

			int nActualDamageType = nDamageType;
			if ( flActualDamage == 0.0 )
			{
				flActualDamage = g_pGameRules->GetAmmoDamage( pAttacker, tr.m_pEnt, info.m_iAmmoType );
			}
			else
			{
				// asw - upped the number on this  so the railgun doesn't always gib things
				nActualDamageType = nDamageType | ((flActualDamage > ASW_GIB_DAMAGE_LIMIT ) ? DMG_ALWAYSGIB : DMG_NEVERGIB );
			}

			if ( !bHitWater || ((info.m_nFlags & FIRE_BULLETS_DONT_HIT_UNDERWATER) == 0) )
			{
				// Damage specified by function parameter
				CTakeDamageInfo dmgInfo( this, pAttacker, flActualDamage, nActualDamageType );
				CalculateBulletDamageForce( &dmgInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
				dmgInfo.ScaleDamageForce( info.m_flDamageForceScale );
				dmgInfo.SetAmmoType( info.m_iAmmoType );
				DoDamageAttributeEffects( tr.m_pEnt, dmgInfo, vecFinalDir, &tr );
				tr.m_pEnt->DispatchTraceAttack( dmgInfo, vecFinalDir, &tr );
			
				if ( !bHitWater || (info.m_nFlags & FIRE_BULLETS_ALLOW_WATER_SURFACE_IMPACTS) )
				{
					if ( bDoServerEffects == true )
					{
						DoImpactEffect( tr, nDamageType );
					}
					else
					{
						bDoImpacts = true;
					}
				}
				else
				{
					// We may not impact, but we DO need to affect ragdolls on the client
					CEffectData data;
					data.m_vStart = tr.startpos;
					data.m_vOrigin = tr.endpos;
					data.m_nDamageType = nDamageType;
					
					DispatchEffect( "RagdollImpact", data );
				}
	
#ifdef GAME_DLL
				if ( nAmmoFlags & AMMO_FORCE_DROP_IF_CARRIED )
				{
					// Make sure if the player is holding this, he drops it
					Pickup_ForcePlayerToDropThisObject( tr.m_pEnt );		
				}
#endif
			}
		}

		// See if we hit glass
		if ( tr.m_pEnt != NULL )
		{
#ifdef GAME_DLL
			surfacedata_t *psurf = physprops->GetSurfaceData( tr.surface.surfaceProps );
			if ( ( psurf != NULL ) && ( psurf->game.material == CHAR_TEX_GLASS ) && ( tr.m_pEnt->ClassMatches( "func_breakable" ) ) )
			{
				bHitGlass = true;
			}
#endif
		}
		float fDiceRoll = 0;
		if ( CBaseEntity::GetPredictionRandomSeed() != -1 )
		{
			// if we're predicting, use a shared float
			fDiceRoll = SharedRandomFloat("Piercing", 0.0f, 1.0f);
		}
		else
		{
			fDiceRoll = RandomFloat( 0.0f, 1.0f );
		}
		bool bPierce = ( fDiceRoll <= fPenetrateChance ) && !bHitGlass && !tr.DidHitWorld();
		if (bPierce)
		{
			CAI_BaseNPC *pNPC = dynamic_cast<CAI_BaseNPC*>(tr.m_pEnt);
			if (pNPC)
			{
#ifdef GAME_DLL
				if ( tr.m_pEnt->Classify() == CLASS_ASW_SHIELDBUG )		// don't let bullets pass through shieldbugs
#else
				if ( dynamic_cast<C_ASW_Shield_Bug*>( tr.m_pEnt ) )
#endif
				{
					bPierce = false;
				}
				else if ((info.m_nFlags & FIRE_BULLETS_NO_PIERCING_SPARK) == 0)
				{
					CEffectData	data;
					data.m_vOrigin = tr.endpos;
					data.m_vNormal = vecDir;
					CPASFilter filter( data.m_vOrigin );
					//filter.SetIgnorePredictionCull(true);
					DispatchEffect( filter, 0.0, "PierceSpark", data );
				}
			}
			else
			{
				bPierce = false;	// don't pierce non-aliens
			}
		}

		// See if we should pass through glass
#ifdef GAME_DLL
		if ( bHitGlass )
		{
			HandleShotImpactingGlass( info, tr, vecFinalDir, &traceFilter );
		}

		// if we hit an entity and aren't at shot end, then see about firing another bullet
		else
#endif
		{
			{			
#ifdef GAME_DLL
				ApplyMultiDamage();		// apply the previous damage, since it'll get cleared when we refire
#endif
				if (bPierce)
				{					
					// Refire the round, as if starting from behind the NPC
					FireBulletsInfo_t behindNPCInfo(info);
					behindNPCInfo.m_iShots = 1;
					behindNPCInfo.m_vecSrc = tr.endpos;
					behindNPCInfo.m_vecDirShooting = vecDir;
					behindNPCInfo.m_vecSpread = vec3_origin;
					behindNPCInfo.m_flDistance = info.m_flDistance*( 1.0f - tr.fraction );
					behindNPCInfo.m_pAdditionalIgnoreEnt = tr.m_pEnt;	

					// alter the angle so we're more likely to hit another enemy
					float zdiff = tr.m_pEnt->GetAbsOrigin().z - GetAbsOrigin().z;
					if (fabs(zdiff) < 70 && bAllowChange)	// alien and marine are roughly on the same floor, let's flatten our penetrated shot, so it's more likely to hit another
					{
						behindNPCInfo.m_vecDirShooting.z = 0;
						behindNPCInfo.m_vecDirShooting.NormalizeInPlace();
					}
					FirePenetratingBullets( behindNPCInfo, --iMaxPenetrate, fPenetrateChance, iSeedPlus, bAllowChange, &vecPiercingTracerEnd);
						// this function returns with vecPiercingTracerEnd set to the end of the tracer
				}
			}
		}

		if ( ( info.m_iTracerFreq != 0 ) && ( tracerCount++ % info.m_iTracerFreq ) == 0 && ( bHitGlass == false ) )
		{
			if ( bDoServerEffects == true )
			{
				Vector vecTracerSrc = vec3_origin;
				if ( pPiercingTracerEnd != NULL )  // this is not the first tracer, move the start out a bit so there's a gap
					vecTracerSrc = info.m_vecSrc + (vecFinalDir * 26.0f);
				else
					ComputeTracerStartPosition( info.m_vecSrc, &vecTracerSrc );

				trace_t Tracer;
				Tracer = tr;
				Tracer.endpos = tr.endpos;//vecPiercingTracerEnd;//

				// if we were a hull, move our endpoint nearer the wall so impact effects work 
				if( (info.m_nFlags & FIRE_BULLETS_HULL) != 0 && asw_allow_hull_shots.GetBool())
				{
					Tracer.endpos += vecFinalDir * 2.9f;
				}

				if ( pPiercingTracerEnd == NULL )
				{
					MakeTracer( vecTracerSrc, Tracer, pAmmoDef->TracerType(info.m_iAmmoType) );
				}
				else
				{
					MakeUnattachedTracer( vecTracerSrc, Tracer, pAmmoDef->TracerType(info.m_iAmmoType) );
					QAngle	vecAngles;
					VectorAngles( vecFinalDir, vecAngles );
					DispatchParticleEffect( "drone_shot_exit", vecTracerSrc, vecAngles );
#ifdef CLIENT_DLL
					CLocalPlayerFilter filter;
					CBaseEntity::EmitSound( filter, entindex(), "ASW_Alien.Penetrate_Flesh" );
#endif //CLIENT_DLL
				}
			}
		}
		// if we're a child call, then let our parent know where our tracer ended
		if (pPiercingTracerEnd != NULL)
		{
			*pPiercingTracerEnd = vecPiercingTracerEnd;
		}
	}

#ifdef GAME_DLL
	ApplyMultiDamage();
#endif
}

void CASW_Marine::FireBouncingBullets( const FireBulletsInfo_t &info, int iMaxBounce, int iSeedPlus )
{
	if (iMaxBounce < 0)
		return;

#ifdef GAME_DLL
	if (ASWGameRules())
		ASWGameRules()->m_fLastFireTime = gpGlobals->curtime;
#endif

	static int	tracerCount;
	trace_t		tr;
	CAmmoDef*	pAmmoDef	= GetAmmoDef();
	int			nDamageType	= pAmmoDef->DamageType(info.m_iAmmoType);
	int			nAmmoFlags	= pAmmoDef->Flags(info.m_iAmmoType);
	
	bool bDoServerEffects = true;

	float flPlayerDamage = info.m_flPlayerDamage;
	if ( flPlayerDamage == 0 )
	{
		if ( nAmmoFlags & AMMO_INTERPRET_PLRDAMAGE_AS_DAMAGE_TO_PLAYER )
		{
			flPlayerDamage = pAmmoDef->PlrDamage( info.m_iAmmoType );
		}
	}

	// the default attacker is ourselves
	CBaseEntity *pAttacker = info.m_pAttacker ? info.m_pAttacker : this;

	// Make sure we don't have a dangling damage target from a recursive call
	if ( g_MultiDamage.GetTarget() != NULL )
	{
		ApplyMultiDamage();
	}
	  
	ClearMultiDamage();
	g_MultiDamage.SetDamageType( nDamageType | DMG_NEVERGIB );

	Vector vecDir;
	Vector vecEnd;
	Vector vecFinalDir;	// bullet's final direction can be changed by passing through a portal
	
	CASWTraceFilterShot traceFilter( this, info.m_pAdditionalIgnoreEnt, COLLISION_GROUP_NONE );

	int iSeed = (CBaseEntity::GetPredictionRandomSeed() + iSeedPlus );// & 255;

	CShotManipulator Manipulator( info.m_vecDirShooting );

	bool bDoImpacts = false;
	bool bDoTracers = false;
	
	for (int iShot = 0; iShot < info.m_iShots; iShot++)
	{
		bool bHitWater = false;
		bool bHitGlass = false;

		// Prediction is only usable on players
		RandomSeed( iSeed + iShot );	// init random system with this seed

		if (info.m_vecSpread[0] < 0)	// weapon wants simple random spread, not gaussian
		{
			QAngle angChange(info.m_vecSpread[0] * random->RandomFloat(-0.5f, 0.5f),
							info.m_vecSpread[1] * random->RandomFloat(-0.5f, 0.5f),
							info.m_vecSpread[2] * random->RandomFloat(-0.5f, 0.5f));
			matrix3x4_t matrix;
			AngleMatrix( angChange, matrix );
			VectorTransform(info.m_vecDirShooting, matrix, vecDir);
		}
		else
		{
			// If we're firing multiple shots, and the first shot has to be bang on target, ignore spread
			if ( iShot == 0 && info.m_iShots > 1 && (info.m_nFlags & FIRE_BULLETS_FIRST_SHOT_ACCURATE) )
			{
				vecDir = Manipulator.GetShotDirection();
			}
			else
			{
				if (info.m_nFlags & FIRE_BULLETS_ANGULAR_SPREAD)
					vecDir = Manipulator.ApplyAngularSpread( info.m_vecSpread );
				else
					vecDir = Manipulator.ApplySpread( info.m_vecSpread );
			}
		}

		vecEnd = info.m_vecSrc + vecDir * info.m_flDistance;

		if( (info.m_nFlags & FIRE_BULLETS_HULL) != 0 && asw_allow_hull_shots.GetBool())
		{
			// hulls that make it easier to hit targets with the shotgun.
			AI_TraceHull( info.m_vecSrc, vecEnd, Vector( -3, -3, -3 ), Vector( 3, 3, 3 ), MASK_SHOT, &traceFilter, &tr );
		}
		else
		{
			AI_TraceLine(info.m_vecSrc, vecEnd, MASK_SHOT, &traceFilter, &tr);
		}		

		vecFinalDir = tr.endpos - tr.startpos;
		if (vecFinalDir == vec3_origin)
		{
			vecFinalDir = info.m_vecDirShooting;
		}
		VectorNormalize( vecFinalDir );

#ifdef GAME_DLL
		if ( ai_debug_shoot_positions.GetBool() )
			NDebugOverlay::Line(info.m_vecSrc, vecEnd, 255, 255, 255, false, .1 );
#endif

		// Now hit all triggers along the ray that respond to shots...
		// Clip the ray to the first collided solid returned from traceline
		CTakeDamageInfo triggerInfo( pAttacker, pAttacker, info.m_flDamage, nDamageType );
		CalculateBulletDamageForce( &triggerInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
		triggerInfo.ScaleDamageForce( info.m_flDamageForceScale );
		triggerInfo.SetAmmoType( info.m_iAmmoType );
#ifdef GAME_DLL
		TraceAttackToTriggers( triggerInfo, tr.startpos, tr.endpos, vecFinalDir );
#endif

		// Make sure given a valid bullet type
		if (info.m_iAmmoType == -1)
		{
			DevMsg("ERROR: Undefined ammo type!\n");
			return;
		}

		Vector vecTracerDest = tr.endpos;

		// do damage, paint decals
		if (tr.fraction != 1.0)
		{
#ifdef GAME_DLL
			// For shots that don't need persistance
			int soundEntChannel = ( info.m_nFlags&FIRE_BULLETS_TEMPORARY_DANGER_SOUND ) ? SOUNDENT_CHANNEL_BULLET_IMPACT : SOUNDENT_CHANNEL_UNSPECIFIED;

			CSoundEnt::InsertSound( SOUND_BULLET_IMPACT, tr.endpos, 200, 0.5, this, soundEntChannel );
#endif

			// See if the bullet ended up underwater + started out of the water
			if ( !bHitWater && ( enginetrace->GetPointContents( tr.endpos ) & (CONTENTS_WATER|CONTENTS_SLIME) ) )
			{
				bHitWater = HandleShotImpactingWater( info, vecEnd, &traceFilter, &vecTracerDest );
			}

			float flActualDamage = info.m_flDamage;

			// If we hit a player, and we have player damage specified, use that instead
			// Adrian: Make sure to use the currect value if we hit a vehicle the player is currently driving.
			if ( flPlayerDamage != 0.0f )
			{
				if ( tr.m_pEnt->IsPlayer() )
				{
					flActualDamage = flPlayerDamage;
				}
#ifdef GAME_DLL
				else if ( tr.m_pEnt->GetServerVehicle() )
				{
					if ( tr.m_pEnt->GetServerVehicle()->GetPassenger() && tr.m_pEnt->GetServerVehicle()->GetPassenger()->IsPlayer() )
					{
						flActualDamage = flPlayerDamage;
					}
				}
#endif
			}

			int nActualDamageType = nDamageType;
			if ( flActualDamage == 0.0 )
			{
				flActualDamage = g_pGameRules->GetAmmoDamage( pAttacker, tr.m_pEnt, info.m_iAmmoType );
			}
			else
			{
				nActualDamageType = nDamageType | ((flActualDamage > ASW_GIB_DAMAGE_LIMIT) ? DMG_ALWAYSGIB : DMG_NEVERGIB );
			}

			if ( !bHitWater || ((info.m_nFlags & FIRE_BULLETS_DONT_HIT_UNDERWATER) == 0) )
			{
				// Damage specified by function parameter
				CTakeDamageInfo dmgInfo( this, pAttacker, flActualDamage, nActualDamageType );
				CalculateBulletDamageForce( &dmgInfo, info.m_iAmmoType, vecFinalDir, tr.endpos );
				dmgInfo.ScaleDamageForce( info.m_flDamageForceScale );
				dmgInfo.SetAmmoType( info.m_iAmmoType );
				tr.m_pEnt->DispatchTraceAttack( dmgInfo, vecFinalDir, &tr );
				DoDamageAttributeEffects( tr.m_pEnt, dmgInfo, vecFinalDir, &tr );
			
				if ( !bHitWater || (info.m_nFlags & FIRE_BULLETS_ALLOW_WATER_SURFACE_IMPACTS) )
				{
					if ( bDoServerEffects == true )
					{
						DoImpactEffect( tr, nDamageType );
					}
					else
					{
						bDoImpacts = true;
					}
				}
				else
				{
					// We may not impact, but we DO need to affect ragdolls on the client
					CEffectData data;
					data.m_vStart = tr.startpos;
					data.m_vOrigin = tr.endpos;
					data.m_nDamageType = nDamageType;
					
					DispatchEffect( "RagdollImpact", data );
				}
	
#ifdef GAME_DLL
				if ( nAmmoFlags & AMMO_FORCE_DROP_IF_CARRIED )
				{
					// Make sure if the player is holding this, he drops it
					Pickup_ForcePlayerToDropThisObject( tr.m_pEnt );		
				}
#endif
			}
		}

		// See if we hit glass
		if ( tr.m_pEnt != NULL )
		{
#ifdef GAME_DLL
			surfacedata_t *psurf = physprops->GetSurfaceData( tr.surface.surfaceProps );
			if ( ( psurf != NULL ) && ( psurf->game.material == CHAR_TEX_GLASS ) && ( tr.m_pEnt->ClassMatches( "func_breakable" ) ) )
			{
				bHitGlass = true;
			}
#endif
		}

		if ( ( info.m_iTracerFreq != 0 ) && ( tracerCount++ % info.m_iTracerFreq ) == 0 && ( bHitGlass == false ) )
		{
			if ( bDoServerEffects == true )
			{
				if (iMaxBounce == 5) // bad hardcoded number for ricochet gun
				{
					Vector vecTracerSrc = vec3_origin;
					ComputeTracerStartPosition( info.m_vecSrc, &vecTracerSrc );

					trace_t Tracer;
					Tracer = tr;
					Tracer.endpos = vecTracerDest;

					MakeTracer( vecTracerSrc, Tracer, pAmmoDef->TracerType(info.m_iAmmoType) );
				}
				else
				{
					Vector vecTracerSrc = info.m_vecSrc;
					trace_t Tracer;
					Tracer = tr;
					Tracer.endpos = vecTracerDest;

					MakeUnattachedTracer( vecTracerSrc, Tracer, pAmmoDef->TracerType(info.m_iAmmoType) );
				}
			}
			else
			{
				bDoTracers = true;
			}
		}
		// See if we should pass through glass
#ifdef GAME_DLL
		if ( bHitGlass )
		{
			HandleShotImpactingGlass( info, tr, vecFinalDir, &traceFilter );
		}
#endif

		if ( tr.DidHitWorld() )
		{
			// Refire the round, bouncing off the surface
			FireBulletsInfo_t BouncingShotInfo(info);
			BouncingShotInfo.m_iShots = 1;
			BouncingShotInfo.m_vecSrc = tr.endpos;
			BouncingShotInfo.m_vecDirShooting = vecDir;
			// reflect the X+Y off the surface (leave Z intact so the shot is more likely to stay flat and hit enemies)
			float proj = (BouncingShotInfo.m_vecDirShooting).Dot( tr.plane.normal );
			VectorMA( BouncingShotInfo.m_vecDirShooting, -proj*2, tr.plane.normal, BouncingShotInfo.m_vecDirShooting );
			BouncingShotInfo.m_vecDirShooting.z = vecDir.z;

			BouncingShotInfo.m_vecSpread = vec3_origin;
			BouncingShotInfo.m_flDistance = info.m_flDistance*( 1.0f - tr.fraction );
			BouncingShotInfo.m_pAdditionalIgnoreEnt = NULL;			

#ifdef GAME_DLL
			ApplyMultiDamage();		// apply the previous damage, since it'll get cleared when we refire
			int iAliensKilledBeforeBounce = GetMarineResource() ? GetMarineResource()->m_iAliensKilled.Get() : 0;
#endif			
			FireBouncingBullets( BouncingShotInfo, --iMaxBounce );

#ifdef GAME_DLL
			if (GetMarineResource())
			{
				int iAliensKilledByBounce = GetMarineResource()->m_iAliensKilled.Get() - iAliensKilledBeforeBounce;
				GetMarineResource()->m_iAliensKilledByBouncingBullets += iAliensKilledByBounce;
			}
#endif
		}

		//iSeed++;
	}

#ifdef GAME_DLL
	ApplyMultiDamage();
#endif
}

CBaseCombatWeapon* CASW_Marine::GetLastWeaponSwitchedTo()
{
	return dynamic_cast<CBaseCombatWeapon*>(m_hLastWeaponSwitchedTo.Get());
}

bool CASW_Marine::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	if (asw_marine_box_collision.GetBool())	// forces simple box collision on the marines (feels better for friendly fire)
	{
		if ( IntersectRayWithBox( ray, WorldAlignMins() + GetAbsOrigin(), WorldAlignMaxs() + GetAbsOrigin(), DIST_EPSILON, &tr ) )
		{
			tr.hitbox = 0;
			tr.hitgroup = HITGROUP_HEAD;
			return true;
		}
	}

	return BaseClass::TestHitboxes(ray, fContentsMask, tr);
}

void CASW_Marine::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	const char* tracer = "ASWUTracer";
	if (GetActiveASWWeapon())
		tracer = GetActiveASWWeapon()->GetUTracerType();
#ifdef CLIENT_DLL
	CEffectData data;
	data.m_vOrigin = tr.endpos;
	data.m_hEntity = this;
	data.m_nMaterial = m_iDamageAttributeEffects;

	DispatchEffect( tracer, data );
#else
	CRecipientFilter filter;
	filter.AddAllPlayers();
	if (gpGlobals->maxClients > 1 && IsInhabited() && GetCommander())
	{ 
		filter.RemoveRecipient(GetCommander());
	}

	UserMessageBegin( filter, tracer );
		WRITE_SHORT( entindex() );
		WRITE_FLOAT( tr.endpos.x );
		WRITE_FLOAT( tr.endpos.y );
		WRITE_FLOAT( tr.endpos.z );
		WRITE_SHORT( m_iDamageAttributeEffects );
	MessageEnd();
#endif

#ifdef GAME_DLL
	if ( GetPet() )
	{
		GetPet()->OnMarineFired( tr.endpos, GetActiveASWWeapon() ? GetActiveASWWeapon()->GetFireRate() : 0.1f );
	}
#endif
}

void CASW_Marine::MakeUnattachedTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	const char* tracer = "ASWUTracerUnattached";	
#ifdef CLIENT_DLL
	CEffectData data;
	data.m_vOrigin = tr.endpos;
	data.m_hEntity = this;
	data.m_vStart = vecTracerSrc;
	data.m_nMaterial = m_iDamageAttributeEffects;

	DispatchEffect( tracer, data );
#else
	CRecipientFilter filter;
	filter.AddAllPlayers();
	if (gpGlobals->maxClients > 1 && IsInhabited() && GetCommander())
	{ 
		filter.RemoveRecipient(GetCommander());
	}

	UserMessageBegin( filter, tracer );
		WRITE_SHORT( entindex() );
		WRITE_FLOAT( tr.endpos.x );
		WRITE_FLOAT( tr.endpos.y );
		WRITE_FLOAT( tr.endpos.z );
		WRITE_FLOAT( vecTracerSrc.x );
		WRITE_FLOAT( vecTracerSrc.y );
		WRITE_FLOAT( vecTracerSrc.z );
		WRITE_SHORT( m_iDamageAttributeEffects );
	MessageEnd();
#endif
}

// returns which slot in the m_hWeapons array this pickup should go in
int CASW_Marine::GetWeaponPositionForPickup( const char* szWeaponClass, int iDesiredSlot )
{	
	if (!szWeaponClass || !ASWEquipmentList())
	{
		Assert(0);
		return 0;
	}
	
	// allow placing in desired slot if it's the backpack slots
	if ( iDesiredSlot >= 3  || asw_item_hotbar_hud.GetBool() )
	{
		if ( iDesiredSlot == -1 )
		{
			iDesiredSlot = 0;
		}

		return iDesiredSlot;
	}

	// if it's an extra type item, return the 3rd slot as that's the only place it'll fit
	CASW_WeaponInfo* pWeaponData = ASWEquipmentList()->GetWeaponDataFor(szWeaponClass);
	if (pWeaponData && pWeaponData->m_bExtra)
		return 2;

	// if item is unique, then check if we're already carrying one
	if (pWeaponData->m_bUnique)
	{
		CBaseCombatWeapon *pWeapon = GetWeapon(0);
		if (pWeapon && !Q_strcmp(szWeaponClass, pWeapon->GetClassname()))
			return 0;

		pWeapon = GetWeapon(1);
		if (pWeapon && !Q_strcmp(szWeaponClass, pWeapon->GetClassname()))
			return 1;
	}
	
	// return the preferred slot, if any
	if ( iDesiredSlot >= 0 && iDesiredSlot <= 1 ) 	
		return iDesiredSlot;

	if (GetWeapon(0) == NULL)		// primary slot is free
		return 0;
	else if (GetWeapon(1) == NULL)	// secondary slot is free
		return 1;
	// all slots are full
	else if (GetActiveWeapon() == GetWeapon(0))		// we have primary currently selected, so exchange with that
		return 0;
	else if (GetActiveWeapon() == GetWeapon(1))		// we have primary currently selected, so exchange with that
		return 1;
	
	return 0;		// otherwise, swap with the primary slot

		/*
	Potential better system?

	for a weapon:  put in primary slot if free
			if not, put in secondary slot, if free
			if not, drop current weapon and put in that slot

	for a pickup:  put in secondary slot, if free
			if not, put in primary slot, if free
			if not, drop secondary and put in secondary
			*/
}

int CASW_Marine::GetNumberOfWeaponsUsingAmmo(int iAmmoIndex)
{	
	int count = 0;
	// we no longer want to check the marine's full inventory for weapons, just the equip slots
	//for ( int i = 0; i < MAX_WEAPONS; i++ )
	for ( int i = GetStartInventoryEquipSlot(); i <= GetEndInventoryEquipSlot(); i++ )
	{
		CBaseCombatWeapon* pWeapon = GetWeapon(i);
		if (!pWeapon)
			continue;
		if (pWeapon->GetPrimaryAmmoType() == iAmmoIndex
			|| pWeapon->GetSecondaryAmmoType() == iAmmoIndex)
			count++;
	}
	return count;
}

bool CASW_Marine::CanStackAmmo( CASW_Ammo* pNewAmmo, CASW_Ammo* pOldAmmo )
{
	if ( !pNewAmmo || !pOldAmmo )
		return false;

	// check if this is ammo, matches the same ammo type as the one we are trying to pick up and the inventory ammo is not at max stack size
	if ( pOldAmmo->GetAmmoType() == pNewAmmo->GetAmmoType() && pOldAmmo->GetClipCount() < pOldAmmo->GetMaxClipCount() )
		return true;

	return false;
}

bool CASW_Marine::HasThisSpecialAbility( CASW_Weapon *pWeapon )
{
	if ( !pWeapon )
		return false;

	for ( int i = 0; i <= GetEndInventoryEquipSlot(); i++ )
	{
		CASW_Weapon* pInvWeapon = GetASWWeapon(i);

		if (pInvWeapon && Q_strcmp(pInvWeapon->GetClassname(), pWeapon->GetClassname()))
			return true;
	}

	return false;
}

// ApplyMeleeDamage() - Use this to apply marine melee damage (weapon or hull attacks)
void CASW_Marine::ApplyMeleeDamage( CBaseEntity *pHitEntity, CTakeDamageInfo &dmgInfo, Vector &vecAttackDir, trace_t *tr )
{
	if ( !pHitEntity )
	{
		return;
	}

	// Knockback
#ifdef GAME_DLL
	CASW_Melee_Attack *pAttack = GetCurrentMeleeAttack();
	
	if ( pAttack )
	{
		if ( pAttack->m_flKnockbackForce > 0.0f )
		{
			CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>(pHitEntity);
			float flFlatForce = pAttack->m_flKnockbackForce;
			float flUpForce = flFlatForce * asw_melee_knockback_up_force.GetFloat();
			
			// knockback aliens on broad strokes
			if ( pAlien )
			{
				Vector vecToTarget = pAlien->WorldSpaceCenter() - WorldSpaceCenter();
				vecToTarget.z = 0;
				VectorNormalize( vecToTarget );

				// undone: knock aliens to the side to better clear a path for the marine
				//Vector vecDirUp( 0, 0, 1 );
				//float flSideForce = flFlatForce * ( RandomInt( -1, 1 ) == -1 ? -1 : 1);
				//Vector vecSide;
				//CrossProduct( vecToTarget, vecDirUp, vecSide );

				pAlien->Knockback( vecToTarget * flFlatForce + Vector( 0, 0, 1 ) * flUpForce );
				pAlien->ForceFlinch( vecAttackDir );
			}
		}
	}
#endif

	ApplyLifeSteal( pHitEntity, dmgInfo.GetDamage() );
	pHitEntity->DispatchTraceAttack( dmgInfo, vecAttackDir, tr );
	m_RecentMeleeHits.AddToTail( pHitEntity );

	ASW_WPN_MSG_CONVAR( asw_melee_debug, "%s(): [%.3f] Doing %f melee damage damage to %d:%s\n", __FUNCTION__, gpGlobals->curtime, dmgInfo.GetDamage(), pHitEntity->entindex(), pHitEntity->GetClassname() );

	ApplyMultiDamage();
}

void CASW_Marine::ApplyLifeSteal( CBaseEntity *pEntity, float flDamageDealt )
{
	CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
	if ( !pAlien )
	{
		return;
	}

	// Do life steal here
	float flHealthStolen = flDamageDealt;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( this, flHealthStolen, mod_lifesteal_melee );
	float flDiff = flDamageDealt - flHealthStolen;

	if ( flDiff > 0 )
	{
#ifdef GAME_DLL
		AddSlowHeal( flHealthStolen, 3, this );
#else
		CLocalPlayerFilter filter;
		CBaseEntity::EmitSound( filter, entindex(), "ASW_Health.Pickup" );

		CUtlReference<CNewParticleEffect> pEffect;
		pEffect = pAlien->ParticleProp()->Create( "lifesteal_stealhealth", PATTACH_ABSORIGIN_FOLLOW );
		pAlien->ParticleProp()->AddControlPoint( pEffect, 1, this, PATTACH_POINT_FOLLOW, "forward" );
		pEffect->SetControlPoint( 1, WorldSpaceCenter() );
#endif
	}
}

void CASW_Marine::PlayMeleeImpactEffects( CBaseEntity *pEntity, trace_t *tr )
{
	if ( !pEntity )
	{
		return;
	}

	UTIL_ImpactTrace( tr, DMG_CLUB );

	CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>(pEntity);

	if ( pAlien )
	{
#ifdef GAME_DLL
		// play a melee hit sound
		CPASAttenuationFilter otherfilter;
		CBaseEntity::EmitSound( otherfilter, pAlien->entindex(), "ASW.MarineMeleeAttack" );
#else	// #ifdef GAME_DLL
		CLocalPlayerFilter filter;
		CBaseEntity::EmitSound( filter, pAlien->entindex(), "ASW.MarineMeleeAttackFP" );
#endif	// #ifdef GAME_DLL
	}

#ifdef CLIENT_DLL
	DispatchParticleEffect( "melee_contact", tr->endpos, QAngle( 0, 0, 0 ) );
#endif	// #ifdef CLIENT_DLL
}

CASW_Melee_Attack* CASW_Marine::GetCurrentMeleeAttack()
{
	return ASWMeleeSystem()->GetMeleeAttackByID( m_iMeleeAttackID.Get() );
}

void CASW_Marine::HandlePredictedAnimEvent( int event, const char* options )
{
	if ( event == AE_EMPTY )
	{
	}
	else if ( event == AE_MELEE_DAMAGE )
	{
		float flYawStart, flYawEnd;

		flYawStart = flYawEnd = 0.0f;

		const char *p = options;
		char token[256];		
		if ( options[0] )
		{
			// Read in yaw start
			p = nexttoken( token, p, ' ' );

			if( token )
			{
				flYawStart = atof( token );
			}

			// Read in yaw end
			p = nexttoken( token, p, ' ' );

			if( token )
			{
				flYawEnd = atof( token );
			}
		}

		DoMeleeDamageTrace( flYawStart, flYawEnd );
	}
	else if ( event == AE_MELEE_START_COLLISION_DAMAGE )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_MELEE_START_COLLISION_DAMAGE\n", IsServer() ? "s" : "   c" );
		}
		m_bMeleeCollisionDamage = true;
	}
	else if ( event == AE_MELEE_STOP_COLLISION_DAMAGE )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_MELEE_STOP_COLLISION_DAMAGE\n", IsServer() ? "s" : "   c" );
		}
		m_bMeleeCollisionDamage = false;
	}
	else if ( event == AE_START_DETECTING_COMBO )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_START_DETECTING_COMBO\n", IsServer() ? "s" : "   c" );
		}
		m_bMeleeComboKeypressAllowed = true;
	}
	else if ( event == AE_STOP_DETECTING_COMBO )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_STOP_DETECTING_COMBO\n", IsServer() ? "s" : "   c" );
		}
		m_bMeleeComboKeypressAllowed = false;
	}
	else if ( event == AE_COMBO_TRANSITION )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_COMBO_TRANSITION\n", IsServer() ? "s" : "   c" );
		}
		m_bMeleeComboTransitionAllowed = true;
	}
	else if ( event == AE_ALLOW_MOVEMENT )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_ALLOW_MOVEMENT\n", IsServer() ? "s" : "   c" );
		}
		m_iMeleeAllowMovement = MELEE_MOVEMENT_FULL;
	}
	else if ( event == AE_SKILL_EVENT )
	{
		if ( asw_melee_debug.GetBool() )
		{
			Msg( "%s AE_SKILL_EVENT %s\n", IsServer() ? "s" : "   c", options );
		}
		char token[256];
		const char *p = options;
		p = nexttoken(token, p, ' ');
		if ( token ) 
		{
			if ( !Q_stricmp( token, "JumpJet" ) && ASWGameMovement() )
			{				
				//m_iMeleeAllowMovement = MELEE_MOVEMENT_FULL;
				//ASWGameMovement()->DoJumpJet();
			}
			else if ( !Q_stricmp( token, "ApplyBuff" ) )
			{
				if ( m_hAbilityAwaitingAnimEvent.Get() )
				{
					m_hAbilityAwaitingAnimEvent->OnBuffAnimEvent();
				}
			}
			else if ( !Q_stricmp( token, "RelectProjectiles" ) )
			{
				m_bReflectingProjectiles = true;
			}
		}
	}
	else
	{
#ifdef GAME_DLL
		//HandleAnimEvent( (animevent_t) event );
#else
		FireEvent( GetAbsOrigin(), GetAbsAngles(), event, options );
#endif
	}
}

// returns weapon's position in our myweapons array
int CASW_Marine::GetWeaponIndex( CBaseCombatWeapon *pWeapon ) const
{
	for ( int i = 0; i < WeaponCount() ; i++ )
	{
		if ( GetWeapon( i ) == pWeapon )
			return i;
	}
	return -1;
}

// DoMeleeDamageTrace()
// performs a melee damage trace forward or in a yaw range (counterclock wise, relative to the marine's forward vector)
void CASW_Marine::DoMeleeDamageTrace( float flYawStart, float flYawEnd )
{
	if ( asw_melee_debug.GetBool() )
	{
		Msg( "%s DoMeleeDamageTrace\n", IsServer() ? "[S]" : "[C]" );
	}

	float flDistance = 50.0f;
	float flTraceSize = 16.0f;
	CASW_Melee_Attack *pAttack = GetCurrentMeleeAttack();

	bool bHitBehindMarine = false;

	if ( pAttack )
	{
		if ( pAttack->m_flTraceDistance > 0 )
		{
			flDistance = pAttack->m_flTraceDistance;
		}
		if ( pAttack->m_flTraceHullSize > 0 )
		{
			flTraceSize = pAttack->m_flTraceHullSize;
		}

		bHitBehindMarine = pAttack->m_bAllowHitsBehindMarine;
	}

	Vector maxs, mins;

	Vector vecTraceForward, vecTraceRight;
	AngleVectors( GetAbsAngles(), &vecTraceForward, &vecTraceRight, NULL );

	Vector vecTraceStart = GetAbsOrigin();

	// For directed attacks, this is the allowed angle tolerance for a hit
	float flAttackConeAngle = 0.0f;

	float flVerticalOffset = WorldAlignSize().z * 0.5;

	if( flVerticalOffset < maxs.z )
	{
		// There isn't enough room to trace this hull, it's going to drag the ground.
		// so make the vertical offset just enough to clear the ground.
		flVerticalOffset = maxs.z + 1.0;
	}

	vecTraceStart.z += flVerticalOffset;

	if ( fabs(flYawStart - flYawEnd) > 0.0f )
	{
		QAngle angleStart = vec3_angle;
		QAngle angleEnd = vec3_angle;

		// If a yaw range is specified, compute an AABB that bounds the yaw range
		flYawStart = AngleNormalize( flYawStart );
		flYawEnd = AngleNormalize( flYawEnd );
		
		flAttackConeAngle = 0.5f * AngleDiff(flYawEnd, flYawStart);

		angleStart[ YAW ] = flYawStart;
		angleEnd[ YAW ] = flYawEnd;

		Vector vecAimStart, vecAimEnd;
		VectorRotate( vecTraceForward, angleStart, vecAimStart );
		VectorRotate( vecTraceForward, angleEnd, vecAimEnd );

		vecTraceForward = (0.5f) * (vecAimStart + vecAimEnd);
		VectorNormalize( vecTraceForward );

		// Compute trace hull size
		// If we're given an angle to sweep out, set the Y hull size to bound the cone	
		Vector vecExtents = 0.5 * ((vecAimEnd - vecAimStart) * flDistance);

		maxs.x = MAX( vecExtents.x, -vecExtents.x );
		maxs.y = MAX( vecExtents.y, -vecExtents.y );

		mins.x = MIN( vecExtents.x, -vecExtents.x );
		mins.y = MIN( vecExtents.y, -vecExtents.y );

		maxs.z = 32.0f;
		mins.z = 4.0f;

		// Yaw angles may behind the marine, so allow hits even if creature is behind the marine
		bHitBehindMarine = true;

#ifdef GAME_DLL
		if ( ai_show_hull_attacks.GetBool() )
		{
			NDebugOverlay::Line( vecTraceStart, vecTraceStart + vecAimStart * flDistance, 255, 255, 0, true, 1.0f );
			NDebugOverlay::Line( vecTraceStart, vecTraceStart + vecAimEnd * flDistance, 0, 255, 0, true, 1.0f );
			NDebugOverlay::Line( vecTraceStart, vecTraceStart + vecTraceForward * flDistance, 255, 0, 0, true, 1.0f );		
		}
#endif
	}
	else
	{
		// otherwise, just use the standard hull
		maxs.x = flTraceSize;
		maxs.y = flTraceSize;
		maxs.z = ASW_MARINE_MELEE_HULL_TRACE_Z;

		mins.x = -flTraceSize;
		mins.y = -flTraceSize;
		mins.z = -ASW_MARINE_MELEE_HULL_TRACE_Z;
	}

	Vector vecTraceEnd = vecTraceStart + (vecTraceForward * flDistance);

	// asw - make melee attacks trace below us too, so it's possible hard to hit things just below you on a slope
	mins.z -= 30;

#ifdef GAME_DLL
	// check for turning on lag compensation	
	CASW_Player *pPlayer = GetCommander();
	bool bLagComp = false;
	if ( pPlayer && IsInhabited() && !CASW_Lag_Compensation::IsInLagCompensation() )
	{
		bLagComp = true;
		CASW_Lag_Compensation::AllowLagCompensation( pPlayer );
		CASW_Lag_Compensation::RequestLagCompensation( pPlayer, pPlayer->GetCurrentUserCommand() );
	}
#endif
	const CBaseEntity * ent = NULL;
	if ( g_pGameRules->IsMultiplayer() )
	{
		// temp remove suppress host
		ent = te->GetSuppressHost();
		te->SetSuppressHost( NULL );
	}

	MeleeTraceHullAttack( vecTraceStart, vecTraceEnd, mins, maxs, bHitBehindMarine, flAttackConeAngle );

	if ( g_pGameRules->IsMultiplayer() )
	{
		te->SetSuppressHost( (CBaseEntity *) ent );
	}
#ifdef GAME_DLL
	if ( bLagComp )
	{
		CASW_Lag_Compensation::FinishLagCompensation();	// undo lag compensation if we need to
	}
#endif
}

CBaseEntity *CASW_Marine::MeleeTraceHullAttack( const Vector &vecStart, const Vector &vecEnd, const Vector &vecMins, const Vector &vecMaxs, bool bHitBehindMarine, float flAttackCone )
{
	VPROF( "CASW_Marine::MeleeTraceHullAttack() - Marine melee attacks" );

	CTakeDamageInfo	dmgInfo( this, this, 0.0f, DMG_CLUB );
	ASWCalculateMarineMeleeDamage( &dmgInfo, this );

	Vector vecAttackDir = vecEnd - vecStart;
	VectorNormalize( vecAttackDir );

	CASW_Trace_Filter_Melee traceFilter( this, COLLISION_GROUP_NONE, this, false, bHitBehindMarine, &vecAttackDir, flAttackCone, &m_RecentMeleeHits );

	Ray_t ray;
	ray.Init( vecStart, vecEnd, vecMins, vecMaxs );

	trace_t tr;
	enginetrace->TraceRay( ray, MASK_SHOT_HULL, &traceFilter, &tr );

	Vector vecAttackerCenter = WorldSpaceCenter();

	CASW_Weapon_Melee *pMeleeWeapon = dynamic_cast<CASW_Weapon_Melee*>(GetActiveASWWeapon());

	// Perform damage on hit entities
	for ( int i = 0; i < traceFilter.m_nNumHits; i++ )
	{
		trace_t* tr = &traceFilter.m_HitTraces[i];
		CBaseEntity *pHitEntity = tr->m_pEnt;

		// TODO: TraceAttack should come from the impact fist?  Would need to somehow mark which bone is being used for which melee attack?
		// allow melee attacks to specify a source offset for effect playback
		Vector vecTraceAttackOffset;
		ASWMeleeSystem()->ComputeTraceOffset( this, vecTraceAttackOffset );

		Vector vecHitDir = tr->endpos - (vecAttackerCenter + vecTraceAttackOffset);
		VectorNormalize( vecHitDir );

		// notify melee weapons
		if ( pMeleeWeapon )
		{
			pMeleeWeapon->OnMeleeDamageTraceHit( dmgInfo, vecHitDir, tr );
		}

		ASWCalculateMarineMeleeDamageForce( &dmgInfo, this, vecHitDir, tr );

		// actually perform the damage
		ApplyMeleeDamage( pHitEntity, dmgInfo, vecHitDir, tr );

#ifdef GAME_DLL
		// Handy debuging tool to visualize HullAttack trace
		if ( ai_show_hull_attacks.GetBool() )
		{
			NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + dmgInfo.GetDamageForce(), 0, 128, 0, true, 1.0f );
			NDebugOverlay::EntityBounds( pHitEntity, 128, 0, 0, 60, 3.0f );
		}
#endif
	}

	// do an impact effect for kicking some things
	PlayMeleeImpactEffects( traceFilter.m_hBestHit, traceFilter.m_pBestTrace );

#ifdef GAME_DLL
	// Handy debuging tool to visualize HullAttack trace
	if ( ai_show_hull_attacks.GetBool() )
	{
		// Draw this using SweptBox since the engine is doing AABB traces
		NDebugOverlay::SweptBox( vecStart, vecEnd, vecMins, vecMaxs, vec3_angle, 255, 0, 0, 255, 1.0f );
	}
#endif

	return traceFilter.m_hBestHit;	
}

void CASW_Marine::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr )
{
#ifdef GAME_DLL
	m_fNoDamageDecal = false;
	if ( m_takedamage == DAMAGE_NO )
		return;
#endif	

	CTakeDamageInfo subInfo = info;

#ifdef GAME_DLL
	SetLastHitGroup( ptr->hitgroup );
	m_nForceBone = ptr->physicsbone;		// save this bone for physics forces
#endif

	Assert( m_nForceBone > -255 && m_nForceBone < 256 );	

	if ( subInfo.GetDamage() >= 1.0 && !(subInfo.GetDamageType() & DMG_SHOCK )
		&& !( subInfo.GetDamageType() & DMG_BURN ) )
	{
#ifdef GAME_DLL
		Bleed( subInfo, ptr->endpos, vecDir, ptr );
		if ( ptr->hitgroup == HITGROUP_HEAD && m_iHealth - subInfo.GetDamage() > 0 )
		{
			m_fNoDamageDecal = true;
		}
#else
		Bleed( subInfo, ptr->endpos, vecDir, ptr );
#endif		
	}

	if( !info.GetInflictor() )
	{
		subInfo.SetInflictor( info.GetAttacker() );
	}

#ifdef GAME_DLL
	AddMultiDamage( subInfo, this );
#endif
}

void CASW_Marine::Bleed( const CTakeDamageInfo &info, const Vector &vecPos, const Vector &vecDir, trace_t *ptr )
{
#ifdef GAME_DLL
	Vector vecDamagePos = info.GetDamagePosition();
	CRecipientFilter filter;
	filter.AddAllPlayers();
	
	// if we've been shot by another marine...
	if ( info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE )
	{
		if ( asw_marine_ff.GetInt() == 0 )
			return;

		UserMessageBegin( filter, "ASWMarineHitByFF" );	
		WRITE_SHORT( entindex() );
		WRITE_FLOAT( vecDamagePos.x );
		WRITE_FLOAT( vecDamagePos.y );
		WRITE_FLOAT( vecDamagePos.z );
		MessageEnd();
	}
	else
	{
		Vector vecInflictorPos = vecDamagePos;
		if ( info.GetInflictor() )
		{
			vecInflictorPos = info.GetInflictor()->GetAbsOrigin();
		}

		UserMessageBegin( filter, "ASWMarineHitByMelee" );
		WRITE_SHORT( entindex() );
		WRITE_FLOAT( vecInflictorPos.x );
		WRITE_FLOAT( vecInflictorPos.y );
		WRITE_FLOAT( vecInflictorPos.z );
		MessageEnd();
	}
#endif
	//DoBloodDecal( subInfo.GetDamage(), vecPos, vecDir, ptr, subInfo.GetDamageType() );
}

void CASW_Marine::RemoveSuitPower( int nPower )
{
	Assert( nPower >= 0 );

	bool bPowerWasFull = false;
	if ( m_iSuitPower >= m_iMaxSuitPower )
		bPowerWasFull = true;

	m_iSuitPower = MAX( m_iSuitPower - nPower, 0 );

	IGameEvent * event = gameeventmanager->CreateEvent( "ability_cast" );
	if ( event )
	{
		CASW_Player *pPlayer = GetCommander();
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		gameeventmanager->FireEvent( event );
	}

	m_bSuitPowerCharging = false;
	float flStartRecharge = gpGlobals->curtime;
		
	// if suit power was not full, only take away a percentage of the recharge time when it resets
	if ( bPowerWasFull == false )
	{
		float flPowerPercent = float(nPower) / float(m_iMaxSuitPower);
		float flPrevStart = GetSuitPowerRechargeStart();
		flStartRecharge = flPrevStart + ( ASW_SUITPOWER_RECHARGE_DELAY * flPowerPercent );
	}

	SetSuitPowerRechargeStart( flStartRecharge );
}

void CASW_Marine::RefundSuitPower( int nPower )
{
	Assert( nPower >= 0 );
	m_iSuitPower = MIN( m_iMaxSuitPower, m_iSuitPower + nPower );

	// Undo-the effects of RemoveSuitPower(), which takes away from the recharge meter
	if ( m_iSuitPower < m_iMaxSuitPower )
	{
		float flPowerPercent = float(nPower) / float(m_iMaxSuitPower);
		float flPrevStart = GetSuitPowerRechargeStart();
		float flStartRecharge = flPrevStart - ( ASW_SUITPOWER_RECHARGE_DELAY * flPowerPercent );
		SetSuitPowerRechargeStart( flStartRecharge );
	}
	else
	{
		SetSuitPowerRechargeStart( gpGlobals->curtime - ASW_SUITPOWER_RECHARGE_DELAY );
	}
}

void CASW_Marine::SetSuitPowerRechargeStart( float flStart ) 
{ 
	// don't go above the max recarge time
	m_fSuitPowerRechargeStart = MIN( flStart, gpGlobals->curtime ); 
}

void CASW_Marine::ASWThinkSuitPowerCharge()
{
	if ( ASWGameRules()->GetGameState() != ASW_GS_INGAME )
	{
		// Don't recharge while they're in the debrief
		SetSuitPowerRechargeStart( gpGlobals->curtime );
		return;
	}

	int nRechargeAmount = m_iMaxSuitPower * asw_power_recharge_percentage.GetFloat();

	int iSuitPower = GetSuitPower();
	if ( iSuitPower >= nRechargeAmount )
	{
		if ( m_bSuitPowerCharging )
		{
			m_bSuitPowerCharging = false;

#ifdef CLIENT_DLL
			IGameEvent * event = gameeventmanager->CreateEvent( "suit_power_full" );
			if ( event )
			{
				int nAvailableSlots = 0;

				for ( int nSlot = GetStartAbilitySlot(); nSlot <= GetEndAbilitySlot(); ++nSlot )
				{
					// check we have a suit ability in that slot
					if ( !GetASWWeapon( nSlot ) )
						continue;

					nAvailableSlots |= ( 1 << ( nSlot - GetStartAbilitySlot() ) );
				}

				CASW_Player *pPlayer = GetCommander();
				event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
				event->SetInt( "availableslots", nAvailableSlots );
				gameeventmanager->FireEventClientSide( event );
			}
#endif
		}
		return;
	}

	if ( !m_bSuitPowerCharging && (GetSuitPowerRechargeStart() + ASW_SUITPOWER_RECHARGE_DELAY) <= gpGlobals->curtime )
	{
		m_bSuitPowerCharging = true;
		m_fNextSuitPowerTick = gpGlobals->curtime;
	}

	if ( m_bSuitPowerCharging && m_fNextSuitPowerTick <= gpGlobals->curtime )
	{
		if ( asw_instant_power_recharge.GetBool() )
		{
			SetSuitPower( nRechargeAmount );
		}
		else
		{
			SetSuitPower( iSuitPower + 1 );
			m_fNextSuitPowerTick = gpGlobals->curtime + 0.3f;
		}
		
		// Msg( "%s: SUIT POWER = %d\n", IsServerDll() ? "S" : "C", GetSuitPower() );
	}
}

void CASW_Marine::SetHealthRechargeStart( float flStart ) 
{ 
	if ( !asw_health_recharge_enabled.GetBool() )
		return;

	// don't go above the max recarge time
	m_bHealthCharged = false;
	m_fHealthRechargeStart = MIN( flStart, gpGlobals->curtime ); 
}

void CASW_Marine::SetHealthStationUseStart( float flStart ) 
{ 
	m_fHealthStationUseStart = MIN( flStart, gpGlobals->curtime ); 
}

void CASW_Marine::ASWThinkHealthCharge()
{
	if ( !asw_health_recharge_enabled.GetBool() )
		return;

	if ( !m_bHealthCharged && (GetHealthRechargeStart() + asw_health_recharge_delay.GetFloat() ) <= gpGlobals->curtime )
	{
		m_bHealthCharged = true;
#ifdef GAME_DLL
		//AddSlowHeal( GetMaxHealth() - GetHealth(), 100, this );
		SetHealth( GetMaxHealth() );

		CPASFilter filter( GetAbsOrigin() );
		UserMessageBegin( filter, "ASWHealthRecharged" );
		WRITE_SHORT( entindex() ); 
		MessageEnd();
#endif
	}
}

bool CASW_Marine::CanDoForcedAction( int iForcedAction )
{
	// check our current weapon allows us to do a forced action
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if ( pWeapon && !pWeapon->CanDoForcedAction( iForcedAction ) )
		return false;

	// check our abilities
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		pWeapon = GetASWWeapon( i );
		if ( pWeapon && !pWeapon->CanDoForcedAction( iForcedAction ) )
			return false;
	}
	return true;
}

bool CASW_Marine::IsMeleeInhibited()
{
	if ( m_bInhibitMelee.Get() )
		return true;

	// allow buffs to prevent melee attacks
	int iBuffs = BuffManager()->GetNumBuffs();
	for ( int i = 0; i < iBuffs; i++ )
	{
		CASW_Buff *pBuff = BuffManager()->GetBuff( i );
		if ( pBuff && pBuff->ShouldPreventMelee() )
			return true;
	}

	// check our current weapon allows us to do a melee attack
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if ( pWeapon && pWeapon->IsMeleeInhibited() )
		return true;

	// check our abilities
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		pWeapon = GetASWWeapon( i );
		if ( pWeapon && pWeapon->IsMeleeInhibited() )
			return true;
	}

	return false;
}

bool CASW_Marine::IsFiringInhibited()
{
	if ( m_bInhibitFiring.Get() )
		return true;

	// check our current weapon allows us to fire
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if ( pWeapon && pWeapon->IsFiringInhibited() )
		return true;

	// check our abilities
	for ( int i = GetStartAbilitySlot(); i <= GetEndAbilitySlot(); i++ )
	{
		pWeapon = GetASWWeapon( i );
		if ( pWeapon && pWeapon->IsFiringInhibited() )
			return true;
	}

	return false;
}
