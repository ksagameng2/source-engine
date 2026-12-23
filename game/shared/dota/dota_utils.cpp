#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_utils.h"
#include "ai_network.h"
#include "ai_networkmanager.h"
#include "ai_initutils.h"
#include "nav_mesh.h"
#include "dota_player.h"
#include "nav_node.h"
#include "coordsize.h"
#include "dota_gamerules.h"
#include "dota_npc_hero.h"
#include "dota_base_ability.h"
#include "dota_gridnav.h"
#include "collisionutils.h"

Vector DropToGround( CBaseEntity *pMainEnt, const Vector &vPos, const Vector &vMins, const Vector &vMaxs )
{
	trace_t trace;
	UTIL_TraceHull( vPos + Vector( 0, 0, 1000 ), vPos + Vector( 0, 0, -5000 ), vMins, vMaxs, MASK_SOLID_BRUSHONLY, pMainEnt, COLLISION_GROUP_NONE, &trace );
	return trace.endpos + Vector( 0, 0, 5 );
}


bool UTIL_DOTA_IsSpaceEmpty( CBaseEntity *pMainEnt, const Vector &vOrigin, const Vector &vMin, const Vector &vMax )
{
	trace_t trace;
	int mask = (pMainEnt) ? pMainEnt->PhysicsSolidMaskForEntity() : MASK_SOLID;
	UTIL_TraceHull( vOrigin, vOrigin, vMin, vMax, mask, pMainEnt, COLLISION_GROUP_NONE, &trace );

	bool bClear = ( trace.fraction == 1 && trace.allsolid != 1 && (trace.startsolid != 1) );
	return bClear;
}

void DeselectAsEnemy( CBaseEntity *pUnit )
{
	if ( pUnit == NULL )
		return;

	CDOTABaseNPCCollector roster( FIND_ENEMY | FIND_BASIC | FIND_HERO | FIND_MECHANICAL, pUnit->GetTeamNumber() );
	TheNextBots().ForEachBot( roster );

	for ( int i = 0; i < roster.m_who.Count(); i++ )
	{
		CDOTA_BaseNPC *pNPC = roster.m_who[i];
		if ( pNPC && pNPC->GetTarget() == pUnit )
		{
			pNPC->SetTarget( NULL );
		}
	}
}

void FindUnitsInRadius( int iTeamNumber, const Vector &vPosition, float flRadius, CUtlVector< EHANDLE > *pEntities, int iFlags, int iOrder )
{
	CDOTABaseNPCCollector roster( iFlags, iTeamNumber );
	TheNextBots().ForEachBot( roster );

	for ( int i = 0; i < roster.m_who.Count(); i++ )
	{
		CDOTA_BaseNPC *pNPC = roster.m_who[i];

		if ( pNPC == NULL )
			continue; 

		if ( pNPC->IsPhantom() )
			continue;

		if ( pNPC->GetTeamNumber() < DOTA_TEAM_FIRST )
			continue; 

		if ( flRadius != FIND_UNITS_EVERYWHERE )
		{
			if ( !IsCircleIntersectingRectangle( pNPC->WorldSpaceCenter().AsVector2D() + pNPC->CollisionProp()->OBBMins().AsVector2D(), pNPC->WorldSpaceCenter().AsVector2D() + pNPC->CollisionProp()->OBBMaxs().AsVector2D(), vPosition.AsVector2D(), flRadius ) )
				continue;
		} 

		pEntities->AddToTail( pNPC );
	}

	//Comb sort the closest one to the top
	if ( iOrder != FIND_ANY_ORDER )
	{
		int iGap = pEntities->Count();
		bool bSwapped = true;

		while ( iGap > 1 || bSwapped ) 
		{
			if ( iGap > 1 ) 
			{
				iGap = (int) (iGap / 1.3);
			}

			int i = 0;
			bSwapped = false;
			while ( i + iGap < pEntities->Count() ) 
			{
				float flDist = (pEntities->Element(i)->GetAbsOrigin() - vPosition).Length2D();
				float flDist2 = (pEntities->Element(i + iGap)->GetAbsOrigin() - vPosition).Length2D();

				if ( (iOrder == FIND_CLOSEST && (flDist > flDist2)) || (iOrder == FIND_FARTHEST && (flDist < flDist2)) ) 
				{
					V_swap( pEntities->Element(i), pEntities->Element(i + iGap) );
					bSwapped = true;
				}

				i++;
			}
		}
	}
}

CDOTA_BaseNPC *DOTA_CreateUnitByName( const char *pUnitName, const Vector &vLocation )
{
	if ( pUnitName == NULL )
		return NULL;

	KeyValues *pKV = DOTAGameRules()->GetUnitsKeyValues();
	if ( !pKV )
		return NULL;

	KeyValues *pKeyValue = pKV->FindKey( pUnitName );
	if ( pKeyValue == NULL )
		return NULL;

	CDOTA_BaseNPC *pDOTANPC = static_cast< CDOTA_BaseNPC * >( CreateEntityByName( pKeyValue->GetString( "BaseClass" ) ) );

	if ( pDOTANPC )
	{
		Vector vValidLocation;
		FindClearSpaceForUnit( pDOTANPC, vLocation, vValidLocation );
		pDOTANPC->SetAbsOrigin( vValidLocation );

		pDOTANPC->SetUnitName( pUnitName );
		DispatchSpawn( pDOTANPC );
	}

	return pDOTANPC;
}

CDOTA_BaseNPC *DOTA_Character_ScriptSpawn( const char *pszScriptName, Vector vOrigin )
{
	if ( pszScriptName == NULL )
		return NULL;

	KeyValues *pKV = DOTAGameRules()->GetUnitsKeyValues();
	if ( !pKV )
		return NULL;

	KeyValues *pKeyValue = pKV->FindKey( pszScriptName );

	if ( pKeyValue == NULL )
		return NULL;
		
	CDOTA_BaseNPC *pDOTANPC = static_cast< CDOTA_BaseNPC * >( CreateEntityByName( pKeyValue->GetString( "BaseClass" ) ) );

	if ( pDOTANPC )
	{
		pDOTANPC->SetAbsOrigin( vOrigin );

		pDOTANPC->SetUnitName( pszScriptName );

		DispatchSpawn( pDOTANPC );
	}

	return pDOTANPC;
}

CDOTA_BaseNPC *CreateUnit( CDOTAPlayer *pPlayer, const char *pUnit, bool bOtherTeam )
{
	Vector vOrigin = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 10.0f );

	bool bHero = false;
	KeyValues *pFound = NULL;
	KeyValues *pKV = DOTAGameRules()->GetHeroesKeyValues();

	for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
	{
		if ( Q_stristr( pKeyValue->GetName(), pUnit ) )
		{
			pFound = pKeyValue;
			bHero = true;
			break;
		}
	}

	if ( pFound == NULL )
	{
		pKV = DOTAGameRules()->GetUnitsKeyValues();

		for ( KeyValues *pKeyValue = pKV->GetFirstSubKey(); pKeyValue != NULL; pKeyValue = pKeyValue->GetNextKey() )
		{
			if ( Q_stristr( pKeyValue->GetName(), pUnit ) )
			{
				pFound = pKeyValue;
				break;
			}
		}
	}


	if ( pFound == NULL )
	{
		Msg( "Couldn't find unit by that name!" );
		return NULL;
	}

	CDOTA_BaseNPC *pDOTANPC = NULL;

	// If it's a hero, custom-spawn it and attach to a player
	if ( bHero == true )
	{
		edict_t *pEdict = engine->CreateFakeClient( "dotafakeclient" );
		if (!pEdict)
		{
			Msg( "Failed to create Bot.\n");
			return NULL;
		}

		// Allocate a player entity for the bot, and call spawn
		//CDOTAPlayer *pPlayer = (CDOTAPlayer*)UTIL_PlayerByIndex( pEdict->e)   CDOTAPlayer::CreatePlayer( "player", pEdict );

		CDOTAPlayer *pPlayer = dynamic_cast< CDOTAPlayer * >( CBaseEntity::Instance( pEdict ) );

		pPlayer->ClearFlags();
		pPlayer->AddFlag( FL_CLIENT | FL_FAKECLIENT );

		CDOTAPlayer *pClientPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );
		if ( pClientPlayer )
		{
			if ( pClientPlayer->GetTeamNumber() == DOTA_TEAM_GOODGUYS )
				pPlayer->ChangeTeam( bOtherTeam ? DOTA_TEAM_BADGUYS : DOTA_TEAM_GOODGUYS );
			else
				pPlayer->ChangeTeam( bOtherTeam ? DOTA_TEAM_GOODGUYS : DOTA_TEAM_BADGUYS );
		}
		else
		{
			pPlayer->ChangeTeam( TEAM_UNASSIGNED );
		}

		pPlayer->RemoveAllItems( true );
		pPlayer->Spawn();

		pDOTANPC = DOTA_Hero_Spawn( pFound->GetName(), pPlayer );
	}
	else
	{
		pDOTANPC = DOTA_Character_ScriptSpawn( pFound->GetName(), vOrigin );

		CDOTAPlayer *pClientPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );
		if ( pClientPlayer )
		{
			if ( pClientPlayer->GetTeamNumber() == DOTA_TEAM_GOODGUYS )
				pDOTANPC->ChangeTeam( bOtherTeam ? DOTA_TEAM_BADGUYS : DOTA_TEAM_GOODGUYS );
			else
				pDOTANPC->ChangeTeam( bOtherTeam ? DOTA_TEAM_GOODGUYS : DOTA_TEAM_BADGUYS );
		}
		else
		{
			pDOTANPC->ChangeTeam( TEAM_UNASSIGNED );
		}
	}

	if ( pDOTANPC )
	{
		Vector vReturnPosition;
		if ( FindClearSpaceForUnit( pDOTANPC, vOrigin, vReturnPosition ) )
		{
			pDOTANPC->SetAbsOrigin( vReturnPosition );
			pDOTANPC->SetControllableByPlayer( pPlayer->entindex() );
		}
	}

	return pDOTANPC;
}

CON_COMMAND_F( dota_create_unit, "Creates an unit", FCVAR_GAMEDLL | FCVAR_CHEAT )
{
	if ( !*args[1] )
	{
		Msg( "No unit specified\n");
		return;
	}

	CDOTAPlayer *player = ToDOTAPlayer( UTIL_GetCommandClient() );

	if ( !player )
	{
		return;
	}

	CreateUnit( player, args[1], ( *args[2] && FStrEq( args[2], "enemy" ) ) );
}

CON_COMMAND_F( dota_create_hero_model, "Creates a hero model", FCVAR_GAMEDLL | FCVAR_CHEAT )
{
	if ( !*args[1] )
	{
		Msg( "No unit specified\n");
		return;
	}

	CDOTAPlayer *player = ToDOTAPlayer( UTIL_GetCommandClient() );

	if ( !player )
	{
		return;
	}

	CDOTA_BaseNPC *pDOTANPC = CreateUnit( player, "npc_dota_creep_badguys_melee", false );

	if ( pDOTANPC )
	{
		bool allowPrecache = CBaseEntity::IsPrecacheAllowed();
		CBaseEntity::SetAllowPrecache( true );
	
		pDOTANPC->PrecacheModel( UTIL_VarArgs( "models/heroes/%s/%s.mdl", args[1], args[1] ) );
		pDOTANPC->SetModel( UTIL_VarArgs( "models/heroes/%s/%s.mdl", args[1], args[1] ) );

		CBaseEntity::SetAllowPrecache( allowPrecache );
	}
}

const char *DOTA_TeamNumberToString( int iTeamNumber )
{
	if ( iTeamNumber == DOTA_TEAM_GOODGUYS )
		return "DOTA_TEAM_GOODGUYS";
	else if ( iTeamNumber == DOTA_TEAM_BADGUYS )
		return "DOTA_TEAM_BADGUYS";

	return "";
}


bool FindClearSpaceForUnit( CBaseEntity *pUnit, Vector vPos, Vector &vReturn )
{
	int nPosX = g_GridNav.WorldToGridPosX( vPos.x );
	int nPosY = g_GridNav.WorldToGridPosY( vPos.y );

	int nClearX, nClearY;
	CFindClosePassableCellPhysicalFilter filter( pUnit );
	g_GridNav.FindClosePassableCell( nPosX, nPosY, nPosX, nPosY, nClearX, nClearY, &filter );

	vReturn = filter.m_vReturnPosition;

	return true;
}

bool FindClearSpaceForUnitAroundEntity( CBaseEntity *pSpot, CDOTA_BaseNPC *pNPC, Vector &vReturn )
{
	if ( pSpot )
	{
		if ( FindClearSpaceForUnit( pNPC, pSpot->GetAbsOrigin() + Vector( 0, 0, 512 ), vReturn ) )
		{
			return true;
		}
	}

	return false;
}

bool DoesEntityPassFilter( CBaseEntity *pEntity, int iFilter, int iTeam)
{
	if ( pEntity && pEntity->IsAlive() == false && !(iFilter  & FIND_DEAD ) )
		return false;

	CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( pEntity );

	if ( pNPC )
	{
		if ( iTeam!=TEAM_ANY )
		{
			if ( pNPC->GetTeamNumber() == iTeam )
			{
				if ( ( iFilter & FIND_ALLIED) == 0 )
					return false;
			}
			else
			{
				if ( ( iFilter & FIND_ENEMY ) == 0 )
					return false;
			}
		}

		//We want only ranged
		if ( ( iFilter & FIND_RANGED_ONLY ) && !pNPC->IsRangedAttacker() )
			return false;

		//We want only melee
		if ( ( iFilter & FIND_MELEE_ONLY ) && pNPC->IsRangedAttacker() )
			return false;

		//We want heroes
		if ( ( iFilter & FIND_HERO ) && pNPC->IsHero() )
			return true;

		//We want basics.
		if ( ( iFilter & FIND_BASIC ) && !pNPC->IsHero() && !pNPC->IsMechanical() && !pNPC->IsBuilding() )
			return true;

		//We want mechanical units
		if ( ( iFilter & FIND_MECHANICAL ) && pNPC->IsMechanical() )
			return true;

		//We want buildings
		if ( ( iFilter & FIND_BUILDING ) && pNPC->IsBuilding() )
			return true;

	}

	return false;
}

void SendEventMessage( CRecipientFilter *pFilter, int iMessageType, Vector vPosition, int iValue, int iKillerUserID, int iVictimUserID)
{
	UserMessageBegin( *pFilter, "OverheadEvent" );
		WRITE_SHORT( iMessageType );
		WRITE_SBITLONG( vPosition.x/4, COORD_INTEGER_BITS-1 );
		WRITE_SBITLONG( vPosition.y/4, COORD_INTEGER_BITS-1 );
		WRITE_SBITLONG( vPosition.z/4, COORD_INTEGER_BITS-1 );
		WRITE_SHORT( iValue ); 
		WRITE_SHORT( iKillerUserID ); 
		WRITE_SHORT( iVictimUserID ); 
	MessageEnd();
}

void UTIL_ScriptSendEventMessage( int iMessageType, Vector vPosition, int iValue )
{
	CBroadcastRecipientFilter broadcastfilter;
	SendEventMessage( &broadcastfilter, iMessageType, vPosition, iValue );
}

enum dota_dev_commands
{
	DOTA_DEV_COMMAND_START_GAME = 0,
	DOTA_DEV_COMMAND_CREEP_SPAWN,
	DOTA_DEV_COMMAND_HERO_TELEPORT,
	DOTA_DEV_COMMAND_HERO_LEVEL,
	DOTA_DEV_COMMAND_HERO_MAX_LEVEL,
	DOTA_DEV_COMMAND_HERO_RESPAWN,
	DOTA_DEV_COMMAND_PLAYER_GIVE_GOLD,
	DOTA_DEV_TOWER_TEST,
	DOTA_DEV_COMMAND_LAST,
};

const char *g_pszDOTADevCommands[DOTA_DEV_COMMAND_LAST] = 
{
	"forcegamestart",
	"forcecreepspawn",
	"hero_teleport",
	"hero_level",
	"hero_maxlevel",
	"hero_respawn",
	"player_givegold",
	"tower_test"
};

//--------------------------------------------------------------------------------------------------------
int DOTADevCommandsAutocomplete( char const *partial, char commands[ COMMAND_COMPLETION_MAXITEMS ][ COMMAND_COMPLETION_ITEM_LENGTH ] )
{
	char *commandName = "dota_dev";
	int numMatches = 0;
	
	for ( int i = 0; i < DOTA_DEV_COMMAND_LAST; i++ )
	{
		Q_snprintf( commands[ numMatches++ ], COMMAND_COMPLETION_ITEM_LENGTH, "%s %s", commandName, g_pszDOTADevCommands[i] );

		// Make sure we don't try to return too many place names
		if ( numMatches == COMMAND_COMPLETION_MAXITEMS )
			return numMatches;
	}

	return numMatches;
}

bool IsDevCommand( int iCommand, const char *pInput )
{
	if ( pInput == NULL )
		return false;

	return FStrEq( g_pszDOTADevCommands[iCommand], pInput );
}

bool CC_GetCommandEnt( const CCommand& args, CBaseEntity **ent, Vector *vecTargetPoint, QAngle *vecPlayerAngle );

CON_COMMAND_F_COMPLETION( dota_dev, "DotA dev commands", FCVAR_GAMEDLL | FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY, DOTADevCommandsAutocomplete )
{
	if ( args.ArgC() == 1 )
	{
		Msg( "Not enough arguments");
		return;
	}

	if ( IsDevCommand( DOTA_DEV_COMMAND_START_GAME, args[1] ) )
	{
		if ( DOTAGameRules() )
		{
			//DOTAGameRules()->CallScriptFunction( "ForceGameStart" );
			DOTAGameRules()->ForceGameStart();
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_CREEP_SPAWN, args[1] ) )
	{
		if ( DOTAGameRules() )
		{
			//DOTAGameRules()->CallScriptFunction( "ForceCreepSpawn" );
			DOTAGameRules()->ForceCreepSpawn();
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_HERO_TELEPORT, args[1] ) )
	{
		CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

		if ( pPlayer )
		{
			if ( pPlayer->GetAssignedHero() )
			{
				Vector vPos = pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 5 );

				pPlayer->GetAssignedHero()->Teleport( &vPos, NULL, NULL );
			}
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_HERO_LEVEL, args[1] ) )
	{
		if ( args.ArgC() == 2 )
		{
			Msg( "Missing level count");
			return;
		}

		CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

		if ( pPlayer )
		{
			if ( pPlayer->GetAssignedHero() )
			{
				CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( pPlayer->GetAssignedHero() );

				if ( pHero )
				{
					int iTimes = atoi( args[2] );

					for( int i = 0; i < iTimes; i++ )
					{
						pHero->HeroLevelUp();
					}
				}
			}
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_HERO_MAX_LEVEL, args[1] ) )
	{
		CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

		if ( pPlayer )
		{
			if ( pPlayer->GetAssignedHero() )
			{
				CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( pPlayer->GetAssignedHero() );

				if ( pHero )
				{
					for( int i = 0; i < DOTA_DEFAULT_MAX_LEVEL; i++ )
					{
						pHero->HeroLevelUp();
					}

					for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
					{
						CDOTABaseAbility *pAbility = pHero->GetAbilityByIndex( i );

						if ( pAbility )
						{
							int iUpgrades = 0;

							if ( pAbility->GetAbilityType() == ABILITY_TYPE_BASIC )
							{
								iUpgrades = DOTA_DEFAULT_UPGRADE_BASIC_ABILITY_LEVEL_MAX;
							}
							else if ( pAbility->GetAbilityType() == ABILITY_TYPE_ULTIMATE )
							{
								iUpgrades = DOTA_DEFAULT_UPGRADE_ULTIMATE_LEVEL_MAX;
							}
							else if ( pAbility->GetAbilityType() == ABILITY_TYPE_ATTRIBUTES )
							{
								iUpgrades = DOTA_DEFAULT_UPGRADE_ATTRIBUTES_LEVEL_MAX;
							}

							for ( int j = 0; j < iUpgrades; j++ )
							{
								if ( pAbility->CanAbilityBeUpgraded() == false )
									break;

								pHero->UpgradeAbility( pAbility );
							}
						}
					}
				}
			}
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_PLAYER_GIVE_GOLD, args[1] ) )
	{
		if ( args.ArgC() == 2 )
		{
			Msg( "Missing gold amount");
			return;
		}

		CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

		if ( pPlayer )
		{
			int iGold = atoi( args[2] );
			pPlayer->ModifyGoldInPurse( iGold );
		}
	}
	else if ( IsDevCommand( DOTA_DEV_COMMAND_HERO_RESPAWN, args[1] ) )
	{
		CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

		if ( pPlayer )
		{
			if ( pPlayer->GetAssignedHero() )
			{
				CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( pPlayer->GetAssignedHero() );

				if ( pHero )
				{
					pHero->RespawnHero();
				}
			}
		}
	}
}

bool ExtractUnitName( const char *pszName, char *outname )
{
	char filename[ 512 ];
	//Q_strncpy( filename, pszScriptName, sizeof( filename ) );
	Q_StripExtension( pszName, filename, sizeof( filename ) );

	// Strip out the unit name.
	const char *name = V_stristr( filename, "npc_" );

	if ( name )
		Q_strncpy( outname, name, MAX_PATH );

	return name != NULL;
}

void AirTime( CDOTA_BaseNPC *pVictim, float fDuration, CDOTABaseAbility *pAbility, CDOTA_BaseNPC *pAttacker )
{
	pVictim->SetAbsVelocity( pVictim->GetAbsVelocity() + Vector( 3000, 0, 0 ) );

	CAutoKeyValues kv( "modifier_stunned" );
	kv.SetFloat( "duration", fDuration );
	kv.SetString( "effectname", "generic_stunned");

	pVictim->AddNewModifier( pAttacker, pAbility, "modifier_stunned", kv );
}


#ifdef DOTA_REPLAY_TEST 
class CDOTA_ReplayActor : public CBaseAnimating
{
public:
	DECLARE_CLASS( CDOTA_ReplayActor, CBaseAnimating );

	bool operator==( const CDOTA_ReplayActor &val ) const 
	{ 
		return val.m_iActorIndex == m_iActorIndex; 
	}

	void AnimateThink( void ) 
	{ 
		StudioFrameAdvance(); 
		SetNextThink( gpGlobals->curtime );
	}

	virtual bool	CanAttack( CBaseEntity *pEnemy ){ return false; }

	int m_iActorIndex;
};

LINK_ENTITY_TO_CLASS( dota_replay_actor, CDOTA_ReplayActor );

#define DOTA_REPLAY_STATE_CHANGED_ORIGIN ( 1 << 0 )
#define DOTA_REPLAY_STATE_CHANGED_ANGLE ( 1 << 1 )
#define DOTA_REPLAY_STATE_CHANGED_SEQUENCE ( 1 << 2 )
#define DOTA_REPLAY_STATE_CHANGED_MODEL ( 1 << 3 )
#define DOTA_REPLAY_STATE_CHANGED_PLAYBACKRATE ( 1 << 4 )

ConVar dota_replay_test( "dota_replay_test", "0" );

class CDOTA_ReplayActorTick
{
public:

	CDOTA_ReplayActorTick()
	{
		m_iStateChange = 0;
		m_vOrigin = vec3_origin;
		m_flAngleY = 0;
		m_iSequence = -1;
		m_flPlaybackRate = 0;
	}

	bool operator==( const int &val ) const 
	{ 
		return val == m_iActorIndex; 
	}

	void AddActor( CDOTA_BaseNPC *pActor )
	{
		m_iszModel = pActor->GetModelName();
		m_vOrigin = pActor->GetAbsOrigin();
		m_flAngleY = pActor->GetAbsAngles().y;
		m_iSequence = pActor->GetSequence();
		m_flPlaybackRate = pActor->GetPlaybackRate();
		m_iActorIndex = pActor->entindex();
	}

	string_t m_iszModel;
	Vector m_vOrigin;
	float m_flAngleY;
	int	m_iSequence;
	float m_flPlaybackRate;

	int m_iActorIndex;

	int m_iStateChange;
};

class CDOTA_ReplayFrameTick
{
public:

	CUtlVector< CDOTA_ReplayActorTick > m_actorticks;
	CUtlVector< int > m_entscreated;
	CUtlVector< int > m_entsremoved;
	int m_iFramecount;
};

class CDOTA_ReplayTest : public CAutoGameSystemPerFrame, public IEntityListener
{
public:
	
	virtual void LevelShutdownPostEntity()
	{
		gEntList.RemoveListenerEntity( this );
	}

	virtual void LevelInitPreEntity( void )
	{
		gEntList.AddListenerEntity( this );	

		pCurrentTick = NULL;
		m_iCurrentReplayTick = 0;

		m_ticks.RemoveAll();
		m_actors.RemoveAll();
	}

	virtual void PreClientUpdate( void );
	virtual void FrameUpdatePreEntityThink( void );

	void OnEntitySpawned( CBaseEntity *pEnt );
	void OnEntityDeleted( CBaseEntity *pEnt );

	int FindActorInList( int iIndex );
	CDOTA_ReplayActorTick *FindActorTickInList( int iIndex );

	int CreateActor( int iIndex );

	void WriteReplayFile( void );
//private:

	CUtlVector< CDOTA_ReplayFrameTick > m_ticks;
	CUtlVector< CDOTA_ReplayActor * > m_actors;

	CUtlVector< CDOTA_ReplayActorTick > m_unittick;

	CDOTA_ReplayFrameTick *pCurrentTick;
	int m_iCurrentReplayTick;
};

CDOTA_ReplayTest g_DOTAReplayTest;

void CDOTA_ReplayTest::WriteReplayFile( void )
{
	CUtlBuffer buf;
	buf.PutShort( 1 );

	buf.PutUnsignedInt( m_ticks.Count() );

	for ( int i = 0; i < m_ticks.Count(); i++ )
	{
		CDOTA_ReplayFrameTick *pTick = &m_ticks[i];

		if ( pTick )
		{
			buf.PutUnsignedInt( pTick->m_iFramecount );
			buf.PutShort( pTick->m_actorticks.Count() );

			for ( int j = 0; j < pTick->m_actorticks.Count(); j++ )
			{
				CDOTA_ReplayActorTick *pActorTick = &pTick->m_actorticks[j];

				if( pActorTick )
				{
					//buf.PutString( STRING( pActorTick->m_iszModel ) );
					buf.PutFloat( pActorTick->m_vOrigin.x );
					buf.PutFloat( pActorTick->m_vOrigin.y );
					buf.PutFloat( pActorTick->m_vOrigin.z );

					buf.PutFloat( pActorTick->m_flAngleY );
				
					buf.PutShort( pActorTick->m_iSequence );
					buf.PutFloat( pActorTick->m_flPlaybackRate );

					buf.PutShort( pActorTick->m_iActorIndex );
				}
			}

			buf.PutShort( pTick->m_entscreated.Count() );

			for ( int j = 0; j < pTick->m_entscreated.Count(); j++ )
			{
				buf.PutShort( pTick->m_entscreated[j] );
			}

			buf.PutShort( pTick->m_entscreated.Count() );

			for ( int j = 0; j < pTick->m_entscreated.Count(); j++ )
			{
				buf.PutShort( pTick->m_entscreated[j] );
			}

			buf.PutShort( pTick->m_entsremoved.Count() );

			for ( int j = 0; j < pTick->m_entsremoved.Count(); j++ )
			{
				buf.PutShort( pTick->m_entsremoved[j] );
			}
		}
	}

	char fullpath[ 512 ] = { 0 };
	char gamePath[256];
	engine->GetGameDir( gamePath, 256 );
	Q_StripTrailingSlash( gamePath );
	Q_snprintf( fullpath, sizeof( fullpath ), "%s/%s", gamePath, "dota_replay.krj" );
	Q_strlower( fullpath );
	Q_FixSlashes( fullpath );

	filesystem->WriteFile( fullpath, "MOD", buf );
}

CON_COMMAND( dota_replay_write, "write" )
{
	g_DOTAReplayTest.WriteReplayFile();
}

CON_COMMAND( dota_replay_set, "test" )
{
	for ( int i = 0; i < g_DOTAReplayTest.m_actors.Count(); i++ )
	{
		UTIL_RemoveImmediate( g_DOTAReplayTest.m_actors[i] );
	}

	g_DOTAReplayTest.m_actors.RemoveAll();
	g_DOTAReplayTest.m_iCurrentReplayTick = (g_DOTAReplayTest.m_ticks.Count()-1) * atof( args[1] );
}

void CDOTA_ReplayTest::OnEntitySpawned( CBaseEntity *pEnt )
{
	if ( pEnt->GetBaseAnimating() == NULL )
		return;

	if ( dota_replay_test.GetInt() == 1 )
	{
		if ( pCurrentTick )
		{
			pCurrentTick->m_entscreated.AddToTail( pEnt->entindex() );
		}
	}
}

void CDOTA_ReplayTest::OnEntityDeleted( CBaseEntity *pEnt )
{
	if ( pEnt->GetBaseAnimating() == NULL )
		return;

	if ( dota_replay_test.GetInt() == 1 )
	{
		if ( pCurrentTick )
		{
			pCurrentTick->m_entsremoved.AddToTail( pEnt->entindex() );
		}

		for ( int i = 0; i < m_unittick.Count(); i++ )
		{
			if ( m_unittick[i].m_iActorIndex == pEnt->entindex() )
			{
				m_unittick.Remove( i );
				break;
			}
		}
	}
}

int CDOTA_ReplayTest::FindActorInList( int iIndex )
{
	for ( int i = 0; i < m_actors.Count(); i++ )
	{
		if( m_actors[i]->m_iActorIndex == iIndex )
			return i;
	}

	return -1;
}

int CDOTA_ReplayTest::CreateActor( int iIndex )
{
	CDOTA_ReplayActor *pActor = ( CDOTA_ReplayActor * )CreateEntityByName( "dota_replay_actor" );
	pActor->m_iActorIndex = iIndex;
	pActor->SetPlaybackRate( 1.0 );
	pActor->SetThink( &CDOTA_ReplayActor::AnimateThink );
	pActor->SetNextThink( gpGlobals->curtime );
	return m_actors.AddToTail( pActor );
}

void CDOTA_ReplayTest::FrameUpdatePreEntityThink( void )
{
	if ( dota_replay_test.GetInt() == 1 )
	{
		if ( pCurrentTick && pCurrentTick->m_iFramecount == gpGlobals->framecount )
			return;

		CDOTA_ReplayFrameTick *pTick = &m_ticks[m_ticks.AddToTail()];

		if ( pTick )
		{
			pCurrentTick = pTick;
			pCurrentTick->m_iFramecount = gpGlobals->framecount;
		}
	}
	else if ( dota_replay_test.GetInt() == 2 )
	{
		if ( m_ticks.IsValidIndex( m_iCurrentReplayTick ) )
		{
			CDOTA_ReplayFrameTick *pRunTick = &m_ticks[m_iCurrentReplayTick];

			if ( pRunTick )
			{
				for ( int i = 0; i < pRunTick->m_entsremoved.Count(); i++ )
				{
					int iIndex = FindActorInList( pRunTick->m_entsremoved[i] );

					if ( iIndex != m_actors.InvalidIndex() )
					{
						CDOTA_ReplayActor *pActor = m_actors[iIndex];

						if ( pActor )
						{
							m_actors.FindAndRemove( pActor );
							UTIL_RemoveImmediate( pActor );
						}
					}
				}

			/*	for ( int i = 0; i < pRunTick->m_entscreated.Count(); i++ )
				{
					int iIndex = FindActorInList( pRunTick->m_entscreated[i] );

					if ( iIndex == m_actors.InvalidIndex() )
					{
						CreateActor( pRunTick->m_entscreated[i] );
					}
				}*/

				for ( int i = 0; i < pRunTick->m_actorticks.Count(); i++ )
				{
					int iIndex = FindActorInList( pRunTick->m_actorticks[i].m_iActorIndex );

					if ( iIndex == m_actors.InvalidIndex() )
					{
						iIndex = CreateActor( pRunTick->m_actorticks[i].m_iActorIndex );
					}

					CDOTA_ReplayActor *pActor = m_actors[iIndex];

					if ( pActor )
					{
						if ( pRunTick->m_actorticks[i].m_iStateChange & DOTA_REPLAY_STATE_CHANGED_MODEL )
							 pActor->SetModel( STRING( pRunTick->m_actorticks[i].m_iszModel ) );

						if ( pRunTick->m_actorticks[i].m_iStateChange & DOTA_REPLAY_STATE_CHANGED_ORIGIN )
							pActor->SetAbsOrigin( pRunTick->m_actorticks[i].m_vOrigin );

						if ( pRunTick->m_actorticks[i].m_iStateChange & DOTA_REPLAY_STATE_CHANGED_ANGLE )
							pActor->SetAbsAngles( QAngle( 0, pRunTick->m_actorticks[i].m_flAngleY, 0 ) );

						if ( pRunTick->m_actorticks[i].m_iStateChange & DOTA_REPLAY_STATE_CHANGED_SEQUENCE )
						{
							pActor->SetSequence( pRunTick->m_actorticks[i].m_iSequence );
							pActor->ResetSequenceInfo();
							pActor->SetCycle( 0.0f );
						}
						
						if ( pRunTick->m_actorticks[i].m_iStateChange & DOTA_REPLAY_STATE_CHANGED_PLAYBACKRATE )
						{
							pActor->SetPlaybackRate( pRunTick->m_actorticks[i].m_flPlaybackRate );
						}
					}
				}
			}

			m_iCurrentReplayTick++;
		}
	} 
}

void CDOTA_ReplayTest::PreClientUpdate( void )
{
	if ( dota_replay_test.GetInt() != 1 )
		return;

	CUtlVector< CDOTA_ReplayActorTick > currentunittick;

	const CEntInfo *pInfo = gEntList.FirstEntInfo();

	for ( ;pInfo; pInfo = gEntList.NextEntInfo( pInfo ) )
	{
		CBaseEntity *pEntity = (CBaseEntity *)pInfo->m_pEntity;
		if ( !pEntity || !pEntity->edict() )
		{
		//	DevWarning( "NULL entity in global entity list!\n" );
			continue;
		}

		if ( pEntity->IsPlayer() )
			continue;
		
		
		CDOTA_ReplayActorTick *pTick = FindActorTickInList( pEntity->entindex() );
		CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( pEntity );

		if ( pNPC == NULL )
			continue;

		if ( pTick == NULL ) 
		{
			int iTick = m_unittick.AddToTail();

			m_unittick[iTick].m_iActorIndex = pEntity->entindex();

			pTick = &m_unittick[iTick];
		}

			
		if ( pNPC->edict()->HasStateChanged() )
		{
			if ( pTick )
			{
				if ( pTick->m_iszModel != pNPC->GetModelName() )
				{
					pTick->m_iszModel = pNPC->GetModelName();
					pTick->m_iStateChange |= DOTA_REPLAY_STATE_CHANGED_MODEL;
				}
				
				if ( (pTick->m_vOrigin - pNPC->GetAbsOrigin()).Length() > pNPC->BoundingRadius2D() * 1.5 )
				{
					pTick->m_vOrigin = pNPC->GetAbsOrigin();
					pTick->m_iStateChange |= DOTA_REPLAY_STATE_CHANGED_ORIGIN;
				}

				Vector axis;
				float deltaAngle;
				RotationDeltaAxisAngle( QAngle( 0, pTick->m_flAngleY, 0 ), pNPC->GetAbsAngles(), axis, deltaAngle );

				if ( fabsf(deltaAngle) > 45.0f )
				{
					pTick->m_flAngleY = pNPC->GetAbsAngles().y;
					pTick->m_iStateChange |= DOTA_REPLAY_STATE_CHANGED_ANGLE;
				}
				
				if ( pTick->m_iSequence != pNPC->GetSequence() )
				{
					pTick->m_iSequence = pNPC->GetSequence();
					pTick->m_iStateChange |= DOTA_REPLAY_STATE_CHANGED_SEQUENCE;
				}
				
				if ( pTick->m_flPlaybackRate != pNPC->GetPlaybackRate() )
				{
					pTick->m_flPlaybackRate = pNPC->GetPlaybackRate();
					pTick->m_iStateChange |= DOTA_REPLAY_STATE_CHANGED_PLAYBACKRATE;
				}

				if ( pTick->m_iStateChange != 0 )
				{
					Msg( "entity %d (%s) changed - %f\n", pEntity->entindex(), pEntity->GetClassname(), gpGlobals->curtime );
					pCurrentTick->m_actorticks.AddToTail( *pTick );
				}

				pTick->m_iStateChange = 0;

				currentunittick.AddToTail( *pTick );
			}
		}
	}

	m_unittick.RemoveAll();
	m_unittick = currentunittick;
}

CDOTA_ReplayActorTick * CDOTA_ReplayTest::FindActorTickInList( int iIndex )
{
	for ( int i = 0; i < m_unittick.Count(); i++ )
	{
		if ( m_unittick[i].m_iActorIndex == iIndex )
			return &m_unittick[i];
	}

	return NULL;
}

#endif