#include "cbase.h"
#include "asw_npc_data.h"
#include "asw_util_shared.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CASW_NPC_Data *g_pASWNPCData = NULL;

static bool NPCDataStringLessFunc( const CUtlString &lhs, const CUtlString &rhs )
{
	return Q_stricmp( lhs.String(), rhs.String() ) < 0;
}

CASW_NPC_Data* ASWNPCData()
{
	if ( !g_pASWNPCData )
	{
		g_pASWNPCData = new CASW_NPC_Data();
		g_pASWNPCData->AddEnums();
		g_pASWNPCData->LoadTierTables();
	}
	return g_pASWNPCData;
}


CASW_NPC_Data::CASW_NPC_Data() :
	m_TierTables( NPCDataStringLessFunc ),
	m_Enums( NPCDataStringLessFunc )
{
	m_pTierTableKeys = NULL;
}

CASW_NPC_Data::~CASW_NPC_Data()
{
	m_Enums.Purge();
	for ( int i = m_TierTables.FirstInorder(); i != m_TierTables.InvalidIndex(); i = m_TierTables.NextInorder( i ) )
	{
		delete m_TierTables.Element( i );
	}
	m_TierTables.Purge();
	if ( m_pTierTableKeys )
	{
		m_pTierTableKeys->deleteThis();
		m_pTierTableKeys = NULL;
	}
}

CASW_NPC_Tier_Table* CASW_NPC_Data::GetTierTable( const char *szNPCClass )
{
	int index = m_TierTables.Find( szNPCClass );
	if ( index != m_TierTables.InvalidIndex() )
	{
		return m_TierTables[ index ];
	}
	return NULL;
}

#define NPCData_Register_Enum_( enumVal, enumName )		RegisterEnum( enumName, (int)enumVal )
#define NPCData_Register_Enum( enumVal )				NPCData_Register_Enum_( enumVal, #enumVal )

void CASW_NPC_Data::AddEnums()
{
	m_Enums.Purge();

	// Blood Color.
	NPCData_Register_Enum( DONT_BLEED );
	NPCData_Register_Enum( BLOOD_COLOR_RED );
	NPCData_Register_Enum( BLOOD_COLOR_YELLOW );
	NPCData_Register_Enum( BLOOD_COLOR_GREEN );
	NPCData_Register_Enum( BLOOD_COLOR_BLOB );
	NPCData_Register_Enum( BLOOD_COLOR_BLOB_FROZEN );
	NPCData_Register_Enum( BLOOD_COLOR_BRIGHTGREEN );

#ifdef GAME_DLL
	// Hull Type.
	NPCData_Register_Enum( HULL_HUMAN );
	NPCData_Register_Enum( HULL_SMALL_CENTERED );
	NPCData_Register_Enum( HULL_WIDE_HUMAN );
	NPCData_Register_Enum( HULL_TINY );
	NPCData_Register_Enum( HULL_WIDE_SHORT );
	NPCData_Register_Enum( HULL_MEDIUM );
	NPCData_Register_Enum( HULL_TINY_CENTERED );
	NPCData_Register_Enum( HULL_LARGE );
	NPCData_Register_Enum( HULL_LARGE_CENTERED );
	NPCData_Register_Enum( HULL_MEDIUM_TALL );
	NPCData_Register_Enum( HULL_TINY_FLUID );
	NPCData_Register_Enum( HULL_MEDIUMBIG );

	// Capabilities.
	NPCData_Register_Enum( bits_CAP_MOVE_GROUND );
	NPCData_Register_Enum( bits_CAP_MOVE_JUMP );
	NPCData_Register_Enum( bits_CAP_MOVE_FLY );
	NPCData_Register_Enum( bits_CAP_MOVE_CLIMB );
	NPCData_Register_Enum( bits_CAP_MOVE_CRAWL );
	NPCData_Register_Enum( bits_CAP_MOVE_SWIM );
	NPCData_Register_Enum( bits_CAP_MOVE_SHOOT );
	NPCData_Register_Enum( bits_CAP_SKIP_NAV_GROUND_CHECK );
	NPCData_Register_Enum( bits_CAP_USE );
	NPCData_Register_Enum( bits_CAP_NO_LOCAL_NAV_CRAWL );
	NPCData_Register_Enum( bits_CAP_AUTO_DOORS );
	NPCData_Register_Enum( bits_CAP_OPEN_DOORS );
	NPCData_Register_Enum( bits_CAP_TURN_HEAD );
	NPCData_Register_Enum( bits_CAP_WEAPON_RANGE_ATTACK1 );
	NPCData_Register_Enum( bits_CAP_WEAPON_RANGE_ATTACK2 );
	NPCData_Register_Enum( bits_CAP_WEAPON_MELEE_ATTACK1 );
	NPCData_Register_Enum( bits_CAP_WEAPON_MELEE_ATTACK2 );
	NPCData_Register_Enum( bits_CAP_INNATE_RANGE_ATTACK1 );
	NPCData_Register_Enum( bits_CAP_INNATE_RANGE_ATTACK2 );
	NPCData_Register_Enum( bits_CAP_INNATE_MELEE_ATTACK1 );
	NPCData_Register_Enum( bits_CAP_INNATE_MELEE_ATTACK2 );
	NPCData_Register_Enum( bits_CAP_USE_WEAPONS );
	NPCData_Register_Enum( bits_CAP_ANIMATEDFACE );
	NPCData_Register_Enum( bits_CAP_USE_SHOT_REGULATOR );
	NPCData_Register_Enum( bits_CAP_FRIENDLY_DMG_IMMUNE );
	NPCData_Register_Enum( bits_CAP_SQUAD );
	NPCData_Register_Enum( bits_CAP_DUCK );
	NPCData_Register_Enum( bits_CAP_NO_HIT_PLAYER );
	NPCData_Register_Enum( bits_CAP_AIM_GUN );
	NPCData_Register_Enum( bits_CAP_NO_HIT_SQUADMATES );
	NPCData_Register_Enum( bits_CAP_SIMPLE_RADIUS_DAMAGE );
	// Common predefined capability groups...
	NPCData_Register_Enum( bits_CAP_DOORS_GROUP );
	NPCData_Register_Enum( bits_CAP_RANGE_ATTACK_GROUP );
	NPCData_Register_Enum( bits_CAP_MELEE_ATTACK_GROUP );
	NPCData_Register_Enum( bits_CAP_MOVE_GROUP );
#endif

	// Collision rules.
	NPCData_Register_Enum( COLLISION_GROUP_NPC );
	NPCData_Register_Enum( HL2COLLISION_GROUP_HOUNDEYE );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_MARINE_POSITION_PREDICTION );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_SHOTGUN_PELLET );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_EGG );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_BLOCK_ALIENS );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_BIG_ALIEN );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_BUZZER );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_BODY_SNATCHER );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_GRENADES );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_NPC_GRENADES );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_BLOB_TINY );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_IGNORE_NPCS );
	NPCData_Register_Enum( ASW_COLLISION_GROUP_PASSABLE );
	NPCData_Register_Enum( HL2COLLISION_GROUP_COMBINE_BALL_NPC );
	NPCData_Register_Enum( HL2COLLISION_GROUP_ANTLION );
	NPCData_Register_Enum( HL2COLLISION_GROUP_HEADCRAB ); 
	NPCData_Register_Enum( TARGET_SLOT_MELEE );
	NPCData_Register_Enum( TARGET_SLOT_RANGED );
	NPCData_Register_Enum( TARGET_SLOT_NONE );
}

void CASW_NPC_Data::RegisterEnum( const char *szEnumName, int iValue )
{
	// add string and int to the enum register
	m_Enums.Insert( szEnumName, iValue );
}

int CASW_NPC_Data::GetEnumValue( const char *szEnumName )
{
	int index = m_Enums.Find( szEnumName );
	if ( index != m_Enums.InvalidIndex() )
	{
		return m_Enums[ index ];
	}
	return 0;
}

void CASW_NPC_Data::LoadTierTables()
{
	if ( m_pTierTableKeys )
	{
		m_pTierTableKeys->deleteThis();
	}
	m_pTierTableKeys = new KeyValues( "TierTable" );
	m_pTierTableKeys->LoadFromFile( g_pFullFileSystem, "resource/swarm/npc_tier_tables.txt", "GAME" );

	// Clear dictionary
	for ( int i = m_TierTables.FirstInorder(); i != m_TierTables.InvalidIndex(); i = m_TierTables.NextInorder( i ) )
	{
		delete m_TierTables.Element( i );
	}
	m_TierTables.Purge();

	for ( KeyValues *pKey = m_pTierTableKeys->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		if ( !Q_stricmp( pKey->GetName(), "TABLE" ) )
		{
			CASW_NPC_Tier_Table *pTable = new CASW_NPC_Tier_Table();
			pTable->LoadFromKeyValues( pKey );
			m_TierTables.Insert( pTable->GetAlienClass(), pTable );
		}
	}
}


// ==================================================================================================

CASW_NPC_Tier::CASW_NPC_Tier()
{
	m_iTier = 0;
	m_iLevel = 1;	
	m_CollisionGroup = COLLISION_GROUP_NPC;
	m_pszModelName = NULL;
	m_flScale = 1.0f;
	m_iBodygroup = 0;
	m_iBodypart = 0;
	m_iSkin = 0;
	m_Color = Color( 255, 255, 255, 255 );
	m_iBloodColor = BLOOD_COLOR_GREEN;
	m_iHealth = 10;
	m_flWalkSpeed = 200.0f;
	m_flRunSpeed = 200.0f;
	m_iXP = 10;
	m_iSpawnPoints = 1;
	m_nTargetSlotType = TARGET_SLOT_MELEE;
#ifdef GAME_DLL
	m_iCapabilities = 0;
	m_Hull = HULL_HUMAN;
#endif
	m_pszPainSound = NULL;
	m_pszPainSoundCrit = NULL;
	m_pszDeathSound = NULL;
	m_pszDeathSoundCrit = NULL;
}

CASW_NPC_Tier::~CASW_NPC_Tier()
{
	delete m_pszModelName;
#ifdef GAME_DLL
	// TODO: Fix cleanup>
	//g_pScriptVM->ReleaseValue( m_ScriptTable );
#endif	// #ifdef GAME_DLL
}

void CASW_NPC_Tier::LoadFromKeyValues( KeyValues *pKeys )
{
	m_pRawKeys = pKeys;

	m_iTier = pKeys->GetInt( "Tier" );
	m_iLevel = pKeys->GetInt( "Level" );	
	m_pszModelName = ASW_AllocString( pKeys->GetString( "Model" ) );
	m_flScale = pKeys->GetFloat( "Scale" );
	m_iBodygroup = pKeys->GetInt( "Bodygroup" );
	m_iBodypart = pKeys->GetInt( "Bodypart" );
	m_iSkin = pKeys->GetInt( "Skin" );
	m_Color = pKeys->GetColor( "Color" );
	m_iHealth = pKeys->GetInt( "Health" );
	m_flWalkSpeed = pKeys->GetFloat( "WalkSpeed" );
	m_flRunSpeed = pKeys->GetFloat( "RunSpeed" );
	m_iXP = pKeys->GetInt( "XP" );
	m_iSpawnPoints = pKeys->GetInt( "SpawnPoints" );
	m_nTargetSlotType = (TargetSlot_t) ASWNPCData()->GetEnumValue( pKeys->GetString( "TargetSlotType", "TARGET_SLOT_NONE" ) );
	m_iBloodColor = ASWNPCData()->GetEnumValue( pKeys->GetString( "BloodColor", "BLOOD_COLOR_GREEN" ) );	
	m_CollisionGroup = (Collision_Group_t) ASWNPCData()->GetEnumValue( pKeys->GetString( "Collision", "COLLISION_GROUP_NPC" ) );
	m_pszPainSound = ASW_AllocString( pKeys->GetString( "PainSound" ) );
	m_pszPainSoundCrit = ASW_AllocString( pKeys->GetString( "PainSoundCrit" ) );
	m_pszDeathSound = ASW_AllocString( pKeys->GetString( "DeathSound" ) );
	m_pszDeathSoundCrit = ASW_AllocString( pKeys->GetString( "DeathSoundCrit" ) );
#ifdef GAME_DLL
	m_Hull = (Hull_t) ASWNPCData()->GetEnumValue( pKeys->GetString( "Hull", "HULL_LARGE" ) );
	const char *pszCapString = pKeys->GetString( "Capabilities" );
	if ( pszCapString )
	{
		CUtlVector<char*, CUtlMemory<char*> > split;
		static const char* seperators[]={ "|", " " };
		Q_SplitString2( pszCapString, seperators, NELEMS( seperators ), split );
		
		m_iCapabilities = 0;
		for ( int i = 0; i < split.Count(); i++ )
		{
			const char *pszString = split[i];
			int iCap = ASWNPCData()->GetEnumValue( pszString );
			m_iCapabilities |= iCap;
			if ( !Q_stricmp( m_pszModelName, "models/aliens/antlion_guard/antlion_guard.mdl" ) )
			{
				Msg( "Antlion Guard - string = %s cap = %d m_caps = %d\n", pszString, iCap, m_iCapabilities );
			}
		}
	}

	g_pScriptVM->CreateTable( m_ScriptTable );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Tier", m_iTier );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Level", m_iLevel );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Model", m_pszModelName );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Scale", m_flScale );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Bodygroup", m_iBodygroup );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Bodypart", m_iBodypart );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Skin", m_iSkin );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Color", pKeys->GetString( "Color" ) );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Health", m_iHealth );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "WalkSpeed", m_flWalkSpeed );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "RunSpeed", m_flRunSpeed );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "XP", m_iXP );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "SpawnPoints", m_iSpawnPoints );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "TargetSlotType", m_nTargetSlotType );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "BloodColor", m_iBloodColor );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Collision", m_CollisionGroup );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Hull", m_Hull );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "Capabilities", m_iCapabilities );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "PainSound", m_pszPainSound );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "PainSoundCrit", m_pszPainSoundCrit );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "DeathSound", m_pszDeathSound );
	g_pScriptVM->SetValue( m_ScriptTable.m_hScript, "DeathSoundCrit", m_pszDeathSoundCrit );

#endif
}

// =======================================================================

CASW_NPC_Tier_Table::CASW_NPC_Tier_Table()
{
	m_szAlienClass = NULL;
}

CASW_NPC_Tier_Table::~CASW_NPC_Tier_Table()
{
	m_Tiers.PurgeAndDeleteElements();
	delete m_szAlienClass;
}

CASW_NPC_Tier *CASW_NPC_Tier_Table::GetTier( int i )
{
	if ( i < 0 || i > m_Tiers.Count() )
		return NULL;

	return m_Tiers[ i ];
}

//---------------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------------
float CASW_NPC_Tier_Table::GetLevelPercent( float flMin, float flMax, float flLevel )
{
	float flDelta = ( flMax - flMin ) + 1;
	flDelta = flDelta * 1.8;
	float flOODelta = 1.0 / flDelta;
	return ( 100.0 * ( 1.0 - ( ( flLevel - flMin ) * flOODelta ) ) );
}

ConVar asw_mixed_tiers( "asw_mixed_tiers", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Spawn aliens from the two nearest tiers, rather than just the tier below current difficulty" );

//---------------------------------------------------------------------------------------------
// Purpose: Returns the tier for a particular alien class appropriate for the current mission difficulty
//---------------------------------------------------------------------------------------------
CASW_NPC_Tier* CASW_NPC_Tier_Table::GetTierForDifficulty( int iMissionDifficulty )
{
	if ( m_Tiers.Count() <= 0 )
		return NULL;

	if ( !asw_mixed_tiers.GetBool() )
	{
		// find the highest tier that's still equal or below our current difficulty
		int iChosenTier = 0;
		int iChosenLevel = -1;
		for ( int i = 0; i < m_Tiers.Count(); i++ )
		{
			if ( m_Tiers[i]->m_iLevel <= iMissionDifficulty && m_Tiers[i]->m_iLevel > iChosenLevel )
			{
				iChosenTier = i;
				iChosenLevel = m_Tiers[i]->m_iLevel;
			}
		}
		return m_Tiers[ iChosenTier ];
	}

	// find the tiers above and below our difficulty
	int iLowerTier = 0;
	int iLowerLevel = -1;
	int iUpperTier = 0;
	int iUpperLevel = 100;
	for ( int i = 0; i < m_Tiers.Count(); i++ )
	{
		if ( m_Tiers[i]->m_iLevel <= iMissionDifficulty && m_Tiers[i]->m_iLevel > iLowerLevel )
		{
			iLowerTier = i;
			iLowerLevel = m_Tiers[i]->m_iLevel;
		}
		if ( m_Tiers[i]->m_iLevel >= iMissionDifficulty && m_Tiers[i]->m_iLevel < iUpperLevel )
		{
			iUpperTier = i;
			iUpperLevel = m_Tiers[i]->m_iLevel;
		}
	}

	if ( iLowerTier == iUpperTier )		// mission difficulty is exactly on a tier, so just spawn that tier
	{
		return m_Tiers[ iLowerTier ];
	}

	// Percentage chance we use the lower tier
	float flRandomPercent = RandomFloat( 0.0f, 100.0f );
	float flLowTierPercent = GetLevelPercent( m_Tiers[ iLowerTier ]->m_iLevel, m_Tiers[ iUpperTier ]->m_iLevel, iMissionDifficulty );

	if ( flRandomPercent < flLowTierPercent )
	{
		return m_Tiers[ iLowerTier ];
	}
	return m_Tiers[ iUpperTier ];
}

void CASW_NPC_Tier_Table::LoadFromKeyValues( KeyValues *pKeys )
{
	m_szAlienClass = ASW_AllocString( pKeys->GetString( "AlienClass", "Unknown" ) );

	for ( KeyValues *pKey = pKeys->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		if ( !Q_stricmp( pKey->GetName(), "ENTRY" ) )
		{
			CASW_NPC_Tier *pTier = new CASW_NPC_Tier();
			pTier->LoadFromKeyValues( pKey );
			m_Tiers.AddToTail( pTier );
		}
	}
}

// =======================================================================

#ifdef GAME_DLL

void cc_npc_tier_tables( const CCommand &args )
{
	if ( !ASWNPCData() )
		return;

	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: npc_tier_table <alien class>\n" );
		return;
	}
	
	CASW_NPC_Tier_Table* pTable = ASWNPCData()->GetTierTable( args[ 1 ] );
	if ( !pTable )
	{
		Msg( "No tier table for class %s\n", args[ 1 ] );
		return;
	}

	Msg( "Tier table for class %s:\n", args[ 1 ] );
	for ( int i = 0; i < pTable->GetNumTiers(); i++ )
	{
		CASW_NPC_Tier *pTier = pTable->GetTier( i );
		if ( !pTier )
			continue;

		Msg( "Tier %d: Level=%d ModelName=%s Health=%d XP=%d caps=%d hull=%d collision=%d\n",
			pTier->m_iTier, pTier->m_iLevel, pTier->m_pszModelName, pTier->m_iHealth, pTier->m_iXP,
			pTier->m_iCapabilities, pTier->m_Hull, pTier->m_CollisionGroup );
	}
}
ConCommand npc_tier_table( "npc_tier_table", cc_npc_tier_tables, "Dump tier tables for a particular class", FCVAR_CHEAT );
#endif

void cc_npc_tier_table_reload( const CCommand &args )
{
	if ( !ASWNPCData() )
		return;

	ASWNPCData()->LoadTierTables();
#ifdef CLIENT_DLL
	engine->ClientCmd( "npc_tier_table_reload_server_only" );
#endif
}
#ifdef GAME_DLL
ConCommand npc_tier_table_reload_server_only( "npc_tier_table_reload_server_only", cc_npc_tier_table_reload, "Reload tier tables", FCVAR_CHEAT );
#else
ConCommand npc_tier_table_reload( "npc_tier_table_reload", cc_npc_tier_table_reload, "Reload tier tables", FCVAR_CHEAT );
#endif
