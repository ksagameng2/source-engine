//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_node.h"
#include "ai_hull.h"
#include "ai_hint.h"
#include "ai_squad.h"
#include "ai_senses.h"
#include "ai_navigator.h"
#include "ai_motor.h"
#include "ai_behavior.h"
#include "ai_baseactor.h" 
#include "ai_behavior_lead.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_assault.h"
#include "soundent.h"
#include "game.h"
#include "npcevent.h"
#include "entitylist.h"
#include "activitylist.h"
#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "sceneentity.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_marine_resource.h"
#include "asw_marine_profile.h"
#include "asw_weapon.h"
#include "asw_marine_speech.h"
//#include "asw_drone.h"
#include "asw_pickup.h"
#include "asw_pickup_weapon.h"
#include "asw_ammo.h"
//#include "asw_shareddefs.h"
//#include "asw_item_ammoclip_shared.h"
#include "asw_gamerules.h"
#include "asw_gamestats.h"
#include "asw_mission_manager.h"
#include "ammodef.h"
#include "asw_shareddefs.h"
#include "asw_sentry_base.h"
#include "asw_button_area.h"
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "asw_fx_shared.h"
#include "asw_parasite.h"
#include "shareddefs.h"
#include "iasw_vehicle.h"
#include "obstacle_pushaway.h"
#include "asw_computer_area.h"
#include "asw_remote_turret_shared.h"
#include "asw_util_shared.h"
#include "EntityFlame.h"
#include "physics_prop_ragdoll.h"
#include "asw_weapon_flashlight_shared.h"
#include "beam_shared.h"
#include "iasw_server_usable_entity.h"
#include "asw_weapon_ammo_bag_shared.h"
#include "datacache/imdlcache.h"
#include "asw_weapon_autogun_shared.h"
#include "asw_burning.h"
#include "asw_door.h"
#include "asw_hack.h"
#include "asw_ammo_quest_item_shared.h"
#include "te_effect_dispatch.h"
#include "asw_trace_filter_melee.h"
#include "ai_moveprobe.h"
#include "asw_ai_senses.h"
#include "particle_parse.h"
#include "persistent_item_system.h"
#include "item_creation.h"
#include "asw_director.h"
#include "asw_body_snatch_state.h"
#include "asw_harvester.h"
#include "ai_network.h"
#include "asw_inventory_manager.h"
#include "asw_melee_system.h"
#include "asw_suit_upgrade_shared.h"
#include "asw_persistent_items.h"
#include "asw_pet.h"
#include "asw_weapon_ability_shared.h"
#include "asw_pickup_money.h"
#include "world.h"
#include "asw_spawner.h"
#include "asw_alien.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ASW_DEFAULT_MARINE_MODEL "models/swarm/marine/marine.mdl"

//#define ASW_MARINE_ALWAYS_VPHYSICS

extern ConVar asw_xp_medic_heal_value;

ConVar asw_marine_fear("asw_marine_fear", "0", FCVAR_CHEAT, "Use fear mechanics.");
ConVar asw_marine_fear_distance_near("asw_marine_fear_distance_near", "500.0f", FCVAR_CHEAT, "When a marine is further than this distance from others they feel fear.");
ConVar asw_marine_fear_distance_far("asw_marine_fear_distance_far", "1000.0f", FCVAR_CHEAT, "When a marine is further than this distance from others they reach maximum fear.");
ConVar asw_marine_fear_use_nco("asw_marine_fear_use_nco", "0", FCVAR_CHEAT, "Fear is base on distance from NCO.");
ConVar asw_marine_draw_arrow_to_bodysnatcher("asw_marine_draw_arrow_to_bodysnatcher", "0", FCVAR_CHEAT );
ConVar asw_marine_killprotection_debugging("asw_marine_killprotection_debugging", "0", FCVAR_CHEAT, "Additional debugging text for marine kill protection." ); ///< TODO: remove
ConVar asw_ammo_stack_debug( "asw_ammo_stack_debug", "0", FCVAR_CHEAT, "Prints debug info about ammo stacks" );
ConVar asw_marine_fall_damage( "asw_marine_fall_damage", "0", FCVAR_CHEAT, "Marines take falling damage" );
ConVar asw_officer_scale( "asw_officer_scale", "1.0", FCVAR_CHEAT, "Officer model scale" );
ConVar asw_melee_scale( "asw_melee_scale", "1.4", FCVAR_CHEAT, "Melee model scale" );
ConVar asw_tech_scale( "asw_tech_scale", "1.0", FCVAR_CHEAT, "Tech model scale" );
ConVar asw_special_weapons_scale( "asw_special_weapons_scale", "1.0", FCVAR_CHEAT, "Special Weapons model scale" );
ConVar asw_bio_weapons_scale( "asw_bio_weapons_scale", "1.15", FCVAR_CHEAT, "bio_weapons model scale" );
ConVar asw_protection_diminishing_returns( "asw_protection_diminishing_returns", "1", FCVAR_CHEAT, "Apply diminishing returns to marine armor protection values" );
ConVar asw_protection_diminishing_returns_approach( "asw_protection_diminishing_returns_approach", "0.9", FCVAR_CHEAT, "Value that damage reduction will approach as protection increases" );
ConVar asw_marine_stumble_on_damage( "asw_marine_stumble_on_damage", "1", FCVAR_CHEAT, "Marine stumbles when he takes damage" );
ConVar asw_stumble_interval( "asw_stumble_interval", "2.0", FCVAR_CHEAT, "Min time between stumbles" );
ConVar asw_target_slots( "asw_target_slots", "0", FCVAR_CHEAT, "Show target slots" );

extern ConVar asw_hl_models;
extern ConVar asw_new_melee_model;
extern ConVar asw_persistent_marines;
extern ConVar asw_item_hotbar_hud;
extern ConVar asw_melee_debug;
extern ConVar asw_xp_debug;
extern ConVar asw_use_item_identification;
extern ConVar asw_marine_health_base;
extern ConVar asw_marine_health_growth;
extern ConVar asw_health_recharge_enabled;

//=========================================================
// Marine activities
//=========================================================

LINK_ENTITY_TO_CLASS( asw_marine, CASW_Marine );

void SendProxy_CropMarineFlagsToPlayerFlagBitsLength( const SendProp *pProp, const void *pStruct, const void *pVarData, DVariant *pOut, int iElement, int objectID)
{
	int mask = (1<<PLAYER_FLAG_BITS) - 1;
	int data = *(int *)pVarData;

	pOut->m_Int = ( data & mask );
}

IMPLEMENT_SERVERCLASS_ST(CASW_Marine, DT_ASW_Marine)
	SendPropExclude	( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude	( "DT_BaseAnimating", "m_flPlaybackRate" ),	
	SendPropExclude	( "DT_BaseAnimating", "m_nSequence" ),	
	SendPropExclude	( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude	( "DT_BaseAnimating", "m_nNewSequenceParity" ),
	SendPropExclude	( "DT_BaseAnimating", "m_nResetEventsParity" ),
	SendPropExclude	( "DT_BaseCombatCharacter", "bcc_localdata" ),
		
	// asw_playeranimstate and clientside animation takes care of these on the client
	SendPropExclude	( "DT_ServerAnimationData" , "m_flCycle" ),	
	SendPropExclude	( "DT_AnimTimeMustBeFirst" , "m_flAnimTime" ),

	// We need to send a hi-res origin to avoid prediction errors sliding along walls
	SendPropExclude	( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropVector	( SENDINFO( m_vecOrigin ), -1,  SPROP_NOSCALE|SPROP_CHANGES_OFTEN, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	
	SendPropFloat	( SENDINFO_VECTORELEM( m_vecVelocity, 0 ), 32, SPROP_NOSCALE|SPROP_CHANGES_OFTEN ),
	SendPropFloat	( SENDINFO_VECTORELEM( m_vecVelocity, 1 ), 32, SPROP_NOSCALE|SPROP_CHANGES_OFTEN ),
	SendPropFloat	( SENDINFO_VECTORELEM( m_vecVelocity, 2 ), 32, SPROP_NOSCALE|SPROP_CHANGES_OFTEN ),

	SendPropFloat	( SENDINFO( m_fAIPitch ), 0, SPROP_NOSCALE),
	SendPropInt		( SENDINFO( m_fFlags ), PLAYER_FLAG_BITS, SPROP_UNSIGNED|SPROP_CHANGES_OFTEN, SendProxy_CropMarineFlagsToPlayerFlagBitsLength ),
	SendPropInt		( SENDINFO( m_iHealth ), 10 ),
	SendPropInt		( SENDINFO( m_iMaxHealth ), 10 ),	
	SendPropFloat	( SENDINFO( m_fHealthRechargeStart ) ),
	SendPropFloat	( SENDINFO( m_fHealthStationUseStart ) ),
	SendPropInt		( SENDINFO( m_iSuitPower ), 10 ),
	SendPropInt		( SENDINFO( m_iMaxSuitPower ), 10 ),
	SendPropFloat	( SENDINFO( m_fSuitPowerRechargeStart ) ),
	SendPropFloat	( SENDINFO( m_fInfestedTime ), 6,	SPROP_UNSIGNED,	0.0f,	64.0f ),
	SendPropTime	( SENDINFO( m_flDevourEndTime ) ),	
	SendPropTime	( SENDINFO( m_flDevourStartTime ) ),	
	SendPropInt		( SENDINFO( m_ASWOrders ), 4),
	SendPropEHandle	( SENDINFO( m_Commander ) ),
	SendPropArray3	( SENDINFO_ARRAY3( m_iAmmo ), SendPropInt( SENDINFO_ARRAY( m_iAmmo ), 10, SPROP_UNSIGNED ) ),
	SendPropBool	( SENDINFO( m_bSlowHeal ) ),
	SendPropBool	( SENDINFO( m_bPreventMovement ) ),
	SendPropFloat	( SENDINFO( m_fFFGuardTime ), 0, SPROP_NOSCALE ),
	SendPropBool    ( SENDINFO( m_bFiringStoredCrit ) ),

	SendPropEHandle ( SENDINFO( m_hSelectedSuitAbility ) ),
	SendPropBool    ( SENDINFO( m_bCastingSuitAbility ) ),
	SendPropBool    ( SENDINFO( m_bInhibitFiring ) ),
	SendPropBool    ( SENDINFO( m_bInhibitMelee ) ),
	SendPropEHandle ( SENDINFO( m_hUsingEntity ) ),
	SendPropEHandle ( SENDINFO( m_hCurrentHack ) ),
	SendPropEHandle ( SENDINFO( m_hHealthPanel ) ),
	
	SendPropVector	( SENDINFO( m_vecFacingPointFromServer ), 0, SPROP_NOSCALE ),
	SendPropEHandle	( SENDINFO( m_hGroundEntity ), SPROP_CHANGES_OFTEN ),
	SendPropEHandle	( SENDINFO( m_hMarineFollowTarget ) ),
	SendPropTime	( SENDINFO( m_fStopMarineTime ) ),
	SendPropTime	( SENDINFO( m_fNextMeleeTime ) ),	
	SendPropTime	( SENDINFO( m_flNextAttack ) ),
	SendPropInt		( SENDINFO( m_iMeleeAttackID ), 7, SPROP_UNSIGNED ),

	SendPropBool	( SENDINFO( m_bOnFire ) ),

	// emotes
	SendPropBool	( SENDINFO( bEmoteMedic ) ),
	SendPropBool	( SENDINFO( bEmoteAmmo ) ),
	SendPropBool	( SENDINFO( bEmoteSmile ) ),
	SendPropBool	( SENDINFO( bEmoteStop ) ),
	SendPropBool	( SENDINFO( bEmoteGo ) ),
	SendPropBool	( SENDINFO( bEmoteExclaim ) ),
	SendPropBool	( SENDINFO( bEmoteAnimeSmile ) ),	
	SendPropBool	( SENDINFO( bEmoteQuestion ) ),	

	// driving
	SendPropEHandle	( SENDINFO( m_hASWVehicle ) ),
	SendPropBool	( SENDINFO( m_bDriving ) ),	
	SendPropBool	( SENDINFO( m_bIsInVehicle ) ),	

	// turret	
	SendPropEHandle	( SENDINFO ( m_hRemoteTurret ) ),

	// fear
	SendPropFloat	( SENDINFO(m_flFear), 0, SPROP_NOSCALE ),

	// knocked out
	SendPropBool	( SENDINFO( m_bKnockedOut ) ),
	SendPropEHandle	( SENDINFO( m_hKnockedOutRagdoll ) ),

	// We want to send all the marine's weapons to all the other marines
	SendPropArray3	( SENDINFO_ARRAY3( m_hMyWeapons ), SendPropEHandle( SENDINFO_ARRAY(m_hMyWeapons) ) ),

	SendPropFloat	( SENDINFO_VECTORELEM( m_vecViewOffset, 0 ), 0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO_VECTORELEM( m_vecViewOffset, 1 ), 0, SPROP_NOSCALE ),
	SendPropFloat	( SENDINFO_VECTORELEM( m_vecViewOffset, 2 ), 0, SPROP_NOSCALE ),

	// movement constraints
	SendPropEHandle		( SENDINFO( m_hConstraintEntity)),
	SendPropVector		( SENDINFO( m_vecConstraintCenter), 0, SPROP_NOSCALE ),
	SendPropFloat		( SENDINFO( m_flConstraintRadius ), 0, SPROP_NOSCALE ),
	SendPropFloat		( SENDINFO( m_flConstraintWidth ), 0, SPROP_NOSCALE ),
	SendPropFloat		( SENDINFO( m_flConstraintSpeedFactor ), 0, SPROP_NOSCALE ),
	SendPropBool		( SENDINFO( m_bConstraintPastRadius ) ),
	SendPropBool		( SENDINFO( m_bNoAirControl ) ),

	// pets
	SendPropEHandle	( SENDINFO( m_hPet ) ),
	SendPropEHandle ( SENDINFO( m_hDisinfestor ) ),
	SendPropFloat	( SENDINFO( m_flDisinfestmentTime) ),

	SendPropInt		( SENDINFO( m_iJumpJetting )),
	SendPropEHandle ( SENDINFO( m_hHoverScorch ) ),

	// melee
	SendPropFloat	( SENDINFO(m_flMeleeHeavyKeyHoldStart), 0, SPROP_NOSCALE ),
	SendPropInt		( SENDINFO( m_iForcedActionRequest ) ),
	SendPropBool	( SENDINFO( m_bReflectingProjectiles ) ),

	//SendPropDataTable( SENDINFO_DT( m_AttributeManager ), &REFERENCE_SEND_TABLE(DT_ASW_Buff_Manager) ),
	//SendPropDataTable( SENDINFO_DT( m_AttributeManager ), &REFERENCE_SEND_TABLE(DT_AttributeManager) ),	
END_SEND_TABLE()

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Marine )
	DEFINE_FIELD( m_bSlowHeal, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecFacingPointFromServer, FIELD_VECTOR ),
	DEFINE_FIELD( m_hASWVehicle, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bDriving, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsInVehicle, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteMedic, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteAmmo, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteStop, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteGo, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteExclaim, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteAnimeSmile, FIELD_BOOLEAN ),
	DEFINE_FIELD( bEmoteQuestion, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_Commander, FIELD_EHANDLE),	
	DEFINE_FIELD( m_hRemoteTurret, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flFear, FIELD_FLOAT ),
	DEFINE_FIELD( m_fHoldingYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_fNextPainSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_fStartedFiringTime, FIELD_TIME ),
	DEFINE_FIELD( m_fNextSlowHealTick, FIELD_FLOAT ),
	DEFINE_FIELD( m_fNextPassiveRegenTick, FIELD_FLOAT ),
	DEFINE_FIELD( m_fNextSlowHurtTick, FIELD_FLOAT ),
	DEFINE_FIELD( m_fInfestedTime, FIELD_TIME ),
	DEFINE_FIELD( m_fStopFacingPointTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_fLastASWThink, FIELD_TIME ),
	DEFINE_FIELD( m_iSlowHealAmount, FIELD_INTEGER ),
	DEFINE_FIELD( m_iInfestCycle, FIELD_INTEGER ),
	DEFINE_FIELD( m_fLastASWThink, FIELD_INTEGER ),
	DEFINE_FIELD( m_Commander, FIELD_EHANDLE),
	DEFINE_FIELD( m_bHacking, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hCurrentHack, FIELD_EHANDLE),
	DEFINE_FIELD( m_hHealthPanel, FIELD_EHANDLE),
	DEFINE_FIELD( m_hSelectedSuitAbility, FIELD_EHANDLE),
	DEFINE_FIELD( m_hUsingEntity, FIELD_EHANDLE),
	DEFINE_FIELD( m_bKnockedOut, FIELD_BOOLEAN),
	DEFINE_FIELD( m_fNextMeleeTime, FIELD_TIME ),
	DEFINE_FIELD( m_fStopMarineTime, FIELD_TIME ),
	DEFINE_FIELD( m_hLastWeaponSwitchedTo, FIELD_EHANDLE ),
	// m_PlayerAnimState - recreated
	// m_MarineSpeech - recreated
	DEFINE_FIELD( m_MarineResource, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nOldButtons, FIELD_INTEGER ),
	DEFINE_FIELD( m_bWantsToFire, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bWantsToFire2, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fMarineAimError, FIELD_FLOAT ),
	DEFINE_FIELD( m_ASWOrders, FIELD_INTEGER ),
	DEFINE_FIELD( m_fOverkillShootTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecOverkillPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_fUnfreezeTime, FIELD_TIME ),
	DEFINE_FIELD( m_hMarineFollowTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fFFGuardTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_fLastStillTime, FIELD_TIME ),
	DEFINE_FIELD( m_bDoneWoundedRebuke, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecMoveToOrderPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_fFriendlyFireDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_hInfestationCurer, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bOnFire, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLastShotAlienTime, FIELD_TIME ),
	DEFINE_FIELD( m_fLastShotJunkTime, FIELD_TIME ),
	DEFINE_FIELD( m_fCameraShiftFraction , FIELD_FLOAT ),
	DEFINE_FIELD( m_fUsingEngineeringAura, FIELD_TIME ),
	DEFINE_FIELD( m_fCachedIdealSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_fNextAlienWalkDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_iLightLevel, FIELD_INTEGER ),
	DEFINE_FIELD( m_fLastFriendlyFireTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_fFriendlyFireAbsorptionTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecMeleeStartPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_bFaceMeleeYaw, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flMeleeStartTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMeleeLastCycle, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMeleeYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_bMeleeCollisionDamage, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMeleeComboKeypressAllowed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMeleeComboKeyPressed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMeleeComboTransitionAllowed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMeleeMadeContact, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iUsableItemsOnMeleePress, FIELD_INTEGER ),
	DEFINE_FIELD( m_iMeleeAllowMovement, FIELD_INTEGER ),
	DEFINE_FIELD( m_bMeleeKeyReleased, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flMeleeHeavyKeyHoldStart, FIELD_FLOAT ),
	DEFINE_FIELD( m_bMeleeHeavyKeyHeld, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bMeleeChargeActivate, FIELD_BOOLEAN ),
	DEFINE_AUTO_ARRAY( m_iPredictedEvent, FIELD_INTEGER ),
	DEFINE_AUTO_ARRAY( m_flPredictedEventTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_iNumPredictedEvents, FIELD_INTEGER ),
	DEFINE_FIELD( m_iOnLandMeleeAttackID, FIELD_INTEGER ),
	DEFINE_FIELD( m_flLastAttributeExplosionSound, FIELD_TIME ),
	DEFINE_FIELD( m_hConstraintEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecConstraintCenter, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_flConstraintRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_flConstraintWidth, FIELD_FLOAT ),
	DEFINE_FIELD( m_flConstraintSpeedFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_bConstraintPastRadius, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flNextStumbleTime, FIELD_FLOAT ),
END_DATADESC()


extern ConVar weapon_showproficiency;
extern ConVar asw_leadership_radius;
extern ConVar asw_debug_marine_chatter;
extern ConVar asw_debug_medals;
extern ConVar ai_show_hull_attacks;
extern int AE_MARINE_UNFREEZE;
ConVar asw_screenflash("asw_screenflash", "0", FCVAR_CHEAT, "Alpha of damage screen flash");
ConVar asw_damage_indicator("asw_damage_indicator", "1", FCVAR_CHEAT, "If set, directional damage indicator is shown");
ConVar asw_marine_server_ragdoll("asw_marine_server_ragdoll", "0", 0, "If set, marines will have server ragdolls instead of clientside ones.");
ConVar asw_marine_death_protection("asw_marine_death_protection", "1", FCVAR_CHEAT, "Prevents marines from dying in one hit, unless on 1 health");
ConVar asw_marine_melee_damage("asw_marine_melee_damage", "20", FCVAR_CHEAT, "How much damage the marine's kick does");
ConVar asw_marine_melee_force("asw_marine_melee_force", "200000", FCVAR_CHEAT, "Marine kick force = this / dist");
ConVar asw_marine_melee_max_force("asw_marine_melee_max_force", "10000", FCVAR_CHEAT, "Maximum force allowed");
ConVar asw_marine_ai_acceleration("asw_marine_ai_acceleration", "4.0f", FCVAR_CHEAT, "Acceleration boost for marine AI");
ConVar asw_marine_scan_beams("asw_marine_scan_beams", "0", 0, "Draw scan beams for marines holding position");
ConVar asw_debug_marine_damage("asw_debug_marine_damage", "0", 0, "Show damage marines are taking");
ConVar asw_marine_ff("asw_marine_ff", "0", FCVAR_CHEAT, "Marine friendly fire setting (0 = none, 1 = FFGuard, 2 = Normal (based on mission difficulty), 3 = Always max)", true, 0, true, 2);
ConVar asw_marine_ff_guard_time("asw_marine_ff_guard_time", "5.0", 0, "Amount of time firing is disabled for when activating friendly fire guard");
ConVar asw_marine_ff_dmg_base("asw_marine_ff_dmg_base", "0.8", 0, "Amount of friendly fire damage on mission difficulty 5");
ConVar asw_marine_ff_dmg_step("asw_marine_ff_dmg_step", "0.5", 0, "Amount friendly fire damage is modified per mission difficuly level away from 5");
ConVar asw_marine_ff_absorption("asw_marine_ff_absorption", "1", FCVAR_NONE, "Friendly fire absorption style (0=none 1=ramp up 2=ramp down)");
ConVar asw_marine_ff_absorption_decay_rate("asw_marine_ff_absorption_decay_rate", "0.33f", 0, "Rate of FF absorption decay");
ConVar asw_marine_ff_absorption_build_rate("asw_marine_ff_absorption_build_rate", "0.25f", 0, "Rate of FF absorption decay build up when being shot by friendlies");
ConVar asw_marine_burn_time_easy("asw_marine_burn_time_easy", "6", 0, "Amount of time marine burns for when ignited on easy difficulty");
ConVar asw_marine_burn_time_normal("asw_marine_burn_time_normal", "8", 0, "Amount of time marine burns for when ignited on normal difficulty");
ConVar asw_marine_burn_time_hard("asw_marine_burn_time_hard", "12", 0, "Amount of time marine burns for when ignited on hard difficulty");
ConVar asw_marine_burn_time_insane("asw_marine_burn_time_insane", "15", 0, "Amount of time marine burns for when ignited on insane difficulty");
ConVar asw_mad_firing_break("asw_mad_firing_break", "4", 0, "Point at which the mad firing counter triggers the mad firing speech");
ConVar asw_mad_firing_decay("asw_mad_firing_decay", "0.15", 0, "Tick down rate of the mad firing counter");
ConVar asw_marine_special_idle_chatter_chance("asw_marine_special_idle_chatter_chance", "0.25", 0, "Chance of marine doing a special idle chatter");
ConVar asw_force_ai_fire("asw_force_ai_fire", "0", FCVAR_CHEAT, "Forces all AI marines to fire constantly");
ConVar asw_realistic_death_chatter("asw_realistic_death_chatter", "0", FCVAR_NONE, "If true, only 1 nearby marine will shout about marine deaths");
ConVar asw_marine_body_snatchers( "asw_marine_body_snatchers", "0", FCVAR_CHEAT, "If true, marines will go through an elaborate sequence of being hauled off by a harvester rather than dying." );
ConVar asw_marine_body_snatch_invuln( "asw_marine_body_snatch_invuln", "5", FCVAR_CHEAT, "Number of seconds for which a marine is invulnerable after being freed from a body snatcher. 0 to disable." );
extern ConVar asw_marine_death_parasite; 
ConVar asw_marine_death_parasite_slowby( "asw_marine_death_parasite_slowby", "0.25", FCVAR_CHEAT );
ConVar asw_marine_death_parasite_healdist( "asw_marine_death_parasite_healdist", "300", FCVAR_CHEAT );
ConVar asw_marine_death_parasite_healtime( "asw_marine_death_parasite_healtime", "0", FCVAR_CHEAT , "Time it takes to heal an incapped marine" );
ConVar asw_marine_death_rescue_knockback_radius( "asw_marine_death_rescue_knockback_radius" , "200", FCVAR_CHEAT, "When a marine is rescued, aliens within this radius will be knocked back." );

float CASW_Marine::s_fNextMadFiringChatter = 0;
float CASW_Marine::s_fNextIdleChatterTime = 0;

void CASW_Marine::DoAnimationEvent( PlayerAnimEvent_t event )
{
	if (gpGlobals->maxClients > 1 && 
				(event == PLAYERANIMEVENT_RELOAD || event == PLAYERANIMEVENT_RELOAD_FAIL || event == PLAYERANIMEVENT_JUMP || event == PLAYERANIMEVENT_WEAPON_SWITCH
				|| event == PLAYERANIMEVENT_HEAL || event == PLAYERANIMEVENT_KICK || event == PLAYERANIMEVENT_THROW_GRENADE
				|| event == PLAYERANIMEVENT_BAYONET || event == PLAYERANIMEVENT_PICKUP || event == PLAYERANIMEVENT_PUNCH
				|| event == PLAYERANIMEVENT_FIRE_GUN_PRIMARY
				|| ( event >= PLAYERANIMEVENT_MELEE && event <= PLAYERANIMEVENT_MELEE_LAST ) ) )
	{
		TE_MarineAnimEventExceptCommander( this, event );	// Send to any clients other than my commander who can see this guy.
	}
	else
	{
		TE_MarineAnimEvent( this, event );	// Send to all clients who can see this guy.
	}
	MDLCACHE_CRITICAL_SECTION();
	m_PlayerAnimState->DoAnimationEvent(event);
}

void CASW_Marine::DoAnimationEventToAll( PlayerAnimEvent_t event )
{	
	TE_MarineAnimEvent( this, event );	// Send to all clients who can see this guy.
	m_PlayerAnimState->DoAnimationEvent(event);
	Msg("CASW_Marine::DoAnimationEventToAll %d\n", (int) event);
}

void CASW_Marine::HandleAnimEvent( animevent_t *pEvent )
{
	if ( GetCurrentMeleeAttack() )
	{
		if ( !GetCurrentMeleeAttack()->AllowNormalAnimEvent( this, pEvent->event ) )
			return;
	}
	if ( pEvent->event == AE_MARINE_UNFREEZE )
	{
		Msg("AE_MARINE_UNFREEZE\n");
		RemoveFlag(FL_FROZEN);
		return;
	}
	else if ( pEvent->event == AE_ASW_FOOTSTEP )
	{
		// footsteps are played clientside
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

CASW_Marine::CASW_Marine() : m_RecentMeleeHits( 16, 16 )
{
	m_MarineResource = NULL;
	m_fUnfreezeTime = 0;
	if ( asw_hl_models.GetBool() )
	{
		m_PlayerAnimState = CreatePlayerAnimState(this, this, LEGANIM_8WAY, false);
	}
	else
	{
		m_PlayerAnimState = CreatePlayerAnimState(this, this, LEGANIM_9WAY, false);
	}
	UseClientSideAnimation();
	m_HackedGunPos = Vector ( 0, 0, ASW_MARINE_GUN_OFFSET_Z );
	m_nOldButtons = 0;
	m_MarineSpeech = new CASW_MarineSpeech(this);
	m_bSlowHeal = false;
	m_flHealRateScale = 1.0f;
	m_iSlowHealAmount = 0;
	m_fNextSlowHealTick = 0;
	m_fNextSlowHurtTick = 0;
	m_fNextPassiveRegenTick = 0;
	m_fHealthRechargeStart = 0;
	m_fHealthStationUseStart = 0;
	m_bHealthCharged = true;
	m_fLastASWThink = gpGlobals->curtime;
	m_iSuitPower = 0;
	m_iMaxSuitPower = 10;
	m_fSuitPowerRechargeStart = 0;
	m_fNextSuitPowerTick = 0;
	m_bSuitPowerCharging = false;
	m_fInfestedTime = 0;
	m_iInfestCycle = 0;
	m_fNextPainSoundTime = 0;
	m_fStopFacingPointTime = 0;
	m_fHoldingYaw = 0;
	m_hKnockedOutRagdoll = NULL;
	m_fNextMeleeTime = 0;
	m_flMeleeHeavyKeyHoldStart = 0;
	m_fMadFiringCounter = 0;
	m_fUsingEngineeringAura = 0;
	m_bDoneOrderChatter = false;
	m_szInitialCommanderNetworkID[0] = '\0';

	// ai control of firing
	m_bWantsToFire = false;
	m_bWantsToFire2 = false;
	m_fMarineAimError = 0;
	m_fStopMarineTime = 0;
	m_flTimeNextScanPing = 0;
	m_fLastStuckTime = 0;
	m_fCameraShiftFraction = 1.0f;
	m_fIdleChatterDelay = random->RandomInt(20, 30);
	m_fRandomFacing = 0;
	m_fNewRandomFacingTime = 0;
	m_fCachedIdealSpeed = 300.0f;

	m_flNextBreadcrumbTime = 0;

	// rappel
	m_hLine = NULL;
	m_bWaitingToRappel = false;
	m_bOnGround = true;
	m_vecRopeAnchor = vec3_origin;

	m_bFiredFromGamepad = false;
}


CASW_Marine::~CASW_Marine()
{
	if (GetMarineResource())
		GetMarineResource()->SetMarineEntity(NULL);
	m_PlayerAnimState->Release();
	delete m_MarineSpeech;

	//DestroyHealthDisplayPanel();
}

// create our custom senses class
CAI_Senses *CASW_Marine::CreateSenses()
{
	CAI_Senses *pSenses = new CASW_BaseAI_Senses;
	pSenses->SetOuter( this );
	return pSenses;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Marine::SelectModel()
{
	SelectModelFromProfile();
}

void CASW_Marine::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();

	StopUsing();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Marine::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SelectModel();
	SetModel( STRING( GetModelName() ) );
	SetHullType( HULL_WIDE_HUMAN );
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetBloodColor( BLOOD_COLOR_RED );
	m_flFieldOfView		= 0.02;
	m_NPCState		= NPC_STATE_NONE;

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND );
	SetMoveType( MOVETYPE_STEP );

	m_HackedGunPos = Vector( 0, 0, ASW_MARINE_GUN_OFFSET_Z );

	// Marines collide/moveprobe as players.
	m_nAITraceMask = MASK_PLAYERSOLID;

	CapabilitiesRemove( bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_NO_HIT_PLAYER );

	SetCollisionGroup( COLLISION_GROUP_PLAYER );

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );

	// join the marines team
	ChangeFaction( FACTION_MARINES );

	SetHealth( 100 );

	NPCInit();
		 
	SetInhabited(false);
	m_Commander = NULL;
	
	m_ASWOrders = ASW_ORDER_HOLD_POSITION;
	m_flFieldOfView = 0.5f;

	SetDistLook( 768.0f );
	m_flDistTooFar = 1024.0f;
	if ( HasSpawnFlags( SF_NPC_LONG_RANGE ) )
	{
		m_flDistTooFar = 2248.0f;
		SetDistLook( 1200.0f );
	}
	SetAIWalkable(false);

	// bias the box south a bit - this feels better for FF collisions with the tilted cam
	//Vector vecSurroundingMins( -16, -18, 0 );
	//Vector vecSurroundingMaxs( 16, 14, 70 );

	//Vector vecSurroundingMins( -20, -22, 0 );
	//Vector vecSurroundingMaxs( 20, 20, 70 );
	//CollisionProp()->SetSurroundingBoundsType( USE_SPECIFIED_BOUNDS, &vecSurroundingMins, &vecSurroundingMaxs );

	// make sure his move_x/y pose parameters are at full moving forwards, so the AI follow movement will detect some sequence motion when calculating goal speed
	SetPoseParameter( "move_x", 1.0f );
	SetPoseParameter( "move_y", 0.0f );

	// TODO: spawns vgui health panel at marine's feet, finish this work soon
	//SpawnHealthDisplayPanel();

	BuffManager()->InitializeAttributes( this );

	CapabilitiesRemove( bits_CAP_TURN_HEAD );

	m_iMaxEnemies[ TARGET_SLOT_MELEE ] = 2;
	m_iMaxEnemies[ TARGET_SLOT_RANGED ] = 3;
}

void CASW_Marine::InitHealth()
{
	CASW_Marine_Profile *pProfile = GetMarineProfile();
	if ( !pProfile )
	{
		Warning( "Tried to set health on a marine with no profile\n" );
		return;
	}
	int iHealth = pProfile->GetMaxHealth();
	CALL_ATTRIB_HOOK_INT( iHealth, mod_health );	// TODO: Handle equipping/unequipping armour pieces mid-mission
	SetHealth( iHealth );
	SetMaxHealth( iHealth );
}

unsigned int CASW_Marine::PhysicsSolidMaskForEntity( void ) const 
{ 
	return MASK_PLAYERSOLID;
}

void CASW_Marine::Precache()
{
	SelectModel();

	BaseClass::Precache();
	
	PrecacheSpeech();

	// FIXME: Remove these before we ship!
	PrecacheModel ( "models/player/shared_parts/head/blend/male_black_head.mdl" );
	PrecacheModel ( "models/corporate_heads/magnus/magnus.mdl" );
	PrecacheModel ( "models/player/officer/body/officer_body.mdl" );
	PrecacheModel ( "models/player/special_weapons/special_weapons.mdl" );
	PrecacheModel ( "models/player/officer/officer.mdl" );
	PrecacheModel ( "models/player/melee/melee.mdl" );
  	PrecacheModel ( "models/player/tech/tech.mdl" );
	PrecacheModel ( "models/player/special_weapons/special_weapons.mdl"  );
	PrecacheModel ( "models/player/bio_weapons/bio_weapons.mdl" );
	PrecacheModel("models/swarm/shouldercone/shouldercone.mdl");
	PrecacheModel("models/swarm/shouldercone/lasersight.mdl");	
	PrecacheModel( "cable/cable.vmt" );

	// hl2 models
	PrecacheModel( "models/police.mdl" );
	PrecacheModel( "models/Combine_Soldier.mdl" );
	PrecacheModel( "models/Kleiner.mdl" );
	PrecacheModel( "models/alyx.mdl" );
	PrecacheScriptSound( "ASW_Weapon_Flamer.FlameLoop" );
	PrecacheScriptSound( "ASW_Weapon_Flamer.FlameStop" );	
	PrecacheScriptSound( "ASWFlashlight.FlashlightToggle" );
	PrecacheScriptSound( "ASW_Flare.IgniteFlare" );
	PrecacheScriptSound( "ASWScanner.Idle1" );
	PrecacheScriptSound( "ASWScanner.Idle2" );
	PrecacheScriptSound( "ASWScanner.Idle3" );
	PrecacheScriptSound( "ASWScanner.Idle4" );
	PrecacheScriptSound( "ASWScanner.Idle5" );
	PrecacheScriptSound( "ASWScanner.Idle6" );
	PrecacheScriptSound( "ASWScanner.Idle7" );
	PrecacheScriptSound( "ASWScanner.Idle8" );
	PrecacheScriptSound( "ASWScanner.Idle9" );
	PrecacheScriptSound( "ASWScanner.Idle10" );
	PrecacheScriptSound( "ASWScanner.Idle11" );
	PrecacheScriptSound( "ASWScanner.Idle12" );
	PrecacheScriptSound( "ASWScanner.Idle13" );
	PrecacheScriptSound( "ASWScanner.Warning1" );
	PrecacheScriptSound( "ASWScanner.Warning2" );
	PrecacheScriptSound( "ASWScanner.Warning3" );
	PrecacheScriptSound( "ASWScanner.Warning4" );
	PrecacheScriptSound( "ASWScanner.Warning5" );
	PrecacheScriptSound( "ASWScanner.Warning6" );
	PrecacheScriptSound( "ASWScanner.Warning7" );
	PrecacheScriptSound( "ASWScanner.Warning8" );
	PrecacheScriptSound( "ASWScanner.Warning9" );
	PrecacheScriptSound( "ASWScanner.Drawing" );
	PrecacheScriptSound( "ASW_Weapon.Reload3" );
	PrecacheScriptSound( "ASWInterface.Button3" );	
	PrecacheScriptSound( "Marine.DeathBeep" );
	PrecacheScriptSound( "Marine.Resurrect" );
	PrecacheScriptSound( "ASW.MarineImpact" );
	PrecacheScriptSound( "ASW.MarineImpactFP" );
	PrecacheScriptSound( "ASW.MarineImpactHeavy" );
	PrecacheScriptSound( "ASW.MarineImpactHeavyFP" );
	PrecacheScriptSound( "ASW.MarineMeleeAttack" );
	PrecacheScriptSound( "ASW.MarineMeleeAttackFP" );
	PrecacheScriptSound( "ASW_Explode_On_Death.Inject" );
	PrecacheScriptSound( "ASW_Drop_Health.Inject" );
	PrecacheScriptSound( "ASW_Disease.Inject" );
	PrecacheScriptSound( "ASW_Disease.Burst" );
	PrecacheScriptSound( "ASW_Hornet_Barrage.Start" );
	PrecacheScriptSound( "ASW_Charge.Start" );
	PrecacheScriptSound( "ASW_Charge.ImpactBlast" );
	PrecacheScriptSound( "ASW_Airstrike.Start" );	
	PrecacheScriptSound( "ASWGrenadeAmmo.Explode" );		
	PrecacheScriptSound( "ASW_XP.LevelUp" );
	PrecacheScriptSound( "ASW_Weapon.FastReload" );
	PrecacheScriptSound( "ASW.SpendSkillPoint" );
	PrecacheScriptSound( "Inventory.SellItem" );
	
	PrecacheScriptSound( "ASW_ElectrifiedSuit.TurnOn" );
	PrecacheScriptSound( "ASW_ElectrifiedSuit.Loop" );
	PrecacheScriptSound( "ASW_Ability.Deny" );
	PrecacheScriptSound( "ASW_Ability.noMana" );
	PrecacheScriptSound( "ASW_Ability.OutOfRange" );
	PrecacheScriptSound( "ASW_Ability.DestinationBlocked" );
	PrecacheScriptSound( "ASW_Ability.DenyCooldown" );
	PrecacheScriptSound( "ASW_JumpJet.Activate" );
	PrecacheScriptSound( "ASW_JumpJet.Loop" );
	PrecacheScriptSound( "ASW_JumpJet.Impact" );	
	PrecacheScriptSound( "ASW_Blink.Teleport" );

	PrecacheScriptSound( "ASW_Weapon_Crit.Normal" );
	PrecacheScriptSound( "ASW_Weapon_Crit.Flame" );
	PrecacheScriptSound( "ASW_Weapon_Crit.Electric" );
	PrecacheScriptSound( "ASW_Weapon_Crit.Freeze" );
	
	PrecacheParticleSystem( "smallsplat" );		// shot
	PrecacheParticleSystem( "smallsplatBRIGHT" );		// death
	PrecacheParticleSystem( "levelUp" );
	PrecacheParticleSystem( "chevron_level_up" );
	PrecacheParticleSystem( "res_circ_converge" );
	PrecacheParticleSystem( "airstrike_ground_marker" );
	PrecacheParticleSystem( "fast_reload" );
	PrecacheParticleSystem( "JumpJet" );
	PrecacheParticleSystem( "jumpjet_impact" );
	PrecacheParticleSystem( "Blink" );
	PrecacheParticleSystem( "immolate_hover_main" );
	PrecacheParticleSystem( "weapon_laser_sight" );
	PrecacheParticleSystem( "weapon_laser_sight_other" );
	PrecacheParticleSystem( "explosion_air_small" );

	UTIL_PrecacheOther( "asw_pet" );
}

void CASW_Marine::PrecacheSpeech()
{
	if (m_MarineSpeech && GetMarineResource())
		m_MarineSpeech->Precache();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : 
//-----------------------------------------------------------------------------
Class_T	CASW_Marine::Classify( void )
{
	return	(Class_T) CLASS_ASW_MARINE;
}

ConVar asw_xp_cheat( "asw_xp_cheat", "0", FCVAR_CHEAT, "Amount of XP to give per think" );

void CASW_Marine::PhysicsSimulate( void )
{
	if ( asw_xp_cheat.GetInt() > 0 )
	{
		IncrementXP( asw_xp_cheat.GetInt() );
	}

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CASW_Player *player = ToASW_Player( UTIL_PlayerByIndex( i ) );

		if ( player && player->GetMarine() == this)
		{
			InhabitedPhysicsSimulate();
			return;
		}
	}
	
	BaseClass::PhysicsSimulate();

	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if (pWeapon)
		pWeapon->ItemPostFrame();

	// check if offhand weapon needs postframe
	CASW_Weapon *pExtra = GetASWWeapon(2);
	if (pExtra && pExtra != pWeapon && pExtra->m_bShotDelayed)
	{
		pExtra->ItemPostFrame();
	}
}

#define ASW_BREADCRUMB_INTERVAL 4.0f

// think only occurs when uninhabited  (in singleplayer at least, not sure about multi)
// this is because we're not calling BaseClass::PhysicsSimulate
void CASW_Marine::Think( void )
{			
	if (!IsInhabited())
	{
		BaseClass::Think();

		ASWThinkEffects();

		m_fCachedIdealSpeed = MaxSpeed();
	}
}

CBaseCombatWeapon* CASW_Marine::ASWAnim_GetActiveWeapon()
{
	return GetActiveWeapon();
}

CASW_Marine_Profile* CASW_Marine::GetMarineProfile()
{
	CASW_Marine_Resource* pMR = GetMarineResource();
	if (!pMR)
		return NULL;

	return pMR->GetProfile();
}

bool CASW_Marine::ASWAnim_CanMove()
{
	return true;
}

// sets which player commands this marine
void CASW_Marine::SetCommander(CASW_Player *player)
{
	m_Commander = player;
}

// store ASWNetworkID of first commander
void CASW_Marine::SetInitialCommander(CASW_Player *player)
{
	Q_snprintf( m_szInitialCommanderNetworkID, sizeof(m_szInitialCommanderNetworkID), "%s", player ? player->GetASWNetworkID() : "None" );
	Msg( " Marine %d:%s SetInitialCommander id to %s\n", entindex(), GetEntityName(), m_szInitialCommanderNetworkID );
}

// called when a player takes direct control of this marine
void CASW_Marine::InhabitedBy(CASW_Player *player)
{
	m_vecSmoothedVelocity = vec3_origin;
	if (!IsInhabited())
	{
		m_vecSmoothedVelocity.z = GetAbsVelocity().z;
	}
	SetInhabited(true);
	

	// stop the AI firing
	m_bWantsToFire = m_bWantsToFire2 = false;
	m_fMarineAimError = 0;

	m_hMarineFollowTarget = NULL;	// we're not following anymore, if we're inhabited

	// always interrupt our current task when inhabiting a marine
	TaskFail(FAIL_NO_PLAYER);
	// set his schedule to holding position
	SetSchedule(SCHED_ASW_HOLD_POSITION);
	MDLCACHE_CRITICAL_SECTION();
	NPCThink();
	GetNavigator()->StopMoving( false );
	SetPoseParameter( "move_x", 0.0f );
	SetPoseParameter( "move_y", 0.0f );
	SetMoveType( MOVETYPE_WALK );
	Teleport(&GetAbsOrigin(), NULL, &m_vecSmoothedVelocity);

	m_iLightLevel = 255;	// reset light level - will get set correctly by first usercmd after this marine is inhabited
}

// called when a player stops direct control of this marine
void CASW_Marine::UninhabitedBy(CASW_Player *player)
{
	SetInhabited(false);
	if (GetActiveWeapon())
		OnUpdateShotRegulator();

	// clear any forward momentum
	Vector vel = GetLocalVelocity();	
	vel.x *= 0.8f;
	vel.y *= 0.8f;
	SetLocalVelocity(vel);

	// stop the AI firing
	m_bWantsToFire = m_bWantsToFire2 = false;
	m_fMarineAimError = 0;
		
	// tell the marine to hold position here
	OrdersFromPlayer(player, ASW_ORDER_HOLD_POSITION, this, true, GetLocalAngles().y);
	
	// make sure his move_x/y pose parameters are at full moving fowards, so the AI follow movement will detect some sequence motion when calculating goal speed
	MDLCACHE_CRITICAL_SECTION();
	SetPoseParameter( "move_x", 1.0f );
	SetPoseParameter( "move_y", 0.0f );

	// make sure he thinks almost immediately
	if (GetHealth() > 0)
	{
		SetThink ( &CAI_BaseNPC::CallNPCThink );
		SetNextThink( gpGlobals->curtime );
	}

	// set his schedule to holding position
	SetSchedule(SCHED_ASW_HOLD_POSITION);

	//Teleport(&GetAbsOrigin(), NULL, &vec3_origin);

	SetMoveType( MOVETYPE_STEP );

	m_iLightLevel = 255;	// reset light level - will get set correctly by first usercmd after this marine is inhabited

	m_nLastThinkTick = gpGlobals->tickcount - 1;	
}

void CASW_Marine::SetInhabited(bool bInhabited)
{
	if (!GetMarineResource())
		return;
	GetMarineResource()->SetInhabited(bInhabited);
}

void CASW_Marine::SetMarineResource(CASW_Marine_Resource *pMR)
{
	if (pMR != m_MarineResource)
	{
		m_MarineResource = pMR;

		PrecacheSpeech();
	}
}


void CASW_Marine::DoImpactEffect( trace_t &tr, int nDamageType )
{
	// don't do impact effects, they're simulated clientside by the tracer usermessage
	return;
	BaseClass::DoImpactEffect(tr, nDamageType);
}

void CASW_Marine::DoMuzzleFlash()
{
	return;	 // asw - muzzle flashes are triggered by tracer usermessages instead to save bandwidth

	// Our weapon takes our muzzle flash command
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		pWeapon->DoMuzzleFlash();
		//NOTENOTE: We do not chain to the base here
		//m_nMuzzleFlashParity = (m_nMuzzleFlashParity+1) & ((1 << EF_MUZZLEFLASH_BITS) - 1);
		BaseClass::BaseClass::DoMuzzleFlash();
	}
	else
	{
		BaseClass::DoMuzzleFlash();
	}
}

static int g_PlayerHurtEvent = 0;
int CASW_Marine::OnTakeDamage_Alive( const CTakeDamageInfo &info ) RESTRICT
{

	// make marines immune to crush damage
	if (info.GetDamageType() & DMG_CRUSH)
	{
		return 0;
	}

	CTakeDamageInfo newInfo(info);

	if ( asw_debug_marine_damage.GetBool() )
	{
		Msg( "Marine taking premodified damage of %f type %d from %s\n", newInfo.GetDamage(), newInfo.GetDamageType(), newInfo.GetAttacker() ? newInfo.GetAttacker()->GetClassname() : "NULL" );
		if ( newInfo.GetDamageType() == DMG_FALL )
		{
			Msg( "** Marine taking fall damage\n" );
		}
	}	
	
	// don't allow FF from melee attacks
	bool bFriendlyFire = newInfo.GetAttacker() && ( newInfo.GetAttacker()->Classify() == CLASS_ASW_MARINE
													|| newInfo.GetAttacker()->Classify() == CLASS_ASW_TECH_FLYING_PET );
	if ( bFriendlyFire )
	{
		CASW_Marine *pOtherMarine = dynamic_cast<CASW_Marine*>(newInfo.GetAttacker());
		if ( pOtherMarine && !pOtherMarine->IsInhabited() && !(newInfo.GetDamageType() & DMG_DIRECT) )
		{
			// don't allow any damage if it's an AI firing:  NOTE: This isn't 100% accurate, since the AI could've fired the shot, then a player switched into the marine while the projectile was in the air
			if (asw_debug_marine_damage.GetBool())
				Msg("  but all ignored, since it's from an AI\n");
			return 0;
		}
		else
		{
			if (newInfo.GetDamageType() & DMG_CLUB)
			{
				if (asw_debug_marine_damage.GetBool())
					Msg("  but all ignored, since it's FF meleee dmg\n");
				return 0;
			}

			// drop the damage down by our absorption buffer
			bool bFlamerDot = !!(newInfo.GetDamageType() & ( DMG_BURN | DMG_DIRECT ) );
			if ( newInfo.GetDamage() > 0 && newInfo.GetAttacker() != this && !bFlamerDot )
			{
				bool bHardcoreMode = ASWGameRules() && ASWGameRules()->IsHardcoreMode();
				if ( !bHardcoreMode && asw_marine_ff_absorption.GetInt() != 0 )
				{
					float flNewDamage = info.GetDamage() * GetFFAbsorptionScale();
					newInfo.SetDamage(flNewDamage);

					if ( asw_debug_marine_damage.GetBool() )
					{
						Msg(" FF damage (%f) reduced to %f from FF absorption (%f)\n", newInfo.GetDamage(), flNewDamage, GetFFAbsorptionScale());
					}
				}
				
				GetMarineSpeech()->QueueChatter( CHATTER_FRIENDLY_FIRE, gpGlobals->curtime + 0.4f, gpGlobals->curtime + 1.0f );

				m_fLastFriendlyFireTime = gpGlobals->curtime;
			}
		}
	}

	// don't kill the marine in one hit unless he's on 1 health
	// bool bKillProtection = false;

	/// An enum used only in this function, indicates the kind of kill
	/// protection that is currently in effect. This isn't state data
	/// on the marine, but just part of the function's program flow.
	/// It's clearer than the alternative (two bools everywhere)
	enum eKillProtection_t
	{
		kKP_None, ///< no kill protection
		kKP_1HP, ///< otherwise lethal damage will only reduce the marine to 1 HP
		kKP_KO, ///< otherwise lethal damage will only knock out the marine. 
		kKP_INFEST, ///< otherwise lethal damage will result in infestation of the marine.
	} iKillProtection = kKP_None;

	if ( //newInfo.GetDamageType() != DMG_CRUSH  &&
		 //newInfo.GetDamageType() != DMG_FALL   &&
		 newInfo.GetDamage() + m_flDamageAccumulator >= GetHealth() )
	{
		if ( GetHealth() > 1 &&
			 asw_marine_death_protection.GetBool() &&
			 !(ASWGameRules() && ASWGameRules()->IsHardcoreMode()) &&
			 newInfo.GetDamageType() != DMG_INFEST ) // no 1 hit protection in hardcore mode
		{
			iKillProtection = kKP_1HP;
		}
		else if ( asw_marine_body_snatchers.GetBool() ) // "Body snatchers" mode means KO instead of die
		{
			if ( info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_HARVESTER ||
				 newInfo.GetDamageType() == DMG_INFEST
				)
			{
				iKillProtection = kKP_None;		// no protection from a body snatcher devouring us
			}
			else
			{
				iKillProtection = kKP_KO;
			}
		}
		else if ( asw_marine_death_parasite.GetBool() ) 
		{
			// parasite death means we become infested instead of dying.
			// However, DMG_INFEST means that our time is up and we should go POP!
			iKillProtection = newInfo.GetDamageType() == DMG_INFEST ? kKP_None : kKP_INFEST;
		}
		else
		{
			if ( asw_marine_killprotection_debugging.GetBool() )
			{
				char buf[256]; 
				newInfo.DebugGetDamageTypeString( newInfo.GetDamageType(), buf, 256 );
				Msg("-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n"
					"Marine %s kill protection NONE because:\n"
					"\tDamageType: %s\n"
					"\tDamage/Health: %f/%f\n"
					"\tasw_marine_body_snatchers: %d\n"
					"-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n",
					GetDebugName(),  
					buf,	// newInfo.GetDamageType()
					(float) newInfo.GetDamage(), (float) GetHealth(),
					asw_marine_body_snatchers.GetInt()
					);
			}
			iKillProtection = kKP_None;
		}
	}
	else
	{
		if ( asw_marine_killprotection_debugging.GetBool() )
		{
			char buf[256]; 
			newInfo.DebugGetDamageTypeString( newInfo.GetDamageType(), buf, 256 );
			Msg("-=- ( non-lethal strike to player ) -=-\n"
				"Marine %s kill protection NONE because:\n"
				"\tDamageType: %s\n"
				"\tDamage/Health: %f/%f\n"
				"\tasw_marine_body_snatchers: %d\n"
				"-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n",
				GetDebugName(), 
				buf,	// newInfo.GetDamageType()
				(float) newInfo.GetDamage(), (float) GetHealth(),
				asw_marine_body_snatchers.GetInt()
				);
		}
	}
		

	// reduce damage thanks to leadership
	// see if we pass the chance
	float fChance = 0.0f;
	//MarineSkills()->GetHighestSkillValueNearby(GetAbsOrigin(),
		//asw_leadership_radius.GetFloat(), true, false, false, false,
		//ASW_MARINE_SKILL_LEADERSHIP, ASW_MARINE_SUBSKILL_LEADERSHIP_DAMAGE_RESIST );
	static int iLeadershipResCount = 0;
	if (random->RandomFloat() < fChance)
	{
		float fNewDamage = newInfo.GetDamage() * 0.5f;
		if (fNewDamage <= 0)
			return 0;
		newInfo.SetDamage(fNewDamage);
		
		iLeadershipResCount++;

		if (asw_debug_marine_damage.GetBool())
		{			
			Msg("  Damage reduced by nearby leadership to %f (leadership resistance applied %d times so far)\n", fNewDamage, iLeadershipResCount);
		}
	}

	// store FF damage dealt based on adjusted damage
	if (newInfo.GetAttacker() && newInfo.GetAttacker()->Classify() == CLASS_ASW_MARINE)
	{
		CASW_Marine *pOtherMarine = dynamic_cast<CASW_Marine*>(newInfo.GetAttacker());
		if ( pOtherMarine )
		{
			CASW_Marine_Resource *pMR = pOtherMarine->GetMarineResource();
			if ( pMR )
			{
				pMR->m_fFriendlyFireDamageDealt += newInfo.GetDamage();
				pMR->m_TimelineFriendlyFire.RecordValue( newInfo.GetDamage() );
			}
		}
	}

	// here we do damage return via the "Thorns" effect
	int iDamageReturn = 0;
	CALL_ATTRIB_HOOK_INT( iDamageReturn, mod_thorns_constant );

	if ( iDamageReturn > 0 )
	{
		if ( asw_debug_marine_damage.GetBool() )
			Msg("  Returned %f %d damage to %s.\n", newInfo.GetDamage(), newInfo.GetDamageType(), newInfo.GetAttacker()->GetClassname() );
		
		Vector vecToTarget = newInfo.GetAttacker()->WorldSpaceCenter() - WorldSpaceCenter();
		vecToTarget.z = 0;
		VectorNormalize( vecToTarget );
		Vector vecForce = vecToTarget * 20 + Vector( 0, 0, 1 ) * 10;
		CTakeDamageInfo returninfo( this, this,
			vecForce, newInfo.GetAttacker()->WorldSpaceCenter(), iDamageReturn, DMG_SHOCK );
		
		if ( newInfo.GetAttacker() != this )
		{
			newInfo.GetAttacker()->TakeDamage( returninfo );
			CASW_Alien *pAlien = dynamic_cast<CASW_Alien*>( newInfo.GetAttacker() );
			if ( pAlien )
			{
				pAlien->ElectroShockBig( vecForce, WorldSpaceCenter() );

				CRecipientFilter filter;
				filter.AddAllPlayers();

				UserMessageBegin( filter, "ASWEnemyZappedByThorns" );
				WRITE_SHORT( entindex() );
				WRITE_SHORT( pAlien->entindex() );
				MessageEnd();
			}
		}
	}

	if ( asw_debug_marine_damage.GetBool() )
		Msg("  Pre-reduction damage from %s is %f.\n", newInfo.GetAttacker()->GetClassname(), newInfo.GetDamage() );

	// now we do damage reduction
	newInfo.SetDamage( AdjustDamageForArmor( newInfo ) );

	int iPreDamageHealth = GetHealth();
	CASW_GameStats.Event_MarineTookDamage( this, newInfo );
	int result = BaseClass::OnTakeDamage_Alive(newInfo);
	int iDamageTaken = iPreDamageHealth - GetHealth();

	if (asw_debug_marine_damage.GetBool() && result > 0)
		Msg("  Marine took final damage: %f of type %d\n", newInfo.GetDamage(), newInfo.GetDamageType());

	// notify weapons of damage
	if (GetASWWeapon(0))
		GetASWWeapon(0)->OnMarineDamage(newInfo);
	if (GetASWWeapon(1))
		GetASWWeapon(1)->OnMarineDamage(newInfo);
	if (GetASWWeapon(2))
		GetASWWeapon(2)->OnMarineDamage(newInfo);
	
	if ( m_iHealth <= 0 )
	{
		CASW_Door *pDoor = dynamic_cast<CASW_Door*>(newInfo.GetInflictor());
		if ( !pDoor )	// can't survive damage from a falling door, even with kill protection or die hard
		{
			// if kill protection is enabled, don't die.
			switch ( iKillProtection )
			{
			case kKP_1HP:
				{
					m_iHealth = 1;
					break;
				}

			case kKP_KO:
				{
					int oldHealth = m_iHealth;
					m_iHealth = 1;
					if ( !m_bKnockedOut )
					{
						CASW_GameStats.Event_MarineKilled( this, newInfo, true );

						SetKnockedOut( true );
						CASW_BodySnatcher * pBodySnatcher = MakeBodySnatcher();

						// failsafe in case couldn't make a bodysnatcher:
						if ( !pBodySnatcher )
						{
							Warning( "Could not make body snatcher; marine %s killed as failsafe.\n", GetDebugName() );
							iKillProtection = kKP_None;
							m_iHealth = oldHealth;
						}
					}
				}
				break;

			case kKP_INFEST:
				{
					m_iHealth = 1;
					if ( !IsInfested() )
					{
						StartInfestationIncap();
					}
					
					break;
				}

			case kKP_None:
				break; // none means none!

			default:
				AssertMsg1( false, "Unknown kill protection type %d", iKillProtection );
				Msg( "Marine %s kill protection %d\n", GetDebugName(), iKillProtection );
			}
		}
	}	 

	if (newInfo.GetDamage() > 0 && !(newInfo.GetAttacker() && newInfo.GetAttacker()->Classify() == CLASS_ASW_TECH_FLYING_PET) )
	{
		if (IsInhabited())
		{
			//Msg("took %f damage\n", info.GetDamage());
			CASW_Player *player = GetCommander();
			if (player)
			{
				if ( asw_screenflash.GetInt() > 0 )
				{
					color32 flash_col = {128,0,0,192};
					flash_col.a = asw_screenflash.GetInt();
					UTIL_ScreenFade( player, flash_col, 0.75f, 0.1f, FFADE_IN | FFADE_MODULATE );				
				}
				if ( asw_damage_indicator.GetBool() )
				{
					// Tell the player's client that he's been hurt.
					CSingleUserRecipientFilter user( player );
					UserMessageBegin( user, "Damage" );
					WRITE_SHORT( clamp( (int)newInfo.GetDamage(), 0, 32000 ) );
					WRITE_LONG( newInfo.GetDamageType() );
					// Tell the client whether they should show it in the indicator
					if ( !(newInfo.GetDamageType() & (DMG_DROWN | DMG_FALL | DMG_BURN | DMG_INFEST | DMG_RADIATION) ) )
					{
						WRITE_BOOL( true );
						WRITE_VEC3COORD( newInfo.GetDamagePosition() );
					}
					else
					{
						WRITE_BOOL( false );
					}
					MessageEnd();
				}
				if (info.GetDamageType() & DMG_BLURPOISON)
				{
					float duration = 0.0f;
					// affect duration by mission difficulty
					if (ASWGameRules())
					{
						duration = 0.8f + (duration * (ASWGameRules()->GetMissionDifficulty() / 10.0f));
					}
					if (duration > 0)
						UTIL_ASW_PoisonBlur( player, duration );
				}
				// play a meaty hit sound when attacked by aliens or FF
				if ( !(info.GetDamageType() & (DMG_BURN | DMG_DIRECT) ) || bFriendlyFire )
				{
					//UTIL_ASW_ScreenShake( GetAbsOrigin(), 4.0f, 30.0f, 0.25f, 128.0f, SHAKE_START );
					if ( !info.GetInflictor() )
					{
						ASW_TransmitShakeEvent( player, 2.0f, 40.0f, 0.25f, SHAKE_START );
					}
					else
					{
						ASW_TransmitShakeEvent( player, 40.0f, 1.0f, 0.4f, SHAKE_START, (info.GetInflictor()->GetAbsOrigin() - GetAbsOrigin()).Normalized() );
					}
					

					// this is the sound that's played for the local player only
					CSingleUserRecipientFilter localfilter( player );
					localfilter.MakeReliable();
					
					// this is the sound that's played for all other players, but the local player
					CPASAttenuationFilter othersfilter( this, "ASW.MarineImpact" );
					othersfilter.RemoveRecipient( player );				

					// if they take more than 10% damage in one hit or their health is below 20%, play a bigger sound
					if ( float(iDamageTaken) / float(GetMaxHealth()) > 0.1 || float(m_iHealth) / float(GetMaxHealth()) < 0.25 )
					{
						//EmitSound( "ASW.MarineImpactHeavyFP" );
						//EmitSound( "ASW_XP.LevelUp" );
						//CBaseEntity::
						EmitSound( localfilter, entindex(), "ASW.MarineImpactHeavyFP" );
						EmitSound( othersfilter, entindex(), "ASW.MarineImpactHeavy" );
					}
					else
					{
						//EmitSound( "ASW.MarineImpactFP" );
						EmitSound( localfilter, entindex(), "ASW.MarineImpactFP" );
						EmitSound( othersfilter, entindex(), "ASW.MarineImpact" );
					}
				}

				IGameEvent * event = gameeventmanager->CreateEvent( "player_hurt", false, &g_PlayerHurtEvent );
				if ( event )
				{
					event->SetInt( "userid", player->GetUserID() );
					event->SetInt( "health", MAX( 0, m_iHealth ) );
					event->SetInt( "priority", 5 );	// HLTV event priority, not transmitted

					if ( newInfo.GetAttacker() && newInfo.GetAttacker()->IsPlayer() )
					{
						CBasePlayer *pOtherPlayer = ToBasePlayer( newInfo.GetAttacker() );
						event->SetInt( "attacker", pOtherPlayer->GetUserID() ); // hurt by other player
					}
					else
					{
						event->SetInt( "attacker", 0 ); // hurt by "world"
					}

					gameeventmanager->FireEvent( event );
				}
			}
		}
		else
		{
			// AI's being hurt, check he has a weapon (and maybe switch if it's not selected)
			CheckAutoWeaponSwitch();
		}
	}	
	
	if ( result > 0 && !m_bKnockedOut ) // don't bother with flinching etc. if KO'd
	{		
		// update our stats
		CASW_Marine_Resource *pMR = GetMarineResource();
		if ( pMR )
		{
			if (newInfo.GetDamage() > 0)
			{
				pMR->m_bHurt = true;

				if (asw_debug_marine_damage.GetBool())
					Msg("Total damage taken is %f and taking damage %f ", pMR->m_fDamageTaken, newInfo.GetDamage());
				pMR->m_fDamageTaken += iDamageTaken;
				pMR->m_TimelineDamageTaken.RecordValue( iDamageTaken );
				pMR->m_TimelineHealth.RecordValue( GetHealth() );

				if (asw_debug_marine_damage.GetBool())
					Msg("so new total is %f (%d/%d) %d lost\n", GetMarineResource()->m_fDamageTaken,
						GetHealth(), GetMaxHealth(), GetMaxHealth() - GetHealth());
			}

			if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
				m_fFriendlyFireDamage += iDamageTaken;

			// check for flagging as wounded
			float fWoundDamageThreshold = 0.5f;
			if (ASWGameRules())
			{
				if (ASWGameRules()->GetSkillLevel() == 1)
					fWoundDamageThreshold = 0.4f;
				if (ASWGameRules()->GetSkillLevel() >= 3)
					fWoundDamageThreshold = 0.6f;
			}
			float fWoundPoint = GetMaxHealth() * fWoundDamageThreshold;
			if (m_iHealth < fWoundPoint)
			{
				pMR->m_bTakenWoundDamage = true;
			}
		}
		if (asw_debug_marine_damage.GetBool())
			Msg("marine took damage %f (total taken %f, ff taken %f)\n",
					newInfo.GetDamage(), pMR->m_fDamageTaken, m_fFriendlyFireDamage);

		// if we take fire damage, catch on fire
		float fPainInterval = 0.7f;

		// To burnb a marine, you have to specifically call ASW_Ignite on him now, 
		// he doesn't ignite automatically from burn dmg any more
		//if (info.GetDamageType() & DMG_BURN)
		//{
		//	ASW_Ignite( 1.0f, 0, newInfo.GetAttacker() );
		//}

		// short stumbles on damage
		if ( !(newInfo.GetDamageType() & (DMG_BURN | DMG_DIRECT) ) && asw_marine_stumble_on_damage.GetBool() )
		{
			Stumble( newInfo.GetAttacker(), newInfo.GetDamageForce(), true );
		}
		// flinch
		else if (gpGlobals->curtime > m_fNextPainSoundTime)
		{
			DoAnimationEvent( PLAYERANIMEVENT_FLINCH );

			if (info.GetDamage() > 35.0f)
				GetMarineSpeech()->PersonalChatter(CHATTER_PAIN_LARGE);
			else
				GetMarineSpeech()->PersonalChatter(CHATTER_PAIN_SMALL);

			m_fNextPainSoundTime = gpGlobals->curtime + fPainInterval;
		}
	}
	BuffManager()->OnOuterTakeDamage( newInfo );

	if ( result > 0 && asw_health_recharge_enabled.GetBool() )
		SetHealthRechargeStart( gpGlobals->curtime );
		
	return result;
}

float CASW_Marine::AdjustDamageForArmor( const CTakeDamageInfo &info )
{
	int iDamageReductionDivider = 150;

	float flBaseDamage = info.GetDamage();
	
	int iTotalArmor = 0;
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if ( pWeapon )
	{
		CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
		if ( pItem )
			iTotalArmor += pItem->GetBaseArmorValue();
	}
	for ( int i = GetStartInventorySuitUpgradeSlot(); i <= GetEndInventorySuitUpgradeSlot(); i++ )
	{
		pWeapon = dynamic_cast<CASW_Weapon*>( GetWeapon( i ) );
		if ( pWeapon )
		{
			CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
			if ( pItem )
				iTotalArmor += pItem->GetBaseArmorValue();
		}
	}

	// now see if the marine has anything wielded that has an armor bonus
	CALL_ATTRIB_HOOK_INT( iTotalArmor, mod_armor );

	CASW_Alien *pBaseAlien = dynamic_cast< CASW_Alien* >( info.GetAttacker() );
	int iAttackerLevel = pBaseAlien ? pBaseAlien->GetLevel() : ASWGameRules()->GetMissionDifficulty();

	float flReduction = 0.0f;

	if ( asw_protection_diminishing_returns.GetBool() )
	{
		float flReductionAsymptote = asw_protection_diminishing_returns_approach.GetFloat();

		// Diminishing returns: Map the reduction to diminish with increased armor
		// flHalfReduction is the required armor to reduce the damage from this source by 50%
		float flHalfReduction = 0.5f * flReductionAsymptote * (float)iDamageReductionDivider * (float)iAttackerLevel;

		flReduction = MIN( 1.0f - ExponentialDecay( flHalfReduction, float(iTotalArmor) / float(iAttackerLevel) ), flReductionAsymptote );
	}
	else
	{
		// get the reduction percentage
		flReduction = ( float(iTotalArmor) / float(iAttackerLevel) ) / float(iDamageReductionDivider);
	}

	// calculate the new damage based on armor values
	float flNewDamage = flBaseDamage - ( flReduction * flBaseDamage );

	// reduce further if they have a damage reduction attribute on them
	CALL_ATTRIB_HOOK_FLOAT( flNewDamage, mod_damage_reduction_constant );

	return flNewDamage;
}

CASW_Weapon* CASW_Marine::GetActiveASWWeapon( void ) const
{
	return dynamic_cast<CASW_Weapon*>(GetActiveWeapon());
}

bool CASW_Marine::IsWounded() const
{
	return ( ( float(GetHealth()) / float(GetMaxHealth()) ) < 0.6f );
}

// asw todo: fix this!
bool CASW_Marine::IsAlienNear()
{
	/*
	CBaseEntity* pEntity = NULL;
	while ((pEntity = gEntList.FindEntityByClassname( pEntity, "asw_drone" )) != NULL)
	{
		CASW_Drone* drone = dynamic_cast<CASW_Drone*>(pEntity);
		if ( drone && drone->GetAbsOrigin().DistTo(GetAbsOrigin()) < 1220.0f)
			return true;
	}*/
	int count = AimTarget_ListCount();
	if ( count )
	{
		CBaseEntity **pList = (CBaseEntity **)stackalloc( sizeof(CBaseEntity *) * count );
		AimTarget_ListCopy( pList, count );

		for ( int i = 0; i < count; i++ )
		{			
			CBaseEntity *pEntity = pList[i];

			// Don't shoot yourself
			if ( pEntity == this )
				continue;

			if (!pEntity->IsAlive() || !pEntity->edict() )
				continue;

			// is it something we dislike?
			Disposition_t rel = CBaseCombatCharacter::IRelationType( pEntity );
			if ( rel != D_HT && rel != D_FR )
				continue;

			// if it's nearby then let's do a reload shout
			if (pEntity->GetAbsOrigin().DistToSqr(GetAbsOrigin()) < 1440000)
				return true;
		}
	}
	return false;
}

void CASW_Marine::HurtJunkItem(CBaseEntity *pEnt, const CTakeDamageInfo &info)
{
	// increase our shot timer, so shooting barrels/crates etc doesn't reduce our accuracy
	if (!(info.GetDamageType() & DMG_DIRECT))	// ignore flame DoT
	{
		m_fLastShotJunkTime = gpGlobals->curtime;
	}
}

void CASW_Marine::HurtAlien(CBaseEntity *pAlien, const CTakeDamageInfo &info)
{
	if ( GetPet() )
	{
		GetPet()->OnMarineAttackedAlien( pAlien );
	}
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if ( pWeapon && pAlien )
	{
		IASW_Spawnable_NPC *pNPC = dynamic_cast<IASW_Spawnable_NPC*>(pAlien);
		if ( pNPC && !(info.GetDamageType() & (DMG_BURN | DMG_BLAST | DMG_DIRECT) ) )
		{
			//float flElectroChance = 0;
			//CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flElectroChance, mod_electro_stun );
			//if ( RandomFloat() < flElectroChance )
			//{
				//pNPC->ElectroStun( 5.0f );
			//}
		}
	}

	// don't do any chatter effects if this alien is being hurt by a burn DoT
	CASW_Burning* pBurning = dynamic_cast<CASW_Burning*>(info.GetInflictor());
	if (pBurning)
		return;

	if (!(info.GetDamageType() & DMG_DIRECT))	// ignore flame DoT
	{
		m_fLastShotAlienTime = gpGlobals->curtime;
	}

	// don't do any hurt alien affects against the little grubs or eggs
	if ( pAlien && ( pAlien->Classify() == CLASS_ASW_GRUB || pAlien->Classify() == CLASS_ASW_HYDRA || pAlien->Classify() == CLASS_ASW_EGG ) )
	{
		return;
	}

	bool bMadFiring = false;
	if (gpGlobals->curtime > s_fNextMadFiringChatter)
	{
		if (!(info.GetDamageType() & (DMG_BURN | DMG_BLAST | DMG_SHOCK)))
		{
			if (pWeapon)
			{
				//Msg("Alien hurt by a %s\n", pWeapon->GetClassname());
				m_fMadFiringCounter += pWeapon->GetMadFiringBias() * (pWeapon->GetFireRate() / pWeapon->GetNumPellets());		// add more per shot for slower weapons
				if (m_fMadFiringCounter >= asw_mad_firing_break.GetInt())
				{
					bMadFiring = true;
					m_fMadFiringCounter = 0;
					//s_fNextMadFiringChatter = gpGlobals->curtime +		// need this?
				}
			}
		}
	}

	if (bMadFiring)
	{		
		// check for autogun kill convos
		bool bSkipChatter = false;
		bool bAutogun = false;
		if (GetMarineProfile())
		{
			if ( GetMarineProfile()->GetVoiceType() == ASW_VOICE_WILDCAT || GetMarineProfile()->GetVoiceType() == ASW_VOICE_WOLFE )	// wildcat or wolfe
			{
				// check we're using an autogun
				bAutogun = (dynamic_cast<CASW_Weapon_Autogun*>(GetActiveASWWeapon()) != NULL);
				if (bAutogun)
				{
					if (CASW_MarineSpeech::StartConversation(CONV_AUTOGUN, this))
						bSkipChatter = true;
					if (GetMarineResource())
						GetMarineResource()->m_iMadFiringAutogun++;
				}
			}
		}
		if (!bSkipChatter)
		{
			GetMarineSpeech()->Chatter(CHATTER_MAD_FIRING);
			if (GetMarineResource() && !bAutogun)
				GetMarineResource()->m_iMadFiring++;
		}
	}
	else
		GetMarineSpeech()->Chatter(CHATTER_FIRING_AT_ALIEN);
	
	if (info.GetDamageType() & DMG_CLUB && GetMarineResource())
		GetMarineResource()->m_iAliensKicked++;
}

/*
// don't send angles when this marine is inhabited
void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID )
{
	if (IsInhabited())
		return NULL;

	return BaseClass::SendProxy_Angles(pProp, pStruct, pData, pOut, iElement, objectID);
}
*/

void CASW_Marine::InhabitedPhysicsSimulate()
{
	BaseClass::InhabitedPhysicsSimulate();

	// check for deleting this
	if ( m_pfnThink == (BASEPTR)&CBaseEntity::SUB_Remove )
	{
		if (GetNextThink() > 0 && GetNextThink() < gpGlobals->curtime)
		{
			SUB_Remove();
		}
	}
}

// post think only happens when inhabited
void CASW_Marine::PostThink()
{
	BaseClass::PostThink();
	
	DispatchAnimEvents( this );		

	// is this correct here? should happen during/before think, not after?
	m_PlayerAnimState->Update( GetAbsAngles()[YAW], GetAbsAngles()[PITCH] );

	if (IsInhabited())
	{
		StudioFrameAdvance();
	}
		
	ASWThinkEffects();

	// check for pushing out phys props jammed inside us
	if ( VPhysicsGetObject() )
	{
#ifdef ASW_MARINE_ALWAYS_VPHYSICS
		VPhysicsGetObject()->UpdateShadow( GetAbsOrigin(), vec3_angle, false, gpGlobals->frametime );
#else		
		//if ( !VectorCompare( oldOrigin, GetAbsOrigin() ) )
		if (gpGlobals->curtime <= m_fLastStuckTime + 1.0f)	// if we were stuck in the last second, make sure our shadow is on
		{
			VPhysicsGetObject()->SetVelocity( &vec3_origin, NULL );
			VPhysicsGetObject()->SetVelocityInstantaneous( &vec3_origin, &vec3_origin );
			//IPhysicsShadowController *pController = VPhysicsGetObject()->GetShadowController();
			//float teleport_dist = pController ? VPhysicsGetObject()->GetTeleportDistance() : 0;
			//if (pController)
				//VPhysicsGetObject()->SetTeleportDistance(0.1f);	// make sure the shadow teleports to its new position
			// move the marine's vphys shadow to our current position
			VPhysicsGetObject()->SetPosition( GetAbsOrigin(), vec3_angle, true );
			//VPhysicsGetObject()->UpdateShadow( GetAbsOrigin(), vec3_angle, false, gpGlobals->frametime );
			VPhysicsGetObject()->EnableCollisions(true);
			// clear its velocity, so the marine doesn't wake up phys objects - doesn't work :/
			VPhysicsGetObject()->SetVelocityInstantaneous( &vec3_origin, &vec3_origin );
			//if (pController)
				//VPhysicsGetObject()->SetTeleportDistance(teleport_dist);	
		}
		else	// no vphysics shadow enabled if we're not stuck
		{
			VPhysicsGetObject()->EnableCollisions(false);
		}
#endif		
	}
	if ( m_bCheckContacts )
	{
		CheckPhysicsContacts();
	}
}

void CASW_Marine::ASWThinkHealOverTime()
{
	// general timer for healing/infestation
	if ((m_bSlowHeal || IsInfested()) && GetHealth() > 0)
	{
		while (gpGlobals->curtime >= m_fNextSlowHealTick)
		{
			if ( m_fNextSlowHealTick == 0 )
			{
				m_fNextSlowHealTick = gpGlobals->curtime;
			}
			m_fNextSlowHealTick += ( ASW_MARINE_HEALTICK_RATE * ( 1.0f / m_flHealRateScale ) );
			// check slow heal isn't over out cap
			if (m_bSlowHeal)
			{
				//if (m_iSlowHealAmount + GetHealth() > GetMaxHealth())
				//m_iSlowHealAmount = GetMaxHealth() - GetHealth();
				if (GetHealth() >= GetMaxHealth() && !IsInfested())		// clear all slow healing once we're at max health
					m_iSlowHealAmount = 0;								//    (and not infested - infestation means we'll be constantly dropping health, so we can keep the heal around)
				int amount = MIN(ASW_MARINE_HEALPERTICK_MAX, m_iSlowHealAmount);

				if (GetHealth() + amount > GetMaxHealth())
					amount = GetMaxHealth() - GetHealth();

				if (asw_debug_marine_damage.GetBool())
					Msg("SH %f: marine applied slow heal of %d\n", gpGlobals->curtime, amount);
				// change the health
				SetHealth(GetHealth() + amount);

				if ( GetMarineResource() )
				{
					GetMarineResource()->m_TimelineHealth.RecordValue( GetHealth() );
				}

				m_iSlowHealAmount -= amount;
				if (m_iSlowHealAmount <= 0)
				{
					m_bSlowHeal = false;
				}
			}
		}
		while ( gpGlobals->curtime >= m_fNextSlowHurtTick )
		{
			if ( m_fNextSlowHurtTick == 0 )
			{
				m_fNextSlowHurtTick = gpGlobals->curtime;
			}
			m_fNextSlowHurtTick += ASW_MARINE_HEALTICK_RATE;
			if (IsInfested())
			{
				m_iInfestCycle++;
				if (m_iInfestCycle >= 3)	// only do the infest damage once per second
				{
					float DamagePerTick = ASWGameRules()->TotalInfestDamage() / 20.0f;  // this is also damage per second (based on standard 20 second infest time, slow heal interval of 0.33f and us only applying this every 1 in 3)
					if (asw_debug_marine_damage.GetBool())
						Msg("SH %f: Infest DamagePerTick %f (infest time left = %f)\n", gpGlobals->curtime, DamagePerTick, m_fInfestedTime);
					CTakeDamageInfo info(NULL, NULL, Vector(0,0,0), GetAbsOrigin(), DamagePerTick,
						DMG_INFEST);
					TakeDamage(info);
					m_iInfestCycle = 0;

					m_fInfestedTime-=1.0f;
					if (m_fInfestedTime <= 0)
					{
						m_fInfestedTime = 0;
						GetMarineResource()->SetInfested(false);
						if (!m_bPlayedCureScream)	// play some effects of the parasite dying
						{
							m_bPlayedCureScream = true;
							CSoundParameters params;
							if ( CBaseEntity::GetParametersForSound( "ASW_Parasite.Death", params, NULL ) )
							{
								Vector vecOrigin = WorldSpaceCenter();
								CPASAttenuationFilter filter( vecOrigin, params.soundlevel );
								EmitSound_t ep;
								ep.m_nChannel = CHAN_AUTO;
								ep.m_pSoundName = params.soundname;
								ep.m_flVolume = params.volume;
								ep.m_SoundLevel = params.soundlevel;
								ep.m_nPitch = params.pitch;
								ep.m_pOrigin = &vecOrigin;
								CBaseEntity::EmitSound( filter, 0 /*sound.entityIndex*/, ep );
							}
							UTIL_ASW_DroneBleed( WorldSpaceCenter(), Vector(0, 0, 1), 4 );
						}
						if (m_hInfestationCurer.Get() && m_hInfestationCurer->GetMarineResource())
						{
							m_hInfestationCurer->GetMarineResource()->m_iCuredInfestation++;
							m_hInfestationCurer = NULL;
						}
					}
				}				
			}
		}
	}
}



void CASW_Marine::ASWThinkIncapacitation()
{
	Assert( IsIncap() );

	// parasite technique:
	if ( asw_marine_death_parasite.GetBool() && IsInfested() )
	{
		CASW_Marine * RESTRICT pDisinfestor =  GetDisinfestor();
		// if i'm cured, cast out the vile demons
		if ( pDisinfestor && gpGlobals->curtime > m_flDisinfestmentTime)
		{
			GetMarineResource()->SetInfested(false);
			// play some effects of the parasite dying
			CSoundParameters params;
			if ( CBaseEntity::GetParametersForSound( "ASW_Parasite.Death", params, NULL ) )
			{
				Vector vecOrigin = WorldSpaceCenter();
				CPASAttenuationFilter filter( vecOrigin, params.soundlevel );
				EmitSound_t ep;
				ep.m_nChannel = CHAN_AUTO;
				ep.m_pSoundName = params.soundname;
				ep.m_flVolume = params.volume;
				ep.m_SoundLevel = params.soundlevel;
				ep.m_nPitch = params.pitch;
				ep.m_pOrigin = &vecOrigin;
				CBaseEntity::EmitSound( filter, 0 /*sound.entityIndex*/, ep );
			}
				UTIL_ASW_DroneBleed( WorldSpaceCenter(), Vector(0, 0, 1), 4 );
			
			OnStopInfestationIncap( pDisinfestor );

			// set to half health.
			m_iHealth = GetMaxHealth() / 2;

			m_hDisinfestor = NULL;
		}
		else if ( gpGlobals->curtime > m_flDevourEndTime && 
				 !pDisinfestor )
		{
			// if incap time has lapsed, die.
			// exception: if I'm actively being healed, 
			// let that finish; don't die under the knife.

			TakeDamage(CTakeDamageInfo(NULL, NULL, Vector(0,0,0), GetAbsOrigin(), 
				GetMaxHealth(),	DMG_INFEST) );
		}
		else 
		{
			// if neither cured nor dead, blather on about being infested
			if ( GetMarineSpeech()->GetPersonalChatterTime() < gpGlobals->curtime )
			{
				GetMarineSpeech()->PersonalChatter(CHATTER_INFESTED);
			}
		}
	}
}

void CASW_Marine::ASWThinkPassiveRegeneration()
{
	// passive regen
	while ( gpGlobals->curtime >= m_fNextPassiveRegenTick )
	{
		if ( m_fNextPassiveRegenTick == 0 )
		{
			m_fNextPassiveRegenTick = gpGlobals->curtime;
		}
		m_fNextPassiveRegenTick += 5.0f;

		int amount = 0;
		CALL_ATTRIB_HOOK_INT( amount, mod_passive_regen );

		if (GetHealth() + amount > GetMaxHealth())
		{
			amount = GetMaxHealth() - GetHealth();
		}

		if ( amount > 0 )
		{
			if (asw_debug_marine_damage.GetBool())
			{
				Msg("SH %f: marine applied passive regen of %d\n", gpGlobals->curtime, amount);
			}

			// change the health
			SetHealth(GetHealth() + amount);

			if ( GetMarineResource() )
			{
				GetMarineResource()->m_TimelineHealth.RecordValue( GetHealth() );
			}
		}
	}
}

void CASW_Marine::ASWThinkBodysnatchFailsafe()
{
	// failsafe test my body snatch state
	if ( m_bKnockedOut )
	{
		CASW_Body_Snatch_State * RESTRICT pSnatchState = GetBodySnatchStateEvenIfInvalid();
		Assert(pSnatchState);
		if ( pSnatchState->m_fStartTime != 0 || 
			 pSnatchState->IsAttached() )
		{
			Assert( pSnatchState->m_hMarine.Get() );
			if ( pSnatchState->m_hSnatcher.Get() == NULL &&
				gpGlobals->curtime > pSnatchState->m_fStartTime + 1.0f  
				)  // the harvester somehow went away without the callback happening
			{
				pSnatchState->OnSnatcherKilled();
			}
			else if ( asw_marine_draw_arrow_to_bodysnatcher.GetBool() )
			{
				CBaseEntity *pSnatch = pSnatchState->m_hSnatcher.Get();
				if ( pSnatch ) 
					NDebugOverlay::HorzArrow( GetAbsOrigin(), pSnatch->GetAbsOrigin(), 4, 255, 255, 0, 255, true, 0.2f );
			}
		}
	}
}

void CASW_Marine::ASWThinkUsingEntity()
{
	float fDeltaTime = gpGlobals->curtime - m_fLastASWThink;
	if (m_hUsingEntity.Get())
	{
		IASW_Server_Usable_Entity* pUsable = dynamic_cast<IASW_Server_Usable_Entity*>(m_hUsingEntity.Get());
		if (pUsable)
		{		
			if (!pUsable->IsUsable(this))
			{
				StopUsing();				
			}
			else
			{
				pUsable->MarineUsing(this, fDeltaTime);
			}
		}
	}
}

void CASW_Marine::ASWThinkMarineFear()
{
	// update fear
	float flClosestMarineDistance = FLT_MAX;
	bool bFearUseNCO = asw_marine_fear_use_nco.GetBool();

	if ( !asw_marine_fear.GetBool() || ( bFearUseNCO && GetMarineProfile()->GetMarineClass() == MARINE_CLASS_NCO ) )
	{
		// We have NO fear!
		flClosestMarineDistance = 0.0f;
	}
	else
	{
		CASW_Game_Resource *pGameResource = ASWGameResource();
		for (int i = 0; i < pGameResource->GetMaxMarineResources(); i++ )
		{
			CASW_Marine_Resource* pMR = pGameResource->GetMarineResource(i);
			if ( !pMR )
				continue;

			CASW_Marine *pMarine = pMR->GetMarineEntity();

			if ( !pMarine || pMarine == this )
				continue;

			if ( bFearUseNCO && pMarine->GetMarineProfile()->GetMarineClass() != MARINE_CLASS_NCO )
			{
				// If NCO is the key, don't check distance to any other type
				continue;
			}

			float flDistance = GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() );

			if ( bFearUseNCO )
			{
				// Distance is scaled based on his leadership skill mapped from 0-5 to 1.5 to 0.5
				//flDistance *= ( 1.0f - static_cast<float>( pMarine->GetMarineProfile()->m_iSkills[ ASW_MARINE_SKILL_LEADERSHIP ] ) / 5.0f )+ 0.5f;
			}

			if ( flDistance < flClosestMarineDistance )
			{
				flClosestMarineDistance = flDistance;
			}
		}
	}

	float flFearDistanceNear = asw_marine_fear_distance_near.GetFloat();
	float flFearDistanceFar = asw_marine_fear_distance_far.GetFloat();

	m_flFear = clamp( ( flClosestMarineDistance - flFearDistanceNear ) / 
		( flFearDistanceFar - flFearDistanceNear ),
		0.0f, 1.0f );
}

void CASW_Marine::ASWThinkUpdateMarineResource()
{
	CASW_Marine_Resource *RESTRICT pResource = GetMarineResource();
	if ( !pResource )
	{
		AssertMsg1( false, "No marine resource for %s\n", GetDebugName() );
		return;
	}
	// we know we always have a marine resource from here on.

	// update this marine's resource
	if ( GetActiveASWWeapon() )
	{
		//Msg("Updating firing for %s\n", GetMarineResource()->GetProfile()->GetShortName());
		if ( GetActiveASWWeapon()->IsFiring() )
		{
			if ( GetActiveASWWeapon()->IsRapidFire() )
				pResource->SetFiring(1);
			else
				pResource->SetFiring(2);
		}
		else
		{
			pResource->SetFiring(0);
		}
	}
	else 
	{
		pResource->SetFiring(0);
	}

	if (asw_debug_medals.GetBool() && IsInhabited() && gpGlobals->maxClients <= 1)
	{
		GetMarineResource()->DebugMedalStatsOnScreen();
	}

	// network down whether we're applying our engineering aura
	pResource->m_bUsingEngineeringAura = (m_fUsingEngineeringAura >= gpGlobals->curtime - 0.2f);
}

void CASW_Marine::ASWThinkFriendlyFireTimers()
{
	float fDeltaTime = gpGlobals->curtime - m_fLastASWThink;
	/*
	// check for FFGuard time running out
	if (m_fFFGuardTime != 0 && gpGlobals->curtime > m_fFFGuardTime)
	{
	// power up weapons again (play a sound?)
	}
	*/

	if ( gpGlobals->curtime > m_fLastFriendlyFireTime + 2.0f )
	{
		m_fFriendlyFireAbsorptionTime = MAX( 0, m_fFriendlyFireAbsorptionTime - fDeltaTime * asw_marine_ff_absorption_decay_rate.GetFloat() );
	}
	else
	{
		m_fFriendlyFireAbsorptionTime = MIN( 1.0f, m_fFriendlyFireAbsorptionTime + fDeltaTime * asw_marine_ff_absorption_build_rate.GetFloat() );
	}
};

void CASW_Marine::ASWThinkFreezeThaw()
{
	// unfreeze the marine sometime after he's started getting up
	if ((GetFlags() & FL_FROZEN) && m_fUnfreezeTime != 0 && !m_bKnockedOut )
	{
		if (gpGlobals->curtime >= m_fUnfreezeTime)
		{
			m_fUnfreezeTime = 0;
			RemoveFlag(FL_FROZEN);
			AssertMsg( !IsEffectActive( EF_NODRAW ), "Unfroze an invisible marine!" );
		}
	}
}

void CASW_Marine::ASWThinkMadFiring()
{
	float fDeltaTime = gpGlobals->curtime - m_fLastASWThink;
	if (m_fMadFiringCounter > 0 && GetActiveASWWeapon() && !GetActiveASWWeapon()->IsReloading())	// don't tick down the mad firing counter while you're reloading
	{
		m_fMadFiringCounter -= fDeltaTime * asw_mad_firing_decay.GetFloat();

		if (asw_debug_marine_chatter.GetBool())
		{
			float fFraction = m_fMadFiringCounter / asw_mad_firing_break.GetFloat();
			//char buffer[256];
			//Q_snprintf(buffer, sizeof(buffer), );			
			engine->Con_NPrintf( 1, "MadFiringCounter: (%f) %f/%f", fFraction,
				m_fMadFiringCounter, asw_mad_firing_break.GetFloat() );
		}
	}
}

void CASW_Marine::ASWThinkChatter()
{
	//if (GetAbsVelocity() != vec3_origin || (GetMarineResource() && GetMarineResource()->IsFiring())
	bool bMoving = IsInhabited() ? GetAbsVelocity() != vec3_origin : GetSmoothedVelocity().Length()>1.0f;
	if (bMoving || (GetMarineResource() && GetMarineResource()->IsFiring())
		|| m_hUsingEntity.Get())

	{
		m_fLastStillTime = gpGlobals->curtime;
	}
	else if (gpGlobals->curtime > m_fLastStillTime + m_fIdleChatterDelay && m_fLastStillTime != 0)
	{			
		if (asw_debug_marine_chatter.GetBool())
			Msg("%s trying to idle chatter (cur=%f snextidle=%f idlechatdelay=%f(%f)\n", 
			GetMarineProfile()->GetShortName(),
			gpGlobals->curtime, s_fNextIdleChatterTime, m_fIdleChatterDelay, m_fLastStillTime + m_fIdleChatterDelay
			);
		if (gpGlobals->curtime > s_fNextIdleChatterTime && GetMarineSpeech()->AllowCalmConversations(-1))	// check no-one else idle chatted recently
		{
			if (asw_debug_marine_chatter.GetBool())
				Msg("  and there's a free gap, woot!\n");
			bool bDidIdle = false;

			// do a special idle?
			if (random->RandomFloat() < asw_marine_special_idle_chatter_chance.GetFloat())
			{
				int iTryConversation = CONV_NONE;
				if (GetMarineProfile()->GetVoiceType() == ASW_VOICE_SARGE)
				{
					if (random->RandomFloat() < 0.5f)
						iTryConversation = CONV_SARGE_IDLE;
					else
						iTryConversation = CONV_SARGE_JAEGER_CONV1;
				}
				else if (GetMarineProfile()->GetVoiceType() == ASW_VOICE_JAEGER)
				{
					if (random->RandomFloat() < 0.5f)
						iTryConversation = CONV_STILL_BREATHING;
					else
						iTryConversation = CONV_SARGE_JAEGER_CONV2;
				}
				else if (GetMarineProfile()->GetVoiceType() == ASW_VOICE_CRASH)
				{
					if (random->RandomFloat() < 0.5f)
						iTryConversation = CONV_CRASH_COMPLAIN;
					else
						iTryConversation = CONV_CRASH_IDLE;
				}
				else if (GetMarineProfile()->GetVoiceType() == ASW_VOICE_WOLFE)
				{
					iTryConversation = CONV_WOLFE_BEST;
				}
				else if (GetMarineProfile()->GetVoiceType() == ASW_VOICE_VEGAS)
				{
					iTryConversation = CONV_TEQUILA;
				}
				if (iTryConversation != CONV_NONE && CASW_MarineSpeech::StartConversation(iTryConversation, this))
					bDidIdle = true;
				else if (GetMarineSpeech()->Chatter(CHATTER_IDLE))	// fall back to regular idle if the conversation failed to start
					bDidIdle = true;
			}
			else if (GetMarineSpeech()->Chatter(CHATTER_IDLE))
				bDidIdle = true;

			if (bDidIdle)
				s_fNextIdleChatterTime = gpGlobals->curtime + random->RandomInt(15, 25);
			//s_fNextIdleChatterTime = gpGlobals->curtime + random->RandomInt(30, 60);
			//m_fIdleChatterDelay = random->RandomInt(10, 20);
			m_fIdleChatterDelay = random->RandomInt(25, 40);
		}
		else
		{
			if (asw_debug_marine_chatter.GetBool())
				Msg(" but we can't cos someone else did an idle chat recently\n");
			//m_fIdleChatterDelay = random->RandomInt(5, 10);
			m_fIdleChatterDelay = random->RandomInt(20, 35);
		}
		m_fLastStillTime = gpGlobals->curtime;

	}	
	
	GetMarineSpeech()->Update();
}

void CASW_Marine::ASWThinkBreadcrumbs()
{

	if ( gpGlobals->curtime > m_flNextBreadcrumbTime )
	{
		CASW_GameStats.Event_MarineBreadcrumb( this );
		m_flNextBreadcrumbTime = gpGlobals->curtime + ASW_BREADCRUMB_INTERVAL;
	}
};

void CASW_Marine::ASWThinkEffects()
{
	float fDeltaTime = gpGlobals->curtime - m_fLastASWThink;

	BuffManager()->Update( fDeltaTime );

	if ( IsIncap() )
		ASWThinkIncapacitation();
	else
		ASWThinkHealOverTime(); // also hurt over time

	ASWThinkPassiveRegeneration();

	ASWThinkSuitPowerCharge(); 
	ASWThinkHealthCharge(); 

	// test post-bodysnatch invulnerability timer
	if ( m_fInvulnerabilityTimeout != 0 )
	{
		AssertMsg( m_takedamage == DAMAGE_NO, "Something reset m_takedamage while the marine was counting down invuln\n" );
		if ( gpGlobals->curtime >= m_fInvulnerabilityTimeout )
		{
			ExpireInvulnerabilityTimer();
		}
	}

	ASWThinkBodysnatchFailsafe();
	ASWThinkUsingEntity();

	if (m_vecFacingPointFromServer.Get()!=vec3_origin && gpGlobals->curtime > m_fStopFacingPointTime)
	{
		m_vecFacingPointFromServer = vec3_origin;
	}

	ASWThinkMarineFear();
	// update emotes
	TickEmotes(fDeltaTime);
	ASWThinkUpdateMarineResource();
	ASWThinkFriendlyFireTimers();


	ASWThinkFreezeThaw();
	ASWThinkMadFiring();
	ASWThinkChatter();

	if (!IsInhabited())
	{
		// uninhabited ticking of the hacking puzzles
		if (m_hCurrentHack.Get())
		{
			CUserCmd ucmd;
			m_hCurrentHack->ASWPostThink(NULL, this, &ucmd, fDeltaTime);		// todo send deltatime parameter
		}
	}
	else
	{
		if ( asw_target_slots.GetBool() )
		{
			int iLine = 1;
			for ( int k = 0; k < NUM_TARGET_SLOT_TYPES; k++ )
			{
				for ( int i = 0; i < m_iMaxEnemies[ k ]; i++ )
				{
					if ( i >= m_hEnemiesTargetingMe[ k ].Count() )
					{
						engine->Con_NPrintf( iLine++, "%s[%d] = Empty", TargetSlotString( (TargetSlot_t) k ), i);
					}
					else
					{
						CASW_Alien *pAlien = static_cast<CASW_Alien*>( m_hEnemiesTargetingMe[ k ][ i ].Get() );
						CASW_Spawner *pSpawner = pAlien->GetSpawner();
						CASW_Combat_Arena *pArena = pAlien->GetCombatArena();
						engine->Con_NPrintf( iLine++, "%s[%d] = %d (%s) spawner=%d arena=%d sight=%f", TargetSlotString( (TargetSlot_t) k ), i,
							m_hEnemiesTargetingMe[ k ][ i ]->entindex(), 
							m_hEnemiesTargetingMe[ k ][ i ]->GetClassname(),
							pSpawner ? pSpawner->entindex() : -1,
							pArena ? pArena->m_iRoomIndex : -1,
							pAlien->GetSenses()->GetDistLook()
							);
					}
				}
			}
		}
	}

	ASWThinkBreadcrumbs();

	m_fLastASWThink = gpGlobals->curtime;
}
/*
void CASW_Marine::Activate( void )
{
	BaseClass::Activate();

	// Find all drones 
	CBaseEntity *pObject = NULL;
	while ( ( pObject = gEntList.FindEntityByClassname( pObject, "asw_drone" ) ) != NULL )
	{
		// Tell the AI sensing list that we want to consider this
		g_AI_SensedObjectsManager.AddEntity( pObject );		
	}
}
*/

bool CASW_Marine::AIWantsToFire()
{
	return m_bWantsToFire || (asw_force_ai_fire.GetBool());
}

bool CASW_Marine::AIWantsToFire2()
{
	return m_bWantsToFire2;
}

bool CASW_Marine::AIWantsToReload()
{
	return false;
}

void CASW_Marine::FlashlightToggle()
{
	if (IsEffectActive( EF_DIMLIGHT ))
		FlashlightTurnOff();
	else
		FlashlightTurnOn();
}

bool CASW_Marine::FlashlightTurnOn( bool playSound /*= false*/ )
{
	if (!IsEffectActive( EF_DIMLIGHT ))
	{
		AddEffects( EF_DIMLIGHT );
		EmitSound( "ASWFlashlight.FlashlightToggle" );	
	}
	return true;
}

void CASW_Marine::FlashlightTurnOff( bool playSound /*= false*/ )
{
	if (IsEffectActive( EF_DIMLIGHT ))
	{
		EmitSound( "ASWFlashlight.FlashlightToggle");
		RemoveEffects( EF_DIMLIGHT );
	}	
}

bool CASW_Marine::HasFlashlight()
{
	for (int i=0; i<MAX_WEAPONS; ++i) 
	{
		CASW_Weapon_Flashlight *pFlashlight = dynamic_cast<CASW_Weapon_Flashlight*>(m_hMyWeapons[i].Get());
		if (pFlashlight)
			return true;
	}
	return false;
}	

// player (and player controlled marines) always avoid marines
bool CASW_Marine::ShouldPlayerAvoid( void )
{
	return true;
}

void CASW_Marine::IncrementXP( float flInc )
{
	//static float s_flTotal = 0;
	//Msg( "IncrementXP %f total %f\n", flInc, s_flTotal );
	//s_flTotal += flInc;

	if ( GetActiveWeapon() )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( GetActiveWeapon(), flInc, mod_xp_earned );
	}

	CASW_Marine_Resource *pMR = GetMarineResource();
	if ( pMR )
	{
		pMR->m_TimelineXPTotal.RecordValue( flInc );
	}

	if ( GetCommander() )
	{
		// NOTE: If a player disconnects, he won't earn any XP for this marine
		CRecipientFilter filter;
		filter.AddRecipient( GetCommander() );
		filter.MakeReliable();

		UserMessageBegin( filter, "ASWIncrementXP" );
		WRITE_SHORT( entindex() );
		WRITE_FLOAT( flInc );
		MessageEnd();
	}
}


void CASW_Marine::SetInvulnerabilityTimer( float secs ) RESTRICT
{
	AssertMsg( m_fInvulnerabilityTimeout == 0, "Tried to set invuln timer when it was already set" );
	AssertMsg( m_takedamage == DAMAGE_YES, "Set invulnerability when marine was not m_takeamage == DAMAGE_YES" );
	Assert( secs > 0 );
	m_fInvulnerabilityTimeout = gpGlobals->curtime + secs;
	m_takedamage = DAMAGE_NO;
	AddEffects( EF_ITEM_BLINK );	
}

void CASW_Marine::ExpireInvulnerabilityTimer( ) RESTRICT
{
	AssertMsg( m_takedamage == DAMAGE_NO, "when marine was not m_takeamage == DAMAGE_NO while invulnerable" );
	m_fInvulnerabilityTimeout = 0;
	m_takedamage = DAMAGE_YES;
	RemoveEffects( EF_ITEM_BLINK );	
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------


// as basecombat char, but we don't allow picking up of ammo unless we are
//  holding a gun that uses it
// also allow double the max if we're carrying two guns of that type
int CASW_Marine::GiveAmmo( int iCount, int iAmmoIndex, bool bSuppressSound)
{
	int iGuns = GetNumberOfWeaponsUsingAmmo(iAmmoIndex);
	if (iGuns <= 0)
		return 0;

	if (iCount <= 0)
		return 0;

	if ( iAmmoIndex < 0 || iAmmoIndex >= MAX_AMMO_SLOTS )
		return 0;

	// don't check the max amount any more.  
	// clip sizes can be modified by attributes on the gun now
	// OLD AMMO
	int iMax = GetAmmoDef()->MaxCarry(iAmmoIndex, this) * iGuns;
	int iAdd = MIN( iCount, iMax - m_iAmmo[iAmmoIndex] );
	if ( iAdd < 1 )
		return 0;

	// Ammo pickup sound
	if ( !bSuppressSound )
	{
		EmitSound( "BaseCombatCharacter.AmmoPickup" );
	}

	m_iAmmo.Set( iAmmoIndex, m_iAmmo[iAmmoIndex] + iAdd );

	return iAdd;
}

int CASW_Marine::GiveAmmoToAmmoBag( int iCount, int iAmmoIndex, bool bSuppressSound)
{
	if (iCount <= 0)
		return 0;

	//if ( !g_pGameRules->CanHaveAmmo( this, iAmmoIndex ) )
	//{
		// game rules say I can't have any more of this ammo type.
//		return 0;
	//}

	if ( iAmmoIndex < 0 || iAmmoIndex >= MAX_AMMO_SLOTS )
		return 0;

	CASW_Weapon_Ammo_Bag *pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(GetWeapon(0));
	if (!pBag || !pBag->HasRoomForAmmo(iAmmoIndex))
	{
		pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(GetWeapon(1));
		if (!pBag || !pBag->HasRoomForAmmo(iAmmoIndex))
			return 0;
	}

	// Ammo pickup sound
	if ( !bSuppressSound )
	{
		EmitSound( "BaseCombatCharacter.AmmoPickup" );
	}

	int iAdd = pBag->AddAmmo(iCount, iAmmoIndex);

	return iAdd;
}

bool CASW_Marine::CarryingAGunThatUsesAmmo( int iAmmoIndex)
{
	int n = WeaponCount();
	for ( int i = 0; i < n; i++ )
	{
		CBaseCombatWeapon* pWeapon = GetWeapon(i);
		if ( !pWeapon )
			continue;
		if ( pWeapon->GetPrimaryAmmoType() == iAmmoIndex
			 || pWeapon->GetSecondaryAmmoType() == iAmmoIndex )
			return true;
	}
	return false;
}

void CASW_Marine::Weapon_Equip( CBaseCombatWeapon *pWeapon )
{
	// Add the weapon to my weapon inventory
	for ( int i = 0; i < MAX_WEAPONS; i++ ) 
	{
		if ( !m_hMyWeapons[i] ) 
		{
			m_hMyWeapons.Set( i, pWeapon );
			break;
		}
	}

	Weapon_Equip_Post( pWeapon );
}

void CASW_Marine::Weapon_Equip_In_Index( CBaseCombatWeapon *pWeapon, int index )
{
	if ( GetWeapon(index) == NULL )
	{
		m_hMyWeapons.Set(index, pWeapon);

		IGameEvent * event = gameeventmanager->CreateEvent( "item_equip_in_slot" );
		if ( event )
		{
			CASW_Player *pPlayer = GetCommander();
			event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
			event->SetInt( "entindex", pWeapon->entindex() );
			event->SetString( "classname", pWeapon->GetClassname() );
			event->SetInt( "slot", index );

			gameeventmanager->FireEvent( event );
		}

		Weapon_Equip_Post( pWeapon );
	}		
}

// some things to do on the weapon after it's been put into the array
void CASW_Marine::Weapon_Equip_Post( CBaseCombatWeapon *pWeapon )
{
	AddWeaponToScavengedList( dynamic_cast<CASW_Weapon*>( pWeapon ) );

	// Weapon is now on my team
	pWeapon->ChangeTeam( GetTeamNumber() );

	// ----------------------
	//  Give Primary Ammo
	// ----------------------
	// If gun doesn't use clips, just give ammo
	if (pWeapon->GetMaxClip1() == -1)
	{
		GiveAmmo(pWeapon->GetDefaultClip1(), pWeapon->m_iPrimaryAmmoType); 
	}
	// If default ammo given is greater than clip
	// size, fill clips and give extra ammo
	else if (pWeapon->GetDefaultClip1() >  pWeapon->GetMaxClip1() )
	{
		pWeapon->m_iClip1 = pWeapon->GetMaxClip1();
		GiveAmmo( (pWeapon->GetDefaultClip1() - pWeapon->GetMaxClip1()), pWeapon->m_iPrimaryAmmoType); 
	}

	// ----------------------
	//  Give Secondary Ammo
	// ----------------------
	// If gun doesn't use clips, just give ammo
	if (pWeapon->GetMaxClip2() == -1)
	{
		GiveAmmo(pWeapon->GetDefaultClip2(), pWeapon->m_iSecondaryAmmoType); 
	}
	// If default ammo given is greater than clip
	// size, fill clips and give extra ammo
	else if ( pWeapon->GetDefaultClip2() > pWeapon->GetMaxClip2() )
	{
		pWeapon->m_iClip2 = pWeapon->GetMaxClip2();
		GiveAmmo( (pWeapon->GetDefaultClip2() - pWeapon->GetMaxClip2()), pWeapon->m_iSecondaryAmmoType); 
	}

	pWeapon->Equip( this );

	// Gotta do this *after* Equip because it may whack maxRange
	if ( IsPlayer() == false )
	{
		// If SF_NPC_LONG_RANGE spawn flags is set let weapon work from any distance
		if ( HasSpawnFlags(SF_NPC_LONG_RANGE) )
		{
			m_hActiveWeapon->m_fMaxRange1 = 999999999;
			m_hActiveWeapon->m_fMaxRange2 = 999999999;
		}
	}

	WeaponProficiency_t proficiency;
	proficiency = CalcWeaponProficiency( pWeapon );
	
	if( weapon_showproficiency.GetBool() != 0 )
	{
		Msg("%s equipped with %s, proficiency is %s\n", GetClassname(), pWeapon->GetClassname(), GetWeaponProficiencyName( proficiency ) );
	}

	SetCurrentWeaponProficiency( proficiency );

	// Pass the lighting origin over to the weapon if we have one
	pWeapon->SetLightingOrigin( GetLightingOrigin() );

	UpdateBodygroups();
}

// hide/show bodygroups based on equipped items
void CASW_Marine::UpdateBodygroups()
{
	// enable all bodygroups
	int iBodyGroups = GetNumBodyGroups();
	for ( int i = 0; i < iBodyGroups; i++ )
	{
		SetBodygroup( i, 0 );
	}

	// now disable bodygroups according to equipped items
	for ( int i = GetStartInventoryEquipSlot(); i <= GetEndInventoryEquipSlot(); i++ )
	{
		CASW_Weapon *pWeapon = GetASWWeapon( i );
		if ( pWeapon )
		{
			pWeapon->HideMarineBodyGroups();
		}
	}
	for ( int i = GetStartInventorySuitUpgradeSlot(); i <= GetEndInventorySuitUpgradeSlot(); i++ )
	{
		CASW_Weapon *pWeapon = GetASWWeapon( i );
		if ( pWeapon )
		{
			pWeapon->HideMarineBodyGroups();
		}
	}
}

// all marines will send all their weapons to everyone
//   since it's only 3 weapons per marine and knowing the other players' stuff will be handy
void CASW_Marine::SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	// Skip this work if we're already marked for transmission.
	if ( pInfo->m_pTransmitEdict->Get( entindex() ) )
		return;

	BaseClass::SetTransmit( pInfo, bAlways );

	for ( int i=0; i < MAX_WEAPONS; i++ )
	{
		CBaseCombatWeapon *pWeapon = m_hMyWeapons[i];
		if ( !pWeapon )
			continue;

		// The local player is sent all of his weapons.
		pWeapon->SetTransmit( pInfo, bAlways );
	}

	CVGuiScreen *pHealthPanel = m_hHealthPanel.Get();
	if ( pHealthPanel )
	{
		pHealthPanel->SetTransmit( pInfo, bAlways );
	}
}

void CASW_Marine::TookAmmoPickup( const char *szAmmoType )
{
	//DoAnimationEvent(PLAYERANIMEVENT_PICKUP);

	//CASW_GameStats.Event_MarineTookPickup( this, szAmmoType, "" );
}

bool CASW_Marine::TakeWeaponPickup( CASW_Weapon* pWeapon, int iDesiredSlot )
{
	if ( !pWeapon || iDesiredSlot < 0 || iDesiredSlot >= WeaponCount() )
		return false;

	// the weapon is still spawning, delay the pickup request
	if ( pWeapon->m_bSpawnDelayDenyPickup )
		return false;

	if ( pWeapon->GetOwner() )	// already carried by someone
		return false;

	const CASW_WeaponInfo *pInfo = pWeapon->GetWeaponInfo();
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
	if ( !pInfo || !pItem )
		return false;

	//check if this is a special ability we are trying to pick up
	// this will go away eventually when special ability weapons will not drop in the world
	if ( pItem->IsSuitAbility() && HasThisSpecialAbility( pWeapon ) )
		return false;

	// find the index this weapon is meant to go in
	int index = GetWeaponPositionForPickup( pWeapon->GetClassname(), iDesiredSlot );
	// is there already a weapon in this slot?
	CASW_Weapon* pOldWeapon = GetASWWeapon(index);

	// check we're allowed to take this item
	bool bAllowed = true;
	if ( index >= GetStartInventorySuitUpgradeSlot() && index <= GetEndInventorySuitUpgradeSlot() )
	{
		CASW_Suit_Upgrade *pSuit = dynamic_cast< CASW_Suit_Upgrade* >( pWeapon );
		if ( !pSuit )
			return false;
		bAllowed = pItem->IsUsableByMarineClass( this );
		if (!bAllowed)
			return false;

		KeyValues *pKeys = pItem->GetASWStaticData()->pKVItem;
		if ( pKeys )
		{
			KeyValues *pItemType = pKeys->FindKey( "item_type" );
			if ( pItemType )
			{
				for ( int i = SLOT_OFFSET_HELMET; i < ASW_SUIT_UPGRADE_SLOTS; i++ )
				{
					const char *szItemType = GetItemTypeForSuitSlot( (SuitSlotOffset_t) i );
					if ( szItemType && pItemType->GetInt( szItemType ) == 1 && index != GetStartInventorySuitUpgradeSlot() + i )
						return false;
				}
			}
		}
	}
	else
	{
		if ( pItem->IsSuitAbility() )
			return false;
	}

	// now check to see if this item is for our class, if so, continue
	// if not, see if the class pickup delay has expired
	if ( !pWeapon->AllowedToPickup( this ) )
		return false;

	//CASW_GameStats.Event_MarineTookPickup( this, pWeapon->GetClassname(), pOldWeapon ? pOldWeapon->GetClassname() : "" );

	// if we're swapping with a current weapon, drop it
	bool bSwapped = false;
	if ( pOldWeapon )
	{
		if ( !DropWeapon(index, true) )		// todo: set the pickup denial error
		{
			return false;
		}

		bSwapped = true;
	}

	IGameEvent * event = gameeventmanager->CreateEvent( "item_pickup" );
	if ( event )
	{
		CASW_Player *pPlayer = GetCommander();
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", pWeapon->entindex() );
		event->SetString( "classname", pWeapon->GetWeaponInfo()->szClassName );
		event->SetInt( "slot", index );
		event->SetBool( "swapped", bSwapped );

		gameeventmanager->FireEvent( event );
	}

	// equip the weapon
	Weapon_Equip_In_Index( pWeapon, index );

	// set the number of clips
	if (pWeapon->GetPrimaryAmmoType()!=-1)
		GiveAmmo(pWeapon->GetPrimaryAmmoCount(), pWeapon->GetPrimaryAmmoType());

	//maybe switch to this weapon, if current is none
	if ( GetActiveWeapon()==NULL )
	{
		Weapon_Switch( pWeapon );
	}

	if ( ASWInventoryManager() )
	{
		ASWInventoryManager()->OnWeaponPickedUp( GetCommander(), pWeapon );
	}

	pWeapon->InitWeaponVisibility();

	CreateWeaponPickupIcon( pWeapon );
	return true;
}

void CASW_Marine::CreateWeaponPickupIcon( CASW_Weapon* pWeapon )
{
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
	if ( !pItem )
		return;

	if ( !pItem->GetASWStaticData() )
		return;

	const CASW_WeaponInfo *pInfo = pWeapon->GetWeaponInfo();
	if ( !pInfo )
		return;

	Vector vecAmmoPos = pWeapon->WorldSpaceCenter();
	// send a message to the client so we can display the animated icon on the HUD
	if ( GetCommander() )
	{
		CRecipientFilter filter;
		filter.AddRecipient( GetCommander() );
		filter.MakeReliable();
		UserMessageBegin( filter, "ASWPickupWeaponAnimate" );
		WRITE_SHORT( pItem->GetASWStaticData()->m_iID );
		WRITE_FLOAT( vecAmmoPos.x );
		WRITE_FLOAT( vecAmmoPos.y );
		WRITE_FLOAT( vecAmmoPos.z );
		MessageEnd();
	}
}

// moves a weapon in your inventory into a new slot
bool CASW_Marine::MoveInventory( CASW_Weapon* pWeapon, int iDesiredSlot )
{
	if ( !pWeapon || pWeapon->GetOwner() != this || iDesiredSlot < 0 || iDesiredSlot >= WeaponCount() )
		return false;

	const CASW_WeaponInfo *pInfo = pWeapon->GetWeaponInfo();
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL );
	if ( !pInfo || !pItem )
		return false;

	// find slot of the weapon we're moving around
	int iSlot = -1;
	for ( int i = GetStartInventoryEquipSlot(); i <= GetEndInventorySuitUpgradeSlot() ; i++ )
	{
		if ( GetWeapon( i ) == pWeapon )
		{
			iSlot = i;
			break;
		}
	}
	if ( iSlot == -1 )
		return false;
	
	CASW_Ammo *pNewAmmo = dynamic_cast<CASW_Ammo*>( pWeapon );
	if ( iDesiredSlot <= GetEndInventoryEquipSlot() )
	{
		// allow players to put ammo in the top slot because the loadout allows this to happen and it's confusing otherwise
		//if ( pNewAmmo )
		//	return false;

		if ( asw_item_hotbar_hud.GetBool() == false )
		{
			// check the weapon can fit in one of these slots
			bool bExtraItem = pWeapon->GetWeaponInfo() && pWeapon->GetWeaponInfo()->m_bExtra;
			if ( ( bExtraItem && iDesiredSlot != 2 ) ||
				( !bExtraItem && iDesiredSlot == 2 ) )
				return false;
		}
	}
	else if ( iDesiredSlot >= GetStartInventorySuitUpgradeSlot() && iDesiredSlot <= GetEndInventorySuitUpgradeSlot() )
	{
		CASW_Suit_Upgrade *pSuit = dynamic_cast< CASW_Suit_Upgrade* >( pWeapon );
		if ( !pSuit )
			return false;
		
		// check suit upgrade is the right class
		if ( !pItem->IsUsableByMarineClass( this ) )
			return false;
	}
	else
	{
		//check if this is a special ability we are trying to pick up
		if ( pItem->IsSuitAbility() )
			return false;
	}

	// if dragging into a suit slot, check it's the right type
	if ( iDesiredSlot >= GetStartInventorySuitUpgradeSlot() && iDesiredSlot <= GetEndInventorySuitUpgradeSlot() )
	{
		int iSuitSlot = iDesiredSlot - GetStartInventorySuitUpgradeSlot();
		const char *szRequiredKey = GetItemTypeForSuitSlot( (SuitSlotOffset_t) iSuitSlot );
		if ( szRequiredKey )
		{
			if ( pItem->GetASWStaticData() && pItem->GetASWStaticData()->pKVItem )
			{
				KeyValues *pKV = pItem->GetASWStaticData()->pKVItem->FindKey( "item_type", false );
				if ( !pKV || !pKV->FindKey( szRequiredKey, false ) )
					return false;
			}
		}
	}

	bool bCanUseNewWeapon = pItem->IsUsableByMarineClass( this );

	// we're going to let you place unusable items in your hotbar for now, but you still won't be able to select them
	if ( asw_item_hotbar_hud.GetBool() == false )
	{
		// check the marine can use this weapon, if he's moving it from the backpack to the equipped slots
		if ( iDesiredSlot <= GetEndInventoryEquipSlot() && iSlot > GetEndInventoryEquipSlot() )
		{
			if ( !bCanUseNewWeapon )
				return false;
		}
	}

	// if we're moving the active weapon into another slot, then holster it
	bool bMovingActiveWeapon = ( GetActiveWeapon() == pWeapon );
	bool bMovingOffhandItem = ( GetSelectedSuitAbility() == pWeapon ) && IsCastingSuitAbility();
	int iMaxPrimary = 2;
	if ( asw_item_hotbar_hud.GetBool() )
		iMaxPrimary = GetEndInventoryEquipSlot();

	if ( bMovingOffhandItem && iDesiredSlot > iMaxPrimary )
	{
		EndCastSelectedSuitAbility();
	}

	// TODO: if this was the active weapon, then make sure to holster it if we're moving to a slot not in the 3

	// see if there's already a weapon in the slot
	CASW_Weapon *pOtherWeapon = GetASWWeapon( iDesiredSlot );

	// now do the unidentified restriction checks
	if ( !CanMoveWithIdentifyRules( pWeapon, pOtherWeapon, iSlot, iDesiredSlot ) )
		return false;

	bool bOtherWasActiveWeapon = ( pOtherWeapon && GetActiveWeapon() == pOtherWeapon );
	if ( pOtherWeapon )
	{
		CASWScriptCreatedItem *pOtherItem = static_cast<CASWScriptCreatedItem*>( pOtherWeapon->GetAttributeContainer() ? pOtherWeapon->GetAttributeContainer()->GetItem() : NULL );
		if ( pOtherItem && pOtherItem->IsSuitAbility() )
		{
			// if the other weapon that we are swapping with is a special ability, check if it is being swapped into a non-hotbar slot
			if ( iSlot > GetEndInventoryEquipSlot() )
				return false;
		}

		if ( bOtherWasActiveWeapon && ( bCanUseNewWeapon || iSlot > iMaxPrimary ) )
		{
			if ( !pOtherWeapon->Holster( NULL ) )
				return false;
			ClearActiveWeapon();
		}
		bool bCanUseOtherWeapon = pOtherItem && pOtherItem->IsUsableByMarineClass( this );

		// check to see if the other item we are swapping with is ammo and if it's the same type as us
		CASW_Ammo* pOldAmmo = GetASWEquippedAmmo(iDesiredSlot);
		int iCurrentCount = pNewAmmo ? pNewAmmo->GetClipCount() : 0;
		// if it is, see if we can add to the current clip size or not
		if ( HandleAmmoStack( pNewAmmo, pOldAmmo, iSlot, iDesiredSlot ) )
			return true;
		int iCountAfterStack = pNewAmmo ? pNewAmmo->GetClipCount() : 0;
		if ( iCountAfterStack != iCurrentCount )		// if we stacked some ammo, then don't do the swap
			return false;

		pOtherWeapon->CheckRemoveAttributes();
		pWeapon->CheckRemoveAttributes();
		m_hMyWeapons.Set( iSlot, pOtherWeapon );
		pOtherWeapon->CheckProvideAttributes();
		// if we're swapping into the previously active weapon, then bring this weapon up
		if ( bMovingActiveWeapon && bCanUseOtherWeapon )
		{
			Weapon_Switch( pOtherWeapon );
		}
	}
	else
	{
		pWeapon->CheckRemoveAttributes();
		m_hMyWeapons.Set( iSlot, NULL );
	}

	if ( bMovingActiveWeapon && iDesiredSlot > iMaxPrimary )
	{
		if ( !pWeapon->Holster( NULL ) )
			return false;
		ClearActiveWeapon();
	}

	// todo: if moving into the slot previously occupied by the active weapon, then bring this weapon up?

	m_hMyWeapons.Set( iDesiredSlot, pWeapon );

	IGameEvent * event = gameeventmanager->CreateEvent( "item_equip_in_slot" );
	if ( event )
	{
		CASW_Player *pPlayer = GetCommander();
		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", pWeapon->entindex() );
		event->SetString( "classname", pWeapon->GetClassname() );
		event->SetInt( "slot", iDesiredSlot );

		gameeventmanager->FireEvent( event );
	}

	pWeapon->CheckProvideAttributes();
	if ( bOtherWasActiveWeapon && iDesiredSlot <= GetEndInventoryEquipSlot() && bCanUseNewWeapon )
	{
		Weapon_Switch( pWeapon );
	}

	if ( GetActiveWeapon() == NULL )
	{
		SwitchToNextBestWeapon( NULL );
	}

	// update visibility for the new slots
	pWeapon->InitWeaponVisibility();
	if ( pOtherWeapon )
	{
		pOtherWeapon->InitWeaponVisibility();
	}
	
	return true;
}

int CASW_Marine::TakeAmmoPickup( CASW_Ammo* pAmmo, int iDesiredSlot )
{
	if ( !pAmmo || iDesiredSlot < 0 || iDesiredSlot >= WeaponCount() || pAmmo->GetClipCount() <= 0 )
		return 0;

	if ( pAmmo->GetOwner() )	// already carried by someone
		return 0;

	// store this ammo's clip count
	int iClipCount = pAmmo->GetClipCount();

	bool bIsQuestItem = false;
	// always allow quest items to be picked up
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>(pAmmo->GetAttributeContainer()->GetItem());
	if ( pItem && pItem->IsQuestItem() )
	{
		bIsQuestItem = true;
	}

	if ( !bIsQuestItem )
	{
		if ( !ASWGameRules()->MarineCanPickupAmmo( this, pAmmo ) )
			return 0;

		int iGivenClips = GiveAmmo( iClipCount, pAmmo->GetAmmoType() );
		if ( iGivenClips <= 0 )
			return 0;

		CreateAmmoPickupIcon( pAmmo, iGivenClips );
		if ( pItem && GetCommander() )
		{
			CSteamID steamIDForPlayer;
			if ( GetCommander()->GetSteamID( &steamIDForPlayer ) )
			{
				CASW_GameStats.Event_ItemClaimed( steamIDForPlayer, pItem );
			}
		}
		pAmmo->RemoveClips( iGivenClips );
		return iGivenClips;
	}

	// It puts the quest item in the basket
	ASWGameResource()->PickupQuestItem( pAmmo );
	pAmmo->m_OnPickup.FireOutput( this, this );
	UTIL_Remove( pAmmo );
	return 0;
}

void CASW_Marine::CreateAmmoPickupIcon( CASW_Ammo* pAmmo, int iAmount )
{
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pAmmo->GetAttributeContainer()->GetItem() );
	if ( !pItem )
		return;

	if ( !pItem->GetASWStaticData() )
		return;

	const CASW_WeaponInfo *pInfo = pAmmo->GetWeaponInfo();
	if ( !pInfo )
		return;

	Vector vecAmmoPos = pAmmo->WorldSpaceCenter();
	// send a message to the client so we can display the animated icon on the HUD
	if ( GetCommander() )
	{
		CRecipientFilter filter;
		filter.AddRecipient( GetCommander() );
		filter.MakeReliable();
		UserMessageBegin( filter, "ASWPickupAmmoAnimate" );
		WRITE_SHORT( pItem->GetASWStaticData()->m_iID );
		WRITE_SHORT( iAmount );
		WRITE_FLOAT( vecAmmoPos.x );
		WRITE_FLOAT( vecAmmoPos.y );
		WRITE_FLOAT( vecAmmoPos.z );
		MessageEnd();
	}
}

void CASW_Marine::CreateCrystalPickupIcon( CASW_Pickup_Crystal* pCrystal, int iType, int iAmount )
{
	Vector vecCrystalPos = pCrystal->WorldSpaceCenter();
	// send a message to the client so we can display the animated icon on the HUD
	if ( GetCommander() )
	{
		CRecipientFilter filter;
		filter.AddRecipient( GetCommander() );
		filter.MakeReliable();
		UserMessageBegin( filter, "ASWPickupCrystalAnimate" );
		WRITE_SHORT( iType );
		WRITE_SHORT( iAmount );
		WRITE_FLOAT( vecCrystalPos.x );
		WRITE_FLOAT( vecCrystalPos.y );
		WRITE_FLOAT( vecCrystalPos.z );
		MessageEnd();
	}
}

bool CASW_Marine::HandleAmmoStack(CASW_Ammo* pNewAmmo, CASW_Ammo* pOldAmmo, int iNewAmmoIndex, int iOldAmmoIndex )
{
	if ( !pNewAmmo || !pOldAmmo )
		return false;

	if ( asw_ammo_stack_debug.GetBool() )	Msg( "HandleAmmoStack " );
	if ( pNewAmmo && pOldAmmo && pNewAmmo->GetAmmoType() == pOldAmmo->GetAmmoType())
	{		
		// check to see if it is the same ammo type as the new one
		int iMax = pOldAmmo->GetMaxClipCount();
		int iCountHeld = pOldAmmo->GetClipCount();
		int iSpace = iMax - iCountHeld;
		if ( asw_ammo_stack_debug.GetBool() )	Msg( "Ammo matches, we have %d space in the old stack\n", iSpace );
		// we can fit this clip so just add the count to what we have and delete the old one
		int iDiff = MIN( pNewAmmo->GetClipCount(), iSpace );
		if ( asw_ammo_stack_debug.GetBool() )	Msg( " Diff = %d\n", iDiff );

		if ( iDiff > 0 )
		{
			CreateAmmoPickupIcon( pNewAmmo, iDiff );

			pOldAmmo->AddClips( iDiff );
			pNewAmmo->RemoveClips( iDiff );

			if ( asw_ammo_stack_debug.GetBool() )	Msg("  Moved over %d clips from old to new.  old now has %d new now has %d\n", iDiff, pOldAmmo->GetClipCount(), pNewAmmo->GetClipCount() );
			
			// if the new ammo still has ammo in it but we were asked to put it in the same spot as the old ammo, 
			// we want to automatically find a space for the new ammo to go
			if ( pNewAmmo && pNewAmmo->GetClipCount() && iNewAmmoIndex == iOldAmmoIndex )
			{
				if ( asw_ammo_stack_debug.GetBool() )	Msg("   New still has ammo in, so HandleAmmoStack returning false\n" );
				//bFindNewSpot = true;
				return false;
			}
			else
			{
				if ( asw_ammo_stack_debug.GetBool() )	Msg("   New ammo has nothing left, so HandleAmmoStack returning true\n" );
				return true;
			}
		}
	}
	if ( asw_ammo_stack_debug.GetBool() )	Msg( "wrong type\n" );
	return false;
}

bool CASW_Marine::TakeAmmoPickup(CASW_Ammo* pAmmo)
{
	int iCount = 1;
	
	if (!iCount)
		iCount = 1;

	// check to see if we already have this ammo type first
	// if not, check to see if there is an inventory slot to add this ammo to our inventory
	CASW_Ammo* pClip = GetASWEquippedAmmo(0);
	int iEmptySpot = 0;
	int iMax;
	int iCountHeld;
	// start at 3 so we skip over the weapons
	for ( int i=GetStartInventoryEquipSlot() ; i <= GetEndInventoryBeltSlot(); i++ )
	{
		pClip = GetASWEquippedAmmo(i);
		if ( pClip )
		{
			iMax = pClip->GetMaxClipCount();
			iCountHeld = pClip->GetClipCount();
			if ( pClip->GetAmmoType() == pAmmo->GetAmmoType() && iCountHeld < iMax )
			{
				iCount = MIN( iCount, iMax - iCountHeld );	
				pClip->AddClips( iCount );
				pAmmo->Kill();
				
				EmitSound( "BaseCombatCharacter.AmmoPickup" );

				return true;
			}
		}
		else if ( iEmptySpot <= GetEndInventoryEquipSlot() )
		{
			iEmptySpot = i;
		}
	}
	

	if ( iEmptySpot == 0 )
	{
		Msg( "No more room to pick up this ammo!" );
		return false;
	}
	else if ( iEmptySpot > 0 )
	{
		// we didn't find the clip and we have an empty spot, so create a new clip and add
		// it to the player's "inventory"
		pClip = pAmmo;
		Weapon_Equip_In_Index( pClip, iEmptySpot );
		pClip->SetWeaponVisible(false);
		
		// Ammo pickup sound
		EmitSound( "BaseCombatCharacter.AmmoPickup" );

		return true;
	}

	return false;
}

bool CASW_Marine::DropWeapon(int iWeaponIndex, bool bNoSwap)
{
	CASW_Weapon* pWeapon = GetASWWeapon(iWeaponIndex);
	if ( !pWeapon )
		return false;

	if ( asw_item_hotbar_hud.GetBool() )
	{
		if ( GetSelectedSuitAbility() == pWeapon && IsCastingSuitAbility() && DropWeapon(pWeapon, bNoSwap) )
		{
			EndCastSelectedSuitAbility();
			return true;
		}
	}

	return DropWeapon(pWeapon, bNoSwap);
}

bool CASW_Marine::DropWeapon(CASW_Weapon* pWeapon, bool bNoSwap, const Vector *pvecTarget /* = NULL */, const Vector *pVelocity /* = NULL */ )
{
	// dropping the weapon entity itself
	const CASW_WeaponInfo *pInfo = pWeapon->GetWeaponInfo();
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer() ? pWeapon->GetAttributeContainer()->GetItem() : NULL );
	if ( !pInfo || !pItem )
		return false;

	//check if this is a special ability we are trying to pick up
	// this will go away eventually when special ability weapons will not drop in the world
	if ( pItem->IsSuitAbility() )
		return false;

	// if we are using item identification, we can assume that we are not letting players drop
	// their primarily selected weapons.  So if it's not a consumable or ammo, don't let people drop it
	if ( !CanMoveWithIdentifyRules( pWeapon ) )
		return false;

	RemoveWeaponFromScavengedList( pWeapon );

	// set clips in the dropped weapon
	int iAmmoIndex = pWeapon->GetPrimaryAmmoType();
	int bullets_on_player = GetAmmoCount(iAmmoIndex);
	int nMaxClip1 = pWeapon->GetMaxClip1();
	int iClips = ( nMaxClip1 == 0 ? 0 : bullets_on_player / nMaxClip1 );

	if ( GetNumberOfWeaponsUsingAmmo(iAmmoIndex) > 1 )
	{
		// need to leave at least X clips with the marine, since he has a gun using this ammo
		int iMax = GetAmmoDef()->MaxCarry( iAmmoIndex, this );
		int iKeep = MAX(0, (bullets_on_player - iMax));
		iClips = ( nMaxClip1 == 0 ? 0 : iKeep / nMaxClip1 );
	}
	pWeapon->SetPrimaryAmmoCount( iClips * nMaxClip1 );

	// remove ammo from the marine correspondingly
	if (iAmmoIndex != -1)
	{
		int current_bullets = GetAmmoCount(pWeapon->GetPrimaryAmmoType());
		current_bullets -= pWeapon->GetPrimaryAmmoCount();
		if (current_bullets < 0)
			current_bullets = 0;
		SetAmmoCount(current_bullets, pWeapon->GetPrimaryAmmoType());
	}

	// throw the weapon a bit
	QAngle gunAngles;
	VectorAngles( BodyDirection2D(), gunAngles );
	Vector vecForward;
	pWeapon->SetAbsOrigin(GetAbsOrigin()+(vecForward*80));

	// put the pickup in our hand
	int iBIndex = -1;
	int iWeaponBoneIndex = -1;

	/*
	CStudioHdr *hdr = pWeapon->GetModelPtr();
	// If I have a hand, set the weapon position to my hand bone position.
	if ( hdr && hdr->numbones() > 0 )
	{
		// Assume bone zero is the root
		for ( iWeaponBoneIndex = 0; iWeaponBoneIndex < hdr->numbones(); ++iWeaponBoneIndex )
		{
			iBIndex = LookupBone( hdr->pBone( iWeaponBoneIndex )->pszName() );
			// Found one!
			if ( iBIndex != -1 )
			{
				break;
			}
		}

		if ( iBIndex == -1 )
		{
			iBIndex = LookupBone( "ValveBiped.Weapon_bone" );
		}
	}
	else
	{
		iBIndex = LookupBone( "ValveBiped.Weapon_bone" );
	}*/

	if ( iBIndex != -1)  
	{
		Vector origin;
		QAngle angles;
		matrix3x4_t transform;

		// Get the transform for the weapon bonetoworldspace in the NPC
		GetBoneTransform( iBIndex, transform );

		// find offset of root bone from origin in local space
		// Make sure we're detached from hierarchy before doing this!!!
		pWeapon->SetAbsOrigin( Vector( 0, 0, 0 ) );
		pWeapon->SetAbsAngles( QAngle( 0, 0, 0 ) );
		pWeapon->InvalidateBoneCache();
		matrix3x4_t rootLocal;
		pWeapon->GetBoneTransform( iWeaponBoneIndex, rootLocal );

		// invert it
		matrix3x4_t rootInvLocal;
		MatrixInvert( rootLocal, rootInvLocal );

		matrix3x4_t weaponMatrix;
		ConcatTransforms( transform, rootInvLocal, weaponMatrix );
		MatrixAngles( weaponMatrix, angles, origin );
		
		pWeapon->Teleport( &origin, &angles, NULL );
	}
	// Otherwise just set in front of me.
	else 
	{
		Vector vFacingDir = BodyDirection2D();
		vFacingDir = vFacingDir * 10.0; 
		pWeapon->SetAbsOrigin( Weapon_ShootPosition() + vFacingDir );
	}

	AngleVectors( gunAngles, &vecForward, NULL, NULL );
	Vector vecThrow;
	ThrowDirForWeaponStrip( pWeapon, vecForward, &vecThrow );

	// apply the desired velocity, if any
	if (pvecTarget)
	{
		// I've been told to throw it somewhere specific.
		vecThrow = VecCheckToss( this, pWeapon->GetAbsOrigin(), *pvecTarget, 0.2, 1.0, false );
	}
	else
	{
		if ( pVelocity )
		{
			vecThrow = *pVelocity;
			float flLen = vecThrow.Length();
			if (flLen > 400)
			{
				VectorNormalize(vecThrow);
				vecThrow *= 400;
			}
		}
		else
		{
			// Nowhere in particular; just drop it.
			float throwForce = ( IsPlayer() ) ? 400.0f : random->RandomInt( 64, 128 );
			vecThrow = BodyDirection3D() * throwForce;
		}
	}

	pWeapon->Drop( vecThrow );
	pWeapon->MarineDropped(this);
	Weapon_Detach(pWeapon);

	// switch to the next weapon, if any
	if (!bNoSwap)
	{
		if (SwitchToNextBestWeapon(NULL))
		{
			// explicitly tell this client to play the weapon switch anim, since he didn't predict this change
			TE_MarineAnimEventJustCommander(this, PLAYERANIMEVENT_WEAPON_SWITCH);
		}
	}
		
	return true;
}

// this functions exsits to test the new identification system
// we are not letting players drop their primary weapons nor are we letting them 
// put anything into the primary slots that are going to move their primary weapons out of their slots
bool CASW_Marine::CanMoveWithIdentifyRules( CASW_Weapon *pFromWeapon, CASW_Weapon *pToWeapon /*= NULL*/, int iFromSlot /*= -1*/, int iToSlot /*= -1*/ )
{
	// if we're not using the item identification system, go about things as normal
	if ( asw_use_item_identification.GetBool() == false )
		return true;

	if ( !pFromWeapon )
		return false;

	const CASW_WeaponInfo *pFromInfo = pFromWeapon->GetWeaponInfo();
	CASWScriptCreatedItem *pFromItem = static_cast<CASWScriptCreatedItem*>( pFromWeapon->GetAttributeContainer() ? pFromWeapon->GetAttributeContainer()->GetItem() : NULL );
	if ( !pFromInfo || !pFromItem )
		return false;

	// this prevents us from dropping our weapon
	if ( iFromSlot <= GetEndInventoryEquipSlot() )
	{
		// first check if the item is a weapon that is identified, not a consumable or ammo, and is in an equip slot
		// if so, keep it from being dropped
		if ( iToSlot == -1 && pFromWeapon->IsIdentified() && !pFromItem->IsAmmo() && !pFromItem->IsQuestItem() && !pFromInfo->m_bIsConsumable )
			return false;

		// don't allow any identified items (current weapon, ammo and consumables) into the belt slots
		if ( iToSlot > GetEndInventoryEquipSlot() && pFromWeapon->IsIdentified() )
			return false;
	}

	if ( iToSlot >= 0 && iToSlot <= GetEndInventoryEquipSlot() )
	{
		// if we're trying to place an unidentified item or ammo in the equip slots, disallow it
		if ( !pFromWeapon->IsIdentified() || pFromItem->IsAmmo() )
			return false;

		// if we're trying to put a suit upgrade item into an equip slot, disallow it
		if ( pFromItem->IsSuitUpgrade() )
			return false;
	}

	// don't allow suit upgrade to drop at all or move from their current position if they are identified
	// assume that suit upgrades were placed int he slot in the loadout screen so nothing can exist 
	// in those slots that aren't supposed to be there
	if ( iToSlot == -1 && iFromSlot >= GetStartInventorySuitUpgradeSlot() && iFromSlot <= GetEndInventorySuitUpgradeSlot() )
		return false;

	// also don't allow putting anything in the suit slots that isn't identified
	if ( iToSlot >= GetStartInventorySuitUpgradeSlot() && iToSlot <= GetEndInventorySuitUpgradeSlot() )
	{
		if ( !pFromWeapon->IsIdentified() || !pFromItem->IsSuitUpgrade() )
			return false;
	}

	// OTHER WEAPON CHECKS
	if ( pToWeapon )
	{
		const CASW_WeaponInfo *pToInfo = pToWeapon->GetWeaponInfo();
		CASWScriptCreatedItem *pToItem = static_cast<CASWScriptCreatedItem*>( pToWeapon->GetAttributeContainer() ? pToWeapon->GetAttributeContainer()->GetItem() : NULL );
		if ( !pToInfo || !pToItem )
			return false;

		if ( iFromSlot <= GetEndInventoryEquipSlot() )
		{		
			if ( !pToWeapon->IsIdentified() )
				return false;
		}

		// now do the same thing we did with the primary weapons, but as if something is trying to swap with it
		if ( iFromSlot > GetEndInventoryEquipSlot() && iToSlot <= GetEndInventoryEquipSlot() )
		{
			if ( pToWeapon->IsIdentified() && !pToItem->IsAmmo() && !pToInfo->m_bIsConsumable )
				return false;
		}

		if ( iToSlot >= GetStartInventorySuitUpgradeSlot() && iToSlot <= GetEndInventorySuitUpgradeSlot() )
		{
			if ( pToWeapon->IsIdentified() )
				return false;
		}
	}

	return true;
}

void CASW_Marine::Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget /* = NULL */, const Vector *pVelocity /* = NULL */ )
{
	CASW_Weapon* pASWWeapon = dynamic_cast<CASW_Weapon*>(pWeapon);
	if (!pASWWeapon)
		return;

	DropWeapon(pASWWeapon, false, pvecTarget, pVelocity);
}

// healing
void CASW_Marine::AddSlowHeal( int iHealAmount, float flHealRateScale, CASW_Marine *pMedic )
{
	if ( GetHealth() <= 0 )
		return;

	if ( asw_marine_death_parasite.GetBool() && IsInfested() ) 
	{
		// during the infestation incap sequence, we cannot be healed.
		return;
	}

	if (iHealAmount > 0)
	{
		m_flHealRateScale = flHealRateScale;
		if (!m_bSlowHeal)
		{
			m_bSlowHeal = true;
			m_fNextSlowHealTick = gpGlobals->curtime +  ( ASW_MARINE_HEALTICK_RATE * ( 1.0f / m_flHealRateScale ) );
		}
		m_iSlowHealAmount += iHealAmount;

		// subtract FF from the amount healed, before storing it in the medic's healing stats
		int iMedicMedalHealed = iHealAmount;
		// don't give credit for healing more than the marine's max health
		if (GetHealth() + iHealAmount > GetMaxHealth())
		{
			iMedicMedalHealed = GetMaxHealth() - GetHealth();
			//Msg("  healing more than we have health for, so cutting down to %d\n", iMedicMedalHealed);
		}

		//Msg("healing marine for %d, ff damage is %f\n", iMedicMedalHealed, m_fFriendlyFireDamage);
		if (m_fFriendlyFireDamage > 0)
		{
			iMedicMedalHealed -= m_fFriendlyFireDamage;

			m_fFriendlyFireDamage -= iHealAmount;
			if (m_fFriendlyFireDamage < 0)
				m_fFriendlyFireDamage = 0;
				
			//Msg(" So new medic medal healed is %d and new m_fFriendlyFireDamage is %f\n", iMedicMedalHealed, m_fFriendlyFireDamage);
		}
		if (iMedicMedalHealed > 0 && pMedic && pMedic != this && pMedic->GetMarineResource())
		{
			pMedic->GetMarineResource()->m_iMedicHealing += iMedicMedalHealed;

			if ( pMedic->GetMarineProfile() && pMedic->GetMarineProfile()->GetMarineClass() == MARINE_CLASS_MEDIC )
			{
				float flXPAwarded = static_cast<float>( iMedicMedalHealed ) * asw_xp_medic_heal_value.GetFloat();
				pMedic->IncrementXP( flXPAwarded );

				if ( asw_xp_debug.GetBool() )
				{
					DevMsg( "XP: %.1f for heal\n", flXPAwarded );
				}
			}
		}

		// healing puts out fires
		if (IsOnFire())
		{
			Extinguish();
			/*
			CEntityFlame *pFireChild = dynamic_cast<CEntityFlame *>( GetEffectEntity() );
			if ( pFireChild )
			{
				SetEffectEntity( NULL );
				UTIL_Remove( pFireChild );				
				Extinguish();
			}
			*/
		}

		// count heal for stats
		if (GetMarineResource())
		{
			GetMarineResource()->m_iHealCount++;
		}
	}
}	

#define HEALTH_PANEL_MATERIAL		"vgui/class_icons/medic"
#define HEALTH_PANEL_WRITEZ		"engine/writez"

//-----------------------------------------------------------------------------
// THIS CODE LIFTED RIGHT OUT OF TF2, to defer the pain of making vgui-on-an-entity
// code available to all CBaseAnimating.
//-----------------------------------------------------------------------------
void CASW_Marine::SpawnHealthDisplayPanel()
{
	// FIXME: Deal with dynamically resizing control panels?

	// If we're attached to an entity, spawn control panels on it instead of use
	CBaseEntity *pEntityToSpawnOn = this;
	/*
	char *pOrgLL = "controlpanel0_ll";
	char *pOrgUR = "controlpanel0_ur";

	Assert( pEntityToSpawnOn );

	// Lookup the attachment point...
	int nLLAttachmentIndex = pEntityToSpawnOn->LookupAttachment(pOrgLL);

	if (nLLAttachmentIndex <= 0)
	{
		return;
	}

	int nURAttachmentIndex = pEntityToSpawnOn->LookupAttachment(pOrgUR);
	if (nURAttachmentIndex <= 0)
	{
		return;
	}
	*/
	const char *pScreenName = "marine_inforing_panel";//"marine_inforing_panel";
	const char *pScreenClassname = "vgui_screen";
/*
	int nLLAttachmentIndex = 0;
	int nURAttachmentIndex = 0;

	// Compute the screen size from the attachment points...
	matrix3x4_t	panelToWorld;
	pEntityToSpawnOn->GetAttachment( nLLAttachmentIndex, panelToWorld );
	//matrix = m_Attachments[number-1].m_AttachmentToWorld;

	matrix3x4_t	worldToPanel;
	MatrixInvert( panelToWorld, worldToPanel );

	// Now get the lower right position + transform into panel space
	Vector lr, lrlocal;
	pEntityToSpawnOn->GetAttachment( nURAttachmentIndex, panelToWorld );
	MatrixGetColumn( panelToWorld, 3, lr );
	VectorTransform( lr, worldToPanel, lrlocal );

	float flWidth = lrlocal.x;
	float flHeight = lrlocal.y;
*/
	float flWidth = 256.0f;
	float flHeight = 256.0f;

	CVGuiScreen *pScreen = CreateVGuiScreen( pScreenClassname, pScreenName, pEntityToSpawnOn, this, 0 );
	pScreen->SetActualSize( flWidth, flHeight );
	pScreen->SetActive( true );
	pScreen->SetOverlayMaterial( HEALTH_PANEL_WRITEZ );
	pScreen->MakeVisibleOnlyToTeammates( false );
	pScreen->SetTransparency( false );
	pScreen->SetAbsOrigin( Vector( GetAbsOrigin().x - (flWidth/2), GetAbsOrigin().y - (flHeight/2), GetAbsOrigin().z ) );
	//QAngle vecScreenAngs = GetAbsAngles();
	//vecScreenAngs.z += 90.0f;
	//pScreen->SetAbsAngles( QAngle( 0, 0, 0 ) );

	m_hHealthPanel.Set( pScreen );

	CVGuiScreen *pHealthPanel = m_hHealthPanel.Get();
	if ( pHealthPanel )
	{
		pHealthPanel->Activate();
	}

	//m_bDisplayEnabled = true;
	//m_iNumDisplayContacts = 0;
	
	//m_flNextDisplayUpdateTime = gpGlobals->curtime - 1.0f;
}

//-----------------------------------------------------------------------------
void CASW_Marine::DestroyHealthDisplayPanel()
{
	Assert( m_hHealthPanel != NULL );
	m_hHealthPanel->SUB_Remove();
	//m_bDisplayEnabled = false;
}

// using entities over time
bool CASW_Marine::StartUsing(CBaseEntity* pEntity)
{	
	if ( GetHealth() <= 0 )
		return false;

	IASW_Server_Usable_Entity* pUsable = dynamic_cast<IASW_Server_Usable_Entity*>(pEntity);
	if (pUsable)
	{
		if ( !pUsable->IsUsable( this ) )
			return false;

		if ( !pUsable->RequirementsMet( this ) )
			return false;
		
		// if the marine is using something currently, have him stop using it
		IASW_Server_Usable_Entity* pCurUsing = dynamic_cast<IASW_Server_Usable_Entity*>( m_hUsingEntity.Get() );
		if (pCurUsing)
		{		
			pCurUsing->MarineStoppedUsing(this);
			m_hUsingEntity = NULL;
		}

		pUsable->MarineStartedUsing( this );
		m_hUsingEntity = pEntity;
		return true;
	}
	else
	{
		AssertMsg1( false, "CASW_Marine::StartUsing called on a %s which isn't a usable entity\n", 
			pEntity ? pEntity->GetClassname() : "null pointer" );
	}
	return false;
}

void CASW_Marine::StopUsing()
{	
	if ( !m_hUsingEntity )
		return;

	IASW_Server_Usable_Entity* pUsable = dynamic_cast<IASW_Server_Usable_Entity*>(m_hUsingEntity.Get());
	if (pUsable)
	{		
		pUsable->MarineStoppedUsing(this);
	}

	m_hUsingEntity = NULL;
}

void CASW_Marine::BecomeInfested(CASW_Alien* pAlien)
{
	if (!GetMarineResource())
		return;

	m_fInfestedTime = 20;
	GetMarineSpeech()->ForceChatter(CHATTER_INFESTED, ASW_CHATTER_TIMER_TEAM);
	GetMarineResource()->SetInfested(true);
	if (m_fNextSlowHurtTick < gpGlobals->curtime)
	{
		m_fNextSlowHurtTick = gpGlobals->curtime + ASW_MARINE_HEALTICK_RATE;
	}
	// do some damage to us immediately
	float DamagePerTick = ASWGameRules()->TotalInfestDamage() / 20.0f;
	if (asw_debug_marine_damage.GetBool())
		Msg("%f: Infest DamagePerTick %f (infest time left = %f)\n", gpGlobals->curtime, DamagePerTick, m_fInfestedTime);
	CTakeDamageInfo info(NULL, NULL, Vector(0,0,0), GetAbsOrigin(), DamagePerTick,
		DMG_INFEST);
	TakeDamage(info);
	m_bPlayedCureScream = false;
}

// This differs from BecomeInfested above because that is old functionality for
// parasites as an enemy that makes a marine sick and damages him over time.
// This is for parasites as a mechanism for recoverable incapacitation.
void CASW_Marine::StartInfestationIncap()
{
	if (!GetMarineResource())
		return;

	StopUsing();
	
	// halt any currently selected ability (eg, waiting to be cast)
	if ( IsCastingSuitAbility() )
	{
		EndCastSelectedSuitAbility();
	}

	// quash any outstanding buffs
	for ( int slot = 0 ; slot < GetAbilitySlots(); ++slot )
	{
		int iAbilitySlot = slot + GetStartAbilitySlot();

		// check we have a suit ability in that slot
		CASW_Weapon_Ability* pAbility = assert_cast<CASW_Weapon_Ability*>( GetWeapon( iAbilitySlot ) );
		if ( pAbility )
		{
			pAbility->HaltPersistentActivity();
		}
	}
	BuffManager()->RemoveAllBuffs();

	GetMarineSpeech()->ForceChatter(CHATTER_INFESTED, ASW_CHATTER_TIMER_TEAM);
	GetMarineResource()->SetInfested(true);
	m_flDevourStartTime = gpGlobals->curtime;
	m_flDevourEndTime = gpGlobals->curtime+asw_marine_death_parasite.GetFloat();


	// check if our mission is over (from all the marines dying)
	if (ASWGameRules() && ASWGameRules()->GetMissionManager())
		ASWGameRules()->GetMissionManager()->MarineKOed(this);
}

// This makes the starbursty effect when a marine is cured
// it's super perfy!
void MakeCircularZaps( const Vector &origin, const Vector &normal, float fRadius = 80 )
{
	Assert( fabs( 1 - normal.Length() ) < 0.00001f );

#pragma region static data
	// static const fltx4 vRadius = { 80, 80, 80, 80  } ;
	// sixteen points around a circle
	ALIGN16 static const float vPointXs[] = 
	{
		1.000000, 0.923880, 0.707107, 0.382683,
		0.000000, -0.382683, -0.707107, -0.923880,
		-1.000000, -0.923880, -0.707107, -0.382683,
		-0.000000, 0.382683, 0.707107, 0.923880
	};
	// sixteen points around a circle
	ALIGN16 static const float vPointYs[] = 
	{
		0.000000, 0.382683, 0.707107, 0.923880,
		1.000000, 0.923880, 0.707107, 0.382683,
		0.000000, -0.382683, -0.707107, -0.923880,
		-1.000000, -0.923880, -0.707107, -0.382683
	};
	ALIGN16 static const float vZero[4] = { 0,0,0,0 };

	FourVectors vPoints[4] =
	{
		FourVectors( vPointXs      ,
					 vPointYs      ,
					 vZero   ),
		FourVectors( vPointXs + 4  ,
					 vPointYs + 4  ,
					 vZero   ),
		FourVectors( vPointXs + 8  ,
					 vPointYs + 8  ,
					 vZero   ),
		FourVectors( vPointXs + 12 ,
					 vPointYs + 12 ,
					 vZero   )
	};
#pragma endregion

	FourVectors mOrigin( origin, origin, origin, origin );
	
	// because the normal is, well, normal, we can determine if it is
	// equal to 0,0,1 by just comparing z
	if ( normal.z != 1 )
	{
		// construct a matrix to rotate the circle of points into the correct plane
		VMatrix mRot = SetupMatrixAxisToAxisRot( Vector( 0,0,1 ), normal );

		// rotate all the points
		vPoints[0].RotateBy( mRot.As3x4() );
		vPoints[1].RotateBy( mRot.As3x4() );
		vPoints[2].RotateBy( mRot.As3x4() );
		vPoints[3].RotateBy( mRot.As3x4() );
	}
	// hopefully the compiler will write back fRadius to the memory long
	// enough before this to avoid LHS
	fltx4 vRadius = ReplicateX4( fRadius );

	vPoints[0] *= vRadius;
	vPoints[1] *= vRadius;
	vPoints[2] *= vRadius;
	vPoints[3] *= vRadius;
	
	vPoints[0] += mOrigin;
	vPoints[1] += mOrigin;
	vPoints[2] += mOrigin;
	vPoints[3] += mOrigin;


	CBaseEntity *pPreviouslySuppressedEntity = (CBaseEntity*) te->GetSuppressHost(); // 
	te->SetSuppressHost( NULL );
	for ( int i = 0 ; i < 4 ; ++i )
	{
		// swizzle out the vectors and draw the effect
		VectorAligned dest[4];
		vPoints[i].StoreAlignedContigVectorASIMD(dest);
		
		for ( int j = 0 ; j < 4 ; ++j )
		{
			DispatchParticleEffect( "tracer_electricity", origin, dest[j], vec3_angle );
		}
		
	}
	te->SetSuppressHost( pPreviouslySuppressedEntity );
	
}

void CASW_Marine::OnStopInfestationIncap( CASW_Marine *pHealer )
{
	if ( pHealer->GetMarineResource() && ASWGameResource() )
	{
		ASWGameResource()->SetInfestationCuresLeft( ASWGameResource()->GetInfestationCuresLeft() - 1 );
		pHealer->GetMarineResource()->m_iCuredInfestation++;		
		m_hDisinfestor = NULL;

		// show number of cures left on everyone's HUD
		CReliableBroadcastRecipientFilter filter;
		UserMessageBegin( filter, "ShowIncapCures" );

		MessageEnd();
	}

	float flRadius = asw_marine_death_rescue_knockback_radius.GetFloat();

	// knock back nearby aliens and create an impressive particle effect
	// from jump jet code:
	CEffectData data;

	data.m_nHitBox = GetParticleSystemIndex( "jumpjet_impact" );
	data.m_vOrigin = this->GetAbsOrigin();
	data.m_vStart = Vector( flRadius, 0, 0 );
	data.m_vAngles = this->GetAbsAngles();
#ifdef CLIENT_DLL
	data.m_hEntity = NULL;
#else
	data.m_nEntIndex = 0;
#endif

	CBroadcastRecipientFilter filter;
	DispatchEffect( filter, 0.0f, "ParticleEffect", data );
	this->EmitSound( filter, this->entindex(), "ASW_JumpJet.Impact" );
#ifdef GAME_DLL
	// scorch the ground
	trace_t           tr;
	UTIL_TraceLine ( this->GetAbsOrigin(), this->GetAbsOrigin() + Vector( 0, 0, -80 ), MASK_SHOT, 
		this, COLLISION_GROUP_NONE, &tr);
	if ((tr.m_pEnt != GetWorldEntity()) || (tr.hitbox != 0))
	{
		// non-world needs smaller decals
		if( tr.m_pEnt && !tr.m_pEnt->IsNPC() )
		{
			UTIL_DecalTrace( &tr, "SmallScorch" );
		}
	}
	else
	{
		UTIL_DecalTrace( &tr, "Scorch" );
	}

	UTIL_ASW_ScreenShake( this->GetAbsOrigin(), 25.0, 150.0, 1.0, 750, SHAKE_START );

	// ASWGameRules()->RadiusDamage( CTakeDamageInfo( this, this, iBaseDamage, DMG_CLUB ), this->GetAbsOrigin(), flRadius * 0.5f, CLASS_NONE, NULL, true );
	ASWGameRules()->StumbleAliensInRadius( this, this->GetAbsOrigin(), flRadius );
	// make zaps in a circle around me to accompany the knockback and make it look
	// like a Frankenstein-style resurrection
	MakeCircularZaps( GetAbsOrigin(), tr.plane.normal );
#endif

}


void CASW_Marine::CureInfestation(CASW_Marine *pHealer, float fCureFraction)
{
	if (!GetMarineResource())
		return;

	if (m_fInfestedTime != 0)
	{
		m_fInfestedTime = m_fInfestedTime * fCureFraction;
		if (pHealer)
			m_hInfestationCurer = pHealer;	

		if (m_fInfestedTime < 0)
			m_fInfestedTime = 0;
	}
	//m_fInfestedTime = 0;
	//GetMarineResource()->SetInfested(false);
}

// if we died from infestation, then gib
bool CASW_Marine::ShouldGib( const CTakeDamageInfo &info )
{
	if (info.GetDamageType() & DMG_INFEST)
		return true;

	return BaseClass::ShouldGib(info);
}

// if we gibbed from infestation damage, spawn some parasites, unless we're actually using infestation as an incap mechanic.
bool  CASW_Marine::Event_Gibbed( const CTakeDamageInfo &info )
{
	if ( (info.GetDamageType() & DMG_INFEST) && !asw_marine_death_parasite.GetBool() )
	{
		if (asw_debug_marine_damage.GetBool())
			Msg("marine infest gibbed at loc %f, %f, %f\n", GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z);
		if (asw_debug_marine_damage.GetBool())
			NDebugOverlay::EntityBounds(this, 255,0,0, 255, 15.0f);
		int iNumParasites = 3 + random->RandomInt(0,2);
		Vector vecSpawnPos[5];
		QAngle angParasiteFacing[5];
		float fJumpDistance[5];
		// for some reason if we calculate these inside the loop, the random numbers all come out the same.  Worrying.
		angParasiteFacing[0] = GetAbsAngles(); angParasiteFacing[0].y = random->RandomInt(0,360);
		angParasiteFacing[1] = GetAbsAngles(); angParasiteFacing[1].y = random->RandomInt(0,360);
		angParasiteFacing[2] = GetAbsAngles(); angParasiteFacing[2].y = random->RandomInt(0,360);
		angParasiteFacing[3] = GetAbsAngles(); angParasiteFacing[3].y = random->RandomInt(0,360);
		angParasiteFacing[4] = GetAbsAngles(); angParasiteFacing[4].y = random->RandomInt(0,360);
		fJumpDistance[0] = random->RandomInt(30,70);
		fJumpDistance[1] = random->RandomInt(30,70);
		fJumpDistance[2] = random->RandomInt(30,70);
		fJumpDistance[3] = random->RandomInt(30,70);
		fJumpDistance[4] = random->RandomInt(30,70);
		for (int i=0;i<iNumParasites;i++)
		{
			bool bBlocked = true;			
			int k = 0;
			vecSpawnPos[i] = vec3_origin;
			while (bBlocked && k<10)
			{
				vecSpawnPos[i] = GetAbsOrigin();
				vecSpawnPos[i].z += random->RandomInt(25,45);
				if (k > 0)
				{
					vecSpawnPos[i].x += random->RandomInt(-15, 15);
					vecSpawnPos[i].y += random->RandomInt(-15, 15);
				}
				
								
				// check if there's room at this position
				trace_t tr;
				UTIL_TraceHull( vecSpawnPos[i], vecSpawnPos[i]+Vector(0,0,1), 
					NAI_Hull::Mins(HULL_TINY),NAI_Hull::Maxs(HULL_TINY),
					MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );	
				if (asw_debug_marine_damage.GetBool())
					NDebugOverlay::Box(vecSpawnPos[i], NAI_Hull::Mins(HULL_TINY),NAI_Hull::Maxs(HULL_TINY), 255,255,0,255,15.0f);
				if ( tr.fraction == 1.0 )
				{
					bBlocked = false;
				}

				k++;				
			}

			if (bBlocked)
				continue;	// couldn't find room for parasites

			if (asw_debug_marine_damage.GetBool())
				Msg("Found an unblocked pos for this entity, trying to spawn it there %f, %f, %f\n", vecSpawnPos[i].x, 
					vecSpawnPos[i].y, vecSpawnPos[i].z);

			CASW_Parasite* pParasite = dynamic_cast<CASW_Parasite*>(CreateNoSpawn("asw_parasite",
				vecSpawnPos[i], angParasiteFacing[i], this));

			if (pParasite)
			{
				pParasite->Spawn();
				pParasite->AddSolidFlags( FSOLID_NOT_SOLID );
				pParasite->SetSleepState(AISS_WAITING_FOR_INPUT);
				pParasite->SetJumpFromEgg(true, fJumpDistance[i]);
				pParasite->Wake();
			}
		}
	}
	//DispatchParticleEffect( "sprayblood", PATTACH_ABSORIGIN_FOLLOW, this );
	QAngle	vecAngles;
	VectorAngles( -info.GetDamageForce(), vecAngles );
	DispatchParticleEffect( "smallsplatBRIGHT", GetAbsOrigin()+Vector(0,0,60), vecAngles );
	/*
	Vector vecDir = RandomVector(-1, 1);
	UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,60)+vecDir*20, vecDir, BloodColor(), 5 );
	vecDir = RandomVector(-1, 1);
	UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,40)+vecDir*20, vecDir, BloodColor(), 5 );
	vecDir = RandomVector(-1, 1);
	UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,20)+vecDir*20, vecDir, BloodColor(), 5 );
	*/
	return BaseClass::Event_Gibbed(info);	
}

float CASW_Marine::GetIdealSpeed() const
{
	return m_fCachedIdealSpeed;	
}

CRagdollProp* CASW_Marine::GetRagdollProp()
{
	return dynamic_cast<CRagdollProp*>(m_hKnockedOutRagdoll.Get());
}

void CASW_Marine::Event_Killed( const CTakeDamageInfo &info )
{
	if ( ASWGameRules() && ASWGameRules()->GetMissionManager() )
	{
		ASWGameRules()->GetMissionManager()->MarineKilled(this);
	}

	CASW_GameStats.Event_MarineKilled( this, info, false );

	StopUsing();

	// store off our death position
	GetMarineResource()->m_vecDeathPosition = GetAbsOrigin();
	GetMarineResource()->m_fDeathTime = gpGlobals->curtime;

	GetMarineResource()->SetFiring(0);

	
	// drop all of our equipment
	// Calculate death force
	Vector forceVector = CalcDeathForceVector( info );
	float flMagnitude = forceVector.Length();
	if ( flMagnitude > 20000 )
	{
		forceVector *= 20000 / flMagnitude;
	}

	for ( int i = GetStartInventoryBeltSlot(); i <= GetEndInventoryBeltSlot(); i++ )
	{
		CBaseCombatWeapon *pDroppedWeapon = GetWeapon(i);
		if ( pDroppedWeapon )
		{
			// Drop quest items
			if ( dynamic_cast<CASW_Ammo_Quest_Item*>( pDroppedWeapon ) )
			{
				// Drop any weapon that I own
				if ( VPhysicsGetObject() )
				{
					Vector weaponForce = forceVector * VPhysicsGetObject()->GetInvMass();
					Weapon_Drop( pDroppedWeapon, NULL, &weaponForce );
				}
				else
				{
					Weapon_Drop( pDroppedWeapon, NULL, &forceVector );
				}
			}
		}
	}

	// see if any other marines are nearby to shout out about us
	if ( ASWGameResource() )
	{
		CASW_Game_Resource *pGameResource = ASWGameResource();
		if (pGameResource)
		{
			if ( asw_realistic_death_chatter.GetBool() )
			{
				int iNumNearby = 0;
				for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					CASW_Marine *pOtherMarine = pMR ? pMR->GetMarineEntity() : NULL;
					if (pOtherMarine && pOtherMarine != this 
						&& pOtherMarine->GetHealth() > 0
						&& GetAbsOrigin().DistTo(pOtherMarine->GetAbsOrigin()) < 800)
						iNumNearby++;
				}
				if (iNumNearby > 0)
				{
					int iChosen = random->RandomInt(1, iNumNearby);
					for (int i=0;i<pGameResource->GetMaxMarineResources() && iChosen > 0;i++)
					{
						CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
						CASW_Marine *pOtherMarine = pMR ? pMR->GetMarineEntity() : NULL;
						if (pOtherMarine && pOtherMarine != this 
							&& pOtherMarine->GetHealth() > 0
							&& GetAbsOrigin().DistTo(pOtherMarine->GetAbsOrigin()) < 800)
						{
							iChosen--;
							if (iChosen <= 0)
							{
								if (asw_debug_marine_chatter.GetBool())
									Msg("making marine CHATTER_MARINE_DOWN %s\n", pOtherMarine->GetMarineProfile()->GetShortName());
								pOtherMarine->GetMarineSpeech()->QueueChatter(CHATTER_MARINE_DOWN, gpGlobals->curtime+0.5f, gpGlobals->curtime+1.50f);
							}
						}
					}
				}
			}
			else
			{
				// pick one marine for each player to shout about the marine death
				for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
				{
					CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));
					if ( !pOtherPlayer)
						continue;

					Vector vecPlayerPos = vec3_origin;
					if ( pOtherPlayer->GetMarine() )
					{
						vecPlayerPos = pOtherPlayer->GetMarine()->GetAbsOrigin();
					}

					// tell all other marines to shout about this death
					CASW_Marine *pChosenMarine = NULL;

					// count how many marines this player has
					int iNumMarines = 0;
					for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
					{
						CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
						CASW_Marine *pOtherMarine = pMR ? pMR->GetMarineEntity() : NULL;
						if (pOtherMarine && pOtherMarine != this 
							&& pOtherMarine->GetHealth() > 0
							&& ( vecPlayerPos == vec3_origin || pOtherMarine->GetAbsOrigin().DistTo( vecPlayerPos ) < 800 ) )
						{
							iNumMarines++;
						}
					}

					// now choose one to play the sound
					int iChosen = random->RandomInt(1, iNumMarines);
					for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
					{
						CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
						CASW_Marine *pOtherMarine = pMR ? pMR->GetMarineEntity() : NULL;
						if (pOtherMarine && pOtherMarine != this 
							&& pOtherMarine->GetHealth() > 0
							&& ( vecPlayerPos == vec3_origin || pOtherMarine->GetAbsOrigin().DistTo( vecPlayerPos ) < 800 ) )
						{
							iChosen--;
							if ( iChosen <= 0 )
							{
								pChosenMarine = pOtherMarine;
								break;
							}						
						}
					}

					if ( pChosenMarine )
					{
						// do private full volume chatter
						pChosenMarine->GetMarineSpeech()->QueueChatter(CHATTER_MARINE_DOWN, gpGlobals->curtime+0.5f, gpGlobals->curtime+1.50f, pOtherPlayer);
					}
				}
			}
		}
	}	

	if ( asw_persistent_marines.GetBool() && ASWInventoryManager() && GetMarineResource() )
	{
		ASWInventoryManager()->UpdateSteamLoadout( GetMarineResource() );
	}

	BaseClass::Event_Killed(info);

	if (asw_debug_marine_chatter.GetBool())
		Msg("making marine CHATTER_DIE %s\n", GetMarineProfile()->GetShortName());
	GetMarineSpeech()->ForceChatter(CHATTER_DIE, ASW_CHATTER_TIMER_NONE);

	CASW_Player *pCommander = GetCommander();

	if ( IsInhabited() && pCommander )
	{
		// play death beep to the person controlling this marine
		pCommander->EmitPrivateSound( "Marine.DeathBeep" );
	}

	// check if this mission has a tech req
	if ( ASWGameRules() && ASWGameRules()->m_bMissionRequiresTech )
	{
		CASW_Game_Resource *pGameResource = ASWGameResource();
		if ( pGameResource )
		{
			// count number of live techs
			bool bTech = false;
			for ( int i=0;i<pGameResource->GetMaxMarineResources();i++ )
			{
				CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
				if ( pMR && pMR->GetHealthPercent() > 0 && pMR->GetProfile() && pMR->GetProfile()->CanHack() )
				{
					bTech = true;
					break;
				}
			}
			if ( !bTech )
			{
				// tell all clients that it's time to restart
				CReliableBroadcastRecipientFilter users;
				users.MakeReliable();
				UserMessageBegin( users, "ASWTechFailure" );
				MessageEnd();
			}
		}
	}

	CASW_Marine *pOtherMarine = NULL;

	// print a message if marine was killed by another marine
	if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE )
	{
		pOtherMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
		if (pOtherMarine && GetMarineProfile() && pOtherMarine->GetMarineProfile())
		{
			if (pOtherMarine == this)
			{
				if (GetMarineProfile()->IsFemale())
					UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_suicide_female", GetMarineProfile()->GetShortName());
				else
					UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_suicide_male", GetMarineProfile()->GetShortName());
			}
			else
			{
				UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_team_killed", GetMarineProfile()->GetShortName(),
					pOtherMarine->GetMarineProfile()->GetShortName());
			}
		}
	}

	m_bSlowHeal = false;	// no healing if we're dead!

	BuffManager()->OnOuterEvent_Killed( info );

	// Fire a game event so instructor messages can close
	IGameEvent * event = gameeventmanager->CreateEvent( "player_death" );
	if ( event )
	{
		if ( pOtherMarine )
		{
			event->SetInt("killer", ( pOtherMarine->GetCommander() ? pOtherMarine->GetCommander()->GetUserID() : 0 ) );
		}

		event->SetInt("victim", ( pCommander ? pCommander->GetUserID() : 0 ) );
		event->SetInt("priority", 7 );	// HLTV event priority, not transmitted

		gameeventmanager->FireEvent( event );
	}
}

void CASW_Marine::AimGun()
{
	BaseClass::AimGun();

	if (!IsInhabited())
	{
		m_fAIPitch = GetPoseParameter( "aim_pitch" );
	}	
}

void CASW_Marine::DoEmote(int iEmote)
{
	if (GetFlags() & FL_FROZEN || !GetMarineSpeech())	// don't allow this if the marine is frozen
		return;

	switch (iEmote)
	{
		case 0:
		{
			GetMarineSpeech()->Chatter(CHATTER_MEDIC);
			bEmoteMedic = true;
			break;
		}
		case 1:
		{
			GetMarineSpeech()->Chatter(CHATTER_NEED_AMMO);
			bEmoteAmmo = true;
			break;
		}
		case 2:
		{
			bEmoteSmile = true;
			break;
		}
		case 3:
		{
			GetMarineSpeech()->Chatter(CHATTER_HOLD_POSITION);
			DoAnimationEvent(PLAYERANIMEVENT_HALT);
			bEmoteStop = true;
			break;
		}
		case 4:
		{
			GetMarineSpeech()->Chatter(CHATTER_FOLLOW_ME);
			DoAnimationEvent(PLAYERANIMEVENT_GO);
			bEmoteGo = true;
			break;
		}
		case 5:
		{
			GetMarineSpeech()->Chatter(CHATTER_WATCH_OUT);
			bEmoteExclaim = true;
			break;
		}
		case 7:
		{
			GetMarineSpeech()->Chatter(CHATTER_QUESTION);
			bEmoteQuestion = true;
			break;
		}
		default:
		{
			bEmoteAnimeSmile = true;
			break;
		}
	}
}

bool CASW_Marine::IsPlayerAlly( CBasePlayer *pPlayer )
{
	return true;
}

IASW_Vehicle* CASW_Marine::GetASWVehicle()
{
	//IASW_Vehicle* pEnt = m_hASWVehicle.Get();
	//return dynamic_cast<IASW_Vehicle*>(pEnt);
	return dynamic_cast<IASW_Vehicle*>(m_hASWVehicle.Get());
}

// make the marine start driving a particular vehicle
void CASW_Marine::StartDriving(IASW_Vehicle* pVehicle)
{
	if (!pVehicle || IsDriving() || IsInVehicle() || pVehicle->ASWGetDriver()!=NULL)
		return;

	CBaseEntity* pEnt = pVehicle->GetEntity();
	if (!pEnt)
		return;

	//Must be able to stow our weapon
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();	
	if ( ( pWeapon != NULL ) && ( pWeapon->Holster( NULL ) == false ) )
		return;

	pVehicle->ASWSetDriver(this);
	pVehicle->ASWStartEngine();

	m_bDriving = true;
	m_bIsInVehicle = true;
	m_hASWVehicle = pEnt;

	AddEffects( EF_NODRAW );
	SetCollisionGroup( COLLISION_GROUP_IN_VEHICLE );
	m_takedamage = DAMAGE_NO;
}

void CASW_Marine::StopDriving(IASW_Vehicle* pVehicle)
{
	if (!pVehicle || !IsDriving())
		return;

	CBaseEntity* pEnt = pVehicle->GetEntity();
	if (!pEnt)
		return;

	// try and place the marine outside the vehicle
	Vector v = pEnt->GetAbsOrigin() - UTIL_YawToVector(pEnt->GetAbsAngles().y) * 50;
	trace_t tr;
	Ray_t ray;
	ray.Init( v + Vector(0,0,1), v, CollisionProp()->OBBMins(), CollisionProp()->OBBMaxs() );
	UTIL_TraceRay( ray, MASK_PLAYERSOLID, this, COLLISION_GROUP_PLAYER_MOVEMENT, &tr );
	if ( tr.fraction < 1.0 )
		return;	// blocked
	SetAbsOrigin(v);

	// todo: get weapon out again?

	pVehicle->ASWStopEngine();
	pVehicle->ASWSetDriver(NULL);

	m_bDriving = false;
	m_bIsInVehicle = false;
	m_hASWVehicle = NULL;

	

	RemoveEffects( EF_NODRAW );
	SetCollisionGroup( COLLISION_GROUP_PLAYER );
	m_takedamage = DAMAGE_YES;
}

int	CASW_Marine::UpdateTransmitState()
{
	// always call ShouldTransmit() for maines
	//return SetTransmitState( FL_EDICT_FULLCHECK );
	return SetTransmitState( FL_EDICT_ALWAYS );
}

int CASW_Marine::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	// asw temp
	return FL_EDICT_ALWAYS;

	// always transmit if we're inhabited by the target client
	if ( GetCommander() && IsInhabited() && pInfo->m_pClientEnt == GetCommander()->edict() )
	{
		return FL_EDICT_ALWAYS;
	}	

	return BaseClass::ShouldTransmit( pInfo );
}

void CASW_Marine::PhysicsShove()
{
	Vector forward, up, right;
	AngleVectors( EyeAngles(), &forward, &right, &up );

	trace_t tr;
	// Search for objects in a sphere (tests for entities that are not solid, yet still useable)
	Vector searchCenter = WorldSpaceCenter();

	UTIL_TraceLine( searchCenter, searchCenter + forward * 96.0f, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
	if (!tr.m_pEnt)
	{
		UTIL_TraceLine( GetAbsOrigin() + Vector(0,0,25), searchCenter + forward * 96.0f, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
	}
	//UTIL_AddDebugLine(searchCenter, searchCenter + forward * 96.0f, false, false);

	// try the hit entity if there is one, or the ground entity if there isn't.
	CBaseEntity *entity = tr.m_pEnt;

	if (entity && entity->VPhysicsGetObject() )
	{
		IPhysicsObject *pObj = entity->VPhysicsGetObject();

		Vector vPushAway = (entity->WorldSpaceCenter() - WorldSpaceCenter());
		vPushAway.z = 0;

		float flDist = VectorNormalize( vPushAway );
		flDist = MAX( flDist, 1 );

		float flForce = 1.0f; //MarineSkills()->GetSkillBasedValueByMarine(this, ASW_MARINE_SKILL_MELEE, ASW_MARINE_SUBSKILL_MELEE_FORCE);
		//flForce /= flDist;
		flForce = MIN( flForce, asw_marine_melee_max_force.GetFloat() );
		if (asw_debug_marine_damage.GetBool())
		{
			Msg(" Kicking with force %f\n", flForce);
		}

		pObj->ApplyForceOffset( vPushAway * flForce, WorldSpaceCenter() );
	}
}

CASW_Marine_Resource* CASW_Marine::GetMarineResource() const
{
	return dynamic_cast<CASW_Marine_Resource*>(m_MarineResource.Get());
}

void CASW_Marine::Suicide()
{
	if (GetFlags() & FL_FROZEN)	// don't allow this if the marine is frozen
		return;
	m_iHealth = 1;
	if (IsInfested())
	{
		CTakeDamageInfo info(this, this, Vector(0,0,0), GetAbsOrigin(), 100,
					DMG_INFEST);
		TakeDamage(info);
	}
	else
	{
		CTakeDamageInfo info(this, this, Vector(0,0,0), GetAbsOrigin(), 100,
					DMG_NEVERGIB);
		TakeDamage(info);
	}

	SetThink(&CBaseEntity::SUB_Remove);
	SetNextThink(gpGlobals->curtime + 2.0f);
}

bool CASW_Marine::BecomeRagdollOnClient( const Vector &force )
{
	if ( !CanBecomeRagdoll() ) 
		return false;

	// Become server-side ragdoll if we're flagged to do it
	//if ( m_spawnflags & SF_ANTLIONGUARD_SERVERSIDE_RAGDOLL )
	if (asw_marine_server_ragdoll.GetBool())
	{
		CTakeDamageInfo	info;

		// Fake the info
		info.SetDamageType( DMG_GENERIC );
		info.SetDamageForce( force );
		info.SetDamagePosition( WorldSpaceCenter() );		
		IPhysicsObject *pPhysics = VPhysicsGetObject();
		if ( pPhysics )
		{
			VPhysicsDestroyObject();
		}
		CBaseEntity *pRagdoll = CreateServerRagdoll( this, m_nForceBone, info, COLLISION_GROUP_INTERACTIVE_DEBRIS, true );
		FixupBurningServerRagdoll( pRagdoll );
		PhysSetEntityGameFlags( pRagdoll, FVPHYSICS_NO_SELF_COLLISIONS );

		//CBaseEntity *pRagdoll = CreateServerRagdoll( this, 0, info, COLLISION_GROUP_NONE );

		// Transfer our name to the new ragdoll
		pRagdoll->SetName( GetEntityName() );
		//pRagdoll->SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		
		// Get rid of our old body
		//UTIL_Remove(this);
		RemoveDeferred();

		return true;
	}

	return BaseClass::BecomeRagdollOnClient( force );
}

void CASW_Marine::SelectModelFromProfile()
{
	CASW_Marine_Profile *pProfile = GetMarineProfile();
	if ( pProfile )
	{
		//SetModelName( MAKE_STRING( pProfile->m_ModelName ) );
		//m_nSkin = pProfile->m_SkinNum;
		
		// select based on class
		if ( asw_hl_models.GetBool() )
		{
			switch ( pProfile->GetMarineClass() )
			{
			case MARINE_CLASS_NCO:
				SetModelName( AllocPooledString( "models/police.mdl" ) );
				SetModelScale ( asw_melee_scale.GetFloat() );
				m_nSkin = 0; 
				break;
			case MARINE_CLASS_SPECIAL_WEAPONS:
				SetModelName( AllocPooledString( "models/Combine_Soldier.mdl" ) );
				SetModelScale ( asw_special_weapons_scale.GetFloat() );
				m_nSkin = 2;
				break;
			case MARINE_CLASS_MEDIC:
				SetModelName( AllocPooledString( "models/Kleiner.mdl" ) );
				SetModelScale ( asw_bio_weapons_scale.GetFloat() );
				m_nSkin = 3; 
				break;
			case MARINE_CLASS_TECH:
				SetModelName( AllocPooledString( "models/alyx.mdl" ) );
				SetModelScale ( asw_tech_scale.GetFloat() );
				m_nSkin = 1; 
				break;
			}
		}
		else
		{
			switch ( pProfile->GetMarineClass() )
			{
			case MARINE_CLASS_NCO:
				if  ( asw_new_melee_model.GetInt() == 1 ) 
				{
					SetModelName( AllocPooledString( "models/player/melee/melee.mdl" ) );
					SetModelScale ( asw_melee_scale.GetFloat() );
				}
				else
				{
					SetModelName( AllocPooledString( "models/player/officer/officer.mdl" ) );
					SetModelScale ( asw_officer_scale.GetFloat() );
				}
				m_nSkin = 0; 
				break;
			case MARINE_CLASS_SPECIAL_WEAPONS:
				SetModelName( AllocPooledString( "models/player/special_weapons/special_weapons.mdl" ) );
				SetModelScale ( asw_special_weapons_scale.GetFloat() );
				m_nSkin = 2;
				break;
			case MARINE_CLASS_MEDIC:
				SetModelName( AllocPooledString( "models/player/bio_weapons/bio_weapons.mdl" ) );
				SetModelScale ( asw_bio_weapons_scale.GetFloat() );
				m_nSkin = 3; 
				break;
			case MARINE_CLASS_TECH:
				SetModelName( AllocPooledString( "models/player/tech/tech.mdl" ) );
				SetModelScale ( asw_tech_scale.GetFloat() );
				m_nSkin = 1; 
				break;
			}
		}
	}
	else
	{
		SetModelName( AllocPooledString( ASW_DEFAULT_MARINE_MODEL ) );
	}
}

void CASW_Marine::SetModelFromProfile()
{
	SelectModelFromProfile();
	SetModel( STRING( GetModelName() ) );
}

void CASW_Marine::SetKnockedOut(bool bKnockedOut)
{
	if (m_bKnockedOut == bKnockedOut)
		return;

	m_bKnockedOut = bKnockedOut;
	if (m_bKnockedOut)		// make the marine fall over
	{
		StopUsing();
		FlashlightTurnOff();
		InvalidateBoneCache();
		AddSolidFlags( FSOLID_NOT_SOLID );			
		CTakeDamageInfo	info;
		info.SetDamageType( DMG_GENERIC );
		info.SetDamageForce( vec3_origin );
		info.SetDamagePosition( WorldSpaceCenter() );
		m_hKnockedOutRagdoll = (CRagdollProp*) CreateServerRagdoll( this, 0, info, COLLISION_GROUP_NONE );
		if ( GetRagdollProp() )
		{
			GetRagdollProp()->DisableAutoFade();
			GetRagdollProp()->SetThink( NULL );
			GetRagdollProp()->SetUnragdoll( this );
		}			
		AddEffects( EF_NODRAW );
		AddFlag( FL_FROZEN );		

		ASWGameRules()->GetMissionManager()->MarineKOed(this);
		Msg("%s has been knocked unconscious!\n", GetMarineProfile() ? GetMarineProfile()->GetShortName() : "UnknownMarine");
	}
	else		// marine is already knocked out, let's make him get up again
	{
		Assert(IsEffectActive(EF_NODRAW));
		Assert(GetRagdollProp());

		SetStopTime(gpGlobals->curtime + 1.0f);	// make sure he can't move for a while
		DoAnimationEvent(PLAYERANIMEVENT_GETUP);	// animate him standing up

		//Calcs the diff between ragdoll worldspace center and victim worldspace center, moves the victim by this diff.
		//Sets the victim's angles to 0, ragdoll yaw, 0
		QAngle newAngles( 0.0f, 0.0f, 0.0f );
		Vector centerDelta( 0.0f, 0.0f, 0.0f );
		if ( GetRagdollProp() )
		{
			QAngle newAngles( 0, GetRagdollProp()->GetAbsAngles()[YAW], 0 );
			Vector centerDelta = GetRagdollProp()->WorldSpaceCenter() - WorldSpaceCenter();
			centerDelta.z = 0;	// don't put us in the floor
		}
		Vector newOrigin = GetAbsOrigin() + centerDelta;

		// check marine can fit in this new origin
		trace_t tr;			
		UTIL_TraceHull( newOrigin + Vector( 0, 0, 50 ),
			newOrigin - Vector( 0, 0, 50 ),
			WorldAlignMins(), WorldAlignMaxs(),
			MASK_PLAYERSOLID,
			this,
			COLLISION_GROUP_NONE,
			&tr );
		
		if( tr.startsolid || tr.allsolid )
		{
			// teleport to the nearest clear info node
			CAI_Node *pNode = NULL;
			CAI_Node *pNearest = NULL;
			float fNearestDist = -1;
			Vector vecNearestOrigin;

			for (int i=0;i<GetNavigator()->GetNetwork()->NumNodes();i++)
			{
				pNode = GetNavigator()->GetNetwork()->GetNode(i);
				if (!pNode)
					continue;
				float dist = newOrigin.DistTo(pNode->GetOrigin());
				if (dist < fNearestDist || fNearestDist == -1)
				{
					// check the spot is clear
					Vector vecPos = pNode->GetOrigin();
					trace_t tr;			
					UTIL_TraceHull( vecPos + Vector( 0, 0, 50 ),
						vecPos - Vector( 0, 0, 50 ),
						WorldAlignMins(), WorldAlignMaxs(),
						MASK_PLAYERSOLID,
						this,
						COLLISION_GROUP_NONE,
						&tr );
					if( !tr.startsolid && !tr.allsolid )
					{
						fNearestDist = dist;
						pNearest = pNode;
						vecNearestOrigin = tr.endpos;
					}
				}
			}
			// found a valid node, teleport there
			if (!pNearest)
			{
				Msg( "WARNING: Failed to find free node to wake marine up at." );
			}
			else
			{
				newOrigin = vecNearestOrigin;
			}
		}
		else
		{
			newOrigin = tr.endpos;
		}


		Teleport( &newOrigin, &newAngles, &vec3_origin );
		//SetAbsOrigin( tr.endpos );
		SetAbsAngles( newAngles );		
		//GetRagdollProp()->AddEffects( EF_NODRAW );
		RemoveEffects( EF_NODRAW );
		RemoveSolidFlags( FSOLID_NOT_SOLID );		
		if (HasFlashlight())
			FlashlightTurnOn();
		m_fUnfreezeTime = gpGlobals->curtime + 1.4f;
		UTIL_Remove( GetRagdollProp() );
		m_hKnockedOutRagdoll = NULL;

		Msg("%s has got back up.\n", GetMarineProfile() ? GetMarineProfile()->GetShortName() : "UnknownMarine");
	}
}

// marines always move efficiently`
void CASW_Marine::UpdateEfficiency( bool bInPVS )
{
	// Sleeping NPCs always dormant
	if ( GetSleepState() != AISS_AWAKE )
	{
		SetEfficiency( AIE_DORMANT );
		return;
	}

	SetEfficiency( AIE_NORMAL );
	SetMoveEfficiency( AIME_NORMAL );
}

float CASW_Marine::GetIdealAccel( ) const
{
	return GetIdealSpeed() * asw_marine_ai_acceleration.GetFloat();
}

float CASW_Marine::MaxYawSpeed( void )
{ 
	if ( IsCurSchedule(SCHED_ASW_FOLLOW_MOVE) )
		 return BaseClass::MaxYawSpeed() * 2.0f;

	return BaseClass::MaxYawSpeed();
}


#define GROUNDTURRET_VIEWCONE 60.0f
#define GROUNDTURRET_BEAM_SPRITE "materials/effects/bluelaser2.vmt"
void CASW_Marine::Scan()
{
	if (IsInhabited() || GetASWOrders() != ASW_ORDER_HOLD_POSITION || !asw_marine_scan_beams.GetBool())
		return;

	if( gpGlobals->curtime >= m_flTimeNextScanPing )
	{
		m_flTimeNextScanPing = gpGlobals->curtime + 1.0f;
	}

	QAngle	scanAngle;
	Vector	forward;
	Vector	vecEye = GetAbsOrigin();// + m_vecLightOffset;

	// Draw the outer extents
	scanAngle = GetAbsAngles();
	scanAngle.y += (GROUNDTURRET_VIEWCONE / 2.0f);
	AngleVectors( scanAngle, &forward, NULL, NULL );
	ProjectBeam( vecEye, forward, 1, 30, 0.1 );

	scanAngle = GetAbsAngles();
	scanAngle.y -= (GROUNDTURRET_VIEWCONE / 2.0f);
	AngleVectors( scanAngle, &forward, NULL, NULL );
	ProjectBeam( vecEye, forward, 1, 30, 0.1 );

	// Draw a sweeping beam
	scanAngle = GetAbsAngles();
	scanAngle.y += (GROUNDTURRET_VIEWCONE / 2.0f) * sin( gpGlobals->curtime * 3.0f );
	
	AngleVectors( scanAngle, &forward, NULL, NULL );
	ProjectBeam( vecEye, forward, 1, 30, 0.3 );
}

void CASW_Marine::ProjectBeam( const Vector &vecStart, const Vector &vecDir, int width, int brightness, float duration )
{
	CBeam *pBeam;
	pBeam = CBeam::BeamCreate( GROUNDTURRET_BEAM_SPRITE, width );
	if ( !pBeam )
		return;

	trace_t tr;
	AI_TraceLine( vecStart, vecStart + vecDir * 768.0f, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
	
	pBeam->SetStartPos( tr.endpos );
	pBeam->SetEndPos( tr.startpos );
	pBeam->SetWidth( width );
	pBeam->SetEndWidth( 0.1 );
	pBeam->SetFadeLength( 16 );

	pBeam->SetBrightness( brightness );
	pBeam->SetColor( 0, 145+random->RandomInt( -16, 16 ), 255 );
	pBeam->RelinkBeam();
	pBeam->LiveForTime( duration );
}

void CASW_Marine::ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker )
{
	if (!ASWGameRules())
		return;
	// set flame life time by the game difficulty
	int iDiff = ASWGameRules()->GetSkillLevel();
	if (iDiff == 1)
		flFlameLifetime *= asw_marine_burn_time_easy.GetFloat();
	else if (iDiff == 2)
		flFlameLifetime *= asw_marine_burn_time_normal.GetFloat();
	else if (iDiff == 3)
		flFlameLifetime *= asw_marine_burn_time_hard.GetFloat();
	else if (iDiff == 4)
		flFlameLifetime *= asw_marine_burn_time_insane.GetFloat();	

	if (AllowedToIgnite())
	{
		if( IsOnFire() )
			return;

		// scream about being on fire
		GetMarineSpeech()->PersonalChatter(CHATTER_ON_FIRE);

		AddFlag( FL_ONFIRE );
		m_bOnFire = true;
		if (ASWBurning())
			ASWBurning()->BurnEntity(this, pAttacker, flFlameLifetime, 1.0f, flBurnDamage );

		m_OnIgnite.FireOutput( this, this );
	}
}

void CASW_Marine::Ignite( float flFlameLifetime, bool bNPCOnly, float flSize, bool bCalledByLevelDesigner )
{
	return;	// use ASW_Ignite instead;
}

void CASW_Marine::Extinguish()
{
	m_bOnFire = false;
	if (ASWBurning())
		ASWBurning()->Extinguish(this);
	RemoveFlag( FL_ONFIRE );
}

int	CASW_Marine::DrawDebugTextOverlays()
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT)
	{
		char buffer[256];
		Q_snprintf(buffer, sizeof(buffer), "Using: %d (%s)\n",
			m_hUsingEntity.Get(), m_hUsingEntity.Get() ? m_hUsingEntity->GetClassname() : " ");
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);		
		text_offset++;

		if (GetASWOrders() == ASW_ORDER_HOLD_POSITION)
			Q_snprintf(buffer, sizeof(buffer), "ASWOrders: ASW_ORDER_HOLD_POSITION\n");
		else if (GetASWOrders() == ASW_ORDER_FOLLOW)
			Q_snprintf(buffer, sizeof(buffer), "ASWOrders: ASW_ORDER_FOLLOW\n");
		else if (GetASWOrders() == ASW_ORDER_MOVE_TO)
			Q_snprintf(buffer, sizeof(buffer), "ASWOrders: ASW_ORDER_MOVE_TO\n");
		else
			Q_snprintf(buffer, sizeof(buffer), "ASWOrders: Unknown\n");
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);
		text_offset++;

		Q_snprintf(buffer, sizeof(buffer), "FF scale: %f\n",m_fFriendlyFireAbsorptionTime);
		NDebugOverlay::EntityText(entindex(),text_offset,buffer,0);	
		text_offset++;		
	}
	return text_offset;
}

float CASW_Marine::GetReceivedDamageScale( CBaseEntity *pAttacker )
{
	float flScale = 1;

	// if we've been shot by another marine...
	if (pAttacker && ( pAttacker->Classify() == CLASS_ASW_MARINE || pAttacker->Classify() == CLASS_ASW_TECH_FLYING_PET ) )
	{
		if (ASWGameRules() && ASWGameRules()->IsHardcoreMode())
		{
			// full damage in hardcore mode
			flScale = 1;
		}
		else if (asw_marine_ff.GetInt() == 0)		// no FF
		{
			return 0.0f;
		}
		else if (asw_marine_ff.GetInt() == 1)		// FF Guard
		{
			flScale = 0.01f;
			CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pAttacker);
			if ( pMarine )
			{
				pMarine->ActivateFriendlyFireGuard(this);
			}
		}
		else if (asw_marine_ff.GetInt() == 2)	// normal
		{
			// allow friendly fire through based on difficulty level
			int diff = ASWGameRules()->GetMissionDifficulty() - 1;
			flScale = (asw_marine_ff_dmg_base.GetFloat() + asw_marine_ff_dmg_step.GetFloat() * diff);
		}
		else		// full
		{
			// allow max friendly fire damage through, as though on mission difficulty +5
			flScale = (asw_marine_ff_dmg_base.GetFloat() + asw_marine_ff_dmg_step.GetFloat() * 5.0f);
		}
	}
	
	return flScale * BaseClass::GetReceivedDamageScale(pAttacker);
}

void CASW_Marine::ActivateFriendlyFireGuard(CASW_Marine *pVictim)
{
	// stops the marine from being able to fire
	//	todo: make wepaons check this time isn't 0, to prevent firing
	m_fFFGuardTime = gpGlobals->curtime + asw_marine_ff_guard_time.GetFloat();
	// todo: play a sound warning the player of FF
	
}

int CASW_Marine::GetAlienMeleeFlinch()
{
	return 0; //MarineSkills()->GetSkillBasedValueByMarine(this, ASW_MARINE_SKILL_MELEE, ASW_MARINE_SUBSKILL_MELEE_FLINCH);
}

// test: always avoid..
void CASW_Marine::SetPlayerAvoidState()
{
	m_bPlayerAvoidState = ShouldPlayerAvoid();
	m_bPerformAvoidance = true;
}

void CASW_Marine::ThrowAmmo(int iInventorySlot, int iTargetMarine, int iAmmoType)
{
	CASW_Weapon_Ammo_Bag* pAmmoBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(GetASWWeapon(iInventorySlot));
	if (pAmmoBag)
	{
		pAmmoBag->ServerThrowAmmo(iTargetMarine, iAmmoType);
	}
}

void CASW_Marine::OnOutOfAmmo(bool bChatter)
{
	// check if we have clips in our inventory that this gun uses
	CASW_Ammo* pClip = GetASWEquippedAmmo(0);
	CASW_Weapon *pWeapon = GetASWWeapon(0);
	for ( int i=GetStartInventoryEquipSlot() ; i <= GetEndInventoryBeltSlot(); i++ )
	{
		pClip = GetASWEquippedAmmo(i);
		if ( pClip && pClip->CanGiveClipToWeapon(GetActiveASWWeapon()))
			return;
	}				

	if (bChatter && GetMarineSpeech())
	{
		GetMarineSpeech()->Chatter(CHATTER_NO_AMMO);
		bEmoteAmmo = true;
		UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_out_of_ammo", GetMarineProfile()->GetShortName());
	}

	// if marine has no ammo in any offensive weapon, log the position for stats
	if (pWeapon && pWeapon->IsOffensiveWeapon() && (pWeapon->Clip1() > 0 || GetAmmoCount(pWeapon->GetPrimaryAmmoType()) > 0))
		return;

	pWeapon = GetASWWeapon(1);
	if (pWeapon && pWeapon->IsOffensiveWeapon() && (pWeapon->Clip1() > 0 || GetAmmoCount(pWeapon->GetPrimaryAmmoType()) > 0))
		return;

	pWeapon = GetASWWeapon(2);
	if (pWeapon && pWeapon->IsOffensiveWeapon() && (pWeapon->Clip1() > 0 || GetAmmoCount(pWeapon->GetPrimaryAmmoType()) > 0))
		return;

	if (GetMarineResource())
		GetMarineResource()->m_vecOutOfAmmoSpot = GetAbsOrigin();
}

void CASW_Marine::AddWeaponToScavengedList( CASW_Weapon *pWeapon )
{
	CASW_Marine_Resource *pMR = GetMarineResource();
	if ( !pMR )
		return;

	int nLoot = 0;
	while ( nLoot < MAX_WEAPONS && pMR->m_hScavengedLoot[ nLoot ].Get() )
	{
		if ( pMR->m_hScavengedLoot[ nLoot ].Get() == pWeapon )
		{
			// Already in the list
			return;
		}

		nLoot++;
	}

	// Not enough space in the list
	if ( nLoot >= MAX_WEAPONS )
		return;

	pMR->m_hScavengedLoot.Set( nLoot, pWeapon );
}

void CASW_Marine::RemoveWeaponFromScavengedList( CASW_Weapon *pWeapon )
{
	CASW_Marine_Resource *pMR = GetMarineResource();
	if ( !pMR )
		return;

	int nLoot = 0;
	while ( nLoot < MAX_WEAPONS )
	{
		if ( pMR->m_hScavengedLoot[ nLoot ].Get() == pWeapon )
		{
			pMR->m_hScavengedLoot.Set( nLoot, NULL );
			return;
		}

		nLoot++;
	}
}

void CASW_Marine::PhysicsLandedOnGround( float fFallSpeed )
{
	float fFallVel = fabs(fFallSpeed) * 1.17f;			// add 17% onto the fall speed - this makes the fall speeds of AI roughly match up with the ones done by player movement

	if ( GetGroundEntity() != NULL && GetHealth() > 0 && fFallVel >= PLAYER_FALL_PUNCH_THRESHOLD )
	{			
		bool bAlive = true;
		float fvol = 0.5;

		if ( GetWaterLevel() > 0 )
		{
			// They landed in water.
		}
		else
		{
			// Scale it down if we landed on something that's floating...
			if ( GetGroundEntity()->IsFloating() )
			{
				fFallVel -= PLAYER_LAND_ON_FLOATING_OBJECT;
			}

			// They hit the ground.
			if ( fFallVel > PLAYER_MAX_SAFE_FALL_SPEED )
			{

				// If they hit the ground going this fast they may take damage (and die).
				//bAlive = MoveHelper( )->PlayerFallingDamage();
#ifndef CLIENT_DLL
				float fFallVelMod = fFallVel;
				fFallVelMod -= PLAYER_MAX_SAFE_FALL_SPEED;
				float flFallDamage = fFallVelMod * DAMAGE_FOR_FALL_SPEED;
				if ( asw_debug_marine_damage.GetBool() )
				{
					Msg("Marine fell with speed %f modded to %f damage is %f\n", fFallVel, fFallVelMod, flFallDamage);
				}				
				if ( flFallDamage > 0 )
				{
					if ( asw_marine_fall_damage.GetBool() )
					{
						TakeDamage( CTakeDamageInfo( GetContainingEntity(INDEXENT(0)), GetContainingEntity(INDEXENT(0)), flFallDamage, DMG_FALL ) ); 
					}
					CRecipientFilter filter;
					filter.AddRecipientsByPAS( GetAbsOrigin() );

					CBaseEntity::EmitSound( filter, entindex(), "Player.FallDamage" );
				}
				bAlive = GetHealth() > 0;
#endif
				fvol = 1.0;
			}
			else if ( fFallVel > PLAYER_MAX_SAFE_FALL_SPEED / 2 )
			{
				fvol = 0.85;
			}
			else if ( fFallVel < PLAYER_MIN_BOUNCE_SPEED )
			{
				fvol = 0;
			}				
		}

		if ( fvol > 0.0 )
		{
			// asw todo?
			// Play landing sound right away.
			//player->m_flStepSoundTime = 400;

			// Play step sound for current texture.
			//PlayStepSound( mv->m_vecAbsOrigin, m_pSurfaceData, fvol, true );
		}			
	}
}

float CASW_Marine::GetFFAbsorptionScale()
{
	float fScale = 1.0f;
	if ( asw_marine_ff_absorption.GetInt() == 1 )			// ramp damage up over time
	{
		fScale = m_fFriendlyFireAbsorptionTime * m_fFriendlyFireAbsorptionTime;
	}
	else if ( asw_marine_ff_absorption.GetInt() == 2 )		// ramp damage down over time
	{
		fScale = 1.0f - ( m_fFriendlyFireAbsorptionTime * m_fFriendlyFireAbsorptionTime );
	}

	fScale = 0.05f + 0.95f * fScale;		// always do a minimum % damage

	return fScale;
}

void CASW_Marine::OnSkillPointAwarded()
{
	CEffectData	data;

	data.m_nHitBox = GetParticleSystemIndex( "levelUp" );
	data.m_nEntIndex = entindex();
	data.m_fFlags |= PARTICLE_DISPATCH_FROM_ENTITY;
	data.m_nDamageType = PATTACH_ABSORIGIN_FOLLOW;
	data.m_nAttachmentIndex = -1;

	CBroadcastRecipientFilter filter;
	DispatchEffect( filter, 1.0f, "ParticleEffect", data );

	// restore health/suit power
	InitHealth();
	SetSuitPower( m_iMaxSuitPower );
}

inline CASW_Body_Snatch_State *CASW_Marine::GetBodySnatchStateEvenIfInvalid( void ) const
{
	return &GetMarineResource()->m_BodySnatching;
}


CASW_Body_Snatch_State *CASW_Marine::GetBodySnatchState( void ) const
{
	CASW_Marine_Resource * RESTRICT pResource = GetMarineResource();
	CASW_Body_Snatch_State *ret = pResource->m_BodySnatching.IsValid() ? &pResource->m_BodySnatching : NULL;
	if (ret) AssertMsg( ret->m_hMarine.Get() == this, "Bodysnatch state in marine resource points to someone else's marine" );
	return ret;
}

// Marines cannot be frozen. Do not chain to base class, do not do anything.
void CASW_Marine::Freeze( float flFreezeAmount /*= -1.0f*/, CBaseEntity *pFreezer /*= NULL*/, Ray_t *pFreezeRay /*= NULL */ )
{
	return;
}

// Marines cannot be statues.
bool CASW_Marine::ShouldBecomeStatue()
{
	return false;
}

CASW_Pet* CASW_Marine::GetPet() const
{
	return m_hPet.Get();
}

void CASW_Marine::SetPet( CASW_Pet *pPet )
{
	m_hPet = pPet;
}

//-----------------------------------------------------------------------------
// Purpose: Apply a movement constraint to the player
//-----------------------------------------------------------------------------
void CASW_Marine::ActivateMovementConstraint( CBaseEntity *pEntity, const Vector &vecCenter, float flRadius, float flConstraintWidth, float flSpeedFactor, bool constraintPastRadius )
{
	CBaseEntity *pEnt = m_hConstraintEntity.Get();
	IASW_Server_Usable_Entity *pOldConstraint = dynamic_cast< IASW_Server_Usable_Entity* >( pEnt );
	if ( pOldConstraint )
	{
		pOldConstraint->MarineStoppedUsing( this );
	}

	m_hConstraintEntity = pEntity;
	m_vecConstraintCenter = vecCenter;
	m_flConstraintRadius = flRadius;
	m_flConstraintWidth = flConstraintWidth;
	m_flConstraintSpeedFactor = flSpeedFactor;
	m_bConstraintPastRadius = constraintPastRadius;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Marine::DeactivateMovementConstraint( )
{
	m_hConstraintEntity = NULL;
	m_flConstraintRadius = 0.0f;
	m_vecConstraintCenter = vec3_origin;
}

extern ConVar ai_nav_debug_experimental_pathing;
class CBodySnatchPathingNodeValidator : public CAI_Network::IPathingNodeValidator
{
public:
	virtual bool Validate( const CAI_Node *pNode, const CAI_Network * const pNetwork ) const; /// < default impl accepts everything

	inline CBodySnatchPathingNodeValidator( Hull_t hull, const Vector &origin ) : m_iAlienHull( hull ), m_vOrigin( origin ) {}
private:
	Hull_t m_iAlienHull;
	Vector m_vOrigin;
};

/// \param numRetries: if a node isn't found on the first try, double the max distance and try again this many times.
static CAI_Node *FindBodySnatcherSpawnLocation( CASW_Marine * RESTRICT pMarineToSnatch, int numRetries  )
{
	extern ConVar asw_horde_min_distance;
	extern ConVar asw_horde_max_distance;

	float flMinDistSqr = Sqr(asw_horde_min_distance.GetFloat() * 0.75f);
	float flMaxDistSqr = Sqr(asw_horde_max_distance.GetFloat());

	CAI_Node * RESTRICT retval = NULL;

	CAI_Node *pClosestNodeToMarine = UTIL_ASW_NearestNavNodeToPointTestHull ( 
		pMarineToSnatch->GetNavigator()->GetNetwork(),
		pMarineToSnatch->GetAbsOrigin(),
		pMarineToSnatch->CollisionProp()->OBBMins(),
		pMarineToSnatch->CollisionProp()->OBBMaxs(),
		pMarineToSnatch );

	if ( ai_nav_debug_experimental_pathing.GetBool() )
	{
		NDebugOverlay::Circle( pClosestNodeToMarine->GetOrigin(), 16.0f, 255, 255, 0, 255, true, ai_nav_debug_experimental_pathing.GetFloat() );
	}
	
	do {
		retval = g_pBigAINet->FindNodeDistanceAwayFromStart( 
			pClosestNodeToMarine,
			pMarineToSnatch->GetAbsOrigin(), 
			flMinDistSqr, flMaxDistSqr, 
			HULL_LARGE, bits_CAP_MOVE_GROUND,
			CBodySnatchPathingNodeValidator( HULL_LARGE, pMarineToSnatch->GetAbsOrigin() ) 
			);
		flMaxDistSqr *= 4; // 4*Sqr(x) = Sqr(x*2)
	} while ( (retval == NULL) && ( numRetries-- > 0 ) );
	
	return retval;
}

CASW_BodySnatcher *CASW_Marine::MakeBodySnatcher( void ) RESTRICT
{
	CBaseEntity * RESTRICT pOldSnatcher = GetBodySnatcher();
	AssertMsg( pOldSnatcher == NULL, "Marine tried to make a body snatcher when already had one!" );
	if ( pOldSnatcher != NULL )
	{
		return static_cast<CASW_BodySnatcher *>(pOldSnatcher);
	}

	const Vector spawnPos = GetAbsOrigin();
	CASW_BodySnatcher * RESTRICT pSnatcher = NULL;
	
	pSnatcher = static_cast<CASW_BodySnatcher *>( ASWDirector()->SpawnNPCAt( "asw_harvester", ASW_NPC_SPAWN_TYPE_SPECIAL1, spawnPos + Vector(0,0,350), GetAbsAngles(), 0, NULL, ASW_NPC_FLAGS_RESPAWNER ) );

	if ( !pSnatcher )
	{
		CAI_Node *pNode = FindBodySnatcherSpawnLocation( this, 1 );
		if ( pNode )
		{
			pSnatcher = static_cast<CASW_BodySnatcher *>(ASWDirector()->SpawnNPCAt( 
				"asw_harvester", ASW_NPC_SPAWN_TYPE_SPECIAL1, pNode->GetPosition( HULL_LARGE ) + Vector(0,0,12), GetAbsAngles(), 0, NULL, ASW_NPC_FLAGS_RESPAWNER ));
		}
	}

	// if spawn failed try to put the snatcher on a nearby nav node
	if ( !pSnatcher )
	{
		CAI_Node *pNode = UTIL_ASW_NearestNavNodeToPointTestHull ( 
			GetNavigator()->GetNetwork(),
			spawnPos,
			CollisionProp()->OBBMins(),
			CollisionProp()->OBBMaxs(),
			this,
			(CONTENTS_SOLID|CONTENTS_MOVEABLE|CONTENTS_WINDOW|CONTENTS_GRATE),
			static_cast<Collision_Group_t>(GetCollisionGroup()) );

		if ( pNode )
		{
			pSnatcher = static_cast<CASW_BodySnatcher *>(ASWDirector()->SpawnNPCAt( 
				"asw_harvester", ASW_NPC_SPAWN_TYPE_SPECIAL1, pNode->GetOrigin() + Vector(0,0,CollisionProp()->OBBMaxs().z - CollisionProp()->OBBMins().z + 6), GetAbsAngles(), 0, NULL, ASW_NPC_FLAGS_RESPAWNER ));
		}
	}

	if ( pSnatcher )
	{
		AssertMsg( dynamic_cast<CASW_BodySnatcher *>(reinterpret_cast<CBaseEntity *>(pSnatcher)), "SpawnNPCAt(\"asw_harvester\") returned something that isn't a harvester!"  );
		pSnatcher->SetSnatchee(this);
		CASW_Body_Snatch_State * RESTRICT pSnatchState = GetBodySnatchStateEvenIfInvalid();
		pSnatchState->Init( this, pSnatcher );
		return pSnatcher;
	}
	else
	{
		Warning( "Failed to make body-snatcher for fallen marine.\n" );
		return NULL;
	}
}


bool CASW_Marine::IsUsable(CBaseEntity *pUser)
{
	CASW_Marine *pDisinfestor = GetDisinfestor();
	return	asw_marine_death_parasite.GetBool()				&& 
			IsInfested()									&& 
			pUser != this									&&
			( pDisinfestor == NULL || pDisinfestor == pUser)&&
			( GetAbsOrigin().DistToSqr( pUser->GetAbsOrigin() ) <= Sqr(asw_marine_death_parasite_healdist.GetFloat()) );
}

void CASW_Marine::ActivateUseIcon(CASW_Player* pPlayer)
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	if ( GetDisinfestor() )
		return;

	pMarine->StartUsing(this);
}


void CASW_Marine::MarineStartedUsing(CASW_Marine* pMarine)
{
	m_hDisinfestor = pMarine;
	m_flDisinfestmentTime = gpGlobals->curtime + asw_marine_death_parasite_healtime.GetFloat();
}


void CASW_Marine::MarineStoppedUsing(CASW_Marine* pMarine)
{
	m_hDisinfestor = NULL;
}


void CASW_Marine::MarineUsing(CASW_Marine* pMarine, float fDeltaTime)
{
	// not much to do.
}

void CASW_Marine::Stumble( CBaseEntity *pSource, const Vector &vecStumbleDir, bool bShort )
{
	if ( !pSource || GetForcedActionRequest() != 0 )
		return;

	if ( gpGlobals->curtime < m_flNextStumbleTime )
		return;

	//vecStumbleDir.z = 0;
	//vecStumbleDir.NormalizeInPlace();
	
	QAngle staggerAngles;
	VectorAngles( vecStumbleDir, staggerAngles );
	float yawDelta = AngleNormalize( GetAbsAngles()[YAW] - staggerAngles[YAW] );

	if ( yawDelta <= 45 && yawDelta >= -45 )
		m_iForcedActionRequest = bShort ? FORCED_ACTION_STUMBLE_SHORT_FORWARD : FORCED_ACTION_STUMBLE_FORWARD;
	else if ( yawDelta > 45 && yawDelta < 135 )
		m_iForcedActionRequest = bShort ? FORCED_ACTION_STUMBLE_SHORT_RIGHT : FORCED_ACTION_STUMBLE_RIGHT;
	else if ( yawDelta < -45 && yawDelta > -135 )
		m_iForcedActionRequest = bShort ? FORCED_ACTION_STUMBLE_SHORT_LEFT : FORCED_ACTION_STUMBLE_LEFT;
	else
		m_iForcedActionRequest = bShort ? FORCED_ACTION_STUMBLE_SHORT_BACKWARD : FORCED_ACTION_STUMBLE_BACKWARD;

	SetNextStumbleTime( gpGlobals->curtime + asw_stumble_interval.GetFloat() );
}

void CASW_Marine::Knockdown( CBaseEntity *pSource, const Vector &vecImpulse )
{
	if ( !pSource )
		return;

	// already knocked down
	if ( GetForcedActionRequest() >= FORCED_ACTION_KNOCKDOWN_FORWARD && GetForcedActionRequest() <= FORCED_ACTION_KNOCKDOWN_BACKWARD )
		return;

	if ( gpGlobals->curtime < m_flNextStumbleTime )
		return;

	Vector vecKnockdownDir = vecImpulse.Normalized();
	QAngle staggerAngles;
	VectorAngles( vecKnockdownDir, staggerAngles );
	float yawDelta = AngleNormalize( GetAbsAngles()[YAW] - staggerAngles[YAW] );

	if ( yawDelta <= 90 || yawDelta >= -90 )
		m_iForcedActionRequest = FORCED_ACTION_KNOCKDOWN_BACKWARD;
	else
		m_iForcedActionRequest = FORCED_ACTION_KNOCKDOWN_FORWARD;

	ApplyAbsVelocityImpulse( vecImpulse );

	SetNextStumbleTime( gpGlobals->curtime + asw_stumble_interval.GetFloat() );
}

// TODO: this sucks, fix it!
bool CASW_Marine::IsMarine( CBaseEntity* pEntity )
{
	VPROF("CASW_Marine::IsMarine");
	return dynamic_cast<CASW_Marine *>(pEntity) != NULL;
}

void CASW_Marine::FreeTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType )
{
	if ( nTargetSlotType == TARGET_SLOT_NONE )
		return;

	int i = m_hEnemiesTargetingMe[ nTargetSlotType ].Find( pAttacker );
	if ( i != m_hEnemiesTargetingMe[ nTargetSlotType ].InvalidIndex() )
	{
		m_hEnemiesTargetingMe[ nTargetSlotType ].FastRemove( i );
	}
}

bool CASW_Marine::OccupyTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType )
{
	if ( nTargetSlotType == TARGET_SLOT_NONE )
		return true;

	int iReplaceIndex;
	if ( !CanOccupyTargetSlot( pAttacker, nTargetSlotType, &iReplaceIndex ) )
		return false;

	if ( iReplaceIndex != m_hEnemiesTargetingMe[ nTargetSlotType ].InvalidIndex() )
	{
		m_hEnemiesTargetingMe[ nTargetSlotType ][ iReplaceIndex ] = pAttacker;
	}
	else
	{
		m_hEnemiesTargetingMe[ nTargetSlotType ].AddToTail( pAttacker );
	}
	return true;
}

bool CASW_Marine::CanOccupyTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType, int *iReplaceIndex )
{
	if ( nTargetSlotType == TARGET_SLOT_NONE )
		return true;

	if ( iReplaceIndex != NULL )
	{
		*iReplaceIndex = m_hEnemiesTargetingMe[ nTargetSlotType ].InvalidIndex();
	}

	// if there's an empty slot, then use that
	int nCount = m_hEnemiesTargetingMe[ nTargetSlotType ].Count();
	if ( nCount < m_iMaxEnemies[ nTargetSlotType ] )
	{
		return true;
	}

	if ( iReplaceIndex != NULL )
	{
		// see if any of our existing targets want to yield their slot
		// TODO: Need to sort this list by distance?
		for ( int i = 0; i < nCount; i++ )
		{
			// TODO: Change target slot array to be an array of CASW_Aliens instead of base ents
			CASW_Alien *pAlien = assert_cast<CASW_Alien*>( m_hEnemiesTargetingMe[ nTargetSlotType ][ i ].Get() );
			if ( !pAlien || pAlien->CanYieldTargetSlot( this, pAttacker ) )
			{
				*iReplaceIndex = i;
				return true;
			}
		}
	}
	return false;
}

bool CASW_Marine::IsInTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType )
{
	if ( nTargetSlotType == TARGET_SLOT_NONE )
		return true;

	return ( m_hEnemiesTargetingMe[ nTargetSlotType ].Find( pAttacker ) != m_hEnemiesTargetingMe[ nTargetSlotType ].InvalidIndex() );
}

int CASW_Marine::GetNumEntitiesTargeting( TargetSlot_t nTargetSlotType )
{
	if ( nTargetSlotType < 0 || nTargetSlotType >= NUM_TARGET_SLOT_TYPES )
		return 0;

	return m_hEnemiesTargetingMe[ nTargetSlotType ].Count();
}

CBaseEntity *CASW_Marine::GetEntityInTargetSlot( TargetSlot_t nTargetSlotType, int iTargetSlotIndex )
{
	if ( nTargetSlotType < 0 || nTargetSlotType >= NUM_TARGET_SLOT_TYPES )
		return NULL;

	if ( iTargetSlotIndex < 0 || iTargetSlotIndex >= m_hEnemiesTargetingMe[ nTargetSlotType ].Count() )
		return NULL;

	return m_hEnemiesTargetingMe[ nTargetSlotType ][ iTargetSlotIndex ];
}

extern ConVar asw_marine_resurrection_music;
/// issue any special effects or sounds on resurrection
void CASW_Marine::PerformResurrectionEffect( void ) RESTRICT
{
	DispatchParticleEffect( "res_circ_converge", PATTACH_ABSORIGIN_FOLLOW, this );
	if ( asw_marine_resurrection_music.GetBool() )
		this->EmitSound( "Marine.Resurrect" );
}
#include "asw_path_utils.h"
#include "asw_trace_filter_doors.h"


bool CBodySnatchPathingNodeValidator::Validate( const CAI_Node * RESTRICT pNode, const CAI_Network * const  RESTRICT pNetwork ) const
{
	// check if there's a route from this node to the marine(s)
	AI_Waypoint_t *pRoute = ASWPathUtils()->BuildRouteForHull( pNode->GetPosition( m_iAlienHull ), m_vOrigin, NULL, 100, m_iAlienHull );
	bool retval = ( pRoute && !UTIL_ASW_DoorBlockingRoute( pRoute, false ) );
	ASWPathUtils()->DeleteRoute( pRoute );

	if ( !retval && ai_nav_debug_experimental_pathing.GetBool() )
	{
		NDebugOverlay::Circle( pNode->GetOrigin(), 16.0f, 255, 0, 0, 255, true, ai_nav_debug_experimental_pathing.GetFloat() );
	}
	else
	{
		Vector spawnPos = pNode->GetPosition( m_iAlienHull );
		// check the spot is clear
		trace_t tr;			
		UTIL_TraceHull( spawnPos,
			spawnPos + Vector( 0, 0, 1 ),
			NAI_Hull::Mins(m_iAlienHull),
			NAI_Hull::Maxs(m_iAlienHull),
			MASK_PLAYERSOLID,
			NULL,
			COLLISION_GROUP_NONE,
			&tr );

		retval = ( tr.fraction == 1.0 );
	}

	return retval;
};

void ccTestMarinePathCommand_f( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg("Usage: asw_test_marine_res_fx <marine number>\n");
		return;
	}

	int iMarine = atoi( args[1] );
	CASW_Marine_Resource * RESTRICT pMarineRes = ASWGameResource()->GetMarineResource(iMarine);

	if ( !pMarineRes )
	{
		Msg("No such marine.\n");
		return;
	}

	CASW_Marine * RESTRICT pMarine = pMarineRes->GetMarineEntity();

	if ( !pMarine )
	{
		Msg("No such marine.\n");
		return;
	}

	if ( !ai_nav_debug_experimental_pathing.GetBool() )
	{
		ai_nav_debug_experimental_pathing.SetValue( 3 );
	}

	/*
	float dist = atof( args[2] );
	Msg("distance %.2f .. %.2f\n", dist, dist*5);
	dist *= dist;
	*/

	CAI_Node *pNode = FindBodySnatcherSpawnLocation( pMarine, 1 );
	if (pNode)
	{
		NDebugOverlay::Cross3D( pNode->GetOrigin(), Vector(-12,-12,-12), Vector(12,12,12), 255, 0, 0, false, ai_nav_debug_experimental_pathing.GetFloat() );
	}

#if 0
	CRagdollProp* pBodyRags = pMarine->GetRagdollProp();
	Assert(pBodyRags);
	if (!pBodyRags) return;
	
	int iAttachment = pBodyRags->LookupAttachment("zipline");
	Msg("iAttachment: %d\n", iAttachment);
	int iBone = pBodyRags->GetAttachmentBone( iAttachment );
	Msg("iBone: %d\n", iBone);
	int iPhysicsBone = pBodyRags->GetPhysicsBone( iBone );
	Msg("iPhysicsBone: %d\n", iPhysicsBone);

	IPhysicsObject *list[VPHYSICS_MAX_OBJECT_LIST_COUNT];
	int listCount = pBodyRags->VPhysicsGetObjectList( list, ARRAYSIZE(list) );
	Msg("listCount: %d\n", listCount);

	if ( iPhysicsBone < listCount )
	{
		Msg( "ipo* %x\n", list[iPhysicsBone] );
		Msg( "bone name: %s\n", list[iPhysicsBone]->GetName() );
	}
#endif
}
static ConCommand testmarineratt("asw_test_marine_path", ccTestMarinePathCommand_f, "marine #x", FCVAR_CHEAT);
