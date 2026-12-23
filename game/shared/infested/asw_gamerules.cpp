#include "cbase.h"
#include "asw_ammodef.h"

#ifdef CLIENT_DLL
	#include "igameevents.h"
	#include "c_asw_marine.h"
	#include "c_asw_pickup.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_flare_projectile.h"
	#include "c_asw_weapon.h"
	#include "c_asw_game_resource.h"
	#include "c_asw_player.h"
	#include "asw_shareddefs.h"
	#include "c_asw_ammo.h"
	#include <vgui/ILocalize.h>
	#define CAI_BaseNPC C_AI_BaseNPC
	#define CASW_Flare_Projectile C_ASW_Flare_Projectile	
#else
	#include "game_timescale_shared.h"
	#include "asw_marine_resource.h"
	#include "player.h"
	#include "game.h"
	#include "gamerules.h"
	#include "teamplay_gamerules.h"
	#include "asw_player.h"
	#include "voice_gamemgr.h"
	#include "globalstate.h"
	#include "ai_basenpc.h"
	#include "asw_game_resource.h"
	#include "asw_marine.h"
	#include "asw_spawner.h"
	#include "asw_pickup.h"
	#include "asw_flare_projectile.h"
	#include "asw_weapon.h"
	#include "asw_mission_manager.h"
	#include "asw_marine_speech.h"
	#include "asw_gamestats.h"
	#include "asw_announcer.h"
	#include "ai_networkmanager.h"
	#include "ai_initutils.h"
	#include "ai_network.h"
	#include "ai_navigator.h"
	#include "ai_node.h"
	#include "asw_egg.h"
	#include "asw_alien_goo_shared.h"
	#include "asw_parasite.h"
	#include "asw_harvester.h"
	#include "asw_drone_advanced.h"
	#include "asw_parasite.h"
	#include "asw_medals.h"
	#include "asw_mine.h"
	#include "asw_burning.h"
	#include "asw_triggers.h"
	#include "asw_grenade_vindicator.h"
	#include "asw_sentry_top.h"
	#include "asw_sentry_base.h"
	#include "missionchooser/iasw_mission_chooser_source.h"
	#include "asw_objective.h"
	#include "asw_debrief_stats.h"
	#include "props.h"
	#include "vgui/ILocalize.h"
	#include "inetchannelinfo.h"
	#include "asw_util_shared.h"
	#include "filesystem.h"
	#include "asw_intro_control.h"
	#include "asw_tutorial_spawning.h"
	#include "asw_map_scores.h"
	#include "world.h"
	#include "asw_bloodhound.h"
	#include "asw_fire.h"
	#include "engine/IEngineSound.h"
	#include "asw_pickup_weapon.h"
	#include "item_creation.h"
	#include "asw_path_utils.h"
	#include "item_inventory.h"
	#include "asw_steam_items.h"
	#include "asw_ammo.h"
	#include "asw_director.h"
	#include "asw_info_weapon_drop_spot.h"
	#include "asw_npc_data.h"
#endif
#include "asw_gamerules.h"
#include "asw_persistent_items.h"
#include "asw_equipment_list.h"
#include "asw_marine_profile.h"
#include "asw_weapon_parse.h"
#include "asw_weapon_ammo_bag_shared.h"
#include "takedamageinfo.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#include "asw_weapon_effectvolume_shared.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar old_radius_damage;

#define ASW_LAUNCHING_STEP 0.25f			// time between each stage of launching

ConVar asw_stim_time_scale("asw_stim_time_scale", "0.35f", FCVAR_CHEAT | FCVAR_REPLICATED, "Time scale during stimpack slomo");
ConVar asw_objective_update_time_scale("asw_objective_update_time_scale", "0.2f", FCVAR_CHEAT | FCVAR_REPLICATED, "Time scale during objective updates");
ConVar asw_debug_alien_damage("asw_debug_alien_damage", "0", 0, "Print damage aliens receive");

extern ConVar asw_controls;
extern ConVar asw_allow_detach;

#ifdef CLIENT_DLL
//
#elif defined(GAME_DLL)

extern ConVar asw_force_store;
extern ConVar asw_random_weapons;
extern ConVar asw_difficulty_alien_damage_step;

#else 
#error("Compiled neither client nor server, WTF?")
#endif

ConVar ammo_dummy( "ammo_dummy", "0", FCVAR_CHEAT | FCVAR_REPLICATED );

ConVar asw_persistent_marines("asw_persistent_marines", "1", FCVAR_REPLICATED, "Use persistent per player marine profiles instead of static lists");
ConVar	sk_plr_dmg_ar2			( "sk_plr_dmg_ar2","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_ar2			( "sk_npc_dmg_ar2","0", FCVAR_REPLICATED);
ConVar	sk_max_ar2				( "sk_max_ar2","0", FCVAR_REPLICATED);
// SMG1
ConVar	sk_plr_dmg_smg1_grenade	( "sk_plr_dmg_smg1_grenade","0", FCVAR_REPLICATED);
ConVar	sk_npc_dmg_smg1_grenade	( "sk_npc_dmg_smg1_grenade","0", FCVAR_REPLICATED);
ConVar	sk_max_smg1_grenade		( "sk_max_smg1_grenade","0", FCVAR_REPLICATED );
// Rifle
ConVar	sk_plr_dmg_asw_r			( "sk_plr_dmg_asw_r","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_r			( "sk_npc_dmg_asw_r","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_r				( "sk_max_asw_r","0", FCVAR_REPLICATED);
// Grenade Ammo
ConVar	sk_plr_dmg_asw_g			( "sk_plr_dmg_asw_g","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_g			( "sk_npc_dmg_asw_g","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_g				( "sk_max_asw_g","0", FCVAR_REPLICATED);
// Autogun
ConVar	sk_plr_dmg_asw_ag			( "sk_plr_dmg_asw_ag","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_ag			( "sk_npc_dmg_asw_ag","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_ag				( "sk_max_asw_ag","0", FCVAR_REPLICATED);
// Shotgun
ConVar	sk_plr_dmg_asw_sg			( "sk_plr_dmg_asw_sg","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_sg			( "sk_npc_dmg_asw_sg","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_sg				( "sk_max_asw_sg","0", FCVAR_REPLICATED);
// Assault Shotgun
ConVar	sk_plr_dmg_asw_asg			( "sk_plr_dmg_asw_asg","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_asg			( "sk_npc_dmg_asw_asg","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_asg				( "sk_max_asw_asg","0", FCVAR_REPLICATED);
// Flamer
ConVar	sk_plr_dmg_asw_f			( "sk_plr_dmg_asw_f","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_f			( "sk_npc_dmg_asw_f","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_f				( "sk_max_asw_f","0", FCVAR_REPLICATED);
// Pistol
ConVar	sk_plr_dmg_asw_p			( "sk_plr_dmg_asw_p","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_p			( "sk_npc_dmg_asw_p","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_p				( "sk_max_asw_p","0", FCVAR_REPLICATED);
// Mining laser
ConVar	sk_plr_dmg_asw_ml			( "sk_plr_dmg_asw_ml","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_ml			( "sk_npc_dmg_asw_ml","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_ml				( "sk_max_asw_ml","0", FCVAR_REPLICATED);
// Chainsaw
ConVar	sk_plr_dmg_asw_cs			( "sk_plr_dmg_asw_cs","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_cs			( "sk_npc_dmg_asw_cs","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_cs				( "sk_max_asw_cs","0", FCVAR_REPLICATED);
// Rails
ConVar	sk_plr_dmg_asw_rg			( "sk_plr_dmg_asw_rg","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_rg			( "sk_npc_dmg_asw_rg","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_rg				( "sk_max_asw_rg","0", FCVAR_REPLICATED);
// Flares
ConVar	sk_plr_dmg_asw_flares			( "sk_plr_dmg_asw_flares","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_flares			( "sk_npc_dmg_asw_flares","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_flares				( "sk_max_asw_flares","0", FCVAR_REPLICATED);
// BuffGrenades
ConVar	sk_plr_dmg_asw_buffgren			( "sk_plr_dmg_asw_buffgren","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_buffgren			( "sk_npc_dmg_asw_buffgren","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_buffgren				( "sk_max_asw_buffgren","0", FCVAR_REPLICATED);
// Medkit
ConVar	sk_plr_dmg_asw_medkit			( "sk_plr_dmg_asw_medkit","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_medkit			( "sk_npc_dmg_asw_medkit","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_medkit				( "sk_max_asw_medkit","0", FCVAR_REPLICATED);
// Med Satchel
ConVar	sk_plr_dmg_asw_medsat			( "sk_plr_dmg_asw_medsat","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_medsat			( "sk_npc_dmg_asw_medsat","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_medsat				( "sk_max_asw_medsat","0", FCVAR_REPLICATED);
// Med Satchel self heal secondary fire
ConVar	sk_plr_dmg_asw_medself			( "sk_plr_dmg_asw_medself","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_medself			( "sk_npc_dmg_asw_medself","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_medself				( "sk_max_asw_medself","0", FCVAR_REPLICATED);
// Med Stim
ConVar	sk_plr_dmg_asw_stim			( "sk_plr_dmg_asw_stim","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_stim			( "sk_npc_dmg_asw_stim","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_stim				( "sk_max_asw_stim","0", FCVAR_REPLICATED);
// Welder
ConVar	sk_plr_dmg_asw_welder			( "sk_plr_dmg_asw_welder","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_welder		( "sk_npc_dmg_asw_welder","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_welder				( "sk_max_asw_welder","0", FCVAR_REPLICATED);
// Extinguisher
ConVar	sk_plr_dmg_asw_ext			( "sk_plr_dmg_asw_ext","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_ext			( "sk_npc_dmg_asw_ext","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_ext				( "sk_max_asw_ext","0", FCVAR_REPLICATED);
// Mines
ConVar	sk_plr_dmg_asw_mines			( "sk_plr_dmg_asw_mines","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_mines			( "sk_npc_dmg_asw_mines","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_mines				( "sk_max_asw_mines","0", FCVAR_REPLICATED);
// PDW
ConVar	sk_plr_dmg_asw_pdw			( "sk_plr_dmg_asw_pdw","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_pdw			( "sk_npc_dmg_asw_pdw","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_pdw				( "sk_max_asw_pdw","0", FCVAR_REPLICATED);
// Hand Grenades
ConVar	sk_npc_dmg_asw_hg			( "sk_npc_dmg_asw_hg","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_hg				( "sk_max_asw_hg","0", FCVAR_REPLICATED);
// Spare Parts
ConVar	sk_plr_dmg_asw_spareparts			( "sk_plr_dmg_asw_spareparts","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_spareparts			( "sk_npc_dmg_asw_spareparts","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_spareparts				( "sk_max_asw_spareparts","0", FCVAR_REPLICATED);
// Quest Item
ConVar	sk_plr_dmg_asw_quest_item		( "sk_plr_dmg_asw_quest_item","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_quest_item		( "sk_npc_dmg_asw_quest_item","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_quest_item			( "sk_max_asw_quest_item","0", FCVAR_REPLICATED);
// Generic ammo for consumables (test)
ConVar	sk_plr_dmg_asw_gc			( "sk_plr_dmg_asw_gc","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_gc			( "sk_npc_dmg_asw_gc","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_gc				( "sk_max_asw_gc","0", FCVAR_REPLICATED);
// Generic bullet ammo for consumables (test)
ConVar	sk_plr_dmg_asw_gc_bul			( "sk_plr_dmg_asw_gc_bul","0", FCVAR_REPLICATED );
ConVar	sk_npc_dmg_asw_gc_bul			( "sk_npc_dmg_asw_gc_bul","0", FCVAR_REPLICATED);
ConVar	sk_max_asw_gc_bul				( "sk_max_asw_gc_bul","0", FCVAR_REPLICATED);

ConVar asw_flare_autoaim_radius("asw_flare_autoaim_radius", "250", FCVAR_REPLICATED | FCVAR_CHEAT, "Radius of autoaim effect from flares");
ConVar asw_vote_kick_fraction("asw_vote_kick_fraction", "0.6", FCVAR_REPLICATED | FCVAR_ARCHIVE, "Fraction of players needed to activate a kick vote");
ConVar asw_vote_leader_fraction("asw_vote_leader_fraction", "0.6", FCVAR_REPLICATED | FCVAR_ARCHIVE, "Fraction of players needed to activate a leader vote");
ConVar asw_vote_map_fraction("asw_vote_map_fraction", "0.6", FCVAR_REPLICATED | FCVAR_ARCHIVE, "Fraction of players needed to activate a map vote");
ConVar asw_marine_collision("asw_marine_collision", "0", FCVAR_REPLICATED, "Whether marines collide with each other or not, in a multiplayer game");
ConVar asw_skill( "asw_skill","2", FCVAR_REPLICATED | FCVAR_ARCHIVE, "Game skill level (1-4)." );
ConVar asw_money( "asw_money", "1", FCVAR_REPLICATED, "Can players collect money?" );
ConVar asw_client_build_maps("asw_client_build_maps", "0", FCVAR_REPLICATED, "Whether clients compile random maps rather than getting sent them");
ConVar asw_item_spawn_flip_debug("asw_item_spawn_flip_debug", "0", FCVAR_REPLICATED | FCVAR_CHEAT, "Turn on to see debug output for the item spawn flipping");
#ifdef VPROF_ENABLED
ConVar asw_vprof_suppress_briefings( "asw_vprof_suppress_briefings", "0", FCVAR_REPLICATED | FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY, "If true, turn vprof off when a mission ends and restart it after (if it was on)" );
#endif

REGISTER_GAMERULES_CLASS( CAlienSwarm );

BEGIN_NETWORK_TABLE_NOBASE( CAlienSwarm, DT_ASWGameRules )
	#ifdef CLIENT_DLL
		RecvPropInt(RECVINFO(m_iGameState)),
		RecvPropInt(RECVINFO(m_iSpecialMode)),
		RecvPropBool(RECVINFO(m_bMissionSuccess)),
		RecvPropBool(RECVINFO(m_bMissionFailed)),
		RecvPropInt(RECVINFO(m_nLocationID)),
		RecvPropInt(RECVINFO(m_iMissionDifficulty) ),
		RecvPropInt(RECVINFO(m_iSkillLevel) ),
		RecvPropInt(RECVINFO(m_iCurrentVoteYes) ),
		RecvPropInt(RECVINFO(m_iCurrentVoteNo) ),
		RecvPropInt(RECVINFO(m_iCurrentVoteType) ),
		RecvPropString(RECVINFO(m_szCurrentVoteDescription) ),
		RecvPropFloat(RECVINFO(m_fVoteEndTime)),
		RecvPropBool(RECVINFO(m_bMissionRequiresTech)),
		RecvPropBool(RECVINFO(m_bCheated)),
		RecvPropInt(RECVINFO(m_iUnlockedModes)),
		RecvPropFloat(RECVINFO(m_fPreventStimMusicTime)),
		RecvPropFloat(RECVINFO(m_flStimEndTime)),
		RecvPropFloat(RECVINFO(m_flStartStimTime)),
		RecvPropEHandle(RECVINFO(m_hStartStimPlayer)),
		RecvPropTime(RECVINFO( m_fForceReadyTime ) ),
	#else
		SendPropInt(SENDINFO(m_iGameState), 8, SPROP_UNSIGNED ),
		SendPropInt(SENDINFO(m_iSpecialMode), 3, SPROP_UNSIGNED),
		SendPropBool(SENDINFO(m_bMissionSuccess)),
		SendPropBool(SENDINFO(m_bMissionFailed)),
		SendPropInt(SENDINFO(m_nLocationID)),
		SendPropInt(SENDINFO(m_iMissionDifficulty) ),
		SendPropInt(SENDINFO(m_iSkillLevel) ),
		SendPropInt(SENDINFO(m_iCurrentVoteYes) ),
		SendPropInt(SENDINFO(m_iCurrentVoteNo) ),
		SendPropInt(SENDINFO(m_iCurrentVoteType) ),
		SendPropString(SENDINFO(m_szCurrentVoteDescription) ),
		SendPropFloat(SENDINFO(m_fVoteEndTime) ),
		SendPropBool(SENDINFO(m_bMissionRequiresTech)),
		SendPropBool(SENDINFO(m_bCheated)),
		SendPropInt(SENDINFO(m_iUnlockedModes), 4, SPROP_UNSIGNED ),
		SendPropFloat(SENDINFO(m_fPreventStimMusicTime), 0, SPROP_NOSCALE),
		SendPropFloat(SENDINFO(m_flStimEndTime), 0, SPROP_NOSCALE),
		SendPropFloat(SENDINFO(m_flStartStimTime), 0, SPROP_NOSCALE),
		SendPropEHandle(SENDINFO(m_hStartStimPlayer)),
		SendPropTime( SENDINFO( m_fForceReadyTime ) ),
	#endif
END_NETWORK_TABLE()

BEGIN_DATADESC( CAlienSwarmProxy )
	DEFINE_KEYFIELD( m_iSpeedrunTime, FIELD_INTEGER, "speedruntime" ),
	DEFINE_KEYFIELD( m_iSpeedrunTimeSingleplayer, FIELD_INTEGER, "speedruntimesp" ),
	DEFINE_KEYFIELD( m_iMapDifficultyModifier, FIELD_INTEGER, "difficultymodifier" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( asw_gamerules, CAlienSwarmProxy );
IMPLEMENT_NETWORKCLASS_ALIASED( AlienSwarmProxy, DT_AlienSwarmProxy )

#ifdef CLIENT_DLL
	void RecvProxy_ASWGameRules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
	{
		CAlienSwarm *pRules = ASWGameRules();
		Assert( pRules );
		*pOut = pRules;
	}

	BEGIN_RECV_TABLE( CAlienSwarmProxy, DT_AlienSwarmProxy )
		RecvPropDataTable( "asw_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_ASWGameRules ), RecvProxy_ASWGameRules )		
	END_RECV_TABLE()
#else
	void* SendProxy_ASWGameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
	{
		CAlienSwarm *pRules = ASWGameRules();
		Assert( pRules );
		pRecipients->SetAllRecipients();
		return pRules;
	}

	BEGIN_SEND_TABLE( CAlienSwarmProxy, DT_AlienSwarmProxy )
		SendPropDataTable( "asw_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_ASWGameRules ), SendProxy_ASWGameRules )
	END_SEND_TABLE()
#endif


// shared ammo definition
// JAY: Trying to make a more physical bullet response
#define BULLET_MASS_GRAINS_TO_LB(grains)	(0.002285*(grains)/16.0f)
#define BULLET_MASS_GRAINS_TO_KG(grains)	lbs2kg(BULLET_MASS_GRAINS_TO_LB(grains))

// exaggerate all of the forces, but use real numbers to keep them consistent
#define BULLET_IMPULSE_EXAGGERATION			3.5
// convert a velocity in ft/sec and a mass in grains to an impulse in kg in/s
#define BULLET_IMPULSE(grains, ftpersec)	((ftpersec)*12*BULLET_MASS_GRAINS_TO_KG(grains)*BULLET_IMPULSE_EXAGGERATION)

CAmmoDef *GetAmmoDef()
{
	return GetASWAmmoDef();
}

CASW_AmmoDef *GetASWAmmoDef()
{
	static CASW_AmmoDef def;
	static bool bInitted = false;

	if ( !bInitted )
	{
		bInitted = true;
		// asw ammo
		//				name				damagetype					tracertype				player dmg		npc damage		carry				physics force impulse		flags	ammo classname
		// rifle
		def.AddAmmoType("ASW_R",			DMG_BULLET,					TRACER_LINE,			"ammo_dummy",	"ammo_dummy",	"sk_max_asw_r",		BULLET_IMPULSE(200, 1225),	0, "asw_ammo_rifle" );
		// autogun
		def.AddAmmoType("ASW_AG",			DMG_BULLET,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"sk_max_asw_ag",	BULLET_IMPULSE(200, 1225),	0, "asw_ammo_autogun" );
		// shotgun/vindicator
		def.AddAmmoType("ASW_SG",			DMG_BULLET | DMG_BUCKSHOT,	TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"sk_max_asw_sg",	BULLET_IMPULSE(200, 1225),	0, "asw_ammo_shotgun" );
		// fuel (flamer/chainsaw)
		def.AddAmmoType("ASW_F",			DMG_BURN,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"sk_max_asw_f",		BULLET_IMPULSE(200, 1225),	0, "asw_ammo_fuel" );
		// pistol/PDW
		def.AddAmmoType("ASW_P",			DMG_BULLET,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"sk_max_asw_p",		BULLET_IMPULSE(200, 1225),	0, "asw_ammo_pistol" );
		// charges (railgun/mininglaser)
		def.AddAmmoType("ASW_RG",			DMG_SONIC,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"sk_max_asw_rg",	BULLET_IMPULSE(200, 1225),	0, "asw_ammo_railgun"  );
		// explosive ammo (grenade launcher/flechette launcher)
		def.AddAmmoType("ASW_EXP",			DMG_BURN,					TRACER_NONE,			"ammo_dummy",	"ammo_dummy",	"sk_max_asw_g",		BULLET_IMPULSE(200, 1225),	0, "asw_ammo_explosive" );

		// medkit
		def.AddAmmoType("ASW_MEDKIT",		DMG_SONIC,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"ammo_dummy",		BULLET_IMPULSE(200, 1225),	0 );
		// welder
		def.AddAmmoType("ASW_WELDER",		DMG_SONIC,					TRACER_LINE_AND_WHIZ,	"ammo_dummy",	"ammo_dummy",	"ammo_dummy",		BULLET_IMPULSE(200, 1225),	0 );		

		// Quest Item
		def.AddAmmoType("ASW_QUEST_ITEM",	DMG_GENERIC,				TRACER_NONE,			"ammo_dummy",	"ammo_dummy",	"ammo_dummy",		0,							0, "asw_ammo_quest_item" );

		// Generic consumable ammo (test)
		def.AddAmmoType("ASW_GC",		DMG_BULLET,						TRACER_NONE,			"ammo_dummy",	"ammo_dummy",	"ammo_dummy",		0,							0 );
		// Generic consumable bullet ammo (test)
		def.AddAmmoType("ASW_GC_BUL",			DMG_BULLET,				TRACER_LINE,			"ammo_dummy",	"ammo_dummy",	"ammo_dummy",		BULLET_IMPULSE(200, 1225),	0 );
	}

	return &def;
}

static CViewVectors g_ASWViewVectors(
	Vector( 0, 0, 66 ),		//VEC_VIEW (m_vView) eye position

	Vector(-20, -20, 0 ),	//VEC_HULL_MIN (m_vHullMin) hull min
	Vector( 20,  20, 72 ),	//VEC_HULL_MAX (m_vHullMax) hull max

	Vector(-20, -20, 0 ),	//VEC_DUCK_HULL_MIN (m_vDuckHullMin) duck hull min
	Vector( 20,  20, 36 ),	//VEC_DUCK_HULL_MAX	(m_vDuckHullMax) duck hull max
	Vector( 0, 0, 28 ),		//VEC_DUCK_VIEW		(m_vDuckView) duck view

	Vector( -10, -10, -10 ),	//VEC_OBS_HULL_MIN	(m_vObsHullMin) observer hull min
	Vector(  10,  10,  10 ),	//VEC_OBS_HULL_MAX	(m_vObsHullMax) observer hull max

	Vector( 0, 0, 14 )		//VEC_DEAD_VIEWHEIGHT (m_vDeadViewHeight) dead view height
);							


const CViewVectors *CAlienSwarm::GetViewVectors() const
{
	return &g_ASWViewVectors;
}

bool CAlienSwarm::ShouldCollide( int collisionGroup0, int collisionGroup1 )
{	
	if ( collisionGroup0 > collisionGroup1 )
	{
		// swap so that lowest is always first
		int tmp = collisionGroup0;
		collisionGroup0 = collisionGroup1;
		collisionGroup1 = tmp;
	}

	//Msg("ShouldCollide %d / %d\n", collisionGroup0, collisionGroup1);
	//return false;
	//if (collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN || collisionGroup1 == ASW_COLLISION_GROUP_BIG_ALIEN)
	//{
		//Msg("ShouldCollide %d / %d (bigalien=%d, player=%d, playermove=%d, pred=%d)\n", collisionGroup0, collisionGroup1, ASW_COLLISION_GROUP_BIG_ALIEN,
			//COLLISION_GROUP_PLAYER, COLLISION_GROUP_PLAYER_MOVEMENT, ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION);
	//}

	// HL2 treats movement and tracing against players the same, so just remap here
	if ( collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT )
	{
		collisionGroup0 = COLLISION_GROUP_PLAYER;
	}

	if( collisionGroup1 == COLLISION_GROUP_PLAYER_MOVEMENT )
	{
		collisionGroup1 = COLLISION_GROUP_PLAYER;
	}

	// body-snatchers don't collide with other aliens and otherwise act like hl2_collision_group_antlion
	/*
	if ( collisionGroup1 == ASW_COLLISION_GROUP_BODY_SNATCHER )
	{
		if ( collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN	||
			 collisionGroup0 == ASW_COLLISION_GROUP_EGG			||
			 collisionGroup0 == HL2COLLISION_GROUP_ANTLION		||
			 collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB		|| 
			 collisionGroup0 == HL2COLLISION_GROUP_HOUNDEYE		||
			 collisionGroup0 == COLLISION_GROUP_NPC	 )
		{
			return false;
		}
		else
		{
			collisionGroup1 = HL2COLLISION_GROUP_ANTLION;
			if ( collisionGroup0 > collisionGroup1 )
			{
				// swap so that lowest is always first
				int tmp = collisionGroup0;
				collisionGroup0 = collisionGroup1;
				collisionGroup1 = tmp;
			}
		}
	}
	*/

	/*
	// aliens shouldn't walk into players (but will this make them get stuck? - might need some extra push out stuff for em)
	if ((collisionGroup0 == HL2COLLISION_GROUP_ANTLION || collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN)
		&& collisionGroup1 == COLLISION_GROUP_PLAYER)
	{
		//Msg("  dropping out at the obvious spot\n");
		return true;
	}
	else
	{
		//Msg(" not dropping out at the obvious spot\n");
	}
	*/

	// grubs don't collide with one another
	/*
	if (collisionGroup0 == HL2COLLISION_GROUP_HOUNDEYE
		&& collisionGroup1 == HL2COLLISION_GROUP_HOUNDEYE)
	{
		//Msg("Skipped houndeye col\n");
		return false;
	}
	*/
/*
	// grubs don't collide with marines
	if (collisionGroup0 == HL2COLLISION_GROUP_HOUNDEYE
			&& collisionGroup1 == COLLISION_GROUP_PLAYER)
	{
		//Msg("COL:%d ", collisionGroup0 );
		return false;
	}

	if (collisionGroup1 == HL2COLLISION_GROUP_HOUNDEYE)
	{
		//Msg("COL:%d ", collisionGroup0 );
		return false;
	}
*/
	// asw test, let drones pass through one another
	/*
#ifndef CLIENT_DLL
	if ((collisionGroup0 == HL2COLLISION_GROUP_ANTLION || collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN)
			&& collisionGroup1 == HL2COLLISION_GROUP_ANTLION && asw_springcol.GetBool())
			return false;
#endif

	if (collisionGroup0 == ASW_COLLISION_GROUP_BLOB_TINY && collisionGroup1 == ASW_COLLISION_GROUP_BLOB_TINY )
		return false;
	*/

	// players don't collide with buzzers (since the buzzers use vphysics collision and that makes the player get stuck)
	if (collisionGroup0 == COLLISION_GROUP_PLAYER && collisionGroup1 == ASW_COLLISION_GROUP_BUZZER)
		return false;

	// this collision group only blocks drones
	if (collisionGroup1 == ASW_COLLISION_GROUP_BLOCK_ALIENS)
	{
		if ( collisionGroup0 == HL2COLLISION_GROUP_ANTLION || collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN || collisionGroup0 == COLLISION_GROUP_NPC || collisionGroup0 == COLLISION_GROUP_NONE )
			return true;
		else
			return false;
	}

	// asw: player (marine) doesn't collide with other players (marines)
	//  and doesn't collide with aliens either, in multiplayer games
	if (gpGlobals->maxClients > 1 && !asw_marine_collision.GetBool())
	{
		if (collisionGroup0 == COLLISION_GROUP_PLAYER && collisionGroup1 == COLLISION_GROUP_PLAYER)
		{
			return false;
		}
		//if (collisionGroup0 == COLLISION_GROUP_PLAYER)
		//{
			//if (collisionGroup1 == COLLISION_GROUP_NPC ||
				//collisionGroup1 == HL2COLLISION_GROUP_ANTLION ||
				//collisionGroup1 == COLLISION_GROUP_PLAYER)
				//return false;
		//}
	}

	// eggs and parasites don't collide
	if (collisionGroup1 == ASW_COLLISION_GROUP_EGG
		&& collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB)
		return false;

	// eggs and aliens don't collide
	if (collisionGroup1 == ASW_COLLISION_GROUP_EGG
		&& collisionGroup0 == COLLISION_GROUP_NPC)
		return false;
	
	// so our parasites don't stop gibs from flying out of people alongside them
	if (collisionGroup0 == COLLISION_GROUP_DEBRIS
		&& collisionGroup1 == HL2COLLISION_GROUP_HEADCRAB)
		return false;

	// parasites don't get blocked by big aliens
	if (collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB
		&& collisionGroup1 == ASW_COLLISION_GROUP_BIG_ALIEN)
		return false;

	// turn our prediction collision into normal player collision and pass it up
	if (collisionGroup0 == ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION)
		collisionGroup0 = COLLISION_GROUP_PLAYER;
	if (collisionGroup1 == ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION)
		collisionGroup1 = COLLISION_GROUP_PLAYER;

	// grubs don't collide with zombies, aliens or marines
	if (collisionGroup1 == HL2COLLISION_GROUP_HOUNDEYE &&
		(collisionGroup0 == COLLISION_GROUP_PLAYER ||
		 collisionGroup0 == COLLISION_GROUP_NPC))
		
	{
		return false;
	}
	if (collisionGroup0 == HL2COLLISION_GROUP_HOUNDEYE)
	{
		if (collisionGroup1 == HL2COLLISION_GROUP_ANTLION ||
			collisionGroup1 == COLLISION_GROUP_PLAYER ||
			collisionGroup1 == ASW_COLLISION_GROUP_BIG_ALIEN )
		return false;
	}

	if ( collisionGroup1 == ASW_COLLISION_GROUP_SHOTGUN_PELLET )
	{
		if ( collisionGroup0 == ASW_COLLISION_GROUP_SHOTGUN_PELLET || 
			collisionGroup0 == COLLISION_GROUP_WEAPON ||
			collisionGroup0 == COLLISION_GROUP_PROJECTILE )
		{
			return false;
		}
	}

	if ( collisionGroup1 == ASW_COLLISION_GROUP_ALIEN_MISSILE )
	{
		if ( collisionGroup0 == COLLISION_GROUP_NPC ||
			collisionGroup0 == ASW_COLLISION_GROUP_SHOTGUN_PELLET || 
			collisionGroup0 == COLLISION_GROUP_WEAPON ||
			collisionGroup0 == COLLISION_GROUP_PROJECTILE ||
			collisionGroup0 == ASW_COLLISION_GROUP_ALIEN_MISSILE )
		{
			return false;
		}
	}

	if ( collisionGroup1 == ASW_COLLISION_GROUP_PLAYER_MISSILE )
	{
		if ( collisionGroup0 == ASW_COLLISION_GROUP_PLAYER_MISSILE ||
			collisionGroup0 == ASW_COLLISION_GROUP_SHOTGUN_PELLET || 
			collisionGroup0 == COLLISION_GROUP_DEBRIS || 
			collisionGroup0 == COLLISION_GROUP_WEAPON ||
			collisionGroup0 == COLLISION_GROUP_PROJECTILE ||
			collisionGroup0 == COLLISION_GROUP_PLAYER ||
			collisionGroup0 == ASW_COLLISION_GROUP_ALIEN_MISSILE )
		{
			return false;
		}
	}

	// fire wall pieces don't get blocked by aliens/marines
	
	if (collisionGroup1 == ASW_COLLISION_GROUP_IGNORE_NPCS)
	{
		if (collisionGroup0 == ASW_COLLISION_GROUP_EGG || collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB ||
			collisionGroup0 == HL2COLLISION_GROUP_ANTLION || collisionGroup0 == COLLISION_GROUP_PLAYER ||
			collisionGroup0 == COLLISION_GROUP_NPC || collisionGroup0 == COLLISION_GROUP_DEBRIS ||
			collisionGroup0 == ASW_COLLISION_GROUP_SHOTGUN_PELLET || collisionGroup0 == COLLISION_GROUP_DEBRIS
			|| collisionGroup0 == ASW_COLLISION_GROUP_IGNORE_NPCS || collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN)
		{
			return false;
		}
		else// if (collisionGroup0 == COLLISION_GROUP_NONE)	// we want it to collide with doors and things
			return true;
	}

	if (collisionGroup1 == ASW_COLLISION_GROUP_PASSABLE)
		return false;

	// HL2 collision rules

	//If collisionGroup0 is not a player then NPC_ACTOR behaves just like an NPC.
	if ( collisionGroup1 == COLLISION_GROUP_NPC_ACTOR && collisionGroup0 != COLLISION_GROUP_PLAYER )
	{
		collisionGroup1 = COLLISION_GROUP_NPC;
	}

	/*
	if (collisionGroup0 == HL2COLLISION_GROUP_HOUNDEYE && collisionGroup1 == HL2COLLISION_GROUP_HOUNDEYE )
		return false;
		*/

	if ( ( collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB ) && ( collisionGroup1 == HL2COLLISION_GROUP_HEADCRAB ) )
		return false;

	// weapons and NPCs don't collide
	if ( collisionGroup0 == COLLISION_GROUP_WEAPON && (collisionGroup1 >= HL2COLLISION_GROUP_FIRST_NPC && collisionGroup1 <= HL2COLLISION_GROUP_LAST_NPC ) )
		return false;

	//players don't collide against NPC Actors.
	//I could've done this up where I check if collisionGroup0 is NOT a player but I decided to just
	//do what the other checks are doing in this function for consistency sake.
	if ( collisionGroup1 == COLLISION_GROUP_NPC_ACTOR && collisionGroup0 == COLLISION_GROUP_PLAYER )
		return false;

	// In cases where NPCs are playing a script which causes them to interpenetrate while riding on another entity,
	// such as a train or elevator, you need to disable collisions between the actors so the mover can move them.
	if ( collisionGroup0 == COLLISION_GROUP_NPC_SCRIPTED && collisionGroup1 == COLLISION_GROUP_NPC_SCRIPTED )
		return false;

	// Only let projectile blocking debris collide with grenades
	if ( collisionGroup0 == COLLISION_GROUP_DEBRIS_BLOCK_PROJECTILE && ( collisionGroup1 == ASW_COLLISION_GROUP_GRENADES || collisionGroup1 == ASW_COLLISION_GROUP_NPC_GRENADES ) )
		return true;

	// Grenades hit everything but debris, weapons, other projectiles and marines
	if ( collisionGroup1 == ASW_COLLISION_GROUP_GRENADES )
	{
		if ( collisionGroup0 == COLLISION_GROUP_DEBRIS || 
			collisionGroup0 == COLLISION_GROUP_WEAPON ||
			collisionGroup0 == COLLISION_GROUP_PROJECTILE ||
			collisionGroup0 == COLLISION_GROUP_PLAYER )
		{
			return false;
		}
	}

	if ( collisionGroup1 == ASW_COLLISION_GROUP_NPC_GRENADES )
	{
		if ( collisionGroup0 == COLLISION_GROUP_DEBRIS || 
			collisionGroup0 == COLLISION_GROUP_WEAPON ||
			collisionGroup0 == COLLISION_GROUP_PROJECTILE ||
			collisionGroup0 == ASW_COLLISION_GROUP_EGG ||
			collisionGroup0 == ASW_COLLISION_GROUP_BIG_ALIEN ||
			collisionGroup0 == ASW_COLLISION_GROUP_BUZZER ||
			collisionGroup0 == ASW_COLLISION_GROUP_BODY_SNATCHER ||
			collisionGroup0 == ASW_COLLISION_GROUP_BLOB_TINY )
		{
			return false;
		}
	}

	// none of the alien types collide with each other (using soft collision instead)
	if ( IsAlienCollisionGroup( collisionGroup0 ) && IsAlienCollisionGroup( collisionGroup1 ) )
	{
		return false;
	}

	return BaseClass::ShouldCollide( collisionGroup0, collisionGroup1 ); 
}

CBaseCombatWeapon *CAlienSwarm::GetNextBestWeapon( CBaseCombatCharacter *pPlayer, CBaseCombatWeapon *pCurrentWeapon )
{
	// can only autoswitch to primary/secondary or extra item
	// just autoswitch to them in order
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pPlayer);
	if ( !pMarine )
		return NULL;

	for ( int i = 0; i <= GetEndInventoryEquipSlot() ; i++ )
	{
		CASW_Weapon *pWeapon = pMarine->GetASWWeapon( i );
		if ( !pWeapon )
			continue;

		CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
		if ( pItem && !pItem->IsUsableByMarineClass( pMarine ) )
			continue;

		return pWeapon;
	}

	return NULL;
}

Color CAlienSwarm::GetAttributeColoring( CScriptCreatedAttribute *pAttribute )
{
	Color color = Color( 255, 255, 255, 255 );

	if ( !pAttribute )
		return color;

	attribute_scriptfile_data *pAttributeData = pAttribute->GetStaticData();
	if ( !pAttributeData )
		return color;

	const char *nAttributeGroup =  pAttributeData->pKVAttribute->GetString( "group", NULL );

	return GetAttributeColoring( nAttributeGroup );
}

Color CAlienSwarm::GetAttributeColoring( const char *szAttributeGroup )
{
	Color color = Color( 255, 255, 255, 255 );

	if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_damage" )  )
		color = Color( 250, 192, 144, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_fire_rate" )  )
		color = Color( 219, 237, 227, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_reload_time" )  )
		color = Color( 205, 212, 190, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_critical_fast_reload" )  )
		color = Color( 196, 190, 180, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_clip_size" )  )
		color = Color( 235, 233, 203, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_xp_earned" )  )
		color = Color( 165, 92, 226, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_money_earned" )  )
		color = Color( 0, 176, 80, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_fire_damage" ) || !Q_strcmp (  szAttributeGroup  ,  "attrib_crit_reload_fire" )  )
		color = Color( 255, 128, 0, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_explosive" )  )
		color = Color( 170, 100, 32, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_electric_damage" ) || !Q_strcmp (  szAttributeGroup  ,  "attrib_crit_reload_shock" )  )
		color = Color( 255, 255, 0, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_freeze_damage" ) || !Q_strcmp (  szAttributeGroup  ,  "attrib_crit_reload_freeze" )  )
		color = Color( 0, 255, 255, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_chem_damage" ) || !Q_strcmp (  szAttributeGroup  ,  "attrib_crit_reload_chem" )  )
		color = Color( 146, 240, 30, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_piercing" )  )
		color = Color( 117, 146, 60, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_critical_hit" ) || !Q_strcmp (  szAttributeGroup  ,  "attrib_crit_reload_normal" )  )
		color = Color( 255, 0, 0, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_firewall_length" )  )
		color = Color( 255, 51, 0, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_stim_duration" )  )
		color = Color( 157, 242, 80, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_damage_vs_flying" )  )
		color = Color( 197, 190, 151, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_damage_vs_doors" )  )
		color = Color( 157, 170, 30, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_buff_power" )  )
		color = Color( 252, 180, 213, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_buff_duration" )  )
		color = Color( 141, 180, 227, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_scanner_radius" )  )
		color = Color( 83, 142, 213, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_flare_duration" )  )
		color = Color( 149, 215, 179, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_heal_speed" )  )
		color = Color( 242, 221, 220, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_passive_regen" )  )
		color = Color( 204, 192, 218, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_build_speed" )  )
		color = Color( 83, 142, 213, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_hack_speed" )  )
		color = Color( 51, 204, 255, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_xenowound_cure" )  )
		color = Color( 204, 153, 255, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_heal_amount" )  )
		color = Color( 153, 102, 255, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_health" )  )
		color = Color( 255, 51, 153, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_agility" )  )
		color = Color( 255, 124, 128, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_armor" )  )
		color = Color( 240, 240, 240, 255 );
	else if ( !Q_strcmp (  szAttributeGroup  ,  "attrib_melee_damage" )  )
		color = Color( 254, 218, 118, 255 );

	return color;
}

Color CAlienSwarm::GetCritIconColoring( int iCritType )
{
	Color color = Color( 255, 255, 255, 255 );

	switch ( iCritType )
	{
	case ASW_ATT_DMG_CRIT:
		return GetAttributeColoring( "attrib_critical_hit" );
		break;
	case ASW_ATT_DMG_FIRE:
		return GetAttributeColoring( "attrib_fire_damage" );
		break;
	case ASW_ATT_DMG_CHEM:
		return GetAttributeColoring( "attrib_chem_damage" );
		break;
	case ASW_ATT_DMG_ELECTRIC:
		return GetAttributeColoring( "attrib_electric_damage" );
		break;
	case ASW_ATT_DMG_FREEZE:
		return GetAttributeColoring( "attrib_freeze_damage" );
		break;
	}

	return color;
}

float CAlienSwarm::GetWeaponDPS( float flDamage, float flFireRate ) //float flReloadTime, float flMaxClip, float flPellets
{
	// removing the full DPS calculation which considers reloadtime, max clip and pellets
	//float flTotalTime = ((flMaxClip*flFireRate) + flReloadTime);
	//float fltemp = ( (flMaxClip*flPellets) / flTotalTime ) * flDamage;

	float flDPS = (((1 / flFireRate) * 5) * flDamage) / 5;

	return flDPS;
}

float CAlienSwarm::GetBaseWeaponDPS( CASWScriptCreatedItem* pItem )
{
	if ( !pItem )
		return 0;

	float flDamage		= pItem->GetBaseDamage();
	float flFireRate	= MAX( 0.01, pItem->GetBaseFireRate() );
	//float flReloadTime	= MAX( 0.01, pItem->GetBaseReloadTime() );
	//float flMaxClip		= MAX( 1, pItem->GetBaseMaxClip1() );
	//float flPellets		= MAX( 1, pItem->GetBaseNumPellets() );

	return GetWeaponDPS( flDamage, flFireRate );  // flReloadTime, flMaxClip, flPellets	
}

float CAlienSwarm::GetModifiedWeaponDPS( CASWScriptCreatedItem* pItem )
{
	if ( !pItem )
		return 0;

	float flDamage = GetTotalWeaponDamage( pItem->GetBaseDamage(), NULL, pItem );

	float flFireRate = MAX( 0.001, pItem->GetAppliedAttributeValue( pItem->GetBaseFireRate(), "mod_fire_rate" ) );
	//float flReloadTime = MAX( 0.001, pItem->GetAppliedAttributeValue( pItem->GetBaseReloadTime(), "mod_reload_time" ) );
	//float flMaxClip = MAX( 1, pItem->GetAppliedAttributeValue( pItem->GetBaseMaxClip1(), "mod_clip_size" ) );
	//float flPellets  = MAX( 1, pItem->GetBaseNumPellets() );

	return GetWeaponDPS( flDamage, flFireRate ); //, flReloadTime, flMaxClip, flPellets
}

float CAlienSwarm::GetTotalWeaponDamage( float flDamage, CASW_Weapon *pWeapon, CASWScriptCreatedItem* pItem, CBaseEntity *pTarget )
{
	// we're passing in a target for when we support resistances so we can skip damage of a certain type

	if ( !pWeapon && !pItem )
		return 0;

	if ( flDamage == 0 )
	{
		if ( pWeapon )
			flDamage = pWeapon->m_flDamage;
		else	
			flDamage = pItem->GetBaseDamage();
	}
	
	//------ GENERIC --------
	if ( pWeapon )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flDamage, mod_damage );
	}
	else if ( pItem )
	{
		flDamage = pItem->GetAppliedAttributeValue( pItem->GetBaseDamage(), "mod_damage" );
	}
	//--------------------
	
	float flStartDamage = flDamage;

	// this is the number that we want to mod
	float flModdedDamage = flStartDamage;

	//------ FIRE --------
	if ( pWeapon )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flModdedDamage, mod_fire_damage );
	}
	else if ( pItem )
	{
		flModdedDamage = pItem->GetAppliedAttributeValue( flStartDamage, "mod_fire_damage" );
	}
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;
	//--------------------

	//------ ELECTRIC ------
	if ( pWeapon )
	{	
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flModdedDamage, mod_electric_damage );
	}
	else if ( pItem )
	{
		flModdedDamage = pItem->GetAppliedAttributeValue( flStartDamage, "mod_electric_damage" );
	}
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;
	//----------------------

	//------ FREEZE ------
	if ( pWeapon )
	{	
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flModdedDamage, mod_freeze_damage );
	}
	else if ( pItem )
	{
		flModdedDamage = pItem->GetAppliedAttributeValue( flStartDamage, "mod_freeze_damage" );
	}
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;
	//----------------------

	//------ FREEZE ------
	if ( pWeapon )
	{	
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flModdedDamage, mod_chem_damage );
	}
	else if ( pItem )
	{
		flModdedDamage = pItem->GetAppliedAttributeValue( flStartDamage, "mod_chem_damage" );
	}
	if ( flModdedDamage > flStartDamage )
		flDamage += flModdedDamage - flStartDamage;
	//----------------------

	return flDamage;
}

void CAlienSwarm::CreateStandardEntities( void )
{

#ifndef CLIENT_DLL
	// Create the entity that will send our data to the client.

	BaseClass::CreateStandardEntities();

#ifdef _DEBUG
	CBaseEntity *pEnt = 
#endif
	CBaseEntity::Create( "asw_gamerules", vec3_origin, vec3_angle );
	Assert( pEnt );
#endif
}

// return true if our marine is using a weapon that can autoaim at flares
//  and if the target is inside a flare radius
bool CAlienSwarm::CanFlareAutoaimAt(CASW_Marine* pMarine, CBaseEntity *pEntity)
{
	if (!pMarine || !pEntity || !g_pHeadFlare)
		return false;

	CASW_Weapon* pWeapon = pMarine->GetActiveASWWeapon();
	if (!pWeapon)
		return false;

	if (!pWeapon->ShouldFlareAutoaim())
		return false;

	// only aim at certain classes
	CAI_BaseNPC* pNPC = dynamic_cast<CAI_BaseNPC*>(pEntity);
	//CASW_SimpleAI* pAI = dynamic_cast<CASW_SimpleAI*>(pEntity);
	//if (!pNPC && !pAI)
	if (!pNPC)
		return false;

	// go through all our flares and check if this entity is inside any of them
	CASW_Flare_Projectile* pFlare = g_pHeadFlare;
	float dist = 0;
	Vector diff;
	while (pFlare!=NULL)
	{
		diff = pEntity->GetAbsOrigin() - pFlare->GetAbsOrigin();
		dist = diff.Length();
		if (dist <= asw_flare_autoaim_radius.GetFloat())
			return true;

		pFlare = pFlare->m_pNextFlare;
	}

	return false;
}

extern bool IsExplosionTraceBlocked( trace_t *ptr );


void CAlienSwarm::RefreshSkillData( bool forceUpdate )
{
#ifndef CLIENT_DLL
	if ( !forceUpdate )
	{
		if ( GlobalEntity_IsInTable( "skill.cfg" ) )
			return;
	}
	GlobalEntity_Add( "skill.cfg", STRING(gpGlobals->mapname), GLOBAL_ON );
	char	szExec[256];

	ConVar const *skill = cvar->FindVar( "asw_skill" );

	SetSkillLevel( skill ? skill->GetInt() : 1 );

	// HL2 current only uses one skill config file that represents MEDIUM skill level and
	// synthesizes EASY and HARD. (sjb)
	Q_snprintf( szExec,sizeof(szExec), "exec skill_manifest.cfg\n" );

	engine->ServerCommand( szExec );
	engine->ServerExecute();
#endif // not CLIENT_DLL
}

// FIXME: We need to store this data in a spreadsheet!
int g_GameRules_ObjectiveXPBaseTiers[] =
{
	100,
	200,
	500,
	1000,
	2000
};

float CAlienSwarm::GetObjectiveXPForTier( int nTier )
{
	Assert( nTier >= 0 && nTier < sizeof( g_GameRules_ObjectiveXPBaseTiers ) / sizeof( *g_GameRules_ObjectiveXPBaseTiers ) );
	return g_GameRules_ObjectiveXPBaseTiers[ nTier ] * GetMissionDifficulty();
}

bool CAlienSwarm::IsMultiplayer()
{
	return gpGlobals->maxClients > 1;
}

bool CAlienSwarm::MarineCanPickupAmmo(CASW_Marine *pMarine, CASW_Ammo *pAmmo)
{
	if (!pMarine || !pAmmo)
		return false;

	// always allow quest items to be picked up
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>(pAmmo->GetAttributeContainer()->GetItem());
	if ( pItem && pItem->IsQuestItem() )
		return true;

	int iGuns = pMarine->GetNumberOfWeaponsUsingAmmo(pAmmo->m_iAmmoIndex);
	if (iGuns <= 0 )
	{
		// just show the name of the ammo, without the 'take'
#ifdef CLIENT_DLL
		Q_snprintf(m_szEquipDenial, sizeof(m_szEquipDenial), "%s", pAmmo->m_szNoGunText);
#endif
		return false;
	}

	if ( pAmmo->m_iAmmoIndex < 0 || pAmmo->m_iAmmoIndex >= MAX_AMMO_SLOTS )
		return false;

	int iMax = GetAmmoDef()->MaxCarry(pAmmo->m_iAmmoIndex, pMarine ) * iGuns;
	int iAdd = MIN( 1, iMax - pMarine->GetAmmoCount(pAmmo->m_iAmmoIndex) );
	if ( iAdd < 1 )
	{
#ifdef CLIENT_DLL
		Q_snprintf(m_szEquipDenial, sizeof(m_szEquipDenial), "%s", pAmmo->m_szAmmoFullText);
#endif
		return false;
	}

	return true;
}

bool CAlienSwarm::MarineHasRoomInAmmoBag(CASW_Marine *pMarine, int iAmmoIndex)
{
	if (!pMarine)
		return false;

	if ( iAmmoIndex < 0 || iAmmoIndex >= MAX_AMMO_SLOTS )
		return false;

	CASW_Weapon_Ammo_Bag *pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetWeapon(0 ));
	if (pBag)
	{
		if (pBag->HasRoomForAmmo(iAmmoIndex))
			return true;
	}

	pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetWeapon(1));
	if (pBag)
	{
		if (pBag->HasRoomForAmmo(iAmmoIndex))
			return true;
	}

	return false;
}

// Because of the initialization order, 
// we must init the random mission layout 
// PRE entity on the server and
// POST entity on the client,
// because the mapname isn't valid yet at preentity time on client
// but we need the layout object before we initialize entities on the server
void CAlienSwarm::InitializeRandomMissionLayoutAndOtherThingsFromMapName( const char *mapName )
{
	m_bIsIntro = ( !Q_strnicmp( mapName, "intro_", 6 ) );
	m_bIsOutro = ( !Q_strnicmp( mapName, "outro_", 6 ) );
	m_bIsTutorial = ( !Q_strnicmp( mapName, "tutorial", 8 ) );
	m_bIsLobby = ( !Q_strnicmp( mapName, "Lobby", 5 ) );
	m_bRandomMap = ( !Q_strnicmp( mapName, "output", 6 ) || !Q_strnicmp( mapName, "gridrandom", 10 ) );
}



void CAlienSwarm::LevelInitPreEntity()
{
	// check if we're the intro/outro map
#ifdef CLIENT_DLL
	// nothing
#else
	char mapName[255];
	Q_strcpy( mapName, STRING(gpGlobals->mapname) );
	InitializeRandomMissionLayoutAndOtherThingsFromMapName( mapName );

	// hack to reinit squirrel tables until we can get them persistenting across level loads
	ASWNPCData()->LoadTierTables();
#endif

}

void CAlienSwarm::LevelInitPostEntity()
{
	
	// check if we're the intro/outro map
	char mapName[255];
#ifdef CLIENT_DLL
	Q_FileBase( engine->GetLevelName(), mapName, sizeof(mapName) );	
	InitializeRandomMissionLayoutAndOtherThingsFromMapName( mapName );
#else
	Q_strcpy( mapName, STRING(gpGlobals->mapname) );
	g_pAINetworkManager->GetEditOps()->DrawHull( HULL_MEDIUMBIG );	// default to viewing alien drone connections
	m_bCreateItemStores = asw_force_store.GetBool();
#endif
	
	if ( missionchooser && missionchooser->RandomMissions() )
	{
		missionchooser->RandomMissions()->LevelInitPostEntity( mapName );

#ifdef CLIENT_DLL
		IGameEvent *event = gameeventmanager->CreateEvent( "game_newmaplayout" );
		if ( event )
		{
			event->SetString( "mapname", mapName );
			gameeventmanager->FireEventClientSide( event );
		}
#endif
	}

#ifndef CLIENT_DLL
	bPlayedBlipSpeech = false;

	// check launch options
	m_bQuickStart = false;
	m_bEditingMap = false;
	KeyValues *pLaunchOptions = engine->GetLaunchOptions();
	if ( pLaunchOptions )
	{
		for ( KeyValues *pKey = pLaunchOptions->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
		{
			Msg( "Launch options key = %s\n", pKey->GetString() ? pKey->GetString() : "NULL" );
			if ( !Q_stricmp( pKey->GetString(), "edit" ) )
			{
				asw_random_weapons.SetValue( 0 );
				m_bQuickStart = true;
				m_bEditingMap = true;
			}
			else if ( !Q_stricmp( pKey->GetString(), "quick" ) )
			{
				m_bQuickStart = true;
			}
		}
	}

	// create the game resource
	if (ASWGameResource()!=NULL)
	{
		Msg("ASW: ASWGameResource already exists, removing it\n");
		UTIL_Remove( ASWGameResource() );
	}
	
	CreateEntityByName( "asw_game_resource" );
	
	if (ASWGameResource() == NULL)
	{
		Msg("ASW: Error! Failed to create ASWGameResource\n");
		return;
	}

	// find the objective entities
	ASWGameResource()->FindObjectives();

	// make sure we're on easy mode for the tutorial
	if ( IsTutorialMap() )
	{
		asw_skill.SetValue( 0 );	
	}
	m_iSkillLevel = asw_skill.GetInt();
	OnSkillLevelChanged( m_iSkillLevel );

	// set available game modes
	if (MapScores())
	{
		m_iUnlockedModes = (MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_CARNAGE) ? ASW_SM_CARNAGE : 0 ) +
							(MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_UBER) ? ASW_SM_UBER : 0 ) +
							(MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_HARDCORE) ? ASW_SM_HARDCORE : 0 );
	}
	else
	{
		m_iUnlockedModes = 0;
	}
	
	if ( IsLobbyMap() )
	{
		SetGameState( ASW_GS_CAMPAIGNMAP );
		Msg("Setting game state to ASW_GS_CAMPAIGNMAP\n");
	}
	else 
	{
		SetGameState( ASW_GS_BRIEFING );
		SetMaxMarines();
		SetInitialGameMode();
	}	

	if ( GetMissionManager() )
	{
		GetMissionManager()->LevelInitPostEntity();
	}

	// create the burning system
	CASW_Burning *pFire = dynamic_cast<CASW_Burning*>(CreateEntityByName("asw_burning"));	
	pFire->Spawn();

	ConVar *var = (ConVar *)cvar->FindVar( "sv_cheats" );
	if (var)
	{
		m_bCheated = var->GetBool();
	}	

#ifdef GAME_DLL
	if ( missionchooser && missionchooser->RandomMissions() )
	{
		missionchooser->RandomMissions()->LevelInitPostEntity( mapName );
		
		KeyValues *pGenerationOptions = missionchooser->RandomMissions()->GetGenerationOptions();
		if ( !m_bCreateItemStores )
		{
			m_bCreateItemStores = ( pGenerationOptions && pGenerationOptions->GetBool( "ShowItemStore" ) );
		}
	}
#endif

	CreateAnnouncer();
#endif
}

int CAlienSwarm::TotalInfestDamage()
{
	if (IsHardcoreMode())
	{
		return 500;
	}
	return 100 + GetMissionDifficulty() * 25;

	// ASv1 Total infest damage = 90 + difficulty * 20;
	// Infest damage rate = Total infest damage / 20;
	//
	// i.e.:
	// 120 at difficulty 1	 -   6.0 damage/sec  - 2 full skill satchel heals.  ASv1: 1 medpack/satchel
	// 160 at difficulty 3   -   8.0 damage/sec   - 2 full skill satchel heals
	// 200 at difficulty 5	 -  10.0 damage/sec   - 3 full skill satchel heals  ASv1: 2 satchel heals
	// 240 at difficulty 7   -  12.0 damage/sec  - 3+ full skill satchel heals  ASv1: 3 satchel heals, if you get there instantly
	// 260 at difficulty 8   -  13.0 damage/sec  - 3+ full skill satchel heals  Can't outheal
	// 300 at difficulty 10  -  15.0 damage/sec  - 4- full skill satchel heals  Can't outheal  Can survive if healed by a level 3 xenowound marine if they're quick.
	//                                             (double number of heals needed for a 0 skill medic)
	//
	// Med satchel heals 4 health every 0.33 seconds, which is 12 hps/sec (same as ASv1)	
	// Med satchel heals 25 hps at skill 0, 65 hps at skill 5.
	// Med satchel has 4 to 9 charges.
	//  Giving a total hps healed for 1 satchel = 100 to 675
	//  Medkit heals 50 hps for normal marines and 50 to 80 for medics)
	// In ASv1 satchel healed 25 to 85.   Charges were: 6, 7 (at 3 star) or 8 (at 4 star+)
	// Giving a total hps healed for 1 satchel = 150 to 680
}

bool CAlienSwarm::ShouldPlayStimMusic()
{
	return (gpGlobals->curtime > m_fPreventStimMusicTime.Get());
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CAlienSwarm::Damage_IsTimeBased( int iDmgType )
{
	// Damage types that are time-based.
	return ( ( iDmgType & ( DMG_PARALYZE | DMG_NERVEGAS | DMG_RADIATION | DMG_DROWNRECOVER | DMG_ACID | DMG_SLOWBURN ) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CAlienSwarm::Damage_ShouldGibCorpse( int iDmgType )
{
	// Damage types that gib the corpse.
	return ( ( iDmgType & ( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB | DMG_INFEST ) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CAlienSwarm::Damage_NoPhysicsForce( int iDmgType )
{
	// Damage types that don't have to supply a physics force & position.
	int iTimeBasedDamage = Damage_GetTimeBased();
	return ( ( iDmgType & ( DMG_FALL | DMG_BURN | DMG_PLASMA | DMG_DROWN | iTimeBasedDamage | DMG_CRUSH | DMG_PHYSGUN | DMG_PREVENT_PHYSICS_FORCE | DMG_INFEST ) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iDmgType - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CAlienSwarm::Damage_ShouldNotBleed( int iDmgType )
{
	// Damage types that don't make the player bleed.
	return ( ( iDmgType & ( DMG_ACID ) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CAlienSwarm::Damage_GetTimeBased( void )
{
	int iDamage = ( DMG_PARALYZE | DMG_NERVEGAS | DMG_RADIATION | DMG_DROWNRECOVER | DMG_ACID | DMG_SLOWBURN );
	return iDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CAlienSwarm::Damage_GetShouldGibCorpse( void )
{
	int iDamage = ( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB | DMG_INFEST  );
	return iDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CAlienSwarm::Damage_GetNoPhysicsForce( void )
{
	int iTimeBasedDamage = Damage_GetTimeBased();
	int iDamage = ( DMG_FALL | DMG_BURN | DMG_PLASMA | DMG_DROWN | iTimeBasedDamage | DMG_CRUSH | DMG_PHYSGUN | DMG_PREVENT_PHYSICS_FORCE | DMG_INFEST );
	return iDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CAlienSwarm::Damage_GetShouldNotBleed( void )
{
	int iDamage = ( DMG_ACID );
	return iDamage;
}

// movement uses this axis to decide where the marine should go from his forward/sidemove
const QAngle& CAlienSwarm::GetTopDownMovementAxis()
{
	static QAngle axis = ASW_MOVEMENT_AXIS;
	return axis;
}



// some convenience functions just for making OnGameStateChanged more compact
static void OnMissionStart( CAlienSwarm *gamerules );
static void OnMissionEnd( CAlienSwarm *gamerules ); //< gameplay ends either in success or failure

//-----------------------------------------------------------------------------
// Purpose: single entry point for dealing with game state changes.
//-----------------------------------------------------------------------------
void CAlienSwarm::OnGameStateChanged( int iOldState, int iNewState )
{
	Assert( iOldState != iNewState );
	if ( iOldState == iNewState ) 
		return;


#ifdef CLIENT_DLL
	// nothing yet	
#elif defined(GAME_DLL)
	// nothing yet
#else
#error("This file compiled neither client nor server; WTF?")
#endif

	//// shared:

	// just two simple cases for now. If this gets more complicated, 
	// please convert over to a switch() statement rather than 
	// making this a nightmarish tangle of if-statements.
	if ( iNewState == ASW_GS_INGAME )
	{
		OnMissionStart( this );
	}
	else if ( iOldState == ASW_GS_INGAME )
	{
		OnMissionEnd( this );
	}
}


#ifdef VPROF_ENABLED
static bool s_bVProfWasEnabledBeforeBriefing = false;
#endif

static void OnMissionStart( CAlienSwarm *gamerules )
{
#if defined(VPROF_ENABLED) && defined(CLIENT_DLL)
	if ( asw_vprof_suppress_briefings.GetBool() && s_bVProfWasEnabledBeforeBriefing )
	{
		engine->ClientCmd_Unrestricted( "vprof_on" );
	}
#endif
}
static void OnMissionEnd( CAlienSwarm *gamerules ) //< gameplay ends either in success or failure
{
#if defined(VPROF_ENABLED) && defined(CLIENT_DLL)
	if ( asw_vprof_suppress_briefings.GetBool() )
	{
		// if vprof was turned on, turn it off. do this via the console commands so it's more obvious (in the conlog) what's
		// happening, and so that the enabledByUI state doesn't get out of what.
		if ( g_VProfCurrentProfile.IsEnabled() )
		{
			s_bVProfWasEnabledBeforeBriefing = true;
			engine->ClientCmd_Unrestricted( "vprof_off" );
		}
		else
		{
			s_bVProfWasEnabledBeforeBriefing = false;
		}
	}
#endif
}
