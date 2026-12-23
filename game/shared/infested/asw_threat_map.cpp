#include "cbase.h"
#include "asw_threat_map.h"
#include "missionchooser/iasw_mission_chooser.h"
#include "missionchooser/iasw_random_missions.h"
#ifdef CLIENT_DLL
	#include "c_asw_player.h"
	#include "c_asw_marine.h"
	#include "asw_gamerules.h"
	#include "asw_hud_minimap.h"
	#include "asw_hud_objective.h"
	#include <vgui/ISurface.h>
	#include "c_asw_game_resource.h"
	#include "c_asw_marine_resource.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_game_resource.h"
	#include "asw_marine_resource.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

ConVar asw_threat_map_debug( "asw_threat_map_debug", "0", FCVAR_REPLICATED, "Show threat rating of current tile" );
ConVar asw_threat_low_end( "asw_threat_low_end", "0.6", FCVAR_REPLICATED, "Max threat is this much towards start of map" );
ConVar asw_threat_map_decay( "asw_threat_map_decay", "1", FCVAR_REPLICATED | FCVAR_CHEAT, "If set, threat level will decay over time as marines stand in a room" );
ConVar asw_threat_map_decay_rate( "asw_threat_map_decay_rate", "0.15", FCVAR_REPLICATED | FCVAR_CHEAT, "Threat level drop per second" );
ConVar asw_threat_map_full( "asw_threat_map_full", "1", FCVAR_REPLICATED | FCVAR_CHEAT, "Threat level will be max throughout map" );

CASW_Threat_Map::CASW_Threat_Map()
{
	m_vecWorldMins = m_vecWorldMaxs = vec3_origin;
	m_vecStartRoom = m_vecEscapeRoom = vec3_origin;
	m_iTilesWide = 0;
	m_iTilesTall = 0;
}

CASW_Threat_Map::~CASW_Threat_Map()
{
	m_Tiles.PurgeAndDeleteElements();
	m_ThreatInfluence.PurgeAndDeleteElements();
}

void CASW_Threat_Map::InitThreatMap()
{
	Reset();

	if ( !missionchooser || !missionchooser->RandomMissions() )
		return;

	IASW_Random_Missions *pRandomMissions = missionchooser->RandomMissions();
	if ( !pRandomMissions->ValidMapLayout() )
		return;

	pRandomMissions->GetMapBounds( &m_vecWorldMins, &m_vecWorldMaxs );

	m_iTilesWide = ( m_vecWorldMaxs.x - m_vecWorldMins.x ) / ASW_THREAT_TILE_SIZE;
	m_iTilesTall = ( m_vecWorldMaxs.y - m_vecWorldMins.y ) / ASW_THREAT_TILE_SIZE;

	if ( m_iTilesWide <= 0 || m_iTilesTall <= 0 )
		return;

	// place threat influences
	int iRooms = pRandomMissions->GetNumRooms();
	for ( int i = 0 ; i < iRooms ; i++ )
	{
		IASW_Room_Details *pRoom = pRandomMissions->GetRoomDetails( i );
		if ( !pRoom )
			continue;

		Vector vecRoomMins, vecRoomMaxs;
		pRoom->GetWorldBounds( &vecRoomMins, &vecRoomMaxs );
		Vector vecRoomCenter = vecRoomMins + ( ( vecRoomMaxs - vecRoomMins ) * 0.5f );
		int iTilesWide = ( vecRoomMaxs.x - vecRoomMins.x ) / ASW_THREAT_TILE_SIZE;
		int iTilesTall = ( vecRoomMaxs.y - vecRoomMins.y ) / ASW_THREAT_TILE_SIZE;
		//int iSize = iTilesWide * iTilesTall;
		int iTallestEdge = iTilesWide > iTilesTall ? iTilesWide : iTilesTall;

		if ( pRoom->HasTag( "Escape" ) )
		{
			m_vecEscapeRoom = vecRoomCenter;

			// high threat in escape room
			AddThreatInfluence( vecRoomCenter, 1024.0f, 1.0f, 2.0f );
		}
		else if ( pRoom->GetNumExits() <= 1 )
		{
			// negative threat in dead ends
			AddThreatInfluence( vecRoomCenter, 256.0f * iTallestEdge, -1.0f, 1.0f );
		}
		else if ( iTilesWide >= 3 && iTilesTall >= 3 )
		{
			// high threat in big rooms
			AddThreatInfluence( vecRoomCenter, 1024.0f, 1.0f, 1.0f );
		}

		if ( pRoom->HasTag( "Start" ) )
		{
			m_vecStartRoom = vecRoomCenter;
		}
	}

	CreateGapsBetweenThreats();

	// calculate threat per tile
	for ( int y = 0 ; y < m_iTilesTall ; y++ )
	{
		for ( int x = 0 ; x < m_iTilesWide ; x++ )
		{
			CASW_Threat_Tile *pTile = new CASW_Threat_Tile;
			pTile->m_vecMins.x = m_vecWorldMins.x + x * ASW_THREAT_TILE_SIZE;
			pTile->m_vecMins.y = m_vecWorldMins.y + y * ASW_THREAT_TILE_SIZE;
			pTile->m_vecMaxs.x = pTile->m_vecMins.x + ASW_THREAT_TILE_SIZE;
			pTile->m_vecMaxs.y = pTile->m_vecMins.y + ASW_THREAT_TILE_SIZE;
			pTile->m_vecCenter.x = pTile->m_vecMins.x + ASW_THREAT_TILE_SIZE * 0.5f;
			pTile->m_vecCenter.y = pTile->m_vecMins.y + ASW_THREAT_TILE_SIZE * 0.5f;
			pTile->m_flThreatLevel = asw_threat_map_full.GetBool() ? 1.0f : GetThreatInfluenceAt( pTile->m_vecCenter );
			pTile->m_flAlienSupply = 0;
			pTile->m_iPosX = x;
			pTile->m_iPosY = y;
			m_Tiles.AddToTail( pTile );
		}
	}

	m_bValidThreatMap = true;
}

CASW_Threat_Tile* CASW_Threat_Map::GetThreatTile( int x, int y )
{
	if ( !m_bValidThreatMap )
		return NULL;

	int index = y * m_iTilesWide + x;
	if ( index >= m_Tiles.Count() )
		return NULL;

	return m_Tiles[index];
}

CASW_Threat_Tile* CASW_Threat_Map::GetThreatTile( const Vector& pos )
{
	if ( !m_bValidThreatMap )
		return NULL;

	int x = ( pos.x - m_vecWorldMins.x ) / ASW_THREAT_TILE_SIZE;
	int y = ( pos.y - m_vecWorldMins.y ) / ASW_THREAT_TILE_SIZE;

	return GetThreatTile( x, y );
}

void CASW_Threat_Map::AddThreatInfluence( const Vector &vecPos, float flRadius, float flStrength, float flPriority )
{
	CASW_Threat_Influence *pInf = new CASW_Threat_Influence;
	pInf->m_flRadius = flRadius;
	pInf->m_flStrength = flStrength;
	pInf->m_vecPosition = vecPos;
	pInf->m_flPriority = flPriority;

	m_ThreatInfluence.AddToTail( pInf );
}

float CASW_Threat_Map::GetThreatInfluenceAt( const Vector &vecPos )
{
	float flThreat = 0;
	for ( int i = 0 ; i < m_ThreatInfluence.Count() ; i++ )
	{
		float dist = vecPos.DistTo( m_ThreatInfluence[i]->m_vecPosition );
		if ( dist <= m_ThreatInfluence[i]->m_flRadius )
		{
			flThreat += ( 1.0f - ( dist / m_ThreatInfluence[i]->m_flRadius) ) * m_ThreatInfluence[i]->m_flStrength;
		}
	}

	// find how near the end of the map we are
	// TODO: make this use actual flow distance instead of linear distance
	float fDistToStart = m_vecStartRoom.DistTo( vecPos );
	float fDistToEnd = m_vecEscapeRoom.DistTo( vecPos );
	float fDistanceFraction = fDistToStart / ( fDistToStart + fDistToEnd );
	float flLowEnd = asw_threat_low_end.GetFloat() + ( ( 1.0f - asw_threat_low_end.GetFloat() ) * fDistanceFraction );

	flThreat *= flLowEnd;

	return clamp( flThreat, 0, flThreat );
}

// makes sure no threat influences are too close
void CASW_Threat_Map::CreateGapsBetweenThreats()
{
	for ( int i = 0 ; i < m_ThreatInfluence.Count() ; i++ )
	{
		if ( m_ThreatInfluence[i]->m_flStrength <= 0 )
			continue;
		float flPriority = m_ThreatInfluence[i]->m_flPriority;
		Vector vecPos = m_ThreatInfluence[i]->m_vecPosition;
		float flRadius = m_ThreatInfluence[i]->m_flRadius;
		for ( int k = 0 ; k < m_ThreatInfluence.Count() ; k++ )
		{
			if ( i == k )
				continue;

			if ( m_ThreatInfluence[k]->m_flStrength <= 0 )
				continue;

			float dist = vecPos.DistTo( m_ThreatInfluence[k]->m_vecPosition );
			if ( dist <= flRadius && m_ThreatInfluence[k]->m_flPriority <= flPriority )
			{
				m_ThreatInfluence[k]->m_flStrength = 0;
			}
		}
	}
}

void CASW_Threat_Map::Reset()
{
	m_Tiles.PurgeAndDeleteElements();
	m_ThreatInfluence.PurgeAndDeleteElements();
	m_bValidThreatMap = false;
}

void CASW_Threat_Map::DebugThreatMap( bool bMini )
{
#ifdef GAME_DLL
	CASW_Player* pPlayer = dynamic_cast<CASW_Player*>( UTIL_GetListenServerHost() );
	if ( !pPlayer || !pPlayer->GetMarine() )
		return;

	CASW_Marine* pMarine = pPlayer->GetMarine();

	float flWorldSize = 500.0f;
	int iTallestEdge = m_iTilesWide > m_iTilesTall ? m_iTilesWide : m_iTilesTall;
	float flTileSize = flWorldSize / iTallestEdge;
	for ( int x = 0 ; x < m_iTilesWide ; x++ )
	{
		for ( int y = 0 ; y < m_iTilesTall ; y++ )
		{
			CASW_Threat_Tile* pTile = GetThreatTile( x, y );
			if ( !pTile )
				continue;

			Vector vecPos = pMarine->GetAbsOrigin();
			float flHalfSize = flTileSize * 0.5f;
			vecPos.x += x * flTileSize + flHalfSize;
			vecPos.y += y * flTileSize + flHalfSize;

			if ( !bMini )
			{
				vecPos = pTile->m_vecCenter;
				flHalfSize = ASW_THREAT_TILE_SIZE * 0.5f;
			}

			int r = pTile->m_flThreatLevel * 255.0f;
			NDebugOverlay::Box( vecPos, Vector( -flHalfSize, -flHalfSize, -flHalfSize ), Vector( flHalfSize, flHalfSize, flHalfSize ),
								r, r, r, 128, 25.0f );
			NDebugOverlay::Text( vecPos, UTIL_VarArgs( "%d", (int) (pTile->m_flThreatLevel * 10) ), false, 25.0f );
		}
	}
#endif
}

void CASW_Threat_Map::Update()
{
#ifdef GAME_DLL
	VPROF( "CASW_Threat_Map::Update" );
	if ( asw_threat_map_debug.GetBool() )
	{
		CASW_Player* pPlayer = dynamic_cast<CASW_Player*>( UTIL_GetListenServerHost() );
		if ( pPlayer && pPlayer->GetMarine() )
		{
			CASW_Marine* pMarine = pPlayer->GetMarine();
			CASW_Threat_Tile* pTile = GetThreatTile( pMarine->GetAbsOrigin() );
			if ( pTile )
			{
				engine->Con_NPrintf( 5, "Threat: %f", pTile->m_flThreatLevel );
			}
		}
	}
	if ( asw_threat_map_decay.GetBool() )		// NOTE: This code makes the client version of the threat map not match the server's
	{
		CASW_Game_Resource *pGameResource = ASWGameResource();
		if ( !pGameResource || !missionchooser || !missionchooser->RandomMissions())
			return;

		for ( int x = 0 ; x < m_iTilesWide ; x++ )
		{
			for ( int y = 0 ; y < m_iTilesTall ; y++ )
			{
				CASW_Threat_Tile* pTile = GetThreatTile( x, y );
				if ( !pTile )
					continue;

				IASW_Room_Details* pTileRoom = missionchooser->RandomMissions()->GetRoomDetails( pTile->m_vecCenter );
				if ( !pTileRoom )
					continue;

				bool bMarineInRoom = false;
				for ( int i=0;i<pGameResource->GetMaxMarineResources();i++ )
				{
					CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
					if ( !pMR || !pMR->GetMarineEntity() || pMR->GetMarineEntity()->GetHealth() <= 0 )
						continue;

					IASW_Room_Details* pMarineRoom = missionchooser->RandomMissions()->GetRoomDetails( pMR->GetMarineEntity()->GetAbsOrigin() );
					if ( !pMarineRoom )
						continue;

					if ( pMarineRoom == pTileRoom )
					{
						bMarineInRoom = true;
						break;
					}
				}

				if ( bMarineInRoom )
				{
					//float flOldThreat = pTile->m_flThreatLevel;
					pTile->m_flThreatLevel = MAX( 0, pTile->m_flThreatLevel - asw_threat_map_decay_rate.GetFloat() * gpGlobals->frametime );
					//Msg( "Decayed threat from %f to %f\n", flOldThreat, pTile->m_flThreatLevel );
				}
			}
		}
	}
#endif
}

float CASW_Threat_Map::GetThreatLevelAt( const Vector& pos )
{
	if ( !m_bValidThreatMap )
		return 0.0f;

	CASW_Threat_Tile *pTile = GetThreatTile( pos );
	if ( !pTile )
		return 0.0f;

	return pTile->m_flThreatLevel;
}


#ifdef CLIENT_DLL
ThreatMapPanel::ThreatMapPanel( Panel *parent, const char *name ) : Panel(parent, name)
{
	if ( ASWGameRules() && ASWGameRules()->GetGameState() == ASW_GS_INGAME )
	{
		m_pThreatMap = new CASW_Threat_Map;
		m_pThreatMap->InitThreatMap();
	}
	else
	{
		m_pThreatMap = NULL;
	}
}

void ThreatMapPanel::Paint()
{
	if ( !m_pThreatMap )
		return;

	C_ASW_Marine* pMarine = C_ASW_Marine::GetLocalMarine();
	if ( !pMarine )
		return;

	CASWHudMinimap* pMiniMap = GET_HUDELEMENT( CASWHudObjective )->GetMinimap();
	if ( !pMiniMap )
		return;

	for ( int x = 0 ; x < m_pThreatMap->m_iTilesWide ; x++ )
	{
		for ( int y = 0 ; y < m_pThreatMap->m_iTilesTall ; y++ )
		{
			CASW_Threat_Tile* pTile = m_pThreatMap->GetThreatTile( x, y );
			if ( !pTile )
				continue;

			Vector2D mins = pMiniMap->WorldPosToPanel( pTile->m_vecMins );
			Vector2D maxs = pMiniMap->WorldPosToPanel( pTile->m_vecMaxs );

			int r = 50 + pTile->m_flThreatLevel * 200.0f;
			vgui::surface()->DrawSetColor( r, r, r, 192 );
			vgui::surface()->DrawFilledRect( mins.x, maxs.y, maxs.x, mins.y );
		}
	}
}
#endif
