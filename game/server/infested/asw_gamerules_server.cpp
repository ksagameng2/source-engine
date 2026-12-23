#include "cbase.h"
#include "asw_ammodef.h"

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
#include "missionchooser/iasw_map_builder.h"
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
#include "navmesh2/server_nav_mesh_builder.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar old_radius_damage;

#define ASW_LAUNCHING_STEP 0.25f			// time between each stage of launching

extern ConVar asw_debug_alien_damage;
extern ConVar asw_medal_lifesaver_dist;
extern ConVar asw_medal_lifesaver_kills;
extern ConVar asw_tutorial_save_stage;
extern ConVar asw_marine_body_snatchers;
extern ConVar asw_marine_fear;
extern ConVar asw_difficulty_alien_health_step;
extern ConVar asw_difficulty_alien_damage_step;
extern ConVar asw_func_breakable_health_growth;
ConVar asw_marine_explosion_protection("asw_marine_explosion_protection", "0.5f", FCVAR_CHEAT, "Reduction of explosion radius against marines");
ConVar asw_door_explosion_boost("asw_door_explosion_boost", "3.5f", FCVAR_CHEAT, "Sets damage scale for grenades vs doors");
ConVar asw_ww_chatter_interval_min("asw_ww_chatter_interval_min", "200", 0, "Min time between wildcat and wolfe conversation");
ConVar asw_ww_chatter_interval_max("asw_ww_chatter_interval_max", "260", 0, "Max time between wildcat and wolfe conversation");
ConVar asw_compliment_chatter_interval_min("asw_compliment_chatter_interval_min", "180", 0, "Min time between kill compliments");
ConVar asw_compliment_chatter_interval_max("asw_compliment_chatter_interval_max", "240", 0, "Max time between kill compliments");
ConVar asw_vote_duration("asw_vote_duration", "90", FCVAR_ARCHIVE, "Time allowed to vote on a map change.");
ConVar asw_default_mission("asw_default_mission", "ASI-Jac1-LandingBay", FCVAR_ARCHIVE, "Default map used when server restarts");
ConVar asw_override_max_marines("asw_override_max_marines", "0", FCVAR_CHEAT, "Overrides how many marines can be selected for (testing).");
ConVar asw_last_game_variation("asw_last_game_variation", "0", FCVAR_ARCHIVE, "Which game variation was used last game");
ConVar asw_random_weapons("asw_random_weapons", "1", FCVAR_CHEAT, "If turned on, pickups in the level will be replaced with randomly generated weapons");
ConVar asw_random_drop_rate("asw_random_drop_rate", "0.0", FCVAR_CHEAT, "Chance of aliens dropping random items");

ConVar asw_xp_debug("asw_xp_debug", "0", FCVAR_CHEAT, "Show spew for tracking when XP is awarded." );
ConVar asw_xp_all_earn("asw_xp_all_earn", "1", FCVAR_CHEAT, "Allows earning of XP when near someone who kills an alien." );
ConVar asw_xp_near_distance("asw_xp_near_distance", "1400.0", FCVAR_CHEAT, "Max distance for earning partial XP for being near someone who kills an alien." );
ConVar asw_xp_near_factor("asw_xp_near_factor", "0.5", FCVAR_CHEAT, "Mutiplier for XP value when near someone who kills an alien." );
ConVar asw_xp_tech_computer_value("asw_xp_tech_computer_value", "0.0f", FCVAR_CHEAT, "Multiplied with the computer hack level to determind the XP awarded.");
ConVar asw_xp_tech_computer_fast_multiplier("asw_xp_tech_computer_fast_multiplier", "0.0f", FCVAR_CHEAT, "Multiplied with the computer hack XP awarded if done quickly.");
ConVar asw_xp_tech_door_value("asw_xp_tech_door_value", "0.0", FCVAR_CHEAT, "Multiplied with the door hack level to determine the XP awarded.");
ConVar asw_xp_tech_door_fast_multiplier("asw_xp_tech_door_fast_multiplier", "0.0f", FCVAR_CHEAT, "Multiplied with the door hack XP awarded if done quickly.");
ConVar asw_xp_medic_heal_value("asw_xp_medic_heal_value", "0.0f", FCVAR_CHEAT, "Multiplied with the number of health points healed.");
ConVar asw_xp_alien_kill_multiplier("asw_xp_alien_kill_multiplier", "0.4f", FCVAR_CHEAT, "Multiplied with alien kill XP.");
ConVar asw_xp_egg_value("asw_xp_egg_value", "10.0f", FCVAR_CHEAT, "Amount of XP awarded for killing eggs.");

ConVar asw_marine_resurrection_interval( "asw_marine_resurrection_interval", "0", FCVAR_CHEAT, "A dead marine will resurrect after this many seconds. Set zero to disable resurrection."   );
ConVar asw_marine_resurrection_music( "asw_marine_resurrection_music", "1", FCVAR_CHEAT | FCVAR_HIDDEN, "Enable resurrection sound effect."   );
ConVar asw_difficulty_adjust( "asw_difficulty_adjust", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Adjust difficulty for playtesting" );

ConVar asw_stumble_knockback( "asw_stumble_knockback", "300", FCVAR_CHEAT, "Velocity given to aliens that get knocked back" );
ConVar asw_stumble_lift( "asw_stumble_lift", "300", FCVAR_CHEAT, "Upwards velocity given to aliens that get knocked back" );
ConVar asw_auto_force_ready_duration( "asw_auto_force_ready_duration", "30", FCVAR_NONE, "Duration of auto force ready" );
ConVar asw_force_store( "asw_force_store", "0", FCVAR_CHEAT, "Makes store/gambling always show up in the briefing" );

ConVar asw_crystal_pickup_delay( "asw_crystal_pickup_delay", "2.0f", FCVAR_CHEAT | FCVAR_REPLICATED, "The delay before you can pickup a crystal after it's been spawned" );

ConVar asw_objective_slowdown_delay( "asw_objective_slowdown_delay", "0.05", FCVAR_CHEAT, "Delay before the slowdown effect starts." );
ConVar asw_objective_slowdown_time( "asw_objective_slowdown_time", "1.8f", FCVAR_CHEAT, "Length of time that the slowdown effect lasts." );
ConVar asw_marine_count( "asw_marine_count", "0", FCVAR_CHEAT, "Set to override marine count at start of mission (affects health scaling)." );
ConVar asw_resurrect_in_supply_rooms( "asw_resurrect_in_supply_rooms", "0", FCVAR_CHEAT, "Dead marines get resurrected when marines reach a supply room" );

extern ConVar asw_springcol;
ConVar asw_blip_speech_chance("asw_blip_speech_chance", "0.8", FCVAR_CHEAT, "Chance the tech marines will shout about movement on their scanner after a period of no activity");
ConVar asw_instant_restart("asw_instant_restart", "0", 0, "Whether the game should use the instant restart (if not, it'll do a full reload of the map).");

ConVar asw_generate_nav( "asw_generate_nav", "0", FCVAR_CHEAT, "Schedules precomputation of nav data only when a new instance of CAlienSwarm is created. Used to avoid concurrency issues that arise when building a map and changing levels." );

extern bool IsExplosionTraceBlocked( trace_t *ptr );

// shared cvars:


extern ConVar asw_stim_time_scale;
extern ConVar asw_objective_update_time_scale;

extern ConVar asw_controls;
extern ConVar asw_allow_detach;

extern ConVar asw_stim_time_scale ;
extern ConVar asw_objective_update_time_scale ;
extern ConVar ammo_dummy ;

extern ConVar asw_persistent_marines ;
extern ConVar	sk_plr_dmg_ar2 ;
extern ConVar	sk_npc_dmg_ar2 ;
extern ConVar	sk_max_ar2 ;
// Rifle
extern ConVar	sk_plr_dmg_asw_r ;
extern ConVar	sk_npc_dmg_asw_r ;
extern ConVar	sk_max_asw_r ;
// Grenade Ammo
extern ConVar	sk_plr_dmg_asw_g ;
extern ConVar	sk_npc_dmg_asw_g ;
extern ConVar	sk_max_asw_g ;
// Autogun
extern ConVar	sk_plr_dmg_asw_ag ;
extern ConVar	sk_npc_dmg_asw_ag ;
extern ConVar	sk_max_asw_ag ;
// Shotgun
extern ConVar	sk_plr_dmg_asw_sg ;
extern ConVar	sk_npc_dmg_asw_sg ;
extern ConVar	sk_max_asw_sg ;
// Assault Shotgun
extern ConVar	sk_plr_dmg_asw_asg ;
extern ConVar	sk_npc_dmg_asw_asg ;
extern ConVar	sk_max_asw_asg ;
// Flamer
extern ConVar	sk_plr_dmg_asw_f ;
extern ConVar	sk_npc_dmg_asw_f ;
extern ConVar	sk_max_asw_f ;
// Pistol
extern ConVar	sk_plr_dmg_asw_p ;
extern ConVar	sk_npc_dmg_asw_p ;
extern ConVar	sk_max_asw_p ;
// Mining laser
extern ConVar	sk_plr_dmg_asw_ml ;
extern ConVar	sk_npc_dmg_asw_ml ;
extern ConVar	sk_max_asw_ml ;
// Chainsaw
extern ConVar	sk_plr_dmg_asw_cs ;
extern ConVar	sk_npc_dmg_asw_cs ;
extern ConVar	sk_max_asw_cs ;
// Rails
extern ConVar	sk_plr_dmg_asw_rg ;
extern ConVar	sk_npc_dmg_asw_rg ;
extern ConVar	sk_max_asw_rg ;
// Flares
extern ConVar	sk_plr_dmg_asw_flares ;
extern ConVar	sk_npc_dmg_asw_flares ;
extern ConVar	sk_max_asw_flares ;
// BuffGrenades
extern ConVar	sk_plr_dmg_asw_buffgren ;
extern ConVar	sk_npc_dmg_asw_buffgren ;
extern ConVar	sk_max_asw_buffgren ;
// Medkit
extern ConVar	sk_plr_dmg_asw_medkit ;
extern ConVar	sk_npc_dmg_asw_medkit ;
extern ConVar	sk_max_asw_medkit ;
// Med Satchel
extern ConVar	sk_plr_dmg_asw_medsat ;
extern ConVar	sk_npc_dmg_asw_medsat ;
extern ConVar	sk_max_asw_medsat ;
// Med Satchel self heal secondary fire
extern ConVar	sk_plr_dmg_asw_medself ;
extern ConVar	sk_npc_dmg_asw_medself ;
extern ConVar	sk_max_asw_medself ;
// Med Stim
extern ConVar	sk_plr_dmg_asw_stim ;
extern ConVar	sk_npc_dmg_asw_stim ;
extern ConVar	sk_max_asw_stim ;
// Welder
extern ConVar	sk_plr_dmg_asw_welder ;
extern ConVar	sk_npc_dmg_asw_welder ;
extern ConVar	sk_max_asw_welder ;
// Extinguisher
extern ConVar	sk_plr_dmg_asw_ext ;
extern ConVar	sk_npc_dmg_asw_ext ;
extern ConVar	sk_max_asw_ext ;
// Mines
extern ConVar	sk_plr_dmg_asw_mines ;
extern ConVar	sk_npc_dmg_asw_mines ;
extern ConVar	sk_max_asw_mines ;
// PDW
extern ConVar	sk_plr_dmg_asw_pdw ;
extern ConVar	sk_npc_dmg_asw_pdw ;
extern ConVar	sk_max_asw_pdw ;
// Hand Grenades
extern ConVar	sk_npc_dmg_asw_hg ;
extern ConVar	sk_max_asw_hg ;
// Spare Parts
extern ConVar	sk_plr_dmg_asw_spareparts ;
extern ConVar	sk_npc_dmg_asw_spareparts ;
extern ConVar	sk_max_asw_spareparts ;
// Quest Item
extern ConVar	sk_plr_dmg_asw_quest_item ;
extern ConVar	sk_npc_dmg_asw_quest_item ;
extern ConVar	sk_max_asw_quest_item ;
// Generic ammo for consumables (test)
extern ConVar	sk_plr_dmg_asw_gc ;
extern ConVar	sk_npc_dmg_asw_gc ;
extern ConVar	sk_max_asw_gc ;
// Generic bullet ammo for consumables (test)
extern ConVar	sk_plr_dmg_asw_gc_bul ;
extern ConVar	sk_npc_dmg_asw_gc_bul ;
extern ConVar	sk_max_asw_gc_bul ;

extern ConVar asw_flare_autoaim_radius ;
extern ConVar asw_vote_kick_fraction ;
extern ConVar asw_vote_leader_fraction ;
extern ConVar asw_vote_map_fraction ;
extern ConVar asw_marine_collision ;
extern ConVar asw_skill;
extern ConVar asw_money ;
extern ConVar asw_client_build_maps ;
extern ConVar asw_item_spawn_flip_debug ;
#ifdef VPROF_ENABLED
extern ConVar asw_vprof_suppress_briefings;
#endif



CAlienSwarm::CAlienSwarm() :
m_pNavMeshBuilder( NULL )
{
	Msg("CAlienSwarm created\n");
	RefreshSkillData( true );

	ASWEquipmentList();		// load the equipment list

	m_flStimEndTime = 0;
	m_flStartStimTime = 0;
	m_bStartedIntro = 0;
	m_iNumGrubs = 0;	// counts how many grubs have been spawned
	m_fVoteEndTime = 0;
	m_fPreventStimMusicTime = 0;

	m_bMarineInvuln = false;

	m_iGameState = ASW_GS_NONE;
	m_iSpecialMode = 0;
	Msg("Setting game state to none\n");
	m_bMissionSuccess = false;
	m_bMissionFailed = false;

	m_nLocationID = -1;

	m_fNextChatterTime = 0.0f;
	m_fNextIncomingChatterTime = 0.0f;
	m_fLastNoAmmoChatterTime = 0;
	m_fLastFireTime = 0.0f;
	m_fNextWWKillConv = random->RandomInt(asw_ww_chatter_interval_min.GetInt(), asw_ww_chatter_interval_max.GetInt());
	m_fNextCompliment = random->RandomInt(asw_compliment_chatter_interval_min.GetInt(), asw_compliment_chatter_interval_max.GetInt());
	m_bSargeAndJaeger = false;
	m_bWolfeAndWildcat = false;

	// set which entities should stay around when we restart the mission
	m_MapResetFilter.AddKeepEntity("worldspawn");
	m_MapResetFilter.AddKeepEntity("soundent");
	m_MapResetFilter.AddKeepEntity("asw_gamerules");
	m_MapResetFilter.AddKeepEntity("player");
	m_MapResetFilter.AddKeepEntity("asw_player");
	m_MapResetFilter.AddKeepEntity("player_manager");	
	m_MapResetFilter.AddKeepEntity("predicted_viewmodel");
	m_MapResetFilter.AddKeepEntity("sdk_team_manager");
	m_MapResetFilter.AddKeepEntity("scene_manager");
	m_MapResetFilter.AddKeepEntity("event_queue_saveload_proxy");
	m_MapResetFilter.AddKeepEntity("ai_network");

	m_iMissionRestartCount = 0;
	m_bDoneCrashShieldbugConv = false;
	m_bShouldStartMission = false;

	m_fLastBlipSpeechTime = -200.0f;
	m_flNextResurrectionCheckTime = 0.0f;

	m_iSkillLevel = asw_skill.GetInt();
	OnSkillLevelChanged( m_iSkillLevel );

	m_pMissionManager = new CASW_Mission_Manager();	

	m_fVoteEndTime = 0;
	Q_snprintf(m_szCurrentVoteDescription.GetForModify(), 128, "");
	m_szCurrentVoteName[0] = '\0';
	m_iCurrentVoteYes = 0;
	m_iCurrentVoteNo = 0;
	m_iCurrentVoteType = (int) ASW_VOTE_NONE;	

	m_hDebriefStats = NULL;

	m_fMissionStartedTime = 0;

	m_iForceReadyType = ASW_FR_NONE;
	m_fForceReadyTime = 0;
	m_iForceReadyCount = 0;
	m_fLaunchOutroMapTime = 0;
	m_bMissionRequiresTech = false;
	m_fRemoveAliensTime = 0;
	m_fObjectiveSlowDownEndTime = 0.0f;

	m_fNextLaunchingStep = 0;
	m_iMarinesSpawned = 0;
	m_pSpawningSpot = NULL;

	m_bIsIntro = false;
	m_bIsOutro = false;
	//m_bIsTutorial = false;
	m_bRandomMap = false;

	m_bCheckAllPlayersLeft = false;
	m_fEmptyServerTime = false;
	m_bCreateItemStores = false;

	m_pMapBuilder = missionchooser ? missionchooser->MapBuilder() : NULL;
	m_bMapBuildScheduled = false;
	
	if ( asw_generate_nav.GetBool() )
	{
		asw_generate_nav.SetValue( 0 );
		extern ConVar server_precompute_nav_data;
		server_precompute_nav_data.SetValue( 1 );
	}
	m_pNavMeshBuilder = new CServerNavMeshBuilder();

	m_nNumAliveMarines = 0;
}

CAlienSwarm::~CAlienSwarm()
{
	Msg("CAlienSwarm destroyed\n");

	delete m_pNavMeshBuilder;
	delete m_pMissionManager;
}

ConVar asw_reserve_marine_time("asw_reserve_marine_time", "30.0f", 0, "Number of seconds marines are reserved for at briefing start");

void CAlienSwarm::Precache( void )
{
	UTIL_PrecacheOther( "asw_marine" );

	PrecacheEffect( "ASWSpeech" );
	PrecacheEffect( "ASWBloodImpact" );
	PrecacheEffect( "DroneGib" );
	PrecacheEffect( "ParasiteGib" );
	PrecacheEffect( "ASWWelderSparks" );
	PrecacheEffect( "DroneBleed" );
	PrecacheEffect( "MeatbugFastGib" );
	PrecacheEffect( "HarvesterGib" );
	PrecacheEffect( "GrubGib" );
	PrecacheEffect( "ParasiteGib" );
	PrecacheEffect( "HarvesiteGib" );
	PrecacheEffect( "QueenSpitBurst" );
	PrecacheEffect( "EggGibs" );
	PrecacheEffect( "ElectroStun" );
	PrecacheEffect( "PierceSpark" );
	PrecacheEffect( "ExtinguisherCloud" );
	PrecacheEffect( "ASWTracer" );
	PrecacheEffect( "ASWUTracer" );
	PrecacheEffect( "ASWUTracerRG" );
	PrecacheEffect( "ASWUTraceless" );
	PrecacheEffect( "ASWUTracerUnattached" );
	PrecacheEffect( "ASWUTracerDual" );
	PrecacheEffect( "ASWUTracerDualLeft" );
	PrecacheEffect( "ASWUTracerDualRight" );
	PrecacheEffect( "aswwatersplash" );
	PrecacheEffect( "aswstunexplo" );
	PrecacheEffect( "ASWExplodeMap" );
	PrecacheEffect( "ASWAcidBurn" );
	PrecacheEffect( "ASWFireBurst" );
	PrecacheEffect( "aswcorpse" );
	PrecacheEffect( "QueenDie" );
	PrecacheEffect( "ASWWheelDust" );
	PrecacheEffect( "RailgunBeam" );

	BaseClass::Precache();
}

// spawns the marines needed for the tutorial and starts the mission
void CAlienSwarm::StartTutorial(CASW_Player *pPlayer)
{
	if (!ASWGameResource() || !pPlayer)
		return;

	// select Sarge and assign him to the player
	//RosterSelect( pPlayer, 0 );
	CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource(0 );
	if (pMR)
	{
		//pMR->m_iPrimary = ASWEquipmentList()->GetRegularIndex("asw_weapon_rifle");
		//pMR->m_iSecondary = -1;
		//pMR->m_iExtra = -1;
	}

	// select crash as the first marine you meet
	if (asw_tutorial_save_stage.GetInt() >= 1)		// if the player has already discovered Crash on a previous tutorial attempt, give him crash again, since they'll spawn further up the map
	{
		// make sure Sarge has a flamer if he restarts the tutorial past the point where you get a flamer
		if ( CASW_TutorialStartPoint::GetTutorialSaveStage() >= 1 )
		{
			//pMR->m_iSecondary = ASWEquipmentList()->GetRegularIndex("asw_weapon_flamer");
		}

		if (ASWGameResource()->GetObjective(0 ))
			ASWGameResource()->GetObjective(0 )->SetComplete(true);
		//RosterSelect(pPlayer, 6);
	}
	//else
	//RosterSelect(NULL, 6);
	pMR = ASWGameResource()->GetMarineResource(1);
	if (pMR)
	{
		//pMR->m_iPrimary = ASWEquipmentList()->GetRegularIndex("asw_weapon_rifle");
		//pMR->m_iSecondary = -1; // nothing
		//pMR->m_iExtra = -1; // nothing
	}

	// select bastille as your third marine
	if (asw_tutorial_save_stage.GetInt() >= 2)		// if the player has already discovered Bastille on a previous tutorial attempt, give him crash again, since they'll spawn further up the map
	{
		//RosterSelect(pPlayer, 5);
		if (ASWGameResource()->GetObjective(1))
			ASWGameResource()->GetObjective(1)->SetComplete(true);
	}
	//else
	//RosterSelect(NULL, 5);
	pMR = ASWGameResource()->GetMarineResource(2);
	if (pMR)
	{
		//pMR->m_iPrimary = ASWEquipmentList()->GetRegularIndex("asw_weapon_rifle");
		//pMR->m_iSecondary = -1;		// nothing
		//pMR->m_iExtra = -1;		// nothing
	}

	StartMission();	// spawns marines and causes game state to go into ASW_GS_INGAME	
}

void CAlienSwarm::AllowBriefing()
{
	Msg("Cheat allowing return to briefing\n");
	SetGameState(ASW_GS_BRIEFING);
}


void CAlienSwarm::PlayerSpawn( CBasePlayer *pPlayer )
{
	BaseClass::PlayerSpawn( pPlayer );

	CASW_Player *pASWPlayer = ToASW_Player( pPlayer );

	// assign leader if there isn't one already
	if (ASWGameResource() && ASWGameResource()->GetLeader() == NULL)
	{
		if ( pASWPlayer )
		{
			ASWGameResource()->SetLeader( pASWPlayer );
		}
	}

	// spawn a marine resource for this player's marine to go into
	CASW_Marine_Resource* pMR = (CASW_Marine_Resource*)CreateEntityByName( "asw_marine_resource" );
	pMR->SetCommander( pASWPlayer );
	pMR->Spawn();
	ASWGameResource()->AddMarineResource( pMR );	

	if ( ShouldQuickStart() )
	{
		if ( !m_bEditingMap )
		{
			SpawnNextMarine();
			pASWPlayer->SwitchMarine(0 );
		}
		else
		{
			// set controls to freecam
			asw_controls.SetValue( 0 );
			asw_allow_detach.SetValue( 1 );
			engine->ClientCommand( pPlayer->edict(), "firstperson" );
			engine->ClientCommand( pPlayer->edict(), "asw_edit_entities_start" );
		}
	}			
	else if ( !IsIntroMap() && !IsLobbyMap() && !IsOutroMap() )
	{
		engine->ClientCommand( pPlayer->edict(), "leaveeditmode" );				
	}	

	if (IsTutorialMap())
	{
		StartTutorial( pASWPlayer );
	}
	else if ( ShouldQuickStart() )
	{
		StartMission( true );
	}
}

bool CAlienSwarm::ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen )
{	
	GetVoiceGameMgr()->ClientConnected( pEntity );

	CASW_Player *pPlayer = dynamic_cast<CASW_Player*>(CBaseEntity::Instance( pEntity ));
	//Msg("ClientConnected, entindex is %d\n", pPlayer ? pPlayer->entindex() : -1);

	if ( ASWGameResource() )
	{
		int index = ENTINDEX(pEntity) - 1;
		if ( index >= 0 && index < 8 )
		{
			ASWGameResource()->m_bPlayerReady.Set(index, false);
			ASWGameResource()->m_bPlayerNotReady[ index ] = false;
		}

		// if we have no leader
		if ( ASWGameResource()->GetLeader() == NULL )
		{
			if ( pPlayer )
				ASWGameResource()->SetLeader(pPlayer);
			//else
			//Msg("Failed to cast connected player\n");
		}
	}	

	// unready everyone and cancel any force ready
	SetForceReady( ASW_FR_NONE );
	if ( ASWGameResource() )
	{
		for ( int i = 0; i < ASW_MAX_READY_PLAYERS; i++ )
		{
			ASWGameResource()->m_bPlayerReady.Set( i, false );
			ASWGameResource()->m_bPlayerNotReady[ i ] = false;
		}
	}

	return BaseClass::ClientConnected(pEntity, pszName, pszAddress, reject, maxrejectlen);
}

void CAlienSwarm::ClientDisconnected( edict_t *pClient )
{
	//Msg("CAlienSwarm::ClientDisconnected %d\n", pClient);
	if ( pClient )
	{
		CASW_Player *pPlayer = dynamic_cast<CASW_Player*>(CBaseEntity::Instance( pClient ));

		if ( pPlayer )
		{
			RemovePlayerFromAssignedItemList( pPlayer );

			// if they're leader, pick another leader
			if (ASWGameResource() && ASWGameResource()->GetLeader() == pPlayer)
			{
				//Msg("  This is a leader disconnecting\n");
				ASWGameResource()->SetLeader(NULL);
				int iPlayerEntIndex = pPlayer->entindex();

				CASW_Player *pBestPlayer = NULL;
				for (int i=0;i<ASW_MAX_READY_PLAYERS;i++)
				{
					if (i+1 == iPlayerEntIndex)
						continue; 

					// found a connected player?
					CASW_Player *pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i + 1));
					// if they're not connected, skip them
					if (!pOtherPlayer || !pOtherPlayer->IsConnected())
						continue;

					if (!pBestPlayer || pBestPlayer->m_bRequestedSpectator)
						pBestPlayer = pOtherPlayer;
				}
				if (pBestPlayer)
					ASWGameResource()->SetLeader(pBestPlayer);
			}

			SetMaxMarines(pPlayer);

			// reassign marines owned by this player to someone else
			ReassignMarines(pPlayer);

			SetLeaderVote(pPlayer, -1);
			SetKickVote(pPlayer, -1);
			RemoveVote(pPlayer);	// removes map vote

			//UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_player_disco", pPlayer->GetPlayerName());
		}
	}
	BaseClass::ClientDisconnected(pClient);
	m_bCheckAllPlayersLeft = true;
}

void CAlienSwarm::BuildPlayerAssignedItemList( void )
{
	// clear out of PlayerAssignItemList
	Q_memset( m_iPlayerAssignItemList, 0, ASW_MAX_PLAYERS );
	int iNumPlayers = ASWGameResource()->CountAllMarinesAliveOrDead();
	// create and array with the current players so we can randomly pull from it to populate our random list
	int iPlayerList[ASW_MAX_PLAYERS];
	for ( int i = 0; i < iNumPlayers; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );
		if (pPlayer && pPlayer->IsConnected())
		{
			iPlayerList[i] = pPlayer->entindex();
		}
	}

	// our default list is populated in order, now pull from it to fill the random one
	int iNumPlayersInList = iNumPlayers;
	for ( int i = 0; i < iNumPlayers; i++ )
	{
		int iPlayer = RandomInt( 0, iNumPlayersInList-1 );
	
		m_iPlayerAssignItemList[i] = iPlayerList[iPlayer];
		iNumPlayersInList--;
		iPlayerList[iPlayer] = iPlayerList[iNumPlayersInList];
	}
}

void CAlienSwarm::AddPlayerToAssignedItemList( CASW_Player *pPlayer )
{
	if ( !pPlayer )
		return;

	//Msg( "Adding player to list: %i\n", pPlayer->entindex() );
	for ( int i = 0; i < ASW_MAX_PLAYERS; i++ )
	{
		if ( m_iPlayerAssignItemList[i] == 0 )
		{
			m_iPlayerAssignItemList[i] = pPlayer->entindex();
			break;
		}
	}
}

void CAlienSwarm::RemovePlayerFromAssignedItemList( CASW_Player *pPlayer )
{
	if ( !pPlayer )
		return;

	int iDisconnectedPlayer = pPlayer->entindex();
	int iDisconnectedPlayerSlot = -1;

	for ( int i = 0; i < ASW_MAX_PLAYERS; i++ )
	{
		if ( m_iPlayerAssignItemList[i] == iDisconnectedPlayer )
		{
			iDisconnectedPlayerSlot = i;
			break;
		}
	}

	if ( iDisconnectedPlayerSlot == -1 )
		return;

	for ( int i = iDisconnectedPlayerSlot; i < ASW_MAX_PLAYERS; i++ )
	{
		if ( i+1 == ASW_MAX_PLAYERS )
		{
			m_iPlayerAssignItemList[i] = 0;
			break;
		}
		else
		{
			m_iPlayerAssignItemList[i] = m_iPlayerAssignItemList[i+1];
		}
	}
}

int CAlienSwarm::GetAssignmentForDroppedItem( CASW_Weapon *pWeapon )
{
	// if no marine is assigned in the loop below, default to the first player in the list
	int iAssignedMarine = -1;
	int iAssignedMarineSlot = 0;

	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( pWeapon->GetAttributeContainer()->GetItem() );
	if ( pItem )
	{
		for ( int i = 0; i < ASW_MAX_PLAYERS; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( m_iPlayerAssignItemList[i] );
			// no player?  anyone can pick it up
			if ( !pPlayer )
				continue;

			// find the player's marine
			CASW_Player *pASWPlayer = assert_cast<CASW_Player*>(pPlayer);
			if ( !pASWPlayer )
				continue;

			CASW_Marine* pMarine = pASWPlayer->GetMarine();
			if ( !pMarine )
				continue;

			// if the next marine in the list can use it, assign it to him
			if ( pItem->IsUsableByMarineClass( pMarine ) )
			{
				iAssignedMarine = m_iPlayerAssignItemList[i];
				iAssignedMarineSlot = i;
				break;
			}
		}
	}

	// if a player was assigned....
	if ( iAssignedMarine >= 0 )
	{
		// move the assigned marine to the bottom of the list
		for ( int i = iAssignedMarineSlot; i < ASW_MAX_PLAYERS; i++ )
		{
			// if the next slot is not out of range and is not 0 (end of player list), move the next player up and the selected player down 
			if ( i+1 < ASW_MAX_PLAYERS && m_iPlayerAssignItemList[i+1] != 0 )
			{
				m_iPlayerAssignItemList[i] = m_iPlayerAssignItemList[i+1];
				m_iPlayerAssignItemList[i+1] = iAssignedMarine;
			}
		}
	}

	//Msg( "Giving item to player: %i, next drop goes to: %i\n", iAssignedMarine, m_iPlayerAssignItemList[0] );
	return iAssignedMarine;
}

void CAlienSwarm::ReassignMarines(CASW_Player *pPlayer)
{
	if (!ASWGameResource() || !pPlayer)
		return;
	// make sure he's not inhabiting any of them
	pPlayer->LeaveMarines();

	// just remove marines when a player leaves during the briefing
	if ( GetGameState() < ASW_GS_INGAME )
	{
		for (int i = ASWGameResource()->GetMaxMarineResources() - 1; i >= 0 ; i-- )
		{
			CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource( i );
			if ( pMR && pMR->GetCommander() == pPlayer )
			{
				ASWGameResource()->DeleteMarineResource( pMR );
			}
		}

		return;
	}
	int m = ASWGameResource()->GetMaxMarineResources();
	//int iNewCommanderIndex = 1;
	for ( int i = m - 1; i >= 0; i--) 
	{
		CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource(i);
		if (pMR && pMR->GetCommander() == pPlayer)
		{
			//Msg("marine resourceat slot %d belongs to disconnecting player (entindex %d)\n", i, pPlayer->entindex());
			CASW_Player *pNewCommander = NULL;

			// UNDONE: We don't want to give players control of more than 1 marine anymore!
			//int k = 1;
			//while (k <= gpGlobals->maxClients && pNewCommander == NULL)	// loop until we've been round all players, or until we've found a valid one to give this marine to
			//{
			//	//Msg("while loop, k = %d iNewCommanderIndex = %d\n", k, iNewCommanderIndex);
			//	pNewCommander = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iNewCommanderIndex));
			//	//Msg("Newcommander entindex is %d\n", pNewCommander ? pNewCommander->entindex() : -1);
			//	if (pNewCommander && (!pNewCommander->IsConnected() || pNewCommander == pPlayer))
			//		pNewCommander = NULL;
			//	//Msg("after connected/match check: Newcommander entindex is %d\n", pNewCommander ? pNewCommander->entindex() : -1);
			//	
			//	k++;
			//	// loop which commander we're trying to find next (this means the marines get given out in a round robin fashion)
			//	iNewCommanderIndex++;
			//	if (iNewCommanderIndex > gpGlobals->maxClients)
			//	{
			//		//Msg("iNewCommander looping\n");
			//		iNewCommanderIndex = 1;
			//	}
			//}
			////Msg("after search loop: Newcommander entindex is %d\n", pNewCommander ? pNewCommander->entindex() : -1);

			// sets the marine's commander to the other player we found, or no-one
			pMR->SetCommander( pNewCommander );
			if ( pMR->GetMarineEntity() )
				pMR->GetMarineEntity()->SetCommander( pNewCommander );
		}
	}
}

void CAlienSwarm::SetMaxMarines( CASW_Player *pException )
{
	if (GetGameState() != ASW_GS_BRIEFING || !ASWGameResource())
		return;

	CASW_Game_Resource *pGameResource = ASWGameResource();

	// count number of player starts
	int iPlayerStarts = 0;
	if (IsTutorialMap())	// in the tutorial map we just assume max players starts, since briefing isn't used
	{
		iPlayerStarts = 8;
	}
	else
	{
		CBaseEntity *pStartEntity = NULL;
		do
		{
			pStartEntity = gEntList.FindEntityByClassname( pStartEntity, "info_player_start");
			if (pStartEntity && IsValidMarineStart(pStartEntity))
				iPlayerStarts++;
		} while (pStartEntity!=NULL);
	}

	// count number of non spectating players
	int iPlayers = 0;	
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer != pException && pOtherPlayer->IsConnected()
			&& (!(pGameResource->GetNumMarines(pOtherPlayer) <= 0 && pGameResource->IsPlayerReady(pOtherPlayer))) )	// if player is ready with no marines selected, he's spectating, so don't count him
		{
			iPlayers++;
		}
	}	

	if ( iPlayers < 4 )
	{
		pGameResource->SetMaxMarines(4, false);
	}
	else
	{
		pGameResource->SetMaxMarines(iPlayers, true);
	}

	// if we don't have enough player starts, lower the max
	if (iPlayerStarts < pGameResource->m_iMaxMarines)
	{
		pGameResource->SetMaxMarines(iPlayerStarts, pGameResource->m_bOneMarineEach);
	}

	if (asw_override_max_marines.GetInt() > 0 )
	{
		pGameResource->SetMaxMarines(asw_override_max_marines.GetInt(), false);
	}

	// if doing persistent marines test, then limit to one marine each
	if ( asw_persistent_marines.GetBool() )
	{
		pGameResource->SetMaxMarines( 4, true );
	}

	// if we have too many selected, deselect some
	//int k = 0;
	//while (pGameResource->m_iNumMarinesSelected > pGameResource->m_iMaxMarines && k < 255)
	//{
	//pGameResource->RemoveAMarine();
	//k++;
	//}
}

// a player wants to start the mission
//  flag it so we can trigger the start in our next think
void CAlienSwarm::RequestStartMission(CASW_Player *pPlayer)
{
	if (!ASWGameResource())
		return;

	if ( g_ai_threadedgraphbuild.GetBool() && !g_pAINetworkManager->IsInitialized() )
	{
		Msg( "Map node graph is still generating.\n" );
		return;
	}

	// check we actually have some marines selected before starting
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if (!pGameResource)
		return;
	int m = pGameResource->GetMaxMarineResources();	
	bool bCanStart = false;
	bool bTech = false;
	for (int i=0;i<m;i++)
	{
		if (pGameResource->GetMarineResource(i))
		{
			bCanStart = true;

			// check for a tech
			if ( pGameResource->GetMarineResource(i)->GetProfile() && pGameResource->GetMarineResource(i)->GetProfile()->CanHack() )
				bTech = true;
		}
	}
	if (!bCanStart)
		return;
	if (m_bMissionRequiresTech && !bTech)
		return;

	if (ASWGameResource()->AreAllOtherPlayersReady(pPlayer->entindex()))
	{
		m_bShouldStartMission = true;
	}
}

extern void asw_bloodhound_reset_f();

void CAlienSwarm::StartMission( bool bForce )
{	
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if (!pGameResource)
		return;

	if (m_iGameState != ASW_GS_BRIEFING && !bForce)
		return;	

	// check we actually have some marines selected before starting
	int iMaxMarineResources = pGameResource->GetMaxMarineResources();
	int iMarineCount = 0;

	bool bCanStart = false;
	bool bTech = false;
	for ( int i=0; i<iMaxMarineResources; i++ )
	{
		CASW_Marine_Resource *pMR =  pGameResource->GetMarineResource( i );
		if ( pMR )
		{
			bCanStart = true;

			// check for a tech
			if ( pMR->GetProfile() && pMR->GetProfile()->CanHack() )
			{
				bTech = true;
			}

			pMR->m_TimelineDamageTaken.Start();
			pMR->m_TimelineFriendlyFire.Start();
			pMR->m_TimelineKills.Start();
			pMR->m_TimelineKillsTotal.Start();
			pMR->m_TimelineMoneyTotal.Start();
			pMR->m_TimelineXPTotal.Start();
			pMR->m_TimelineHealth.Start();

			iMarineCount++;

#if !defined(NO_STEAM)
			// force caching of the commander's steam ID into the resource
			pMR->GetCommanderSteamID();
#endif
		}
	}
	if ( !bForce )
	{
		if (!bCanStart)
			return;
		if (m_bMissionRequiresTech && !bTech)	
			return;
	}
	
	if ( asw_resurrect_in_supply_rooms.GetBool() )
	{
		pGameResource->SetInfestationCuresLeft( 0 );
	}
	else
	{
		pGameResource->SetInfestationCuresLeft( iMarineCount + 1 );
	}

	// update alien health according to number of marines in this mission
	pGameResource->SetStartingMarineCount( iMarineCount );
	if ( asw_marine_count.GetInt() > 0 )
	{
		pGameResource->SetStartingMarineCount( asw_marine_count.GetInt() );
	}
	OnSkillLevelChanged( m_iSkillLevel );

	SetForceReady(ASW_FR_NONE);

	// Turn off fear if there's a single marine (useful for developing)
	if ( iMarineCount <= 1 )
	{
		asw_marine_fear.SetValue( false );
	}

	engine->ServerCommand("exec newmapsettings\n");

	// store our current leader (so we can keep the same leader after a map load)
	pGameResource->RememberLeaderID();

	// activate the level's ambient sounds
	StartAllAmbientSounds();

	// carnage mode?
	if (IsCarnageMode())
	{
		ASW_ApplyCarnage_f(2);
	}

	m_Medals.OnStartMission();	

	Msg("==STARTMISSION==\n");

	if ( iMarineCount <= 0 )		// go straight ingame if there are no marines
	{
		SetGameState( ASW_GS_INGAME );
	}
	else
	{
		SetGameState( ASW_GS_LAUNCHING );
	}
	m_fNextLaunchingStep = gpGlobals->curtime + ASW_LAUNCHING_STEP;

	// reset various chatter timers
	CASW_Drone_Advanced::s_fNextTooCloseChatterTime = 0;
	CASW_Egg::s_fNextSpottedChatterTime = 0;
	CASW_Marine::s_fNextMadFiringChatter = 0;
	CASW_Marine::s_fNextIdleChatterTime = 0;
	CASW_Parasite::s_fNextSpottedChatterTime = 0;
	CASW_Parasite::s_fLastHarvesiteAttackSound = 0;	
	CASW_Alien_Goo::s_fNextSpottedChatterTime = 0;
	CASW_Harvester::s_fNextSpawnSoundTime = 0;
	CASW_Harvester::s_fNextPainSoundTime = 0;
	CASW_Spawner::s_iFailedUberSpawns = 0;
	CASW_Spawner::s_iUberDronesSpawned = 0;
	CASW_Spawner::s_iNormalDronesSpawned = 0;
	m_fMissionStartedTime = gpGlobals->curtime;

	// check if certain marines are here for conversation triggering
	bool bSarge, bJaeger, bWildcat, bWolfe;
	bSarge = bJaeger = bWildcat = bWolfe = false;
	for ( int i=0; i<iMaxMarineResources; i++ )
	{
		if (pGameResource->GetMarineResource(i) && pGameResource->GetMarineResource(i)->GetProfile())
		{
			if (pGameResource->GetMarineResource(i)->GetProfile()->GetVoiceType() == ASW_VOICE_SARGE)
				bSarge = true;
			if (pGameResource->GetMarineResource(i)->GetProfile()->GetVoiceType() == ASW_VOICE_JAEGER)
				bJaeger = true;
			if (pGameResource->GetMarineResource(i)->GetProfile()->GetVoiceType() == ASW_VOICE_WILDCAT)
				bWildcat = true;
			if (pGameResource->GetMarineResource(i)->GetProfile()->GetVoiceType() == ASW_VOICE_WOLFE)
				bWolfe = true;
		}
	}

	m_bSargeAndJaeger = bSarge && bJaeger;
	m_bWolfeAndWildcat = bWildcat && bWolfe;

	if (IsCarnageMode())
		asw_last_game_variation.SetValue(1);
	else if (IsUberMode())
		asw_last_game_variation.SetValue(2);
	else if (IsHardcoreMode())
		asw_last_game_variation.SetValue(3);
	else
		asw_last_game_variation.SetValue(0 );

	CASW_GameStats.Event_MissionStarted();

	if ( asw_random_weapons.GetBool() )
	{
		ConvertPickupsToRandomWeapons();
	}

	ConvertAmmoPickupsToAmmoItems();
	BuildPlayerAssignedItemList();

	// Show objectives
	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ShowObjectives" );
	WRITE_FLOAT( 10.0f );
	MessageEnd();

	// notify players of our mission start
	IGameEvent * event = gameeventmanager->CreateEvent( "asw_mission_start" );
	if ( event )
	{	
		gameeventmanager->FireEvent( event );
	}

	GetAnnouncer()->DispatchResponse( "MissionStart" );
	if ( GetMissionManager() )
	{
		GetMissionManager()->MissionStarted();
	}

	if ( ASWDirector() )
	{
		ASWDirector()->SendMessage( ASW_DIRECTOR_MSG_BLOCKSPAWN_START );
	}

	asw_bloodhound_reset_f();
}

void CAlienSwarm::SetLocationID( int nLocationID )
{
	m_nLocationID = nLocationID;
}

void CAlienSwarm::UpdateLaunching()
{
	if (!ASWGameResource())
		return;

	if (gpGlobals->curtime < m_fNextLaunchingStep)
		return;

	int iNumMarines = ASWGameResource()->GetNumMarines(NULL);

	if (m_iMarinesSpawned >=iNumMarines || !SpawnNextMarine())
	{
		// we've spawned all we can, finish up and go to ingame state

		// any players with no marines should be set to spectating one
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

			if ( pOtherPlayer && pOtherPlayer->IsConnected() && ASWGameResource())
			{
				if (ASWGameResource()->GetNumMarines(pOtherPlayer) == 0 )
					pOtherPlayer->SpectateNextMarine();
			}
		}	

		// notify all our alien spawners that the mission has started
		for ( int nSpawner = 0; nSpawner < ISpawnerAutoList::AutoList().Count(); ++nSpawner )
		{
			CASW_Spawner *pSpawner = static_cast< CASW_Spawner* >( ISpawnerAutoList::AutoList()[ nSpawner ] );
			pSpawner->MissionStart();
		}

		SetGameState( ASW_GS_INGAME );
		Msg( "Setting game state to ingame\n" );

		// tell all players to switch to their first marines
		// loop through all clients, count number of players on each team
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CASW_Player* pPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

			if ( pPlayer && !m_bEditingMap )
			{
				pPlayer->SwitchMarine(0 );
			}
		}

		CReliableBroadcastRecipientFilter filter;
		UserMessageBegin( filter, "ShowObjectives" );
		WRITE_FLOAT( 10.0f );
		MessageEnd();
	}
	else
	{
		// still have more marines to spawn, set up our next launch stage
		m_fNextLaunchingStep = gpGlobals->curtime + ASW_LAUNCHING_STEP;
	}
}

void CAlienSwarm::ReportMissingEquipment()
{
}

void CAlienSwarm::RestartMissionCountdown( CASW_Player *pPlayer )
{
	if ( GetGameState() != ASW_GS_INGAME )
	{
		RestartMission( pPlayer );
		return;
	}

	SetForceReady( ASW_FR_INGAME_RESTART );


	if ( asw_persistent_marines.GetBool() && ASWInventoryManager() )
	{
		for ( int k=0 ; k < ASWGameResource()->GetMaxMarineResources() ; k++ )
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( k );					
			if ( pMR )
			{
				ASWInventoryManager()->UpdateSteamLoadout( pMR );
			}
		}
	}
}

void CAlienSwarm::RestartMission(CASW_Player *pPlayer)
{
	if (GetGameState() >= ASW_GS_CAMPAIGNMAP)
		return;
	// if a player is requesting the restart, then check everyone is ready
	/*
	if ( pPlayer GetGameState() > ASW_GS_INGAME )	// allow restart without readiness during the game/briefing
	{
	// check other players are ready for the restart
	if (ASWGameResource() && !ASWGameResource()->AreAllOtherPlayersReady(pPlayer->entindex()))
	{
	Msg("not all players are ready!\n");
	return;
	}
	}*/

	// if we're ingame, then upload for state (we don't do this once the mission is over, as stats are already sent on MissionComplete)
	// Stats todo:
	//if (GetGameState() == ASW_GS_INGAME && ASWGameStats())
	//ASWGameStats()->AddMapRecord();

	SetForceReady(ASW_FR_NONE);

	if (!asw_instant_restart.GetBool())
	{
		if (ASWGameResource())
			ASWGameResource()->RememberLeaderID();

		engine->ChangeLevel(STRING(gpGlobals->mapname), NULL);
		return;
	}

	CBaseEntity *pEnt;
	CBaseEntity *pNextEntity;

	// notify players of our mission restart
	IGameEvent * event = gameeventmanager->CreateEvent( "asw_mission_restart" );
	if ( event )
	{
		m_iMissionRestartCount++;
		event->SetInt( "restartcount", m_iMissionRestartCount );		
		gameeventmanager->FireEvent( event );
	}

	// reset the node count since we'll be loading all these in again
	CNodeEnt::m_nNodeCount = 0;

	// find the first entity in the entity list
	pEnt = gEntList.FirstEnt();

	// as long as we've got a valid pointer, keep looping through the list
	while (pEnt != NULL)
	{
		if (m_MapResetFilter.ShouldCreateEntity(pEnt->GetClassname()))		// resetting this entity
		{
			pNextEntity = gEntList.NextEnt(pEnt);
			UTIL_Remove(pEnt);		// mark entity for deletion
			pEnt = pNextEntity;
		}
		else	// keeping this entity, so don't destroy it
		{	
			pEnt = gEntList.NextEnt(pEnt);
		}
	}

	// causes all marked entity to be actually removed
	gEntList.CleanupDeleteList();

	// with any unrequired entities removed, we use MapEntity_ParseAllEntities to reparse the map entities
	// this in effect causes them to spawn back to their normal position.
	MapEntity_ParseAllEntities(engine->GetMapEntitiesString(), &m_MapResetFilter, true);

	// let the players know the mission is restarting
	UTIL_ClientPrintAll(HUD_PRINTCENTER, "Restarting Mission");

	m_pMissionManager = new CASW_Mission_Manager();

	// respawn players
	for (int i=1;i<=gpGlobals->maxClients;i++)
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex(i);

		if (pPlayer)
			pPlayer->Spawn();
	}

	// reset our game state and setup game resource, etc
	LevelInitPostEntity();

	m_fLastBlipSpeechTime = -200.0f;
}

void CAlienSwarm::BuildRandomMission( const char *szNewMapName, KeyValues *pMissionSettings, KeyValues *pMissionDefinition )
{
	// schedule level generation
	if ( !m_pMapBuilder )
	{		
		Warning( "Failed to create map builder; cannot build mission.\n" );
		return;
	}

	Assert (ASWGameResource() );
	Q_snprintf( ASWGameResource()->m_szMapGenerationStatus.GetForModify(), 128, "Generating map..." );
	m_pMapBuilder->ScheduleMapGeneration( szNewMapName, Plat_FloatTime() + 1.0f, pMissionSettings, pMissionDefinition );
	m_bMapBuildScheduled = true;
}

bool CAlienSwarm::IsBuildingRandomMission()
{
	return ( m_pMapBuilder && m_pMapBuilder->IsBuildingMission() );
}

void CAlienSwarm::VerifySpawnLocation( CASW_Marine *pMarine )
{
	// check spawn location is clear
	Vector vecPos = pMarine->GetAbsOrigin();
	trace_t tr;
	UTIL_TraceHull( vecPos,
		vecPos + Vector( 0, 0, 1 ),
		pMarine->CollisionProp()->OBBMins(),
		pMarine->CollisionProp()->OBBMaxs(),
		MASK_PLAYERSOLID,
		pMarine,
		COLLISION_GROUP_NONE,
		&tr );
	if( tr.fraction == 1.0 )		// current location is fine
		return;

	// now find the nearest clear info node
	CAI_Node *pNode = NULL;
	CAI_Node *pNearest = NULL;
	float fNearestDist = -1;

	for (int i=0;i<pMarine->GetNavigator()->GetNetwork()->NumNodes();i++)
	{
		pNode = pMarine->GetNavigator()->GetNetwork()->GetNode(i);
		if (!pNode)
			continue;
		float dist = pMarine->GetAbsOrigin().DistTo(pNode->GetOrigin());
		if (dist < fNearestDist || fNearestDist == -1)
		{
			// check the spot is clear
			vecPos = pNode->GetOrigin();		
			UTIL_TraceHull( vecPos,
				vecPos + Vector( 0, 0, 1 ),
				pMarine->CollisionProp()->OBBMins(),
				pMarine->CollisionProp()->OBBMaxs(),
				MASK_PLAYERSOLID,
				pMarine,
				COLLISION_GROUP_NONE,
				&tr );
			if( tr.fraction == 1.0 )
			{
				fNearestDist = dist;
				pNearest = pNode;
			}
		}
	}
	// found a valid node, teleport there
	if (pNearest)
	{
		Vector vecPos = pNearest->GetOrigin();
		pMarine->Teleport( &vecPos, NULL, NULL );
	}
}

// spawns a marine for each marine in the marine resource list
bool CAlienSwarm::SpawnNextMarine()
{
	if (!ASWGameResource())
		return false;

	if (m_iMarinesSpawned == 0 )
	{
		if (IsTutorialMap())
			m_pSpawningSpot = CASW_TutorialStartPoint::GetTutorialStartPoint(0 );
		else
			m_pSpawningSpot = GetMarineSpawnPoint(NULL);
	}

	if (!m_pSpawningSpot)
	{
		Msg("Failed to spawn a marine! No more spawn points could be found.\n");
		return false;
	}	

	for (int i=m_iMarinesSpawned;i<ASWGameResource()->GetMaxMarineResources() && m_pSpawningSpot;i++)
	{
		CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource(i);
		if ( !pMR || pMR->GetMarineEntity() || !pMR->GetProfile() || pMR->GetProfile()->GetMarineClass() == MARINE_CLASS_UNDEFINED )		// don't spawn marines who haven't picked suits yet
			continue;

		if ( !SpawnMarineAt( pMR, m_pSpawningSpot->GetAbsOrigin() + Vector(0,0,1), m_pSpawningSpot->GetAbsAngles() ) )
		{
			Msg( "Failed to spawn marine %s\n", pMR->GetProfile()->GetShortName() );
			return false;
		}
		m_iMarinesSpawned++;

		// grab the next spawn spot
		if (IsTutorialMap())
		{
			m_pSpawningSpot = CASW_TutorialStartPoint::GetTutorialStartPoint(i+1);
		}
		else
		{
			m_pSpawningSpot = GetMarineSpawnPoint(m_pSpawningSpot);
			if (!m_pSpawningSpot)
			{
				Warning("Failed to find a marine spawn point.  Map must have 8 info_player_start points!\n");
				return false;
			}
		}

		return true;
	}
	return true;
}

/**
@param bResurrection  if true, we are resurrecting a marine while the map is in progress; restore initial weapon values rather than save them
*/
bool CAlienSwarm::SpawnMarineAt( CASW_Marine_Resource * RESTRICT pMR, const Vector &vecPos, const QAngle &angFacing, bool bResurrection )
{
	Assert( pMR );
	// create the marine
	CASW_Marine * RESTRICT pMarine = (CASW_Marine*) CreateEntityByName( "asw_marine" );
	if ( !pMarine )
	{
		Msg("ERROR - Failed to spawn a marine!");
		return false;
	}

	if ( pMR->GetProfile() )
	{
		pMarine->SetName( AllocPooledString( pMR->GetProfile()->GetShortName() ) );
	}
	DispatchSpawn( pMarine );
	pMarine->SetLocalOrigin( vecPos );
	VerifySpawnLocation( pMarine );
	pMarine->m_vecLastSafePosition = vecPos;
	pMarine->SetAbsVelocity( vec3_origin );
	pMarine->SetAbsAngles( angFacing );
	pMarine->m_fHoldingYaw = angFacing[YAW];
	// set the marine's commander, marine resource, etc
	pMarine->SetMarineResource( pMR );
	pMarine->SetCommander( pMR->m_Commander );
	pMarine->SetInitialCommander( pMR->m_Commander.Get() );	

	pMarine->SetModelFromProfile();
	UTIL_SetSize( pMarine, pMarine->GetHullMins(), pMarine->GetHullMaxs() );
	pMR->SetMarineEntity( pMarine );
	pMR->SetInfested( false );

	if ( asw_persistent_marines.GetBool() )
	{
		if ( !pMR->GetProfile() )
		{
			Msg( "Error filling out marine's loadout, as he has no profile\n" );
			return true;
		}
		CASW_MarineInventory *pInventory = pMR->GetProfile()->Inventory();
		if ( !pInventory )
		{
			Msg( "Error filling out marine's loadout, as couldn't get his inventory from the persistent marine ID\n" );
			return true;
		}

		pInventory->GiveInventoryToMarine( pMarine );
	}

	pMarine->InitHealth();

	return true;
}

CBaseEntity* CAlienSwarm::GetMarineSpawnPoint(CBaseEntity *pStartEntity)
{	
	do
	{
		pStartEntity = gEntList.FindEntityByClassname( pStartEntity, "info_player_start");
		if (pStartEntity && IsValidMarineStart(pStartEntity))
			return pStartEntity;
	} while (pStartEntity!=NULL);

	return NULL;
}

// make sure this spot doesn't have a marine on it already
bool CAlienSwarm::IsValidMarineStart(CBaseEntity *pSpot)
{
	//CBaseEntity *ent = NULL;
	/*
	for ( CEntitySphereQuery sphere( pSpot->GetAbsOrigin(), 128 ); ent = sphere.GetCurrentEntity(); sphere.NextEntity() )
	{
	CASW_Marine* marine;
	marine = dynamic_cast<CASW_Marine*>(ent);
	if (marine!=NULL)
	{
	Msg("rejecting this start spot as a marine is nearby\n");
	return false;
	}
	}*/

	//Msg("this start spot is good\n");
	return true;
}

void CAlienSwarm::StartStim( float duration, CBaseEntity *pSource )
{
	m_flStimEndTime = gpGlobals->curtime + duration;
	m_flStartStimTime = gpGlobals->curtime;
	m_hStartStimPlayer = pSource;
}

void CAlienSwarm::StopStim()
{
	m_flStimEndTime = gpGlobals->curtime;
}

void CAlienSwarm::PlayerThink( CBasePlayer *pPlayer )
{
}

// --------------------------------------------------------------------------------------------------- //
// Voice helper
// --------------------------------------------------------------------------------------------------- //

class CVoiceGameMgrHelper : public IVoiceGameMgrHelper
{
public:
	virtual bool		CanPlayerHearPlayer( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity )
	{
		// players can always hear each other in Infested
		return true;
	}
};
CVoiceGameMgrHelper g_VoiceGameMgrHelper;
IVoiceGameMgrHelper *g_pVoiceGameMgrHelper = &g_VoiceGameMgrHelper;

// World.cpp calls this but we don't use it in Infested.
void InitBodyQue()
{
}

// alters damage based on the level of the alien
float CAlienSwarm::ModifyDamageByLevel( float flDamage, int iLevel )
{
	if ( iLevel < 1 )
		return flDamage;

	if ( asw_debug_alien_damage.GetBool() )
	{
		Msg("Modifying alien damage by level %d. Base damage is %f.  Modified is ", iLevel, flDamage );
	}
	float fDiff = iLevel - 1;
	float f = 1.0 + fDiff * asw_difficulty_alien_damage_step.GetFloat();
	if ( asw_debug_alien_damage.GetBool() )
	{
		Msg("%d\n", (int) (f* flDamage));
	}
	return MAX(1.0f, f * flDamage);
}

void CAlienSwarm::Think()
{
	GetVoiceGameMgr()->Update( gpGlobals->frametime );
	SetSkillLevel( asw_skill.GetInt() );

	ThinkUpdateTimescale();

	switch (m_iGameState)
	{
	case ASW_GS_BRIEFING:	
		{
			// let our mission chooser source think while we're relatively idle in the briefing, in case it needs to be scanning for missions
			if (missionchooser && missionchooser->LocalMissionSource() && IsMultiplayer())
			{
				missionchooser->LocalMissionSource()->IdleThink();
			}
			if ( m_bShouldStartMission )
				StartMission();

			CheckForceReady();
		}
		break;
	case ASW_GS_LAUNCHING:
		{
			UpdateLaunching();
		}
		break;
	case ASW_GS_DEBRIEF:
		{
			CheckForceReady();
			if (gpGlobals->curtime >= m_fRemoveAliensTime && m_fRemoveAliensTime != 0 )
			{
				RemoveAllAliens();
				RemoveNoisyWeapons();
			}
		}
		break;
	case ASW_GS_INGAME:
		{
			if ( m_iForceReadyType == ASW_FR_INGAME_RESTART )
			{
				CheckForceReady();
			}

			m_pNavMeshBuilder->Update();
		}
		break;
	case ASW_GS_OUTRO:
		{
			if (gpGlobals->curtime > m_fLaunchOutroMapTime)
			{
				Msg("[S] m_fLaunchOutroMapTime is up, doing changelevel!\n");
				m_fLaunchOutroMapTime = 0;
				if (engine->IsDedicatedServer())
				{
					// change to a single mission
					engine->ChangeLevel(asw_default_mission.GetString(), NULL);
				}
				else
				{
					// move server to the outro
					const char *pszOutro = "outro_jacob";	 // the default
					engine->ChangeLevel(pszOutro, NULL);
				}
			}
		}
		break;
	}

	ThinkCheckForPlayersLeft();

	if (m_iCurrentVoteType != ASW_VOTE_NONE)
		UpdateVote();

	ThinkUpdateMapbuilder();
	ThinkResurrections();
}


void CAlienSwarm::ThinkUpdateTimescale() RESTRICT 
{
	if ( GetGameState() != ASW_GS_INGAME )
	{
		// No slowdown when we're not in game
		GameTimescale()->SetDesiredTimescale( 1.0f );
		return;
	}

	if ( gpGlobals->curtime >= ( m_fObjectiveSlowDownEndTime - asw_objective_slowdown_time.GetFloat() ) && gpGlobals->curtime < m_fObjectiveSlowDownEndTime )
	{
		GameTimescale()->SetDesiredTimescale( asw_objective_update_time_scale.GetFloat(), 0.08f, 0.1f, 2.0f );
		return;
	}

	if ( m_flStimEndTime > gpGlobals->curtime )
	{
		GameTimescale()->SetDesiredTimescale( asw_stim_time_scale.GetFloat() );
		return;
	}

	GameTimescale()->SetDesiredTimescale( 1.0f );
}

void CAlienSwarm::ThinkCheckForPlayersLeft() RESTRICT
{
	// notify all difficulty listeners
	int nNumAliveMarines = ASWGameResource()->CountAllAliveMarines();

	if ( m_nNumAliveMarines != nNumAliveMarines )
	{
		m_nNumAliveMarines = nNumAliveMarines;

		for ( int i = 0; i < m_pNumAliveMarinesListeners.Count(); i++ )
		{
			INumAliveMarinesListener* pListener = m_pNumAliveMarinesListeners[i];
			pListener->OnNumAliveMarinesChanged( m_nNumAliveMarines );
		}
	}

	// check if all players have left and we need to restart the server
	if (m_bCheckAllPlayersLeft)
	{
		int iPlayers = 0;

		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

			if ( pOtherPlayer && pOtherPlayer->IsConnected())
			{
				iPlayers++;
			}
		}

		if (iPlayers == 0 )
		{
			m_fEmptyServerTime += gpGlobals->frametime;
			if (m_fEmptyServerTime > 10.0f)
			{
				if (engine->IsDedicatedServer())
				{
					// change to a single mission
					Msg("Empty dedicated server restarting map\n");
					engine->ChangeLevel(asw_default_mission.GetString(), NULL);
				}
			}
		}
		else
		{
			m_bCheckAllPlayersLeft = false;
			m_fEmptyServerTime = 0;
		}
	}
}

void CAlienSwarm::ThinkUpdateMapbuilder() RESTRICT
{
	if ( m_pMapBuilder )
	{
		if ( m_bMapBuildScheduled && m_pMapBuilder->IsBuildingMission() )
		{
			m_pMapBuilder->Update( Plat_FloatTime() );
			ASWGameResource()->m_fMapGenerationProgress = m_pMapBuilder->GetProgress();
			if ( Q_strcmp( m_pMapBuilder->GetStatusMessage(), ASWGameResource()->m_szMapGenerationStatus.Get() ) )
			{
				Q_snprintf( ASWGameResource()->m_szMapGenerationStatus.GetForModify(), 128, "%s", m_pMapBuilder->GetStatusMessage() );
			}
		}
		else if ( m_bMapBuildScheduled ) // finished building
		{
			m_bMapBuildScheduled = false;
			Assert( m_pMapBuilder->GetProgress() == 1.0f );

			// check if all the clients have finished generating this map
			bool bAllFinished = true;
			if ( asw_client_build_maps.GetBool() )
			{
				CBasePlayer *pListenServer = engine->IsDedicatedServer() ? NULL : UTIL_GetListenServerHost();
				for ( int i = 1; i <= gpGlobals->maxClients; i++ )
				{
					CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));
					if ( pOtherPlayer && pOtherPlayer->IsConnected()
						&& pOtherPlayer != pListenServer					// listen server doesn't generate the map clientside
						&& pOtherPlayer->m_fMapGenerationProgress.Get() < 1.0f )
					{
						bAllFinished = false;
						break;
					}
				}
			}

			if ( bAllFinished )
			{
				// make sure the random convars are on	
				asw_random_weapons.SetValue( 1 );
				asw_money.SetValue( 1 );

				//launch the map
				char fixedname[ 512 ];
				Q_strncpy( fixedname, m_pMapBuilder->GetMapName(), sizeof( fixedname ) );
				Q_StripExtension( fixedname, fixedname, sizeof( fixedname ) );

				engine->ChangeLevel( fixedname, NULL );
			}
		}
	}
}

// broken into a function so can be more useful computation later -- eg, 
// are any marines inside an exit trigger
inline bool ResurrectionsAllowed()
{
	float fResInterval = asw_marine_resurrection_interval.GetFloat();
	if ( fResInterval <= 0 ) // resurrection disabled
		return false;

	if ( asw_marine_body_snatchers.GetBool() )
	{
		static bool warnonce = false;
		if ( !warnonce )
		{
			Warning( "Marine resurrections and body-snatchers enabled simultaneously. Don't do that.\n" );
			warnonce=true;
		}
		return false;
	}

	return true;
}

void CAlienSwarm::ThinkResurrections() RESTRICT
{
	if ( !asw_resurrect_in_supply_rooms.GetBool() )
		return;

	if ( gpGlobals->curtime < m_flNextResurrectionCheckTime )	
		return;

	// Make sure we are in a random mission.
	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	// if any marine is in a resupply room, we can do resurrections
	const int numMarineResources = ASWGameResource()->GetMaxMarineResources();
	CASW_Marine *pResupplyMarine = NULL;
	for ( int i=0; i < numMarineResources ; i++ )
	{
		CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
		CASW_Marine *pMarine = pMR ? pMR->GetMarineEntity() : NULL;
		if ( pMarine )
		{
			IASW_Room_Details *pRoom = missionchooser->RandomMissions()->GetRoomDetails( pMarine->GetAbsOrigin() );
			if ( !pRoom )
				continue;

			if ( pRoom->HasTag( "Resupply" ) )
			{
				pResupplyMarine = pMarine;
				break;
			}
		}
	}

	m_flNextResurrectionCheckTime = gpGlobals->curtime + 1.0f;

	if ( GetGameState() != ASW_GS_INGAME  ||
		gpGlobals->curtime - m_fMissionStartedTime < 5.0f ) // work around a strange bug where marines would resurrect before the black screen faded in
		return;

	if ( pResupplyMarine )
	{
		for ( int i=0; i < numMarineResources ; i++ )
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
			if ( pMR && !pMR->IsAlive() //&&  // if marine exists, is dead, and 
				//( (gpGlobals->curtime - pMR->m_fDeathTime) >= fResInterval ) // died long enough ago
				)
			{
				Resurrect( pMR, pResupplyMarine );
				return; // don't do two in a frame
			}
		}
	}
}

extern ConVar asw_horde_min_distance;

// Respawn a dead marine.
void CAlienSwarm::Resurrect( CASW_Marine_Resource * RESTRICT pMR, CASW_Marine *pRespawnNearMarine )  
{
	//AssertMsg1( !pMR->IsAlive() && 
		//((gpGlobals->curtime - pMR->m_fDeathTime) >= asw_marine_resurrection_interval.GetFloat() ),
		//"Tried to respawn %s before its time!", pMR->GetProfile()->GetShortName() );

	CAI_Network* RESTRICT pNetwork = g_pBigAINet;
	if ( !pNetwork || !pNetwork->NumNodes() )
	{
		Warning("Error: Can't resurrect marines as this map has no node network\n");
		asw_marine_resurrection_interval.SetValue( 0.0f );
		return;
	}

	// walk over the network to find a node close enough to the marines. (For now I'll just choose one at random.)
	const Vector &vecMarineHullMins = NAI_Hull::Mins( HULL_HUMAN );
	const Vector &vecMarineHullMaxs = NAI_Hull::Maxs( HULL_HUMAN );
	const int iNumNodes = pNetwork->NumNodes();
	CAI_Node * RESTRICT pSpawnNode = NULL;
	float flNearestDist = FLT_MAX;
	Vector vecSpawnPos;
	Vector vecChosenSpawnPos;
	for ( int i = 0; i < iNumNodes; ++i )
	{
		CAI_Node * RESTRICT const pNode = pNetwork->GetNode( i );
		if ( !pNode || pNode->GetType() != NODE_GROUND )
			continue;

		vecSpawnPos = pNode->GetPosition( HULL_HUMAN );

		// find the nearest marine to this node
		//float flDistance = 0;
		CASW_Marine *pMarine = pRespawnNearMarine; //dynamic_cast<CASW_Marine*>(UTIL_ASW_NearestMarine( vecSpawnPos, flDistance ));
		if ( !pMarine )
			return;

		// TODO: check for exit triggers
#if 0
		// check node isn't in an exit trigger
		bool bInsideEscapeArea = false;
		for ( int d=0; d < pSpawnMan->m_EscapeTriggers.Count(); d++ )
		{
			if (pSpawnMan->m_EscapeTriggers[d]->CollisionProp()->IsPointInBounds( vecPos ) )
			{
				bInsideEscapeArea = true;
				break;
			}
		}
		if ( bInsideEscapeArea )
			continue;
#endif

		float flDist = pMarine->GetAbsOrigin().DistToSqr( vecSpawnPos );
		if ( flDist < flNearestDist )
		{
			// check if there's a route from this node to the marine(s)
			AI_Waypoint_t * RESTRICT const pRoute  = ASWPathUtils()->BuildRoute( vecSpawnPos, pMarine->GetAbsOrigin(), NULL, 100 );
			if ( !pRoute )
			{
				continue;
			}
			else
			{
				ASWPathUtils()->DeleteRoute( pRoute ); // don't leak routes
			}

			if ( !ASWDirector() )
				continue;

			if ( !ASWDirector()->ValidSpawnPoint( vecSpawnPos + Vector(0,0,32), vecMarineHullMins, vecMarineHullMaxs, true ) )
				continue;

			// if down here, have a candidate node
			pSpawnNode = pNode;
			flNearestDist = flDist;
			vecChosenSpawnPos = vecSpawnPos;
		}
	}

	if ( !pSpawnNode ) // no acceptable resurrect locations
		return;

	// WISE FWOM YOUW GWAVE!
	if ( !SpawnMarineAt( pMR, vecChosenSpawnPos + Vector(0,0,1), QAngle(0,0,0 ), true ) )
	{
		Msg( "Failed to spawn marine %s\n", pMR->GetProfile()->GetShortName() );
		return ;
	}
	else
	{
		CASW_Marine *pMarine = pMR->GetMarineEntity();
		AssertMsg1( pMarine, "SpawnMarineAt failed to populate marine resource %s with a marine entity!\n", pMR->GetProfile()->GetShortName() );
		// switch commander to the marine if he hasn't already got one selected
		if ( !pMR->GetCommander()->GetMarine() )
			pMR->GetCommander()->SwitchMarine(0 );
		pMarine->PerformResurrectionEffect();
	}
}

void CAlienSwarm::MarineInvuln()
{
	m_bMarineInvuln = !m_bMarineInvuln;
	char text[256];

	if (m_bMarineInvuln)
		Q_snprintf( text,sizeof(text), "Marines now invulnerable\n" );
	else
		Q_snprintf( text,sizeof(text), "Marines can now be hurt\n" );		

	UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, text );

	for (int i=0;i<12;i++)
	{
		CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource(i);
		if (pMR!=NULL && pMR->GetMarineEntity()!=NULL && pMR->GetMarineEntity()->GetHealth() > 0 )
		{
			if (m_bMarineInvuln)
				pMR->GetMarineEntity()->m_takedamage	= DAMAGE_NO;
			else
				pMR->GetMarineEntity()->m_takedamage	= DAMAGE_YES;
		}
	}
}

bool CAlienSwarm::CanHaveAmmo( CBaseCombatCharacter *pPlayer, int iAmmoIndex )
{
	if ( iAmmoIndex > -1 )
	{
		// Get the max carrying capacity for this ammo
		int iMaxCarry = GetAmmoDef()->MaxCarry( iAmmoIndex, pPlayer );

		// asw - allow carrying more ammo if we have duplicate guns
		CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(pPlayer);		
		if (pMarine)
		{
			int iGuns = pMarine->GetNumberOfWeaponsUsingAmmo(iAmmoIndex);
			iMaxCarry *= iGuns;
		}

		// Does the player have room for more of this type of ammo?
		if ( pPlayer->GetAmmoCount( iAmmoIndex ) < iMaxCarry )
			return true;
	}

	return false;
}

// changes standard pickups into randomly generated items
void CAlienSwarm::ConvertPickupsToRandomWeapons()
{
	if ( asw_persistent_marines.GetBool() )
	{
		ASWSteamItems()->ConvertPickupsToRandomWeapons();
		return;
	}
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		CASW_Pickup_Weapon *pPickup = dynamic_cast<CASW_Pickup_Weapon*>(ent);
		if ( pPickup )
		{
			randomitemcriteria_t pCriteria;
			pCriteria.iItemLevel = 1;
			pCriteria.pszItemName = pPickup->GetWeaponClass();
			pCriteria.iItemQuality = AE_RARITY2;
			pCriteria.vecAbsOrigin = pPickup->GetAbsOrigin();
			pCriteria.vecAbsAngles = pPickup->GetAbsAngles();
			CASW_Weapon *pWeapon = dynamic_cast<CASW_Weapon*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
			if ( pWeapon )
			{
				UTIL_Remove( pPickup );

				// fill it with ammo
				int iPrimaryAmmo = pWeapon->GetDefaultClip1();	
				int iSecondaryAmmo = pWeapon->GetDefaultClip2();

				pWeapon->SetClip1( iPrimaryAmmo );
				pWeapon->SetClip2( iSecondaryAmmo );

				// marine's should never have any ammo on them that isn't contained within an ammobox pickup item
				// the only time a marine gets ammo that isn't in a gun is when they are about to load it into the gun during Reload

				if ( pWeapon->GetPrimaryAmmoType()!=-1 )
				{
					int iBullets = pWeapon->GetMaxClip1();

					pWeapon->SetPrimaryAmmoCount( iBullets );
				}

			}
		}
	}
}

// changes standard pickups into randomly generated items
void CAlienSwarm::ConvertAmmoPickupsToAmmoItems()
{
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		CASW_Ammo *pPickup = dynamic_cast<CASW_Ammo*>(ent);
		if ( pPickup && ( ( !pPickup->GetAttributeContainer()->GetItem() ) || ( !pPickup->GetAttributeContainer()->GetItem()->IsValid() ) ) )
		{
			randomitemcriteria_t pCriteria;
			pCriteria.iItemLevel = 1;
			pCriteria.pszItemName = pPickup->GetClassname();
			pCriteria.iItemQuality = AE_RARITY1;
			pCriteria.vecAbsOrigin = pPickup->GetAbsOrigin();
			pCriteria.vecAbsAngles = pPickup->GetAbsAngles();
			CASW_Ammo *pAmmo = dynamic_cast<CASW_Ammo*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
			if ( pAmmo )
			{
				pAmmo->CopyInfoFromOther( pPickup );
				UTIL_Remove( pPickup );
			}
		}
	}
}

// item spawning
bool CAlienSwarm::GetDropPositionForSpawnedItem( CASW_Weapon *pWeapon, const Vector &vecStartPos, const float flNearbyDist, Vector *pVecResult  )
{
	// try spawning increasingly further away from the source after each failed attempt to find a free grid square
	for ( int iGridMax = 3; iGridMax <= 7; iGridMax += 2 )
	{
		if ( GetDropPositionForSpawnedItem( pWeapon, vecStartPos, iGridMax, flNearbyDist, pVecResult ) )
			return true;
	}

	return false;
}

bool CAlienSwarm::GetDropPositionForSpawnedItem( CASW_Weapon *pWeapon, const Vector &vecStartPos, const int iGridMax, const float flNearbyDist, Vector *pVecResult  )
{
	Vector vecEndPos = vecStartPos;

	const int		iHalfGridMax = iGridMax / 2;
	const float		flGridSize = flNearbyDist * ( 52.0f / 40.0f );
	const int		iGridListSize = iGridMax * iGridMax;

	bool* bGrid = (bool *)stackalloc( iGridMax * iGridMax * sizeof(bool) );
	int* iGridList = (int *)stackalloc( iGridListSize * sizeof(int) );

	for ( int i=0; i<iGridMax; i++ )
	{
		for ( int j=0; j<iGridMax; j++ )
		{
			bGrid[ i + j * iGridMax ] = true;
			iGridList[ i * iGridMax + j ] = i * iGridMax + j;
		}
	}

	for ( int i = 0; i < iGridMax * 2; i++ )
	{
		int iFirstIndex = RandomInt( 0, iGridListSize - 1 );
		int iSecondIndex = RandomInt( 0, iGridListSize - 1 );
		int iFirstValue = iGridList[ iFirstIndex ];
		iGridList[ iFirstIndex ] = iGridList[ iSecondIndex ];
		iGridList[ iSecondIndex ] = iFirstValue;
	}

	if ( asw_item_spawn_flip_debug.GetBool() )
	{
		Msg( "*** NEW ITEMFLIP: List is " );
		for ( int i = 0; i < iGridListSize; i++ )
		{
			Msg( "%d,", iGridList[ i ] );
		}
		Msg( "\n" );
	}

	bool bValidSpot = false;

	for ( int i=0; i<iGridListSize; i++ )
	{
		int iRandNumY = iGridList[ i ] / iGridMax;
		int iRandNumX = iGridList[ i ] - ( iRandNumY * iGridMax );

		if ( asw_item_spawn_flip_debug.GetBool() )
			Msg( "  ITEMFLIP: Testing spot %d %d\n", iRandNumX, iRandNumY );

		// if this spot was previously marked as an obstructed spot, we may have hit our pattern
		// increment the iRandNumX position by 1
		if ( bGrid[ iRandNumX + iRandNumY * iGridMax ] == false )
		{
			if ( asw_item_spawn_flip_debug.GetBool() )
				Msg( "  ITEMFLIP: This spot was previously marked as bad, shifting position (%d-%d)\n", iRandNumX, iRandNumY );
		}
		else
		{
			// assume the item can fit in a 28 unit space
			int iGridOffsetX = (iRandNumX-iHalfGridMax)*flGridSize;
			int iGridOffsetY = (iRandNumY-iHalfGridMax)*flGridSize;

			Vector vecGridPos = vecStartPos;
			vecGridPos.x += iGridOffsetX;
			vecGridPos.y += iGridOffsetY;

			bool bWeaponNear = false;

			// first we see if there are any items on the ground where you want to place ours
			CBaseEntity *pNearby[256];
			int nearbyCount = UTIL_EntitiesInBox( pNearby, ARRAYSIZE(pNearby), vecGridPos + Vector(-flNearbyDist,-flNearbyDist,-64), vecGridPos + Vector(flNearbyDist,flNearbyDist,16), 0 );
			if ( asw_item_spawn_flip_debug.GetBool() )
				NDebugOverlay::Box(Vector( 0, 0, 0 ), vecGridPos + Vector(-flNearbyDist,-flNearbyDist,-64), vecGridPos + Vector(flNearbyDist,flNearbyDist,16), 0, 0, 255, 0, 4.0f );
			for ( int i = 0; i < nearbyCount; i++ )
			{
				// if there is a weapon here, we don't want to do the trace below and just want to mark it as a bad spot
				CASW_Weapon *pGroundWep = dynamic_cast<CASW_Weapon*>( pNearby[i] );
				CInfoWeaponReserveSpot *pSpot = dynamic_cast<CInfoWeaponReserveSpot*>( pNearby[i] );
				if ( ( pGroundWep && (pGroundWep != pWeapon) && !pGroundWep->GetOwner() && !pGroundWep->m_bSpawnDelayDenyPickup ) || pSpot )
				{
					bWeaponNear = true;
					if ( asw_item_spawn_flip_debug.GetBool() )
					{
						NDebugOverlay::Box(vecGridPos, Vector(-flNearbyDist,-flNearbyDist,0), Vector(flNearbyDist,flNearbyDist,0), 255, 0, 0, 0, 3.0f );
						NDebugOverlay::Text( vecGridPos, pGroundWep ? pGroundWep->GetClassname() : "Unknown", true, 3.0f );
						Msg( "  ITEMFLIP: Bad spot, weapon near or reserved by other weapon (%d-%d) %s\n", iRandNumX, iRandNumY, pGroundWep ? pGroundWep->GetClassname() : "" );
					}
					break;
				}
			}

			if ( !bWeaponNear )
			{
				// we have our end pos, 

				// now do a single trace at the center of the box to figure out if this is a ledge
				trace_t tr;
				UTIL_TraceLine( vecGridPos + Vector( 0, 0, 32), vecGridPos - Vector( 0, 0, 128),
					MASK_PLAYERSOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
				if ( !tr.startsolid && tr.fraction < 1.0f )
				{
					// trace from the spawn origin to the spot we want to place the item to see if we have LOS
					trace_t tr2;
					UTIL_TraceLine( vecStartPos, tr.endpos + Vector( 0, 0, 16 ),
						MASK_PLAYERSOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr2 );

					if ( tr2.fraction == 1.0 )
					{
						trace_t tr3;
						// if the trace is good, do a hull trace to see if we are embedded in a wall or if we are on stairs
						UTIL_TraceHull( tr.endpos + Vector( 0, 0, 42 ),
							tr.endpos,
							Vector(-flNearbyDist,-flNearbyDist,0), Vector(flNearbyDist,flNearbyDist,0),
							MASK_PLAYERSOLID_BRUSHONLY,
							NULL,
							COLLISION_GROUP_NONE,
							&tr3 );
						if ( !tr3.startsolid && tr3.plane.normal.z < 0.4 && tr3.fraction > 0.75 )		// current location is fine
						{
							// we found a valid spot
							bValidSpot = true;
							vecEndPos = tr3.endpos;
						}
						else
						{
							if ( asw_item_spawn_flip_debug.GetBool() )
								Msg( "  ITEMFLIP: third trace failed, hull is either starting in solid, hit too high or slope plane is too great (%d-%d)\n", iRandNumX, iRandNumY );
						}
					}
					else
					{
						if ( asw_item_spawn_flip_debug.GetBool() )
							Msg( "  ITEMFLIP: second trace failed, don't have LOS (%d-%d)\n", iRandNumX, iRandNumY );
					}
				}
				else
				{
					if ( asw_item_spawn_flip_debug.GetBool() )
					{
						Msg( "  ITEMFLIP: first trace failed, ledge or start solid (%d-%d).  Hit %d %s\n", iRandNumX, iRandNumY, tr.m_pEnt ?  tr.m_pEnt->entindex() : -1, tr.m_pEnt ? tr.m_pEnt->GetClassname() : "NULL");
						NDebugOverlay::Line( vecGridPos + Vector( 0, 0, 32 ), vecGridPos - Vector( 0, 0, 128), 255, 255, 0, true, 30.0f );
					}
				}
			}

			if ( bValidSpot == false )
			{
				// mark it as a bad spot, 
				bGrid[ iRandNumX + iRandNumY * iGridMax ] = false;
				if ( asw_item_spawn_flip_debug.GetBool() )
					NDebugOverlay::Box(vecGridPos, Vector(-flNearbyDist,-flNearbyDist,0), Vector(flNearbyDist,flNearbyDist,0), 255, 0, 0, 0, 3.0f );				
			}
		}

		if ( bValidSpot == true )
		{
			if ( asw_item_spawn_flip_debug.GetBool() )
			{
				NDebugOverlay::Box(vecEndPos, Vector(-flNearbyDist,-flNearbyDist,0), Vector(flNearbyDist,flNearbyDist,0), 0, 255, 0, 0, 3.0f );
				Msg( "   SUCCESS\n");
			}
			break;
		}
	}

	// if we didn't find any spots, just put it at the floor of the spawn spot
	if ( bValidSpot == false )
	{
		trace_t tr;
		UTIL_TraceLine( vecStartPos, vecStartPos - Vector( 0, 0, 128),
			MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );

		vecEndPos = tr.endpos;
		if ( asw_item_spawn_flip_debug.GetBool() )
		{
			NDebugOverlay::Box(vecEndPos, Vector(-flNearbyDist,-flNearbyDist,0), Vector(flNearbyDist,flNearbyDist,0), 255, 0, 255, 0, 3.0f );
			Msg( "   FAILED TO FIND A SPOT\n");
		}
	}

	*pVecResult = vecEndPos;
	return bValidSpot;
}

// AI Class stuff

Class_T s_alienClasses[]={
	( Class_T ) CLASS_ASW_DRONE,
	( Class_T ) CLASS_ASW_SHIELDBUG,
	( Class_T ) CLASS_ASW_PARASITE,
	( Class_T ) CLASS_ASW_HARVESTER,
	( Class_T ) CLASS_ASW_GRUB,
	( Class_T ) CLASS_ASW_ZOMBIE,
	( Class_T ) CLASS_ASW_HYDRA,
	( Class_T ) CLASS_ASW_BLOB,
	( Class_T ) CLASS_ASW_SHAMAN,
	( Class_T ) CLASS_ASW_RUNNER,
	( Class_T ) CLASS_ASW_MORTAR_BUG,
	( Class_T ) CLASS_ASW_MEATBUG,
	( Class_T ) CLASS_ASW_QUEEN,
	( Class_T ) CLASS_ASW_BOOMER,
	( Class_T ) CLASS_ASW_BOOMERMINI,
	( Class_T ) CLASS_ASW_RANGER,
	( Class_T ) CLASS_ASW_FLOCK,
	( Class_T ) CLASS_ASW_ANTLION,
	( Class_T ) CLASS_ASW_HEADCRAB,
	( Class_T ) CLASS_ASW_ANTLION_GUARD,
	( Class_T ) CLASS_ASW_COMBINE,
};

Class_T s_humanClasses[]={
	CLASS_PLAYER,
	(Class_T) CLASS_ASW_MARINE,
	(Class_T) CLASS_ASW_COLONIST,
	(Class_T) CLASS_ASW_SENTRY_GUN,
	(Class_T) CLASS_ASW_FRIENDLY_ALIEN,
};

void CAlienSwarm::InitDefaultAIRelationships()
{
	BaseClass::InitDefaultAIRelationships();

	CAI_BaseNPC::AllocateDefaultRelationships();
	
	// set up faction relationships
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_MARINES, FACTION_ALIENS, D_HATE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_MARINES, FACTION_MARINES, D_LIKE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_MARINES, FACTION_COMBINE, D_HATE, 0 );
	
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_ALIENS, FACTION_ALIENS, D_LIKE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_ALIENS, FACTION_MARINES, D_HATE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_ALIENS, FACTION_COMBINE, D_HATE, 1 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_ALIENS, FACTION_FLARES, D_HATE, 999 );

	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_COMBINE, FACTION_ALIENS, D_HATE, 1 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_COMBINE, FACTION_MARINES, D_HATE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_COMBINE, FACTION_COMBINE, D_LIKE, 0 );
	CAI_BaseNPC::SetDefaultFactionRelationship(FACTION_COMBINE, FACTION_FLARES, D_HATE, 999 );
}

void CAlienSwarm::MakeFriendlyToMarines( CASW_Alien *pAlien )
{
	if ( !pAlien || pAlien->GetAlienQuality() == NPC_QUALITY_CHAMPION )
		return;

	pAlien->ClearThreat();
	pAlien->ChangeFaction( FACTION_MARINES );
	pAlien->SetEnemy( NULL );
	pAlien->SetCollisionGroup( COLLISION_GROUP_PLAYER );
}

void CAlienSwarm::RestoreDefaultRelationships( CASW_Alien *pAlien )
{
	if ( !pAlien )
		return;

	pAlien->ChangeFaction( FACTION_ALIENS );
	pAlien->SetEnemy( NULL );
	pAlien->SetCollisionGroup( COLLISION_GROUP_NPC );
}

CASW_Mission_Manager* CAlienSwarm::GetMissionManager()
{
	return m_pMissionManager;
}

void CAlienSwarm::CheatCompleteMission()
{
	if (m_iGameState == ASW_GS_INGAME && GetMissionManager())
		GetMissionManager()->CheatCompleteMission();
}

void CAlienSwarm::MissionComplete(bool bSuccess)
{
	if (m_iGameState >= ASW_GS_DEBRIEF)	// already completed the mission
		return;

	if ( SteamClient() && SteamUserItems() )
	{
		//SteamUserItems()->DeleteAllTemporaryItems();
	}

	StopStim();
	// setting these variables will make the player's go into their debrief screens
	if (bSuccess)
		m_bMissionSuccess = true;
	else
		m_bMissionFailed = true;
	SetGameState(ASW_GS_DEBRIEF);

	// make sure all players are marked as not ready to leave debrief
	if ( ASWGameResource() )
	{
		for ( int i = 0; i < ASW_MAX_READY_PLAYERS; i++ )
		{
			ASWGameResource()->m_bPlayerReady.Set(i, false);
			ASWGameResource()->m_bPlayerNotReady[ i ] = false;
		}
	}

	Msg("Set game state to debrief\n");

	// set all players to FL_FROZEN
	for ( int i = 1; i <= MAX_PLAYERS; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );

		if ( pPlayer )
		{
			pPlayer->AddFlag( FL_FROZEN );
		}
	}

	// freeze all the npcs
	CAI_BaseNPC *npc = gEntList.NextEntByClass( (CAI_BaseNPC *)NULL );
	while (npc)
	{
		npc->SetActivity(ACT_IDLE);
		if (!npc->IsCurSchedule(SCHED_NPC_FREEZE))
			npc->ToggleFreeze();			
		npc = gEntList.NextEntByClass(npc);
	}
	// remove all the spawners	
	int iCount = 0;
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		if (ent!=NULL && 
			(ent->ClassMatches("asw_spawner")				
			)
			)
		{
			UTIL_Remove( ent );
			iCount++;
		}
	}
	// make marine invulnerable
	for ( int i = 0; i < ASWGameResource()->GetMaxMarineResources(); i++ )
	{
		CASW_Marine_Resource* pMR = ASWGameResource()->GetMarineResource(i);
		if ( pMR )
		{
			CASW_Marine *pMarine = pMR->GetMarineEntity();
			if ( pMarine && pMarine->GetHealth() > 0 )
			{
				pMarine->m_takedamage = DAMAGE_NO;
				pMarine->AddFlag( FL_FROZEN );
			}

			pMR->m_TimelineDamageTaken.RecordValue( 0.0f );
			pMR->m_TimelineFriendlyFire.RecordValue( 0.0f );
			pMR->m_TimelineKills.RecordValue( 0.0f );
			pMR->m_TimelineKillsTotal.RecordValue( 0.0f );
			pMR->m_TimelineMoneyTotal.RecordValue( 0.0f );
			pMR->m_TimelineXPTotal.RecordValue( 0.0f );

			if ( pMarine )
			{
				pMR->m_TimelineHealth.RecordValue( pMarine->GetHealth() );
			}
		}
	}

	// award medals	
	if (!m_bCheated)
		m_Medals.AwardMedals();

	// create stats entity to network down all the interesting numbers
	m_hDebriefStats = dynamic_cast<CASW_Debrief_Stats*>(CreateEntityByName("asw_debrief_stats"));

	if (m_hDebriefStats.Get() == NULL)
	{
		Msg("ASW: Error! Failed to create Debrief Stats\n");
		return;
	}
	else if ( ASWGameResource() )
	{
		// Count the number of survivors
		int iNumSurvivors = 0;
		int iTotalMoneyShares = 0;

		for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; i++ )
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(i);
			if ( !pMR || !pMR->GetMarineEntity() )
				continue;

			if ( pMR->IsAlive() && !pMR->GetMarineEntity()->m_bKnockedOut )
			{
				iNumSurvivors++;
				iTotalMoneyShares += iNumSurvivors;
			}
			else
			{
				iTotalMoneyShares++;
			}
		}

		int iNextMoneyRank = iNumSurvivors;

		int iMoneyShareValue = ( 100 / MAX( 1, iTotalMoneyShares ) );

		// fill in debrief stats
		//Msg("Created debrief stats, filling in values\n");	
		int iTotalKills = 0;
		float fWorstPenalty = 0;

		for ( int i = 0 ; i < ASW_MAX_MARINE_RESOURCES; i++ )
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(i);
			if ( !pMR )
				continue;

			if ( asw_persistent_marines.GetBool() && ASWInventoryManager() )
			{
				ASWInventoryManager()->UpdateSteamLoadout( pMR );
			}

			m_hDebriefStats->m_iKills.Set(i, pMR->m_iAliensKilled);
			iTotalKills += pMR->m_iAliensKilled;

			float acc = 0;
			if ( pMR->m_iPlayerShotsFired > 0 )
			{				
				acc = float(pMR->m_iPlayerShotsFired - pMR->m_iPlayerShotsMissed) / float(pMR->m_iPlayerShotsFired);
				acc *= 100.0f;
			}
			m_hDebriefStats->m_fAccuracy.Set(i, acc);
			m_hDebriefStats->m_iFF.Set(i, pMR->m_fFriendlyFireDamageDealt);
			m_hDebriefStats->m_iDamage.Set(i, pMR->m_fDamageTaken);
			m_hDebriefStats->m_iShotsFired.Set(i, pMR->m_iShotsFired);
			m_hDebriefStats->m_iWounded.Set(i, pMR->m_bTakenWoundDamage);
			m_hDebriefStats->m_iAliensBurned.Set(i, pMR->m_iMineKills);
			m_hDebriefStats->m_iHealthHealed.Set(i, pMR->m_iMedicHealing);
			m_hDebriefStats->m_iFastHacks.Set(i, pMR->m_iFastDoorHacks + pMR->m_iFastComputerHacks);
			m_hDebriefStats->m_bSurvived.Set( i, pMR->GetMarineEntity() && pMR->IsAlive() && !pMR->GetMarineEntity()->m_bKnockedOut );
			m_hDebriefStats->m_iAwardedMoney.Set( i, ASWGameResource()->GetTeamMoney() * MAX( 1, iNumSurvivors ) );

			if ( m_hDebriefStats->m_bSurvived[ i ] )
			{
				int iMoneyCollected = pMR->m_TimelineMoneyTotal.GetValue( pMR->m_TimelineMoneyTotal.Count() - 1 );
				int iHighestRank = iNextMoneyRank * iMoneyShareValue;

				// Loop through previous ones to adjust their rank
				for ( int j = 0; j < i; j++ )
				{
					CASW_Marine_Resource *pOtherMR = ASWGameResource()->GetMarineResource(j);
					if ( !pOtherMR )
						continue;

					int iOtherMoneyCollected = pOtherMR->m_TimelineMoneyTotal.GetValue( pOtherMR->m_TimelineMoneyTotal.Count() - 1 );

					if ( iMoneyCollected > iOtherMoneyCollected )
					{
						int iOtherRank = m_hDebriefStats->m_iMoneyRank.Get( j );

						if ( iOtherRank > iMoneyShareValue )
						{
							if ( iOtherRank > iHighestRank )
							{
								iHighestRank = iOtherRank;
							}

							m_hDebriefStats->m_iMoneyRank.Set( j, iOtherRank - iMoneyShareValue );
						}
					}
				}

				m_hDebriefStats->m_iMoneyRank.Set( i, iHighestRank );
				iNextMoneyRank--;
			}
			else
			{
				// They didn't survive, so they get a crappy rank
				m_hDebriefStats->m_iMoneyRank.Set( i, iMoneyShareValue );
			}

			// store the worst penalty for use later when penalizing skill points
			float fPenalty = pMR->m_fFriendlyFireDamageDealt * 2 + pMR->m_fDamageTaken;
			if (fPenalty > fWorstPenalty)
				fWorstPenalty = fPenalty;

			// award an additional skill point if they acheived certain medals in this mission:
			int iMedalPoints = 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_PERFECT, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_IRON_HAMMER, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_INCENDIARY_DEFENCE, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_IRON_SWORD, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_SWARM_SUPPRESSION, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_SILVER_HALO, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_GOLDEN_HALO, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_ELECTRICAL_SYSTEMS_EXPERT, pMR, true)) ? 1 : 0;
			iMedalPoints += (m_Medals.HasMedal(MEDAL_COMPUTER_SYSTEMS_EXPERT, pMR, true)) ? 1 : 0;

			// give each marine a base of 4 skill points
			m_hDebriefStats->m_iSkillPointsAwarded.Set(i, 4 + iMedalPoints);

			// tell everyone about bouncing shot kills for debugging:
			if (pMR->m_iAliensKilledByBouncingBullets > 0 )
			{				
				char buffer[256];
				Q_snprintf(buffer,sizeof(buffer), "%d", pMR->m_iAliensKilledByBouncingBullets);
				UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_bouncing_kills", pMR->GetProfile()->GetShortName(), buffer);
			}
		}		

		// penalize skill points if each marine's penalty is over threshold of 60 and at least 20% of the worst marine's penalty
		for (int i=0;i<ASW_MAX_MARINE_RESOURCES;i++)
		{
			CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(i);
			if (!pMR)
				continue;

			float fPenalty = pMR->m_fFriendlyFireDamageDealt * 2 + pMR->m_fDamageTaken;
			if (fPenalty > 60 && fPenalty >= fWorstPenalty * 0.8f)
			{
				int points = m_hDebriefStats->m_iSkillPointsAwarded[i];
				m_hDebriefStats->m_iSkillPointsAwarded.Set(i, points - 1);
				// double penalty if they've done really badly
				if (fPenalty >= 200 )
				{
					points = m_hDebriefStats->m_iSkillPointsAwarded[i];
					m_hDebriefStats->m_iSkillPointsAwarded.Set(i, points - 1);
				}
			}

			// a marine is dead, give him nothing
			if (pMR->GetHealthPercent() <= 0 )
			{
				// penalize one skill point if they died
				int points = MAX( 0, m_hDebriefStats->m_iSkillPointsAwarded[i] - 1 );
				m_hDebriefStats->m_iSkillPointsAwarded.Set(i, points);
			}
		}

		if ( asw_money.GetBool() )
		{
			// All skill points are based on XP
			for ( int i = 0; i < ASW_MAX_MARINE_RESOURCES; ++i )
			{
				CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
				if ( !pMR )
					continue;

				m_hDebriefStats->m_iSkillPointsAwarded.Set( i, 0 );
			}
		}

		// fill in debrief stats team stats/time taken/etc
		m_hDebriefStats->m_iNumSurvivors = iNumSurvivors;
		m_hDebriefStats->m_iTotalKills = iTotalKills;
		m_hDebriefStats->m_fTimeTaken = gpGlobals->curtime - m_fMissionStartedTime;

		// calc the speedrun time
		int speedrun_time = 180;	// default of 3 mins
		if (GetWorldEntity() && GetSpeedrunTime(gpGlobals->maxClients > 1) > 0 )
			speedrun_time = GetSpeedrunTime(gpGlobals->maxClients > 1);

		// put in the previous best times/kills for the debrief stats
		const char *mapName = STRING(gpGlobals->mapname);
		if (MapScores())
		{
			m_hDebriefStats->m_fBestTimeTaken = MapScores()->GetBestTime(mapName, GetSkillLevel());
			m_hDebriefStats->m_iBestKills = MapScores()->GetBestKills(mapName, GetSkillLevel());
			m_hDebriefStats->m_iSpeedrunTime = speedrun_time;
		}

		// check for updating unlocked modes and scores
		if (MapScores() && GetMissionSuccess())	// && !m_bCheated
		{
			bool bJustUnlockedCarnage = false;
			bool bJustUnlockedUber = false;
			bool bJustUnlockedHardcore = false;

			// unlock special modes only in single mission mode
			if ( GetSkillLevel() >= 2)
			{
				//Msg("Checking for map %s unlocks\n", mapName);
				if (!MapScores()->IsModeUnlocked(mapName, GetSkillLevel(), ASW_SM_CARNAGE))
				{					
					// check for unlocking carnage (if we completed the mission on Insane)
					bJustUnlockedCarnage = (GetSkillLevel() == 4);
					//Msg("Checked just carnage unlock = %d\n", bJustUnlockedCarnage);
				}
				if (!MapScores()->IsModeUnlocked(mapName, GetSkillLevel(), ASW_SM_UBER))
				{
					// check for unlocking uber
					bJustUnlockedUber = (m_hDebriefStats->m_fTimeTaken.Get() < speedrun_time);
					//Msg("Checked just uber unlock = %d (time take %f, speedryn time = %f)\n", bJustUnlockedUber,
					//m_hDebriefStats->m_fTimeTaken.Get(), speedrun_time);
				}
				if (!MapScores()->IsModeUnlocked(mapName, GetSkillLevel(), ASW_SM_HARDCORE))
				{
					// check for unlocking hardcore (all marines alive on normal or above
					if (ASWGameResource())
					{
						bool bAllMarinesAlive = true;
						for (int i=0;i<ASWGameResource()->GetMaxMarineResources();i++)
						{
							CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(i);
							if (!pMR)
								continue;

							if (pMR->GetHealthPercent() <= 0 )
							{
								bAllMarinesAlive = false;
								break;
							}
						}
						bJustUnlockedHardcore = bAllMarinesAlive;
						//Msg("Checked just hardcore unlock = %d\n", bJustUnlockedHardcore);
					}
				}
			}			

			int iUnlockModes = (bJustUnlockedCarnage ? ASW_SM_CARNAGE : 0 ) +
				(bJustUnlockedUber ? ASW_SM_UBER : 0 ) +
				(bJustUnlockedHardcore ? ASW_SM_HARDCORE : 0 );

			// put the just unlocked modes into the debrief stats, so players can print a message on their debrief
			m_hDebriefStats->m_bJustUnlockedCarnage = bJustUnlockedCarnage;
			m_hDebriefStats->m_bJustUnlockedUber = bJustUnlockedUber;
			m_hDebriefStats->m_bJustUnlockedHardcore = bJustUnlockedHardcore;

			// notify players if we beat the speedrun time, even if we already have uber unlocked
			m_hDebriefStats->m_bBeatSpeedrunTime = (m_hDebriefStats->m_fTimeTaken.Get() < speedrun_time);

			// notify the mapscores of our data so it can save it
			MapScores()->OnMapCompleted(mapName, GetSkillLevel(), m_hDebriefStats->m_fTimeTaken.Get(), m_hDebriefStats->m_iTotalKills.Get(), iUnlockModes);
		}

		m_hDebriefStats->Spawn();
	}

	// reset the progress if we finish the tutorial successfully
	if (IsTutorialMap() && bSuccess)
	{
		asw_tutorial_save_stage.SetValue(0 );
	}

	// shut everything up
	StopAllAmbientSounds();


	// store stats for uploading
	CASW_GameStats.Event_MissionComplete( m_bMissionSuccess );

	// stats todo:
	//if (ASWGameStats())
	//ASWGameStats()->AddMapRecord();

	// print debug messages for uber spawning
	//char buffer[256];
	//Q_snprintf(buffer, sizeof(buffer), "Uber: Fail=%d Spawn=%d Normal:%d\n", 
	//CASW_Spawner::s_iFailedUberSpawns,
	//CASW_Spawner::s_iUberDronesSpawned,
	//CASW_Spawner::s_iNormalDronesSpawned);
	//UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, buffer);	

	// set a timer to remove all the aliens once clients have had a chance to fade out
	m_fRemoveAliensTime = gpGlobals->curtime + 2.4f;
}

void CAlienSwarm::ShowObjectiveMessage( CBaseEntity *pObjective, MissionCompleteSequence_t nType )
{
	if ( !pObjective )
		return;

	Msg( "Objective %s ShowObjectivesMessage\n", STRING(pObjective->GetEntityName()) );

	if ( nType == MISSION_COMPLETE_SEQUENCE_COMPLETED )
	{
		m_fObjectiveSlowDownEndTime = gpGlobals->curtime + asw_objective_slowdown_delay.GetFloat() + asw_objective_slowdown_time.GetFloat();
	}

	EHANDLE hObjective = pObjective;

	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "ShowObjectivesMessage" );
	WRITE_EHANDLE( hObjective );
	WRITE_SHORT( nType );
	MessageEnd();
}

void CAlienSwarm::RemoveAllAliens()
{
	m_fRemoveAliensTime = 0;
	int iCount = 0;
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		if (  FStrEq("asw_drone", ent->GetClassname())	|| 
			FStrEq("asw_drone_jumper", ent->GetClassname())	|| 
			FStrEq("asw_alien_goo", ent->GetClassname())	|| 
			FStrEq("asw_grub_sac", ent->GetClassname())	|| 
			FStrEq("asw_grub", ent->GetClassname())	|| 
			FStrEq("asw_harvester", ent->GetClassname())	|| 
			FStrEq("asw_parasite", ent->GetClassname())	|| 
			FStrEq("asw_parasite_defanged", ent->GetClassname())	|| 
			FStrEq("asw_shield_bug", ent->GetClassname())	|| 
			FStrEq("asw_mortar_bug", ent->GetClassname())	|| 
			FStrEq("asw_meatbug", ent->GetClassname())	|| 
			FStrEq("asw_boomer", ent->GetClassname())	|| 
			FStrEq("asw_meatbug_large", ent->GetClassname())	|| 
			FStrEq("asw_meatbug_fast", ent->GetClassname())	|| 
			FStrEq("asw_boomer_fast", ent->GetClassname())	|| 
			FStrEq("asw_hydra", ent->GetClassname())	|| 
			FStrEq("asw_houndeye", ent->GetClassname())	|| 
			FStrEq("asw_queen", ent->GetClassname()) ||
			FStrEq("asw_ranger", ent->GetClassname()) ||
			FStrEq("asw_antlion", ent->GetClassname()) ||
			FStrEq("asw_headcrab", ent->GetClassname()) ||
			FStrEq("asw_headcrab_fast", ent->GetClassname()) ||
			FStrEq("asw_headcrab_poison", ent->GetClassname()) ||
			FStrEq("asw_antlion_guard", ent->GetClassname()) ||
			FStrEq("asw_blob_tiny", ent->GetClassname()) ||
			FStrEq("asw_combine", ent->GetClassname())
			)
		{
			UTIL_Remove( ent );
			iCount++;
		}
	}
	//Msg("CAlienSwarm::RemoveAllAliens removed %d\n", iCount);
}

void CAlienSwarm::RemoveNoisyWeapons()
{
	int iCount = 0;
	CBaseEntity *ent = NULL;
	while ( (ent = gEntList.NextEnt(ent)) != NULL )
	{
		if (  FStrEq("asw_weapon_chainsaw", ent->GetClassname())
			)
		{
			UTIL_Remove( ent );
			iCount++;
		}
	}
}

// send the minimap line draw to everyone
void CAlienSwarm::BroadcastMapLine(CASW_Player *pPlayer, int linetype, int world_x, int world_y)
{
	CRecipientFilter filter;
	filter.AddAllPlayers();
	filter.RemoveRecipient(pPlayer);

	UserMessageBegin( filter, "ASWMapLine" ); // create message 
	WRITE_BYTE( (char) linetype );
	WRITE_BYTE( pPlayer->entindex() );
	WRITE_LONG( world_x );	// send the location of the map line dot
	WRITE_LONG( world_y );
	MessageEnd(); //send message
}

void CAlienSwarm::BlipSpeech(int iMarine)
{
	if (!ASWGameResource())
		return;
	CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(iMarine);
	if ( !pMR || !pMR->GetProfile() || !pMR->GetProfile()->CanScanner() )		// check the requested speech is coming from a tech
		return;
	// check no-one else said some blip speech recently
	if (gpGlobals->curtime - m_fLastBlipSpeechTime < ASW_BLIP_SPEECH_INTERVAL * 0.8f)
		return;

	CASW_Marine *pMarine = pMR->GetMarineEntity();
	if (!pMarine)
		return;

	CASW_MarineSpeech *pSpeech = pMarine->GetMarineSpeech();
	if (!pSpeech)
		return;

	if (!bPlayedBlipSpeech || random->RandomFloat() < asw_blip_speech_chance.GetFloat())
	{
		pSpeech->Chatter(CHATTER_SCANNER);
		bPlayedBlipSpeech = true;
	}

	m_fLastBlipSpeechTime = gpGlobals->curtime;
}

void CAlienSwarm::AlienKilled(CBaseEntity *pAlien, const CTakeDamageInfo &info)
{
	if ( asw_debug_alien_damage.GetBool() )
	{
		Msg("Alien %s killed by attacker %s inflictor %s\n", pAlien->GetClassname(), 
			info.GetAttacker() ? info.GetAttacker()->GetClassname() : "unknown",
			info.GetInflictor() ? info.GetInflictor()->GetClassname() : "unknown");
	}

	if ( GetMissionManager() )
	{
		GetMissionManager()->AlienKilled( pAlien );
	}

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
	if ( pMarine )
	{
		CASW_Marine_Resource *pMR = pMarine->GetMarineResource();
		if ( pMR )
		{
			pMR->m_iAliensKilled++;
			pMR->m_TimelineKills.RecordValue( 1.0f );
			pMR->m_TimelineKillsTotal.RecordValue( 1.0f );

			//if (pMarine->m_fDieHardTime > 0 )
			//{
			//pMarine->GetMarineResource()->m_iLastStandKills++;
			//}

			// count rad volume kills
			if (pAlien && pAlien->Classify() != CLASS_EARTH_FAUNA)
			{
				CASW_Weapon_EffectVolume *pRad = dynamic_cast<CASW_Weapon_EffectVolume*>(info.GetInflictor());
				if ( pRad && pRad->HasEffectFlag( ASW_WEV_BARREL ) )
				{
					pMR->m_iBarrelKills++;
				}

				// count prop kills
				CPhysicsProp *pProp = dynamic_cast<CPhysicsProp*>(info.GetInflictor());
				if ( pProp )
				{
					pMR->m_iBarrelKills++;
				}
			}

			if ( pMR->m_iSavedLife < asw_medal_lifesaver_kills.GetInt() && pAlien->Classify() == CLASS_ASW_DRONE)
			{
				// check if the alien was after another marine and was close to him
				if (pAlien->GetEnemy() != pMarine && pAlien->GetEnemy()
					&& pAlien->GetEnemy()->Classify() == CLASS_ASW_MARINE
					&& pAlien->GetEnemy()->GetHealth() <= 5
					&& pAlien->GetAbsOrigin().DistTo(pAlien->GetEnemy()->GetAbsOrigin()) < asw_medal_lifesaver_dist.GetFloat())
					pMR->m_iSavedLife++;
			}

			if ( pAlien->Classify() == CLASS_ASW_PARASITE )
			{
				CASW_Parasite *pPara = dynamic_cast<CASW_Parasite*>(pAlien);
				if ( !pPara->m_bDefanged )
				{
					pMR->m_iParasitesKilled++;
				}
			}

			// check for doing an conversation from this kill
			CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
			if ( pProfile )
			{
				// Handle swarmopedia entries
				CASW_Alien *pKilledAlien = dynamic_cast<CASW_Alien *>( pAlien );
				if ( pKilledAlien )
				{
					pProfile->UpdateSwarmopediaEntry( swarmopedia_entry_t::ENEMY, pKilledAlien->Classify(), pKilledAlien->GetLevel(), pKilledAlien->GetAlienQuality() );
				}

				if ( gpGlobals->curtime > m_fNextWWKillConv )
				{
					if ( pProfile->GetVoiceType() == ASW_VOICE_WILDCAT )
					{
						m_fNextWWKillConv = gpGlobals->curtime + random->RandomInt(asw_ww_chatter_interval_min.GetInt(), asw_ww_chatter_interval_max.GetInt());
						if (CASW_MarineSpeech::StartConversation(CONV_WILDCAT_KILL, pMarine))
							return;
					}
					else if ( pProfile->GetVoiceType() == ASW_VOICE_WOLFE )
					{
						m_fNextWWKillConv = gpGlobals->curtime + random->RandomInt(asw_ww_chatter_interval_min.GetInt(), asw_ww_chatter_interval_max.GetInt());
						if (CASW_MarineSpeech::StartConversation(CONV_WOLFE_KILL, pMarine))
							return;
					}
				}

				if (gpGlobals->curtime > m_fNextCompliment)
				{
					if (m_bSargeAndJaeger && pProfile->GetVoiceType() == ASW_VOICE_SARGE)
					{
						CASW_Marine *pOtherMarine = ASWGameResource()->FindMarineByVoiceType(ASW_VOICE_JAEGER);
						if (CASW_MarineSpeech::StartConversation(CONV_COMPLIMENT_SARGE, pOtherMarine))
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt(), asw_compliment_chatter_interval_max.GetInt());
						else
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt()*0.2f, asw_compliment_chatter_interval_max.GetInt()-0.2f);
					}
					else if (m_bSargeAndJaeger && pProfile->GetVoiceType() == ASW_VOICE_JAEGER)
					{
						CASW_Marine *pOtherMarine = ASWGameResource()->FindMarineByVoiceType(ASW_VOICE_SARGE);
						if (CASW_MarineSpeech::StartConversation(CONV_COMPLIMENT_JAEGER, pOtherMarine))
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt(), asw_compliment_chatter_interval_max.GetInt());
						else
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt()*0.2f, asw_compliment_chatter_interval_max.GetInt()-0.2f);
					}
					else if (m_bWolfeAndWildcat && pProfile->GetVoiceType() == ASW_VOICE_WILDCAT)
					{
						CASW_Marine *pOtherMarine = ASWGameResource()->FindMarineByVoiceType(ASW_VOICE_WOLFE);
						if (CASW_MarineSpeech::StartConversation(CONV_COMPLIMENT_WILDCAT,  pOtherMarine))
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt(), asw_compliment_chatter_interval_max.GetInt());
						else
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt()*0.2f, asw_compliment_chatter_interval_max.GetInt()-0.2f);
					}
					else if (m_bWolfeAndWildcat && pProfile->GetVoiceType() == ASW_VOICE_WOLFE)
					{
						CASW_Marine *pOtherMarine = ASWGameResource()->FindMarineByVoiceType(ASW_VOICE_WILDCAT);
						if (CASW_MarineSpeech::StartConversation(CONV_COMPLIMENT_WOLFE, pOtherMarine))
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt(), asw_compliment_chatter_interval_max.GetInt());
						else
							m_fNextCompliment = gpGlobals->curtime + random->RandomInt(asw_compliment_chatter_interval_min.GetInt()*0.2f, asw_compliment_chatter_interval_max.GetInt()-0.2f);
					}
				}
			}
		}
		else 
		{
			// count sentry kills	
			CASW_Sentry_Top *pSentry = dynamic_cast<CASW_Sentry_Top*>(info.GetAttacker());
			if (pSentry && pSentry->GetSentryBase() && pSentry->GetSentryBase()->m_hDeployer.Get())
			{
				pMarine = pSentry->GetSentryBase()->m_hDeployer.Get();
				if ( pMarine && pMarine->GetMarineResource() )
				{
					pMarine->GetMarineResource()->m_iSentryKills++;
				}
			}
		}
	}

	if ( asw_random_weapons.GetBool() && RandomFloat() < asw_random_drop_rate.GetFloat() )
	{
		randomitemcriteria_t pCriteria;
		pCriteria.iItemLevel = 1;
		pCriteria.pszItemName = NULL; // weapon class
		pCriteria.iItemQuality = AE_NORMAL;
		float fQuality = RandomFloat();
		if ( fQuality < 0.25f )
		{
			pCriteria.iItemQuality = AE_RARITY2;
		}
		else if ( fQuality < 0.5f )
		{
			pCriteria.iItemQuality = AE_RARITY1;
		}
		pCriteria.vecAbsOrigin = pAlien->GetAbsOrigin() + Vector(0, 0, 40 );
		pCriteria.vecAbsAngles = pAlien->GetAbsAngles();
		ItemGeneration()->GenerateRandomItem( &pCriteria );
	}

	// Give XP for the kill
	if ( pMarine && IsAlienClass( pAlien->Classify() ) )
	{
		float flXPAwarded = 0.0f;
	
		CASW_Alien *pBaseAlien = dynamic_cast< CASW_Alien* >( pAlien );
		if ( pBaseAlien )
		{
			flXPAwarded = pBaseAlien->GetExperience() * CASW_Marine_Profile::GetXPScaleForAlien( pBaseAlien->GetLevel() );
			flXPAwarded *= asw_xp_alien_kill_multiplier.GetFloat();
		}
		else
		{
			CASW_Egg *pEgg = dynamic_cast< CASW_Egg* >( pAlien );
			if ( pEgg )
			{
				flXPAwarded = asw_xp_egg_value.GetFloat();
			}
		}

		if ( flXPAwarded <= 0.0f )
		{
			return;
		}

		if ( !asw_xp_all_earn.GetBool() )
		{
			pMarine->IncrementXP( flXPAwarded );

			if ( asw_xp_debug.GetBool() )
			{
				DevMsg( "XP: %.1f for kill\n", flXPAwarded );
			}
		}
		else
		{
			// loop through all marines
			int iMaxMarines = ASWGameResource()->GetMaxMarineResources();
			for ( int i = 0; i < iMaxMarines; i++ )
			{
				CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( i );
				if ( !pMR )
					continue;

				CASW_Marine *pNearMarine = pMR->GetMarineEntity();
				if ( !pNearMarine || !pNearMarine->IsAlive() || pNearMarine->m_bKnockedOut )
				{
					continue;
				}

				if ( pMarine == pNearMarine )
				{
					pNearMarine->IncrementXP( flXPAwarded );

					if ( asw_xp_debug.GetBool() )
					{
						DevMsg( "XP: %.1f for kill\n", flXPAwarded );
					}
				}
				else if ( pMarine->GetDistanceToEntity( pNearMarine ) < asw_xp_near_distance.GetFloat() )
				{
					// give XP to nearby allies too
					pNearMarine->IncrementXP( flXPAwarded * asw_xp_near_factor.GetFloat() );
					//ASWGameResource()->IncrementTeamXP( flXPAwarded * asw_xp_near_factor.GetFloat() );

					if ( asw_xp_debug.GetBool() )
					{
						DevMsg( "XP: %.1f for nearby\n", flXPAwarded );
					}
				}			
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Custom version of radius damage that doesn't hurt marines so much and has special properties for burn damage
//-----------------------------------------------------------------------------
#define ROBUST_RADIUS_PROBE_DIST 16.0f // If a solid surface blocks the explosion, this is how far to creep along the surface looking for another way to the target
void CAlienSwarm::RadiusDamage( const CTakeDamageInfo &info, const Vector &vecSrcIn, float flRadius, int iClassIgnore, CBaseEntity *pEntityIgnore, bool bDoDamageAttributeEffects, bool bApplyEquallyToMarines )
{
	const int MASK_RADIUS_DAMAGE = MASK_SHOT&(~CONTENTS_HITBOX);
	CBaseEntity *pEntity = NULL;
	trace_t		tr;
	float		flAdjustedDamage, falloff;
	Vector		vecSpot;

	Vector vecSrc = vecSrcIn;
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( info.GetAttacker() );

	if ( flRadius )
		falloff = info.GetDamage() / flRadius;
	else
		falloff = 1.0;

	float fMarineRadius = flRadius * asw_marine_explosion_protection.GetFloat();
	float fMarineFalloff = falloff / MAX(0.01f, asw_marine_explosion_protection.GetFloat());	 

	int bInWater = (UTIL_PointContents ( vecSrc, MASK_WATER ) & MASK_WATER) ? true : false;

	if( bInWater )
	{
		// Only muffle the explosion if deeper than 2 feet in water.
		if( !(UTIL_PointContents(vecSrc + Vector(0, 0, 24),MASK_WATER) & MASK_WATER) )
		{
			bInWater = false;
		}
	}

	vecSrc.z += 1;// in case grenade is lying on the ground

	float flHalfRadiusSqr = Square( flRadius / 2.0f );
	//float flMarineHalfRadiusSqr = flHalfRadiusSqr * asw_marine_explosion_protection.GetFloat();

	// iterate on all entities in the vicinity.
	for ( CEntitySphereQuery sphere( vecSrc, flRadius ); (pEntity = sphere.GetCurrentEntity()) != NULL; sphere.NextEntity() )
	{
		// This value is used to scale damage when the explosion is blocked by some other object.
		float flBlockedDamagePercent = 0.0f;

		if ( pEntity == pEntityIgnore )
			continue;

		if ( pEntity->m_takedamage == DAMAGE_NO )
			continue;

		// UNDONE: this should check a damage mask, not an ignore
		if ( iClassIgnore != CLASS_NONE && pEntity->Classify() == iClassIgnore )
		{// houndeyes don't hurt other houndeyes with their attack
			continue;
		}

		// blast's don't tavel into or out of water
		if (bInWater && pEntity->GetWaterLevel() == 0 )
			continue;

		if (!bInWater && pEntity->GetWaterLevel() == 3)
			continue;

		// check if this is a marine and if so, he may be outside the explosion radius				
		if ( bApplyEquallyToMarines == false && pEntity->Classify() == CLASS_ASW_MARINE )
		{
			if (( vecSrc - pEntity->WorldSpaceCenter() ).Length() > fMarineRadius)
			{
				continue;
			}
		}

		// Check that the explosion can 'see' this entity.
		vecSpot = pEntity->BodyTarget( vecSrc, false );
		UTIL_TraceLine( vecSrc, vecSpot, MASK_RADIUS_DAMAGE, info.GetInflictor(), COLLISION_GROUP_NONE, &tr );

		if( old_radius_damage.GetBool() )
		{
			if ( tr.fraction != 1.0 && tr.m_pEnt != pEntity )
				continue;
		}
		else
		{
			if ( tr.fraction != 1.0 )
			{
				if ( IsExplosionTraceBlocked(&tr) )
				{
					if( ShouldUseRobustRadiusDamage( pEntity ) )
					{
						if( vecSpot.DistToSqr( vecSrc ) > flHalfRadiusSqr )
						{
							// Only use robust model on a target within one-half of the explosion's radius.
							continue;
						}

						Vector vecToTarget = vecSpot - tr.endpos;
						VectorNormalize( vecToTarget );

						// We're going to deflect the blast along the surface that 
						// interrupted a trace from explosion to this target.
						Vector vecUp, vecDeflect;
						CrossProduct( vecToTarget, tr.plane.normal, vecUp );
						CrossProduct( tr.plane.normal, vecUp, vecDeflect );
						VectorNormalize( vecDeflect );

						// Trace along the surface that intercepted the blast...
						UTIL_TraceLine( tr.endpos, tr.endpos + vecDeflect * ROBUST_RADIUS_PROBE_DIST, MASK_RADIUS_DAMAGE, info.GetInflictor(), COLLISION_GROUP_NONE, &tr );
						//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 255, 0, false, 10 );

						// ...to see if there's a nearby edge that the explosion would 'spill over' if the blast were fully simulated.
						UTIL_TraceLine( tr.endpos, vecSpot, MASK_RADIUS_DAMAGE, info.GetInflictor(), COLLISION_GROUP_NONE, &tr );
						//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 0, 0, false, 10 );

						if( tr.fraction != 1.0 && tr.DidHitWorld() )
						{
							// Still can't reach the target.
							continue;
						}
						// else fall through
					}
					else
					{
						continue;
					}
				}

				// UNDONE: Probably shouldn't let children block parents either?  Or maybe those guys should set their owner if they want this behavior?
				if( tr.m_pEnt && tr.m_pEnt != pEntity && tr.m_pEnt->GetOwnerEntity() != pEntity )
				{
					// Some entity was hit by the trace, meaning the explosion does not have clear
					// line of sight to the entity that it's trying to hurt. If the world is also
					// blocking, we do no damage.
					CBaseEntity *pBlockingEntity = tr.m_pEnt;
					//Msg( "%s may be blocked by %s...", pEntity->GetClassname(), pBlockingEntity->GetClassname() );

					UTIL_TraceLine( vecSrc, vecSpot, CONTENTS_SOLID, info.GetInflictor(), COLLISION_GROUP_NONE, &tr );

					if( tr.fraction != 1.0 )
					{
						continue;
					}

					// asw - don't let npcs reduce the damage from explosions
					if (!pBlockingEntity->IsNPC())
					{	
						// Now, if the interposing object is physics, block some explosion force based on its mass.
						if( pBlockingEntity->VPhysicsGetObject() )
						{
							const float MASS_ABSORB_ALL_DAMAGE = 350.0f;
							float flMass = pBlockingEntity->VPhysicsGetObject()->GetMass();
							float scale = flMass / MASS_ABSORB_ALL_DAMAGE;

							// Absorbed all the damage.
							if( scale >= 1.0f )
							{
								continue;
							}

							ASSERT( scale > 0.0f );
							flBlockedDamagePercent = scale;
							//Msg("Object (%s) weighing %fkg blocked %f percent of explosion damage\n", pBlockingEntity->GetClassname(), flMass, scale * 100.0f);
						}
						else
						{
							// Some object that's not the world and not physics. Generically block 25% damage
							flBlockedDamagePercent = 0.25f;
						}
					}
				}
			}
		}
		// decrease damage for marines
		if ( bApplyEquallyToMarines == false && pEntity->Classify() == CLASS_ASW_MARINE )
		{
			flAdjustedDamage = ( vecSrc - tr.endpos ).Length() * fMarineFalloff;
		}
		else
		{
			flAdjustedDamage = ( vecSrc - tr.endpos ).Length() * falloff;
		}
		flAdjustedDamage = info.GetDamage() - flAdjustedDamage;

		if ( flAdjustedDamage <= 0 )
			continue;

		// the explosion can 'see' this entity, so hurt them!
		if (tr.startsolid)
		{
			// if we're stuck inside them, fixup the position and distance
			tr.endpos = vecSrc;
			tr.fraction = 0.0;
		}

		// make explosions hurt asw_doors more
		if (FClassnameIs(pEntity, "asw_door"))
			flAdjustedDamage *= asw_door_explosion_boost.GetFloat();

		CTakeDamageInfo adjustedInfo = info;
		//Msg("%s: Blocked damage: %f percent (in:%f  out:%f)\n", pEntity->GetClassname(), flBlockedDamagePercent * 100, flAdjustedDamage, flAdjustedDamage - (flAdjustedDamage * flBlockedDamagePercent) );
		adjustedInfo.SetDamage( flAdjustedDamage - (flAdjustedDamage * flBlockedDamagePercent) );

		// Now make a consideration for skill level!
		if( info.GetAttacker() && info.GetAttacker()->IsPlayer() && pEntity->IsNPC() )
		{
			// An explosion set off by the player is harming an NPC. Adjust damage accordingly.
			adjustedInfo.AdjustPlayerDamageInflictedForSkillLevel();
		}

		// asw - if this is burn damage, don't kill the target, let him burn for a bit
		if ((adjustedInfo.GetDamageType() & DMG_BURN) && adjustedInfo.GetDamage() > 3)
		{
			if (adjustedInfo.GetDamage() > pEntity->GetHealth())
			{
				int newDamage = pEntity->GetHealth() - random->RandomInt(8, 23);
				if (newDamage <= 3)
					newDamage = 3;
				adjustedInfo.SetDamage(newDamage);
			}

			// check if this damage is coming from an incendiary grenade that might need to collect stats
			CASW_Grenade_Vindicator *pGrenade = dynamic_cast<CASW_Grenade_Vindicator*>(adjustedInfo.GetInflictor());
			if (pGrenade)
			{
				pGrenade->BurntAlien(pEntity);
			}
		}

		Vector dir = vecSpot - vecSrc;
		VectorNormalize( dir );

		// If we don't have a damage force, manufacture one
		if ( adjustedInfo.GetDamagePosition() == vec3_origin || adjustedInfo.GetDamageForce() == vec3_origin )
		{
			CalculateExplosiveDamageForce( &adjustedInfo, dir, vecSrc );
		}
		else
		{
			// Assume the force passed in is the maximum force. Decay it based on falloff.
			float flForce = adjustedInfo.GetDamageForce().Length() * falloff;
			adjustedInfo.SetDamageForce( dir * flForce );
			adjustedInfo.SetDamagePosition( vecSrc );
		}

		if ( tr.fraction != 1.0 && pEntity == tr.m_pEnt )
		{
			ClearMultiDamage( );
			pEntity->DispatchTraceAttack( adjustedInfo, dir, &tr );
			if ( pMarine && bDoDamageAttributeEffects )
			{
				pMarine->DoDamageAttributeEffects( tr.m_pEnt, adjustedInfo, dir, &tr );
			}
			ApplyMultiDamage();
		}
		else
		{
			pEntity->TakeDamage( adjustedInfo );
		}

		// Now hit all triggers along the way that respond to damage... 
		pEntity->TraceAttackToTriggers( adjustedInfo, vecSrc, tr.endpos, dir );
	}
}

// @param pFXFunc an optional function pointer that you may pass in; it will be called upon
//        every alien affected by the stumble.
void CAlienSwarm::StumbleAliensInRadius( CBaseEntity *pInflictor, const Vector &vecSrcIn, float flRadius )
{
	const int MASK_RADIUS_DAMAGE = MASK_SHOT&(~CONTENTS_HITBOX);
	CBaseEntity *pEntity = NULL;
	trace_t		tr;
	Vector		vecSpot;

	Vector vecSrc = vecSrcIn;

	vecSrc.z += 1;// in case grenade is lying on the ground

	float flHalfRadiusSqr = Square( flRadius / 2.0f );
	//float flMarineHalfRadiusSqr = flHalfRadiusSqr * asw_marine_explosion_protection.GetFloat();

	// iterate on all entities in the vicinity.
	for ( CEntitySphereQuery sphere( vecSrc, flRadius ); (pEntity = sphere.GetCurrentEntity()) != NULL; sphere.NextEntity() )
	{
		if ( pEntity->m_takedamage == DAMAGE_NO )
			continue;

		if ( !pEntity->IsNPC() )
			continue;

		// don't stumble marines
		if (pEntity->Classify() == CLASS_ASW_MARINE )
		{
			continue;
		}

		CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
		if ( !pAlien )
			continue;

		// Check that the explosion can 'see' this entity.
		vecSpot = pEntity->BodyTarget( vecSrc, false );
		UTIL_TraceLine( vecSrc, vecSpot, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );


		if ( tr.fraction != 1.0 )
		{
			if ( IsExplosionTraceBlocked(&tr) )
			{
				if( ShouldUseRobustRadiusDamage( pEntity ) )
				{
					if( vecSpot.DistToSqr( vecSrc ) > flHalfRadiusSqr )
					{
						// Only use robust model on a target within one-half of the explosion's radius.
						continue;
					}

					Vector vecToTarget = vecSpot - tr.endpos;
					VectorNormalize( vecToTarget );

					// We're going to deflect the blast along the surface that 
					// interrupted a trace from explosion to this target.
					Vector vecUp, vecDeflect;
					CrossProduct( vecToTarget, tr.plane.normal, vecUp );
					CrossProduct( tr.plane.normal, vecUp, vecDeflect );
					VectorNormalize( vecDeflect );

					// Trace along the surface that intercepted the blast...
					UTIL_TraceLine( tr.endpos, tr.endpos + vecDeflect * ROBUST_RADIUS_PROBE_DIST, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );
					//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 255, 0, false, 10 );

					// ...to see if there's a nearby edge that the explosion would 'spill over' if the blast were fully simulated.
					UTIL_TraceLine( tr.endpos, vecSpot, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );
					//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 0, 0, false, 10 );

					if( tr.fraction != 1.0 && tr.DidHitWorld() )
					{
						// Still can't reach the target.
						continue;
					}
					// else fall through
				}
				else
				{
					continue;
				}
			}

			// UNDONE: Probably shouldn't let children block parents either?  Or maybe those guys should set their owner if they want this behavior?
			if( tr.m_pEnt && tr.m_pEnt != pEntity && tr.m_pEnt->GetOwnerEntity() != pEntity )
			{
				// Some entity was hit by the trace, meaning the explosion does not have clear
				// line of sight to the entity that it's trying to hurt. If the world is also
				// blocking, we do no damage.
				//CBaseEntity *pBlockingEntity = tr.m_pEnt;
				//Msg( "%s may be blocked by %s...", pEntity->GetClassname(), pBlockingEntity->GetClassname() );

				UTIL_TraceLine( vecSrc, vecSpot, CONTENTS_SOLID, pInflictor, COLLISION_GROUP_NONE, &tr );

				if( tr.fraction != 1.0 )
				{
					continue;
				}
			}
		}

		Vector vecToTarget = pAlien->WorldSpaceCenter() - pInflictor->WorldSpaceCenter();
		vecToTarget.z = 0;
		VectorNormalize( vecToTarget );
		pAlien->Knockback( vecToTarget * asw_stumble_knockback.GetFloat() + Vector( 0, 0, 1 ) * asw_stumble_lift.GetFloat() );
		pAlien->ForceFlinch( vecSrc );
	}
}

void CAlienSwarm::FreezeAliensInRadius( CBaseEntity *pInflictor, float flFreezeAmount, const Vector &vecSrcIn, float flRadius )
{
	const int MASK_RADIUS_DAMAGE = MASK_SHOT&(~CONTENTS_HITBOX);
	CBaseEntity *pEntity = NULL;
	trace_t		tr;
	Vector		vecSpot;

	Vector vecSrc = vecSrcIn;

	vecSrc.z += 1;// in case grenade is lying on the ground

	float flHalfRadiusSqr = Square( flRadius / 2.0f );
	//float flMarineHalfRadiusSqr = flHalfRadiusSqr * asw_marine_explosion_protection.GetFloat();

	// iterate on all entities in the vicinity.
	for ( CEntitySphereQuery sphere( vecSrc, flRadius ); (pEntity = sphere.GetCurrentEntity()) != NULL; sphere.NextEntity() )
	{
		if ( pEntity->m_takedamage == DAMAGE_NO )
			continue;

		if ( !pEntity->IsNPC() )
			continue;

		// don't stumble marines
		if ( pEntity->Classify() == CLASS_ASW_MARINE )
		{
			continue;
		}

		CASW_Alien *pAlien = dynamic_cast< CASW_Alien* >( pEntity );
		if ( !pAlien )
			continue;

		// Check that the explosion can 'see' this entity.
		vecSpot = pEntity->BodyTarget( vecSrc, false );
		UTIL_TraceLine( vecSrc, vecSpot, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );


		if ( tr.fraction != 1.0 )
		{
			if ( IsExplosionTraceBlocked(&tr) )
			{
				if( ShouldUseRobustRadiusDamage( pEntity ) )
				{
					if( vecSpot.DistToSqr( vecSrc ) > flHalfRadiusSqr )
					{
						// Only use robust model on a target within one-half of the explosion's radius.
						continue;
					}

					Vector vecToTarget = vecSpot - tr.endpos;
					VectorNormalize( vecToTarget );

					// We're going to deflect the blast along the surface that 
					// interrupted a trace from explosion to this target.
					Vector vecUp, vecDeflect;
					CrossProduct( vecToTarget, tr.plane.normal, vecUp );
					CrossProduct( tr.plane.normal, vecUp, vecDeflect );
					VectorNormalize( vecDeflect );

					// Trace along the surface that intercepted the blast...
					UTIL_TraceLine( tr.endpos, tr.endpos + vecDeflect * ROBUST_RADIUS_PROBE_DIST, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );
					//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 255, 0, false, 10 );

					// ...to see if there's a nearby edge that the explosion would 'spill over' if the blast were fully simulated.
					UTIL_TraceLine( tr.endpos, vecSpot, MASK_RADIUS_DAMAGE, pInflictor, COLLISION_GROUP_NONE, &tr );
					//NDebugOverlay::Line( tr.startpos, tr.endpos, 255, 0, 0, false, 10 );

					if( tr.fraction != 1.0 && tr.DidHitWorld() )
					{
						// Still can't reach the target.
						continue;
					}
					// else fall through
				}
				else
				{
					continue;
				}
			}

			// UNDONE: Probably shouldn't let children block parents either?  Or maybe those guys should set their owner if they want this behavior?
			if( tr.m_pEnt && tr.m_pEnt != pEntity && tr.m_pEnt->GetOwnerEntity() != pEntity )
			{
				// Some entity was hit by the trace, meaning the explosion does not have clear
				// line of sight to the entity that it's trying to hurt. If the world is also
				// blocking, we do no damage.
				//CBaseEntity *pBlockingEntity = tr.m_pEnt;
				//Msg( "%s may be blocked by %s...", pEntity->GetClassname(), pBlockingEntity->GetClassname() );

				UTIL_TraceLine( vecSrc, vecSpot, CONTENTS_SOLID, pInflictor, COLLISION_GROUP_NONE, &tr );

				if( tr.fraction != 1.0 )
				{
					continue;
				}
			}
		}
#ifdef GAME_DLL
		pAlien->Freeze( flFreezeAmount, pInflictor, NULL );
#endif
	}
}

//-----------------------------------------------------------------------------
// Purpose: called each time a player uses a "cmd" command
// Input  : *pEdict - the player who issued the command
//			Use engine.Cmd_Argv,  engine.Cmd_Argv, and engine.Cmd_Argc to get 
//			pointers the character string command.
//-----------------------------------------------------------------------------
bool CAlienSwarm::ClientCommand( CBaseEntity *pEdict, const CCommand &args )
{
	if( BaseClass::ClientCommand( pEdict, args ) )
		return true;

	CASW_Player *pPlayer = (CASW_Player *) pEdict;

	if ( pPlayer->ClientCommand( args ) )
		return true;

	return false;
}

void CAlienSwarm::OnSkillLevelChanged( int iNewLevel )
{
	Msg("Skill level changed\n");
	if (GetGameState() > ASW_GS_BRIEFING)
	{
		m_bCheated = true;
	}
	if (iNewLevel == 1)	//  easy
		m_iMissionDifficulty = 3;
	else if (iNewLevel == 3) // hard
		m_iMissionDifficulty = 7;
	else if (iNewLevel == 4) // insane
		m_iMissionDifficulty = 10;
	else  // normal
		m_iMissionDifficulty = 5;

	CAlienSwarmProxy* pSwarmProxy = dynamic_cast<CAlienSwarmProxy*>(gEntList.FindEntityByClassname( NULL, "asw_gamerules" ));
	if ( pSwarmProxy )
	{
		m_iMissionDifficulty += pSwarmProxy->m_iMapDifficultyModifier;
	}

	int iUnadjustedDifficulty = m_iMissionDifficulty;
	m_iMissionDifficulty += asw_difficulty_adjust.GetInt();

	Msg( "OnSkillLevelChanged %d Difficulty is %d (unadjusted %d)\n", iNewLevel, m_iMissionDifficulty, iUnadjustedDifficulty );

	// change health of certain base entity classes
	for ( CBaseEntity *pEntity = gEntList.FirstEnt(); pEntity != NULL; pEntity = gEntList.NextEnt(pEntity) )
	{
		if ( !Q_stricmp( pEntity->GetClassname(), "func_breakable" ) )
		{
			int iHealth = pEntity->GetHealth();
			int iMaxHealth = pEntity->GetMaxHealth();
			CAlienSwarm::CASW_Initial_Health *pStored = NULL;
			for ( int i = 0; i < m_pAdjustHealthEntities.Count(); i++ )		// find this entity's initial health in our store
			{
				if ( m_pAdjustHealthEntities[i]->m_hEntity.Get() == pEntity )
				{
					pStored = m_pAdjustHealthEntities[i];
					iHealth = m_pAdjustHealthEntities[i]->m_iHealth;
					iMaxHealth = m_pAdjustHealthEntities[i]->m_iMaxHealth;
					break;
				}
			}
			if ( !pStored )		// if we haven't recorded the initial health for this entity yet, do it now
			{
				pStored = new CAlienSwarm::CASW_Initial_Health();
				pStored->m_hEntity = pEntity;
				pStored->m_iHealth = iHealth;
				pStored->m_iMaxHealth = iMaxHealth;
			}
			// adjust health based on the difficulty of the mission
			const float flHealthGrowth = asw_func_breakable_health_growth.GetFloat();
			iHealth = iHealth + iHealth * flHealthGrowth * ( GetMissionDifficulty() - 1 );
			iMaxHealth = iMaxHealth + iMaxHealth * flHealthGrowth * ( GetMissionDifficulty() - 1 );
			pEntity->SetHealth( iHealth );
			pEntity->SetMaxHealth( iMaxHealth );
		}
	}

	// notify all difficulty listeners
	for ( int i = 0; i < m_pDifficultyListeners.Count(); i++ )
	{
		IDifficultyListener* pListener = m_pDifficultyListeners[i];
		pListener->OnDifficultyChanged( m_iMissionDifficulty.Get() );
	}

	// see if the map generation options has a custom spawn selection block in
	bool bChosenSpawnSet = false;
	if ( missionchooser && missionchooser->RandomMissions() )
	{
		KeyValues *pGenerationOptions = missionchooser->RandomMissions()->GetGenerationOptions();
		if ( pGenerationOptions )
		{				
			// see if it's requesting a named spawn selection from the database
			const char *szNamedSpawnSet = pGenerationOptions->GetString( "AlienSpawnSet" );
			if ( szNamedSpawnSet && szNamedSpawnSet[0] )
			{
				bChosenSpawnSet = missionchooser->SpawnSelection()->SetCurrentSpawnSet( szNamedSpawnSet );
			}
			
			if ( !bChosenSpawnSet )
			{
				Warning( "No alien spawn set defined in mission %s\n", pGenerationOptions->GetString( "MissionName", "this" ) );
			}
		}

		if ( !bChosenSpawnSet )
		{
			missionchooser->SpawnSelection()->SetCurrentSpawnSet( iUnadjustedDifficulty );			
		}
	}

	m_iSkillLevel = iNewLevel;
}

void CAlienSwarm::RegisterDifficultyListener( IDifficultyListener* pListener )
{
	m_pDifficultyListeners.AddToTail( pListener );
}

void CAlienSwarm::UnregisterDifficultyListener( IDifficultyListener* pListener )
{
	m_pDifficultyListeners.FindAndRemove( pListener );
}

void CAlienSwarm::RegisterNumAliveMarinesListener( INumAliveMarinesListener* pListener )
{
	m_pNumAliveMarinesListeners.AddToTail( pListener );
}

void CAlienSwarm::UnregisterNumAliveMarinesListener( INumAliveMarinesListener* pListener )
{
	m_pNumAliveMarinesListeners.FindAndRemove( pListener );
}

void CAlienSwarm::RequestSkillUp(CASW_Player *pPlayer)
{
	if (m_iGameState != ASW_GS_BRIEFING)	// don't allow skill change outside of briefing
		return;

	if (m_iSkillLevel < 4 && ASWGameResource() && ASWGameResource()->GetLeader() == pPlayer)
	{
		ConVar *var = (ConVar *)cvar->FindVar( "asw_skill" );
		if (var)
		{
			var->SetValue(m_iSkillLevel + 1);
		}
	}
}

void CAlienSwarm::RequestSkillDown(CASW_Player *pPlayer)
{
	if (m_iGameState != ASW_GS_BRIEFING)	// don't allow skill change outside of briefing
		return;

	if (m_iSkillLevel > 1 && ASWGameResource() && ASWGameResource()->GetLeader() == pPlayer)
	{
		ConVar *var = (ConVar *)cvar->FindVar( "asw_skill" );
		if (var)
		{
			var->SetValue(m_iSkillLevel - 1);
		}
	}

	//SetSkillLevel(m_iSkillLevel - 1);
}

void CAlienSwarm::ClientSettingsChanged( CBasePlayer *pPlayer )
{
	const char *pszNewName = engine->GetClientConVarValue( pPlayer->entindex(), "name" );

	const char *pszOldName = pPlayer->GetPlayerName();

	CASW_Player *pASWPlayer = (CASW_Player*)pPlayer;

	// first check if new name is really different
	if (  pszOldName[0] != 0 && 
		Q_strncmp( pszOldName, pszNewName, MAX_PLAYER_NAME_LENGTH-1 ) )
	{
		// ok, player send different name

		// check if player is allowed to change it's name
		if ( pASWPlayer->CanChangeName() )
		{
			// change name instantly
			pASWPlayer->ChangeName( pszNewName );
		}
		else
		{
			// no change allowed, force engine to use old name again
			engine->ClientCommand( pPlayer->edict(), "name \"%s\"", pszOldName );
		}
	}

	const char *pszFov = engine->GetClientConVarValue( pPlayer->entindex(), "fov_desired" );
	if ( pszFov )
	{
		int iFov = atoi(pszFov);
		if ( m_bIsIntro )
			iFov = clamp( iFov, 20, 90 );
		else
			iFov = clamp( iFov, 20, 90 );
		pPlayer->SetDefaultFOV( iFov );
	}
}

void CAlienSwarm::PlaytestMessage( const char *pchMessage, const char *pchName )
{
	CRecipientFilter filter;

	if ( pchName )
	{
		const char *pchCompairName = pchName;

		bool bException = false;
		if ( pchCompairName[ 0 ] == '-' )
		{
			bException = true;
			pchCompairName++;
		}

		CASW_Game_Resource *pGameResource = ASWGameResource();
		if ( pGameResource )
		{
			for ( int i = 0; i < pGameResource->GetMaxMarineResources(); i++ )
			{
				CASW_Marine_Resource *pMR = pGameResource->GetMarineResource( i );
				if ( !pMR )
					continue;

				CASW_Player *pPlayer = pMR->GetCommander();
				bool bMatch = Q_stristr( pPlayer->GetPlayerName(), pchCompairName ) != NULL;
				if ( bMatch && !bException || !bMatch && bException )
				{
					filter.AddRecipient( pPlayer );
				}
			}
		}
	}
	else
	{
		filter.AddAllPlayers();
	}

	UserMessageBegin ( filter, "ASWPlaytestMessage" );
		WRITE_STRING( pchMessage );
	MessageEnd();
}

// something big in the level has exploded and failed the mission for us
void CAlienSwarm::ExplodedLevel()
{
	if (GetGameState() == ASW_GS_INGAME)
	{
		MissionComplete(false);
		// kill all marines
		CASW_Game_Resource *pGameResource = ASWGameResource();
		if (pGameResource)
		{
			for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
			{
				CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
				if (!pMR)
					continue;

				CASW_Marine *pMarine = pMR->GetMarineEntity();
				if (!pMarine || pMarine->GetHealth() <= 0 )
					continue;

				//CTakeDamageInfo info(NULL, NULL, Vector(0,0,0 ), pMarine->GetAbsOrigin(), 2000,
				//DMG_NEVERGIB);
				//pMarine->TakeDamage(info);

				//if (pMarine->m_iHealth > 0 )
				//{
				pMarine->m_iHealth = 0;
				pMarine->Event_Killed( CTakeDamageInfo( pMarine, pMarine, 0, DMG_NEVERGIB ) );
				pMarine->Event_Dying();
				//}
			}
		}
	}
}

edict_t *CAlienSwarm::DoFindClientInPVS( edict_t *pEdict, unsigned char *pvs, unsigned pvssize )
{
	CBaseEntity *pe = GetContainingEntity( pEdict );
	if ( !pe )
		return NULL;

	Vector view = pe->EyePosition();
	bool bCorpseCanSee;
	CASW_Marine *pEnt = UTIL_ASW_AnyMarineCanSee(view, 384.0f, bCorpseCanSee);
	if (pEnt)
		return pEnt->edict();

	return NULL;		// returns a marine who can see us	
}

void CAlienSwarm::SetInfoHeal( CASW_Info_Heal *pInfoHeal )
{
	if ( m_hInfoHeal.Get() )
	{
		Msg("Warning: Only 1 asw_info_heal allowed per map!\n" );
	}
	m_hInfoHeal = pInfoHeal;
}

CASW_Info_Heal *CAlienSwarm::GetInfoHeal()
{
	return m_hInfoHeal.Get();
}

void CAlienSwarm::ClearLeaderKickVotes(CASW_Player *pPlayer, bool bClearLeader, bool bClearKick)
{
	if (!pPlayer || !ASWGameResource())
		return;

	int iSlotIndex = pPlayer->entindex();		// keep index 1 based for comparing the player set indices
	if (iSlotIndex < 0 || iSlotIndex >= ASW_MAX_READY_PLAYERS)
		return;

	// unflag any players voting for him
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer->IsConnected())
		{
			if ( bClearLeader && pOtherPlayer->m_iLeaderVoteIndex == iSlotIndex )
				pOtherPlayer->m_iLeaderVoteIndex = -1;
			if ( bClearKick && pOtherPlayer->m_iKickVoteIndex == iSlotIndex )
				pOtherPlayer->m_iKickVoteIndex = -1;
		}
	}

	iSlotIndex -= 1;	// make index zero based for our total arrays

	// reset his totals
	if (bClearLeader)
		ASWGameResource()->m_iLeaderVotes.Set(iSlotIndex, 0 );
	if (bClearKick)
		ASWGameResource()->m_iKickVotes.Set(iSlotIndex, 0 );
}

void CAlienSwarm::SetLeaderVote(CASW_Player *pPlayer, int iPlayerIndex)
{
	// if we're leader, then allow us to give leadership over to someone immediately
	if (ASWGameResource() && pPlayer == ASWGameResource()->GetLeader())
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iPlayerIndex));
		if (pOtherPlayer && pOtherPlayer != pPlayer)
		{
			ASWGameResource()->SetLeader(pOtherPlayer);
			UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_player_made_leader", pOtherPlayer->GetPlayerName());
			ClearLeaderKickVotes(pOtherPlayer, true, false);
			return;
		}
	}

	int iOldPlayer = pPlayer->m_iLeaderVoteIndex;
	pPlayer->m_iLeaderVoteIndex = iPlayerIndex;

	// if we were previously voting for someone, update their vote count	
	if (iOldPlayer != -1)
	{
		// this loop goes through every player, counting how many players have voted for the old guy
		int iOldPlayerVotes = 0;
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

			if ( pOtherPlayer && pOtherPlayer->IsConnected())
			{
				if ( pOtherPlayer->m_iLeaderVoteIndex == iOldPlayer )
					iOldPlayerVotes++;
			}
		}

		// updates the target player's game resource entry with the number of leader votes against him
		if (iOldPlayer >= 0 && iOldPlayer < ASW_MAX_READY_PLAYERS && ASWGameResource())
		{
			ASWGameResource()->m_iLeaderVotes.Set(iOldPlayer-1, iOldPlayerVotes);
		}
	}

	if (iPlayerIndex == -1)
		return;

	// check if this player has enough votes now
	int iVotes = 0;
	int iPlayers = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer->IsConnected())
		{
			if ( pOtherPlayer->m_iLeaderVoteIndex == iPlayerIndex )
				iVotes++;

			iPlayers++;
		}
	}

	if (iPlayerIndex > 0 && iPlayerIndex <= ASW_MAX_READY_PLAYERS && ASWGameResource())
	{
		ASWGameResource()->m_iLeaderVotes.Set(iPlayerIndex-1, iVotes);
	}	

	int iVotesNeeded = asw_vote_leader_fraction.GetFloat() * iPlayers;	
	// make sure we're not rounding down the number of needed players
	if ((float(iPlayers) * asw_vote_leader_fraction.GetFloat()) > iVotesNeeded)
		iVotesNeeded++;
	if (iVotesNeeded <= 2)
		iVotesNeeded = 2;
	if (iPlayerIndex > 0 && iVotes >= iVotesNeeded)
	{
		Msg("leader voting %d in (votes %d/%d\n", iPlayerIndex, iVotes, iVotesNeeded);
		// make this player leader!
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iPlayerIndex));
		if (pOtherPlayer)
		{
			ASWGameResource()->SetLeader(pOtherPlayer);
			UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_player_made_leader", pOtherPlayer->GetPlayerName());
			ClearLeaderKickVotes(pOtherPlayer, true, false);
		}
	}
	else if (iVotes == 1 && iPlayerIndex != -1)	// if this is the first vote of this kind, check about announcing it
	{
		pPlayer->m_iKLVotesStarted++;
		if (pPlayer->m_iKLVotesStarted < 3 || (gpGlobals->curtime - pPlayer->m_fLastKLVoteTime) > 10.0f)
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iPlayerIndex));
			if (pOtherPlayer)
			{
				UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_started_leader_vote", pPlayer->GetPlayerName(), pOtherPlayer->GetPlayerName());
			}
		}
		pPlayer->m_fLastKLVoteTime = gpGlobals->curtime;
	}
}

void CAlienSwarm::SetKickVote(CASW_Player *pPlayer, int iPlayerIndex)
{
	if (!pPlayer)
		return;

	int iOldPlayer = pPlayer->m_iKickVoteIndex;
	pPlayer->m_iKickVoteIndex = iPlayerIndex;

	// if we were previously voting for someone, update their vote count	
	if (iOldPlayer != -1)
	{
		// this loop goes through every player, counting how many players have voted for the old guy
		int iOldPlayerVotes = 0;
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

			if ( pOtherPlayer && pOtherPlayer->IsConnected())
			{
				if ( pOtherPlayer->m_iKickVoteIndex == iOldPlayer )
					iOldPlayerVotes++;
			}
		}

		// updates the target player's game resource entry with the number of kick votes against him
		if (iOldPlayer > 0 && iOldPlayer <= ASW_MAX_READY_PLAYERS && ASWGameResource())
		{
			ASWGameResource()->m_iKickVotes.Set(iOldPlayer-1, iOldPlayerVotes);
		}
	}

	if (iPlayerIndex == -1)
		return;


	// check if this player has enough votes now to be kicked
	int iVotes = 0;
	int iPlayers = 0;
	// this loop goes through every player, counting how many players there are and how many there are that
	//  have voted for the same player to be kicked as the one that started this function
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));

		if ( pOtherPlayer && pOtherPlayer->IsConnected())
		{
			if ( pOtherPlayer->m_iKickVoteIndex == iPlayerIndex )
				iVotes++;

			iPlayers++;
		}
	}

	// updates the target player's game resource entry with the number of kick votes against him
	if (iPlayerIndex >= 0 && iPlayerIndex < ASW_MAX_READY_PLAYERS && ASWGameResource())
	{
		ASWGameResource()->m_iKickVotes.Set(iPlayerIndex-1, iVotes);
	}	

	int iVotesNeeded = asw_vote_kick_fraction.GetFloat() * iPlayers;	
	// make sure we're not rounding down the number of needed players
	if ((float(iPlayers) * asw_vote_kick_fraction.GetFloat()) > iVotesNeeded)
	{		
		iVotesNeeded++;
		Msg("Rounding needed votes up to %d\n", iVotesNeeded);
	}
	if (iVotesNeeded < 2)
	{
		Msg("Increasing needed votes to 2 because that's the minimum for a kick vote\n");
		iVotesNeeded = 2;
	}
	Msg("Players %d, Votes %d, Votes needed %d\n", iPlayers, iVotes, iVotesNeeded);
	if (iPlayerIndex > 0 && iVotes >= iVotesNeeded)
	{
		// kick this player
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iPlayerIndex));
		if (pOtherPlayer)
		{
			ClearLeaderKickVotes(pOtherPlayer, false, true);

			Msg("kick voting %d out (votes %d/%d)\n", iPlayerIndex, iVotes, iVotesNeeded);
			ClientPrint( pOtherPlayer, HUD_PRINTCONSOLE, "#asw_kicked_by_vote" );
			UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_player_kicked", pOtherPlayer->GetPlayerName());
			char buffer[256];
			Q_snprintf(buffer, sizeof(buffer), "asw_kick %s\n", pOtherPlayer->GetPlayerName());
			Msg("sending command: %s\n", buffer);
			engine->ServerCommand(buffer);			

			//if (iPlayerIndex >= 0 && iPlayerIndex < ASW_MAX_READY_PLAYERS && ASWGameResource())
			//{
			//ASWGameResource()->m_iKickVotes.Set(iPlayerIndex-1, 0 );
			//}	
		}
	}
	else if (iVotes == 1 && iPlayerIndex != -1)	// if this is the first vote of this kind, check about announcing it
	{
		pPlayer->m_iKLVotesStarted++;
		if (pPlayer->m_iKLVotesStarted < 3 || (gpGlobals->curtime - pPlayer->m_fLastKLVoteTime) > 10.0f)
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(iPlayerIndex));
			if (pOtherPlayer)
			{
				UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_started_kick_vote", pPlayer->GetPlayerName(), pOtherPlayer->GetPlayerName());
			}
		}
		pPlayer->m_fLastKLVoteTime = gpGlobals->curtime;
	}
}

void CAlienSwarm::StartVote(CASW_Player *pPlayer, int iVoteType, const char *szVoteName)
{
	if (!pPlayer)
		return;

	if (GetCurrentVoteType() != ASW_VOTE_NONE)
	{
		ClientPrint(pPlayer, ASW_HUD_PRINTTALKANDCONSOLE, "#asw_vote_already_in_progress");
		return;
	}

	if ( iVoteType != ASW_VOTE_SINGLE_MISSION )
		return;

	// Check this is a valid vote, i.e.:
	//   if it's a map change, check that map exists
	// This can all be done by querying the local mission source...
	if (!missionchooser || !missionchooser->LocalMissionSource())
		return;

	IASW_Mission_Chooser_Source* pMissionSource = missionchooser->LocalMissionSource();

	if ( iVoteType == ASW_VOTE_SINGLE_MISSION && !pMissionSource->MissionExists( szVoteName, true ) )
	{
		ClientPrint(pPlayer, ASW_HUD_PRINTTALKANDCONSOLE, "#asw_mission_doesnt_exist");
		return;
	}

	// start the new vote!
	m_iCurrentVoteType = iVoteType;
	Q_strncpy( m_szCurrentVoteName, szVoteName, 128 );
	// store a pretty description if we can
	if ( iVoteType == ASW_VOTE_SINGLE_MISSION )
	{		
		Q_strncpy( m_szCurrentVoteDescription.GetForModify(), pMissionSource->GetPrettyMissionName(szVoteName), 128 );
	}	
	m_iCurrentVoteYes = 0;
	m_iCurrentVoteNo = 0;
	m_fVoteEndTime = gpGlobals->curtime + asw_vote_duration.GetFloat();
	m_PlayersVoted.Purge();

	// clear out current votes for all players
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>(UTIL_PlayerByIndex(i));
		if (pOtherPlayer)
			pOtherPlayer->m_iMapVoted = 0;
	}

	// print a message telling players about the new vote that has started and how to bring up their voting options
	const char *desc = m_szCurrentVoteDescription;
	if (iVoteType == ASW_VOTE_SINGLE_MISSION)
	{
		UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_vote_mission_start", pPlayer->GetPlayerName(), desc);		
	}

	UTIL_ClientPrintAll(ASW_HUD_PRINTTALKANDCONSOLE, "#asw_press_f1");
	CastVote(pPlayer, true);
}

void CAlienSwarm::CastVote(CASW_Player *pPlayer, bool bVoteYes)
{
	if (!pPlayer)
		return;

	if (m_iCurrentVoteType == ASW_VOTE_NONE)
		return;

	// get an ID for this player
	const char *pszNetworkID = pPlayer->GetASWNetworkID();

	// check this player hasn't voted already
	for (int i=0;i<m_PlayersVoted.Count();i++)
	{
		const char *p = STRING(m_PlayersVoted[i]);
		if (!Q_strcmp(p, pszNetworkID))
		{
			ClientPrint(pPlayer, ASW_HUD_PRINTTALKANDCONSOLE, "#asw_already_voted");
			return;
		}
	}

	pPlayer->m_iMapVoted = bVoteYes ? 2 : 1;

	// add this player to the list of those who have voted
	string_t stringID = AllocPooledString(pszNetworkID);
	m_PlayersVoted.AddToTail(stringID);

	// count his vote
	if (bVoteYes)
		m_iCurrentVoteYes++;
	else
		m_iCurrentVoteNo++;

	UpdateVote();
}

// removes a player's vote from the current vote (used when they disconnect)
void CAlienSwarm::RemoveVote(CASW_Player *pPlayer)
{
	if (!pPlayer || pPlayer->m_iMapVoted == 0 )
		return;

	if (m_iCurrentVoteType == ASW_VOTE_NONE)
		return;

	// count his vote
	if (pPlayer->m_iMapVoted == 2)
		m_iCurrentVoteYes--;
	else
		m_iCurrentVoteNo--;

	UpdateVote();
}

void CAlienSwarm::UpdateVote()
{	
	if (m_iCurrentVoteType == ASW_VOTE_NONE)
		return;

	// check if a yes/no total has reached the amount needed to make a decision
	int iNumPlayers = UTIL_ASW_GetNumPlayers();
	int iNeededVotes = asw_vote_map_fraction.GetFloat() * iNumPlayers;
	if (iNeededVotes < 1)
		iNeededVotes = 1;
	// make sure we're not rounding down the number of needed players
	if ((float(iNumPlayers) * asw_vote_map_fraction.GetFloat()) > iNeededVotes)
		iNeededVotes++;

	if (m_iCurrentVoteYes >= iNeededVotes)
	{
		if (ASWGameResource())
			ASWGameResource()->RememberLeaderID();

		// make it so
		UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_vote_passed" );
		if (m_iCurrentVoteType == ASW_VOTE_SINGLE_MISSION)
		{
			// if we're ingame, then upload for state (we don't do this once the mission is over, as stats are already sent on MissionComplete)
			// stats todo:
			//if (GetGameState() == ASW_GS_INGAME && ASWGameStats())
			//ASWGameStats()->AddMapRecord();

			// changes level into single mission mode
			engine->ChangeLevel(GetCurrentVoteName(), NULL);
		}
		m_iCurrentVoteType = (int) ASW_VOTE_NONE;		
		m_iCurrentVoteYes = 0;
		m_iCurrentVoteNo = 0;
		m_fVoteEndTime = 0;
		m_PlayersVoted.Purge();
	}
	else if (m_iCurrentVoteNo >= iNeededVotes || gpGlobals->curtime >= m_fVoteEndTime		// check if vote has timed out also
		|| (m_iCurrentVoteNo + m_iCurrentVoteYes) >= iNumPlayers)			// or if everyone's voted and it didn't trigger a yes
	{
		// the people decided against this vote, clear it all
		UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_vote_failed" );
		m_iCurrentVoteType = (int) ASW_VOTE_NONE;		
		m_iCurrentVoteYes = 0;
		m_iCurrentVoteNo = 0;
		m_fVoteEndTime = 0;
		m_PlayersVoted.Purge();
	}
}

void CAlienSwarm::SetInitialGameMode()
{
	m_iSpecialMode = 0;
	if (asw_last_game_variation.GetInt() == 1)
		SetCarnageMode(true);
	else if (asw_last_game_variation.GetInt() == 2)
		SetUberMode(true);
	else if (asw_last_game_variation.GetInt() == 3)
		SetHardcoreMode(true);
	Msg("SetInitialGameMode to %d (last variation = %d)\n", m_iSpecialMode.Get(), asw_last_game_variation.GetInt());
}

void CAlienSwarm::SetCarnageMode(bool bCarnageMode)
{
	if (m_iGameState != ASW_GS_BRIEFING)
		return;

	if (bCarnageMode)
	{
		if (MapScores() && MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_CARNAGE))
			m_iSpecialMode |= (int) ASW_SM_CARNAGE;
	}
	else
		m_iSpecialMode &= ~ASW_SM_CARNAGE;

	Msg("Changed carnage mode to %d\n", bCarnageMode);
}

void CAlienSwarm::SetUberMode(bool bUberMode)
{
	if (m_iGameState != ASW_GS_BRIEFING)
		return;

	if (bUberMode)
	{
		if (MapScores() && MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_UBER))
			m_iSpecialMode |= (int) ASW_SM_UBER;
	}
	else
		m_iSpecialMode &= ~ASW_SM_UBER;

	Msg("Changed uber mode to %d\n", bUberMode);
}

void CAlienSwarm::SetHardcoreMode(bool bHardcoreMode)
{
	if (m_iGameState != ASW_GS_BRIEFING)
		return;

	if (bHardcoreMode)
	{
		if (MapScores() && MapScores()->IsModeUnlocked(STRING(gpGlobals->mapname), GetSkillLevel(), ASW_SM_HARDCORE))
			m_iSpecialMode |= (int) ASW_SM_HARDCORE;
	}
	else
		m_iSpecialMode &= ~ASW_SM_HARDCORE;

	Msg("Changed hardcore mode to %d\n", bHardcoreMode);
}

void CAlienSwarm::StopAllAmbientSounds()
{
	CBaseEntity *pAmbient = gEntList.FindEntityByClassname( NULL, "ambient_generic" );
	while ( pAmbient != NULL )
	{
		//Msg("sending ambient generic fade out to entity %d %s\n", pAmbient->entindex(), STRING(pAmbient->GetEntityName()));
		pAmbient->KeyValue("fadeout", "1");
		pAmbient->SetNextThink( gpGlobals->curtime + 0.1f );
		pAmbient = gEntList.FindEntityByClassname( pAmbient, "ambient_generic" );
	}

	CBaseEntity *pFire = gEntList.FindEntityByClassname( NULL, "env_fire" );
	while ( pFire != NULL )
	{
		FireSystem_ExtinguishFire(pFire);
		pFire = gEntList.FindEntityByClassname( pFire, "env_fire" );
	}
}

void CAlienSwarm::StartAllAmbientSounds()
{
	CBaseEntity *pAmbient = gEntList.FindEntityByClassname( NULL, "ambient_generic" );
	while ( pAmbient != NULL )
	{		
		pAmbient->KeyValue("aswactivate", "1");		
		pAmbient = gEntList.FindEntityByClassname( pAmbient, "ambient_generic" );
	}
}

bool CAlienSwarm::AllowSoundscapes()
{
	if (UTIL_ASW_MissionHasBriefing(STRING(gpGlobals->mapname)) && GetGameState() != ASW_GS_INGAME)
		return false;

	return true;
}

void CAlienSwarm::OnPlayerFullyJoined( CASW_Player *pPlayer )
{
	// unready everyone and cancel any force ready
	SetForceReady( ASW_FR_NONE );
	if ( ASWGameResource() )
	{
		for ( int i = 0; i < ASW_MAX_READY_PLAYERS; i++ )
		{
			ASWGameResource()->m_bPlayerReady.Set( i, false );
			ASWGameResource()->m_bPlayerNotReady[ i ] = false;
		}
	}
	if ( m_iForceReadyType == ASW_FR_NONE && GetGameState() == ASW_GS_BRIEFING )
	{
		// check if we have 4 players
		int iPlayers = 0;
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
		{
			CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>( UTIL_PlayerByIndex( i ) );

			if ( pOtherPlayer && pOtherPlayer->IsConnected() && ASWGameResource()->GetNumMarines(pOtherPlayer) > 0 )
			{
				iPlayers++;
			}
		}
		if ( iPlayers >= 4 )
		{

		}
	}
}

void CAlienSwarm::SetForceReady(int iForceReadyType)
{
	if (iForceReadyType < ASW_FR_NONE || iForceReadyType > ASW_FR_INGAME_RESTART)
		return;
	if (GetGameState() == ASW_GS_CAMPAIGNMAP)
		return;
	// make sure force ready types are being requested at the right stage of the game
	if (iForceReadyType == ASW_FR_BRIEFING && GetGameState() != ASW_GS_BRIEFING)
		return;
	if (iForceReadyType == ASW_FR_RESTART && GetGameState() != ASW_GS_DEBRIEF)
		return;
	// don't allow force ready to be changed if there's already a force ready in progress (unless we're clearing it)
	if (m_iForceReadyType != ASW_FR_NONE && iForceReadyType != ASW_FR_NONE)
		return;
	if ( iForceReadyType == ASW_FR_INGAME_RESTART && GetGameState() != ASW_GS_INGAME )
		return;

	m_iForceReadyType = iForceReadyType;

	if (iForceReadyType == ASW_FR_NONE)
	{
		m_fForceReadyTime = 0;
		m_iForceReadyCount = 0;
		return;
	}

	m_fForceReadyTime = gpGlobals->curtime + 5.9f;
	m_iForceReadyCount = 5;

	if ( iForceReadyType == ASW_FR_BRIEFING )
	{
		m_fForceReadyTime = gpGlobals->curtime + asw_auto_force_ready_duration.GetInt() + 0.9f;
		m_iForceReadyCount = asw_auto_force_ready_duration.GetInt();
	}

	// check to see if it should end immediately
	CheckForceReady();

	// if it didn't, print a message saying we're starting a countdown
	char szSecondsBuffer[ 128 ];
	Q_snprintf( szSecondsBuffer, sizeof( szSecondsBuffer ), "%d", m_iForceReadyCount );
	if ( m_iForceReadyType == ASW_FR_INGAME_RESTART )
	{
		UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_ingame_restart_msg", szSecondsBuffer );
	}
	else
	{
		UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_force_ready_msg", szSecondsBuffer );
	}
}

void CAlienSwarm::CheckForceReady()
{
	if ( !ASWGameResource() )
		return;

	// check for activating the force ready in the briefing, based on player readiness
	int iPlayersReady = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )	
	{
		CASW_Player* pOtherPlayer = dynamic_cast<CASW_Player*>( UTIL_PlayerByIndex( i ) );

		if ( pOtherPlayer && pOtherPlayer->IsConnected() && ASWGameResource()->IsPlayerReady( pOtherPlayer ) )
		{
			iPlayersReady++;
		}
	}
	// trigger the force ready if there's not one running already
	if ( ASWGameRules()->GetGameState() == ASW_GS_BRIEFING )
	{
		if ( ASWGameRules()->GetForceReady() == ASW_FR_NONE )
		{
			if ( iPlayersReady > 0 )
			{
				ASWGameRules()->SetForceReady( ASW_FR_BRIEFING );
			}
		}
		else if ( iPlayersReady <= 0 )
		{
			SetForceReady( ASW_FR_NONE );
		}
	}

	if ( m_iForceReadyType <= ASW_FR_NONE )
		return;

	// abort briefing force ready if no marines are selected
	if ( m_iForceReadyType == ASW_FR_BRIEFING && !ASWGameResource()->AtLeastOneMarine() )
	{
		SetForceReady(ASW_FR_NONE);
		return;
	}

	if ( m_iForceReadyType == ASW_FR_BRIEFING )
	{
		if ( ASWGameResource()->AreAllPlayersReady() )
		{
			FinishForceReady();
			return;
		}
	}
	else
	{
		if ( ASWGameResource()->GetLeader() && GetGameState()!=ASW_GS_INGAME )
		{
			// check if everyone made themselves ready anyway
			if ( ASWGameResource()->AreAllOtherPlayersReady(ASWGameResource()->GetLeader()->entindex()) )
			{
				FinishForceReady();
				return;
			}
		}
	}

	int iSecondsLeft = m_fForceReadyTime.Get() - gpGlobals->curtime;
	if (iSecondsLeft < m_iForceReadyCount)
	{
		m_iForceReadyCount = iSecondsLeft;
		char szSecondsBuffer[ 128 ];
		Q_snprintf( szSecondsBuffer, sizeof( szSecondsBuffer ), "%d", iSecondsLeft );
		if ( m_iForceReadyType == ASW_FR_INGAME_RESTART )
		{
			UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_ingame_restart_msg", szSecondsBuffer );
		}
		else
		{
			UTIL_ClientPrintAll( ASW_HUD_PRINTTALKANDCONSOLE, "#asw_force_ready_msg", szSecondsBuffer );
		}
		if (iSecondsLeft <= 0 )
		{
			FinishForceReady();
			return;									
		}
	}		
}

void CAlienSwarm::FinishForceReady()
{
	CASW_Game_Resource *pGameResource = ASWGameResource();
	if (!pGameResource)
		return;

	switch (m_iForceReadyType)
	{
	case ASW_FR_BRIEFING:		// forcing a start of the mission
		{
			// check we actually have some marines selected before starting			
			int m = pGameResource->GetMaxMarineResources();	
			bool bCanStart = false;
			for (int i=0;i<m;i++)
			{
				if (pGameResource->GetMarineResource(i))
				{
					bCanStart = true;
				}
			}
			// don't start under any circumstances until node graph is built.
			bCanStart = bCanStart && !( g_ai_threadedgraphbuild.GetBool() && !g_pAINetworkManager->IsInitialized() );
			if (!bCanStart)
				return;

			SetForceReady(ASW_FR_NONE);	
			SetMaxMarines();

			m_bShouldStartMission = true;			
		}
		break;
	case ASW_FR_RESTART:	// force a mission restart
	case ASW_FR_INGAME_RESTART:
		{
			SetForceReady(ASW_FR_NONE);	
			RestartMission(NULL);		
		}
		break;

	default: break;
	};	
}


void CAlienSwarm::OnSVCheatsEnabled()
{
	m_bCheated = true;
}
//ConCommand asw_notify_ch( "asw_notify_ch", StartedCheating_f, "Internal use", 0 );

int CAlienSwarm::GetSpeedrunTime(bool bMultiplayer)
{
	CAlienSwarmProxy* pSwarmProxy = dynamic_cast<CAlienSwarmProxy*>(gEntList.FindEntityByClassname( NULL, "asw_gamerules" ));
	Assert(pSwarmProxy);

	if (bMultiplayer || pSwarmProxy->m_iSpeedrunTimeSingleplayer == 0 )
		return pSwarmProxy->m_iSpeedrunTime;

	return pSwarmProxy->m_iSpeedrunTimeSingleplayer;
}

void CAlienSwarm::BroadcastSound( const char *sound )
{
	CBroadcastRecipientFilter filter;
	filter.MakeReliable();

	UserMessageBegin ( filter, "BroadcastAudio" );
	WRITE_STRING( sound );
	MessageEnd();
}

void CAlienSwarm::BroadcastStopSound( const char *sound )
{
	CBroadcastRecipientFilter filter;
	filter.MakeReliable();

	UserMessageBegin ( filter, "BroadcastStopAudio" );
	WRITE_STRING( sound );
	MessageEnd();
}

void CAlienSwarm::BroadcastPatchSound( const char *sound )
{
	CBroadcastRecipientFilter filter;
	filter.MakeReliable();

	UserMessageBegin ( filter, "BroadcastPatchAudio" );
	WRITE_STRING( sound );
	MessageEnd();
}

void CAlienSwarm::BroadcastStopPatchSound( const char *sound, float flFadeoutTime /* = 0.0f */ )
{
	CBroadcastRecipientFilter filter;
	filter.MakeReliable();

	UserMessageBegin ( filter, "BroadcastStopPatchAudio" );
	WRITE_STRING( sound );
	WRITE_FLOAT( flFadeoutTime );
	MessageEnd();
}

static void BroadcastPatchSound_f( const CCommand &args )
{
	if ( !ASWGameRules() )
	{
		Warning( "%s(): Can't get ASWGameRules singleton\n" );
		return;
	}

	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: %s sound_script_name\n", args.Arg( 0 ) );
		return;
	}

	ASWGameRules()->BroadcastPatchSound( args.Arg( 1 ) );
}
ConCommand sv_broadcastpatchsound( "asw_sv_broadcastpatchsound", BroadcastPatchSound_f, "broadcast a soundscript to be played via CSoundPatch\n" );

static void BroadcastStopPatchSound_f( const CCommand &args )
{
	if ( !ASWGameRules() )
	{
		Warning( "%s(): Can't get ASWGameRules singleton\n" );
		return;
	}

	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: %s sound_script_name fade_out\n", args.Arg( 0 ) );
		return;
	}

	ASWGameRules()->BroadcastStopPatchSound( args.Arg( 1 ), atof( args.Arg( 2 ) ) );
}
ConCommand sv_broadcaststoppatchsound( "asw_sv_broadcaststoppatchsound", BroadcastStopPatchSound_f, "stop a soundscript playing via CSoundPatch\n" );

CASW_VoiceOfGod * CAlienSwarm::CreateAnnouncer()
{
	CASW_VoiceOfGod *retval = GetAnnouncer();
	if ( retval )
	{
		return retval;
	}
	else
	{
		retval = static_cast<CASW_VoiceOfGod *>(CreateEntityByName( "asw_radioguy" ));
		retval->SetName( MAKE_STRING("@asw_radioguy") );
		m_hAnnouncer = retval;
		return retval;
	}
}

CASW_VoiceOfGod * CAlienSwarm::GetAnnouncer()
{
	return static_cast<CASW_VoiceOfGod *>( m_hAnnouncer.Get() );
}


