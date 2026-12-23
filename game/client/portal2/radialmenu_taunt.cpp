//===== Copyright © Valve Corporation, All rights reserved. ======//
//
//  Radial, context-sensitive menu for co-op communication
//
//================================================================//

#include "cbase.h"

#include "radialmenu_taunt.h"

#include "portal_mp_gamerules.h"
#include "portal_shareddefs.h"
#include "c_keyvalue_saver.h"
#include "c_portal_player.h"
#include "vgui/isurface.h"
#include "tier1/fmtstr.h"
#include "hud_taunt_earned.h"

#include "matchmaking/imatchframework.h"
#include "matchmaking/mm_helpers.h"
#include "matchmaking/portal2/imatchext_portal2.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//--------------------------------------------------------------------------------------------------------
static char s_radialMenuTauntName[ MAX_SPLITSCREEN_PLAYERS ][ 64 ];
static bool s_mouseMenuTauntKeyHeld[ MAX_SPLITSCREEN_PLAYERS ];


ConVar mp_taunt_item( "mp_taunt_item", "", FCVAR_DEVELOPMENTONLY | FCVAR_REPLICATED, "Temporary for testing what will happen when a taunt item is in inventory." );


PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheRadialMenuTaunt )
	PRECACHE( MATERIAL, "vgui/hud/commands/empty" )
	PRECACHE( MATERIAL, "vgui/hud/commands/stick" )
	PRECACHE( MATERIAL, "vgui/hud/commands/cancel" )
PRECACHE_REGISTER_END()


char g_szPositions[ 8 ][ 16 ] = { "North", "South", "West", "East", "NorthWest", "NorthEast", "SouthWest", "SouthEast" };
static char const * TauntPositionByValue( int nValue )
{
	if ( nValue >= 0 && nValue < 8 )
		return g_szPositions[nValue];
	else
		return "none";
}
static int TauntPositionByString( char const *szString )
{
	for ( int k = 0; k < 8; ++ k )
	{
		if ( !Q_stricmp( g_szPositions[k], szString ) )
			return k;
	}
	return 8; // "none"
}
#define TAUNT_VERSION_LATEST 1


ClientMenuManagerTaunt TheClientMenuManagerTaunt[ MAX_SPLITSCREEN_PLAYERS ];

ClientMenuManagerTaunt &GetClientMenuManagerTaunt( int nSlot /*= -1*/ )
{
	if ( nSlot == -1 )
	{
		ASSERT_LOCAL_PLAYER_RESOLVABLE();
		nSlot = GET_ACTIVE_SPLITSCREEN_SLOT();
	}
	return TheClientMenuManagerTaunt[ nSlot ];
}

void ClientMenuManagerTaunt::ClearTauntStatusData( void )
{
	if ( vgui::surface() )
	{
		for ( int i = 0; i < m_TauntData.Count(); i++ )
		{
			TauntStatusData *pTauntStatusData = &(m_TauntData[ i ]);
			if ( pTauntStatusData->nTextureID != -1 )
			{
				vgui::surface()->DestroyTextureID( pTauntStatusData->nTextureID );
				pTauntStatusData->nTextureID = -1;
			}
			if ( pTauntStatusData->nTextureID2 != -1 )
			{
				vgui::surface()->DestroyTextureID( pTauntStatusData->nTextureID2 );
				pTauntStatusData->nTextureID2 = -1;
			}
		}
	}

	m_TauntData.RemoveAll();
}

KeyValues *ClientMenuManagerTaunt::FindMenu( const char *menuName )
{
	UpdateDefaultTaunts();

	return m_customMenuKeys->FindKey( menuName );
}

void ClientMenuManagerTaunt::Flush( void )
{
	Reset();
	AddMenuFile( "scripts/RadialMenuTaunt.txt" );

	ClearTauntStatusData();

	KeyValues *pKVData;
	for ( pKVData = m_menuKeys->GetFirstTrueSubKey(); pKVData; pKVData = pKVData->GetNextTrueSubKey() )
	{
		int nNew = m_TauntData.AddToTail();
		TauntStatusData *pNew = &(m_TauntData[ nNew ]);
		V_strncpy( pNew->szName, pKVData->GetName(), sizeof( pNew->szName ) );
		V_strncpy( pNew->szCommand, pKVData->GetString( "command" ), sizeof( pNew->szCommand ) );
		V_strncpy( pNew->szIcon, pKVData->GetString( "icon" ), sizeof( pNew->szIcon ) );
		V_strncpy( pNew->szIcon2, pKVData->GetString( "icon2" ), sizeof( pNew->szIcon2 ) );
		pNew->bTeamTaunt = pKVData->GetBool( "team", false );

		pNew->nTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( pNew->nTextureID, VarArgs( "vgui/%s", pNew->szIcon ), true, false );

		if ( pNew->szIcon2[0] )
		{
			pNew->nTextureID2 = vgui::surface()->CreateNewTextureID();
			vgui::surface()->DrawSetTextureFile( pNew->nTextureID2, VarArgs( "vgui/%s", pNew->szIcon2 ), true, false );
		}
		else
		{
			pNew->nTextureID2 = -1;
		}

		int nPos = pKVData->GetInt( "pos", -1 );
		V_strncpy( pNew->szPosition, ( ( nPos < 0 || nPos >= 8 ) ? ( "none" ) : ( g_szPositions[ nPos ] ) ), sizeof( pNew->szPosition ) );

		pNew->bOwned = ( nNew == 0 ); // The first one is always available
		pNew->bUsed = false;
	}
}

void ClientMenuManagerTaunt::KeyValueProcessor( IPlayerLocal *pPlayer )
{
#if !defined( NO_STEAM )
	if ( !pPlayer )
		return;

	TitleDataFieldsDescription_t const *fields = g_pMatchFramework->GetMatchTitle()->DescribeTitleDataStorage();
	TitleDataFieldsDescription_t const *fdKey = NULL;

	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);
		char const *szTauntName = pTauntData->szName;

		// Read taunt information
		TitleDataFieldsDescription_t const *fdKeyOwnMarker = TitleDataFieldsDescriptionFindByString( fields, CFmtStr( "MP.taunt.own.%s", szTauntName ) );
		if ( fdKeyOwnMarker && TitleDataFieldsDescriptionGetBit( fdKeyOwnMarker, pPlayer ) )
		{
			DevMsg( "TAUNT owned: %s\n", szTauntName );
			pTauntData->bOwned = true;
		}
		else
		{
			pTauntData->bOwned = false;
		}

		if ( ( ( fdKey = TitleDataFieldsDescriptionFindByString( fields, CFmtStr( "MP.taunt.use.%s", szTauntName ) ) ) != NULL ) &&
			TitleDataFieldsDescriptionGetBit( fdKey, pPlayer ) )
		{
			DevMsg( "TAUNT used: %s\n", szTauntName );
			pTauntData->bUsed = true;
		}
		else
		{
			pTauntData->bUsed = false;
		}
	}

	SetTauntMenuStale();
	m_bLoadedSaveData = true;
#endif
}

bool ClientMenuManagerTaunt::IsTauntTeam( const char *pchTaunt )
{
	TauntStatusData *pTauntData = GetTauntDataByName( pchTaunt );
	if ( pTauntData )
	{
		return pTauntData->bTeamTaunt;
	}

	return false;
}

void ClientMenuManagerTaunt::SetTauntOwned( const char *pchTaunt, bool bAwardSilently /*=false*/ )
{
	TauntStatusData *pTauntData = GetTauntDataByName( pchTaunt );
	if ( !pTauntData )
		return;

	// current hack to force players to perform the taunt when they first earn it
	// don't force if it's the small wave at the start of the game
	if ( V_strcmp( pTauntData->szName, "smallWave" ) != 0 && !bAwardSilently )
	{
		CHUDTauntEarned *pTauntEarned = GET_HUDELEMENT( CHUDTauntEarned );
		if ( pTauntEarned )
		{
			pTauntEarned->OnTauntUnlocked( pTauntData );
		}

		engine->ClientCmd( VarArgs( "taunt_auto %s", pTauntData->szName ) );
	}

	if ( pTauntData->bOwned )
		return;

	SetTauntMenuStale();
	pTauntData->bOwned = true;
	UpdateStorageChange( pTauntData, UPDATE_STORAGE_OWNED );
}

CEG_NOINLINE void ClientMenuManagerTaunt::SetTauntUsed( const char *pchTaunt )
{
	TauntStatusData *pTauntData = GetTauntDataByName( pchTaunt );
	if ( !pTauntData || pTauntData->bUsed )
		return;

	SetTauntMenuStale();
	pTauntData->bUsed = true;

	CEG_PROTECT_MEMBER_FUNCTION( ClientMenuManagerTaunt_SetTauntUsed );

	UpdateStorageChange( pTauntData, UPDATE_STORAGE_USED );
}

void ClientMenuManagerTaunt::SetTauntPosition( const char *pchTaunt, const char *pchPosition )
{
	TauntStatusData *pTauntData = GetTauntDataByName( pchTaunt );
	if ( !pTauntData )
		return;

	bool bMoveToEmpty = ( V_strcmp( pchPosition, "empty" ) == 0 );
	if ( V_strcmp( pTauntData->szPosition, pchPosition ) == 0 || ( bMoveToEmpty && V_strcmp( pTauntData->szPosition, "none" ) != 0 ) )
		return;

	if ( bMoveToEmpty )
	{
		int nPos;
		for ( nPos = 0; nPos < 8; nPos++ )
		{
			bool bNotTaken = true;
			for ( int j = 0; j < m_TauntData.Count(); ++j )
			{
				if ( V_strcmp( m_TauntData[ j ].szPosition, g_szPositions[ nPos ] ) == 0 )
				{
					bNotTaken = false;
					break;
				}
			}

			if ( bNotTaken )
			{
				break;
			}
		}

		if ( nPos >= 8 )
		{
			// Pick a random spot
			pchPosition = "none";
		}
		else
		{
			pchPosition = g_szPositions[ nPos ];
		}
	}
	else
	{
		for ( int j = 0; j < m_TauntData.Count(); ++j )
		{
			if ( V_strcmp( m_TauntData[ j ].szPosition, pchPosition ) == 0 )
			{
				V_strncpy( m_TauntData[ j ].szPosition, "none", sizeof( m_TauntData[ j ].szPosition ) );
				break;
			}
		}
	}

	V_strncpy( pTauntData->szPosition, pchPosition, sizeof( pTauntData->szPosition ) );
	
	SetTauntMenuStale();
}

void ClientMenuManagerTaunt::SetTauntLocked( const char *pchTaunt )
{
	TauntStatusData *pTauntData = GetTauntDataByName( pchTaunt );
	if ( !pTauntData || !pTauntData->bOwned )
		return;

	pTauntData->bOwned = false;
	pTauntData->bUsed = false;

	UpdateStorageChange( pTauntData, UPDATE_STORAGE_OWNED | UPDATE_STORAGE_USED );
}

void ClientMenuManagerTaunt::SetAllTauntsLocked()
{
	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);
		if ( pTauntData->bOwned )
		{
			pTauntData->bOwned = ( i == 0 ); // The first one is always available
			pTauntData->bUsed = false;

			UpdateStorageChange( pTauntData, UPDATE_STORAGE_OWNED | UPDATE_STORAGE_USED );
		}
	}
}

void ClientMenuManagerTaunt::UpdateStorageChange( TauntStatusData *pTauntData, uint32 uiUpdateFlags )
{
#if !defined( NO_STEAM )
	if ( !pTauntData )
		return;

	IPlayerLocal *pPlayer = g_pMatchFramework->GetMatchSystem()->GetPlayerManager()->GetLocalPlayer( XBX_GetActiveUserId() );
	if ( !pPlayer )
	{
		return;
	}

	TitleDataFieldsDescription_t const *fields = g_pMatchFramework->GetMatchTitle()->DescribeTitleDataStorage();

	if ( ( uiUpdateFlags & UPDATE_STORAGE_OWNED ) )
	{
		CFmtStr tdKey( "MP.taunt.own.%s", pTauntData->szName );
		if ( TitleDataFieldsDescription_t const *fdKey = TitleDataFieldsDescriptionFindByString( fields, tdKey ) )
		{
			TitleDataFieldsDescriptionSetBit( fdKey, pPlayer, pTauntData->bOwned );
		}
		else
		{
			Warning( "ClientMenuManagerTaunt::UpdateStorageChange failed to save %s [owned]\n", tdKey.Access() );
		}
	}
	if ( ( uiUpdateFlags & UPDATE_STORAGE_USED ) )
	{
		CFmtStr tdKey( "MP.taunt.use.%s", pTauntData->szName );
		if ( TitleDataFieldsDescription_t const *fdKey = TitleDataFieldsDescriptionFindByString( fields, tdKey ) )
		{
			TitleDataFieldsDescriptionSetBit( fdKey, pPlayer, pTauntData->bUsed );
		}
		else
		{
			Warning( "ClientMenuManagerTaunt::UpdateStorageChange failed to save %s [used]\n", tdKey.Access() );
		}
	}
#endif
}

int ClientMenuManagerTaunt::GetNumTauntsOwned( void )
{
	int nNumTauntsOwned = 0;

	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);
		if ( pTauntData->bOwned )
		{
			nNumTauntsOwned++;
		}
	}

	return nNumTauntsOwned;
}

int ClientMenuManagerTaunt::GetNumTauntsUnused( void )
{
	int nNumTauntsUnused = 0;

	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);
		if ( pTauntData->bOwned && !pTauntData->bUsed )
		{
			nNumTauntsUnused++;
		}
	}

	return nNumTauntsUnused;
}

const TauntStatusData* ClientMenuManagerTaunt::GetUnusedTaunt( int nIndex )
{
	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);
		if ( pTauntData->bOwned && !pTauntData->bUsed )
		{
			if ( nIndex == 0 )
			{
				return pTauntData;
			}

			nIndex--;
		}
	}

	return NULL;
}

void ClientMenuManagerTaunt::ClearCustomMenuKeys( void )
{
	if ( m_customMenuKeys )
	{
		m_customMenuKeys->deleteThis();
	}
	m_customMenuKeys = new KeyValues( "ClientMenu" );

	m_nNumCustomKeys = 0;
}

void ClientMenuManagerTaunt::AddCustomMenuKey( KeyValues *pKeys )
{
	KeyValues *pDefaultKey = m_customMenuKeys->FindKey( "Default", true );
	pDefaultKey->AddSubKey( pKeys );

	m_nNumCustomKeys++;
}

KeyValues * ClientMenuManagerTaunt::GetAllTauntKeys( void )
{
	return m_menuKeys;
}

void ClientMenuManagerTaunt::UpdateDefaultTaunts( void )
{
	if ( m_bOldControllerMode != input->ControllerModeActive() || mp_taunt_item.GetString()[ 0 ] != '\0' )
	{
		SetTauntMenuStale();
		m_bOldControllerMode = input->ControllerModeActive();
	}

	if ( !m_bMenuStale )
		return;

	if ( !m_bLoadedSaveData )
	{
		m_bLoadedSaveData = true;

		// The rest start out unavailable
		for ( int i = 0; i < m_TauntData.Count(); ++i )
		{
			TauntStatusData *pTauntData = &(m_TauntData[ i ]);
			pTauntData->bOwned = ( i == 0 ); // The first one is always available
			pTauntData->bUsed = false;

			UpdateStorageChange( pTauntData, UPDATE_STORAGE_OWNED | UPDATE_STORAGE_USED );
		}
	}
	else if ( m_TauntData.Count() > 0 )
	{
		// Has saved data... makes sure the first one is always available
		TauntStatusData *pTauntData = &(m_TauntData[ 0 ]);
		if ( !pTauntData->bOwned )
		{
			pTauntData->bOwned = true;
			UpdateStorageChange( pTauntData, UPDATE_STORAGE_OWNED );
		}
	}

	ClearCustomMenuKeys();

	bool bPositionsFilled[ 8 ];
	memset( bPositionsFilled, 0, sizeof( bPositionsFilled ) );

	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		TauntStatusData *pTauntData = &(m_TauntData[ i ]);

		// HACK HACK: We can probably do this in a better way after shipping when we can update the PS3's taunt resource file
		bool bItemTaunt = false;

#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
		CEconItemView *pItem = NULL;
#endif

		if ( V_strcmp( pTauntData->szCommand, "taunt trickfire" ) == 0 )
		{
			// We can replace the trick fire slot with the item
			ASSERT_LOCAL_PLAYER_RESOLVABLE();

			C_Portal_Player *pLocalPlayer = C_Portal_Player::GetLocalPlayer();
			if ( pLocalPlayer )
			{
#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
				pItem = pLocalPlayer->GetItemInLoadoutSlot( LOADOUT_POSITION_GESTURE );
				if ( pItem && pItem->IsValid() )
				{
					bItemTaunt = true;
				}
#endif
			}

			// HACK HACK!! ONLY USING THIS UNTIL I CAN GET A VALID GESTURE ITEM
			if ( mp_taunt_item.GetString() && mp_taunt_item.GetString()[ 0 ] != '\0' )
			{
				bItemTaunt = true;
			}
		}

		if ( ( V_strcmp( pTauntData->szPosition, "none" ) != 0 && pTauntData->bOwned ) || bItemTaunt )
		{
			KeyValues *pNewTaunt = NULL;
			pNewTaunt = new KeyValues( pTauntData->szPosition );

			const char *pchCommand = pTauntData->szCommand;
			const char *pchIcon = pTauntData->szIcon;
			const char *pchIcon2 = pTauntData->szIcon2;

			if ( bItemTaunt )
			{
				pchCommand = "taunt item";

#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
				if ( pItem )
				{
					// If we're playing crossplay, these don't work. Use an icon that exposes that.
					if ( ClientIsCrossplayingWithConsole() )
					{
						pchIcon = "hud/commands/gesture_nocrossplay";
						pchIcon2 = "hud/commands/gesture_nocrossplay";
					}
					else
					{
						pchIcon = pItem->GetStaticData()->GetMaterialOverride( TEAM_BLUE );
						pchIcon2 = pItem->GetStaticData()->GetMaterialOverride( TEAM_RED );
					}
				}
				else
#endif
				{
					pchIcon = "hud/commands/gesture_thumbsup_blue";
					pchIcon2 = "hud/commands/gesture_thumbsup_orange";
				}
			}
			
			pNewTaunt->SetString( "command", pchCommand );
			pNewTaunt->SetString( "icon", pchIcon );
			pNewTaunt->SetString( "icon2", pchIcon2 );
			pNewTaunt->SetBool( "new", !pTauntData->bUsed );

			AddCustomMenuKey( pNewTaunt );

			for ( int nPosition = 0; nPosition < 8; nPosition++ )
			{
				if ( bPositionsFilled[ nPosition ] )
					continue;

				if ( V_strcmp( g_szPositions[ nPosition ], pTauntData->szPosition ) == 0 )
				{
					bPositionsFilled[ nPosition ] = true;
					break;
				}
			}
		}
	}

	for ( int nPosition = 0; nPosition < 8; nPosition++ )
	{
		if ( bPositionsFilled[ nPosition ] )
			continue;

		KeyValues *pNewTaunt = new KeyValues( g_szPositions[ nPosition ] );
		pNewTaunt->SetString( "command", "" );
		pNewTaunt->SetString( "icon", "hud/commands/empty" );
		pNewTaunt->SetBool( "new", false );
		AddCustomMenuKey( pNewTaunt );
	}

	// Add a cancel option
	KeyValues *pNewTaunt = new KeyValues( "Center" );
	pNewTaunt->SetString( "command", "done" );

	if ( input->ControllerModeActive() )
	{
		pNewTaunt->SetString( "icon", "hud/commands/stick" );
	}
	else
	{
		pNewTaunt->SetString( "icon", "hud/commands/cancel" );
	}

	pNewTaunt->SetBool( "new", false );
	AddCustomMenuKey( pNewTaunt );

	m_bMenuStale = false;
}

TauntStatusData *ClientMenuManagerTaunt::GetTauntDataByName( const char *pchTaunt )
{
	for ( int i = 0; i < m_TauntData.Count(); ++i )
	{
		if ( V_strcmp( m_TauntData[ i ].szName, pchTaunt ) == 0 )
		{
			return &(m_TauntData[ i ]);
		}
	}

	return NULL;
}
