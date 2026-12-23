//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose:		Player for HL1.
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_player.h"
#include "dota_gamerules.h"
#include "predicted_viewmodel.h"
#include "iservervehicle.h"
#include "eiface.h"
#include "cdll_int.h"
#include "viewport_panel_names.h"
#include "debugoverlay_shared.h"
#include "in_buttons.h"
#include "vscript_server.h"
#include "particle_parse.h"
#include "dota_npc_hero.h"
#include "dota_base_ability.h"
#include "dota_modifier_manager.h"
#include "dota_player_resource.h"
#include "dota_bot.h"
#include "dota_bot_commander.h"
#include "dota_team.h"
#include "coordsize.h"
#include "physics_prop_ragdoll.h"

extern int gEvilImpulse101;

#define SDK_PLAYER_MODEL "models/player.mdl"

ConVar dota_default_gold ( "dota_default_gold", "603", FCVAR_CHEAT );


// -------------------------------------------------------------------------------- //
// Tables.
// -------------------------------------------------------------------------------- //

LINK_ENTITY_TO_CLASS( player, CDOTAPlayer );
PRECACHE_REGISTER(player);

BEGIN_SEND_TABLE_NOBASE( CDOTAPlayer, DT_DOTALocalPlayerExclusive )
	SendPropVector	(SENDINFO( m_vecStartingPosition), -1,  SPROP_NOSCALE, 0.0f, HIGH_DEFAULT ),
	SendPropEHandle (SENDINFO( m_hAssignedHero ) ),
	SendPropInt( SENDINFO( m_iGoldPurse ), -1 ),
END_SEND_TABLE()

IMPLEMENT_SERVERCLASS_ST( CDOTAPlayer, DT_DOTAPlayer )
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),	
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	
	// playeranimstate and clientside animation takes care of these on the client
	SendPropExclude( "DT_ServerAnimationData" , "m_flCycle" ),	
	SendPropExclude( "DT_AnimTimeMustBeFirst" , "m_flAnimTime" ),
	SendPropExclude( "DT_LocalPlayerExclusive" , "m_vecVelocity" ),
	
	
	// Data that only gets sent to the local player.
	SendPropDataTable( "dotaplayerlocaldata", 0, &REFERENCE_SEND_TABLE(DT_DOTALocalPlayerExclusive), SendProxy_SendLocalDataTable ),

END_SEND_TABLE()

BEGIN_ENT_SCRIPTDESC( CDOTAPlayer, CBaseAnimating, "dota_player" )
	DEFINE_SCRIPTFUNC_NAMED( ScriptAddUnitToSelection, "AddUnitToSelection", "" )
END_SCRIPTDESC()
	

// -------------------------------------------------------------------------------- //

void cc_CreatePredictionError_f()
{
	CBaseEntity *pEnt = CBaseEntity::Instance( 1 );
	pEnt->SetAbsOrigin( pEnt->GetAbsOrigin() + Vector( 63, 0, 0 ) );
}

ConCommand cc_CreatePredictionError( "CreatePredictionError", cc_CreatePredictionError_f, "Create a prediction error", FCVAR_CHEAT );
         

CDOTAPlayer::CDOTAPlayer()
{
	UseClientSideAnimation();

	SetViewOffset( Vector( 0, 0, 0 ) );
}


CDOTAPlayer::~CDOTAPlayer()
{
}


void CDOTAPlayer::PhysicsSimulate()
{
	if ( IsFakeClient() )
	{
		PhysicsRunThink();
	}

	BaseClass::PhysicsSimulate();
}

CDOTAPlayer *CDOTAPlayer::CreatePlayer( const char *className, edict_t *ed )
{
	CDOTAPlayer::s_PlayerEdict = ed;
	return (CDOTAPlayer*)CreateEntityByName( className );
}

void CDOTAPlayer::ScriptAddUnitToSelection( HSCRIPT hUnit )
{
	if ( ToEnt( hUnit ) == NULL )
		return;

	AddUnitToSelection( ToEnt( hUnit ) );
}

void CDOTAPlayer::AddUnitToSelection( CBaseEntity *pEntity )
{
	CSingleUserRecipientFilter filter( this );
	filter.MakeReliable();

	UserMessageBegin( filter, "AddUnitToSelection" );
	WRITE_SHORT( pEntity->entindex() ); 
	MessageEnd();
}


void CDOTAPlayer::PreThink(void)
{
	BaseClass::PreThink();
}

void CDOTAPlayer::PostThink()
{
	BaseClass::PostThink();
}

void CDOTAPlayer::Precache()
{
	PrecacheParticleSystem( "hero_levelup" );
	PrecacheScriptSound( "General.Acknowledge" );
	PrecacheScriptSound( "General.Buy" );
	PrecacheScriptSound( "General.Combine" );

	BaseClass::Precache();
}

void CDOTAPlayer::UpdateBotExistence()
{
	DOTAPlayerCommanderSystem()->RegisterPlayer( this );
}

void CDOTAPlayer::Spawn()
{
	SetModel( SDK_PLAYER_MODEL );

	m_iGoldPurse = dota_default_gold.GetInt();

	BaseClass::Spawn();
	 
	SetMoveType( MOVETYPE_FLY );

	SetSolid( SOLID_NONE );
	AddSolidFlags( FSOLID_NOT_SOLID );

	m_vecStartingPosition = GetAbsOrigin();

	m_nLastOrderSequenceNumber = 0;
}

void CDOTAPlayer::InitialSpawn( void )
{
	BaseClass::InitialSpawn();
}

void CDOTAPlayer::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );
}

void CDOTAPlayer::CreateViewModel( int index /*=0*/ )
{

}

void CDOTAPlayer::CheatImpulseCommands( int iImpulse )
{
	if ( iImpulse != 101 )
	{
		BaseClass::CheatImpulseCommands( iImpulse );
		return ;
	}
}

CBaseEntity *CDOTAPlayer::FindPickerEntity( void )
{
	return UTIL_EntityByIndex( GetCrosshairEntity() );
}

CBaseEntity *CDOTAPlayer::EntSelectSpawnPoint( void )
{
	CBaseEntity *pSpot = gEntList.FindEntityByClassname(NULL, "info_player_start");

	if ( !pSpot  )
	{
		Warning( "EntSelectSpawnPoint: no info_player_start on level\n");
		return CBaseEntity::Instance( INDEXENT( 0 ) );
	}
	return pSpot;
}

void CDOTAPlayer::ExecuteOrder( CUnitOrders &orders )
{
	//Already executed these orders.
	if ( orders.m_nOrderSequenceNumber == m_nLastOrderSequenceNumber )
		return;

	m_nLastOrderSequenceNumber = orders.m_nOrderSequenceNumber;

	DOTA_ExecuteOrders( orders, entindex() );
}

void CDOTAPlayer::HandleTeamSelection( const CCommand &args )
{
	if ( args.ArgC() != 2 )
		return;

	if( GetAssignedHero() )
		return;

	if ( FStrEq( "good", args[1] ) )
	{
		ChangeTeam( DOTA_TEAM_GOODGUYS );
	}
	else if ( FStrEq( "bad", args[1] ) )
	{
		ChangeTeam( DOTA_TEAM_BADGUYS );
	}
}

void CDOTAPlayer::ChangeTeam( int iTeamNum )
{
	if ( ( (CDOTATeam *) GetGlobalTeam(iTeamNum) )->IsTeamFull() ) 
		return;

	BaseClass::ChangeTeam( iTeamNum ); 

	CDOTATeam *team = (CDOTATeam *)GetTeam();

	if ( team )
	{
		g_pDOTAPlayerResource->SetPlayerTeamSlot( entindex(), team->GetPlayerTeamSlot( entindex() ) );
	}
}

void CDOTAPlayer::HandleHeroSelection( const CCommand &args )
{
	if ( args.ArgC() != 2 )
		return;

	if ( GetAssignedHero() )
		return;

	//Someone already picked this hero.
	if ( g_pDOTAPlayerResource->IsHeroSelected( args[1] ) )
		return;

	DOTA_Hero_Spawn( args[1], this );
}

bool CDOTAPlayer::ClientCommand( const CCommand &args )
{
	const char *pcmd = args[0];

	if ( FStrEq( pcmd, DOTA_CHOOSE_TEAM_STRING ) )
	{
		HandleTeamSelection( args );
		return true;
	}
	else if ( FStrEq( pcmd, DOTA_CHOOSE_HERO_STRING ) )
	{
		HandleHeroSelection( args );
		return true;
	}
	else if ( FStrEq( pcmd, "location_ping" ) )
	{
	
		return true;
	}
	else if ( FStrEq( pcmd, "ragdoll_test") )
	{
		CTakeDamageInfo	info;
		info.SetDamageType( DMG_GENERIC );
		info.SetDamageForce( vec3_origin );
		info.SetDamagePosition( GetAssignedHero()->WorldSpaceCenter() );

		CRagdollProp *s_pRagdoll = (CRagdollProp*) CreateServerRagdoll( GetAssignedHero()->GetBaseAnimating(), 0, info, COLLISION_GROUP_NONE );
		if ( s_pRagdoll )
		{
			s_pRagdoll->DisableAutoFade();
			s_pRagdoll->SetThink( NULL );
			s_pRagdoll->SetUnragdoll( GetAssignedHero()->GetBaseAnimating() );
		}			
	}

	if ( sv_cheats->GetBool() == true )
	{
		if ( FStrEq( pcmd, "givegold" ) )
		{
			int iGold = atoi( args[1] );

			ModifyGoldInPurse( iGold );

			return true;
		}
	}

	
	return BaseClass::ClientCommand( args );
}

void CDOTAPlayer::NoClipStateChanged( void )
{
//	SetAbsAngles( QAngle( dota_camera_pitch.GetFloat(), dota_camera_yaw.GetFloat() , 0 ) );
//	SnapEyeAngles( GetAbsAngles() );

//	SetAbsOrigin( Vector( GetAbsOrigin().x, GetAbsOrigin().y, dota_camera_distance.GetInt() ) );
}

void CDOTAPlayer::ModifyGoldInPurse( int iGold )
{
	m_iGoldPurse = MAX( 0, m_iGoldPurse + iGold );
}

void CC_Spectate( const CCommand& args )
{
	CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );
	pPlayer->ChangeTeam( TEAM_SPECTATOR );
}

ConCommand spectate( "spectate", CC_Spectate, "Join the spectating team" );


