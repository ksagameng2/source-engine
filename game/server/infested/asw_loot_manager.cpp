#include "cbase.h"
#include "asw_loot_manager.h"
#include "asw_loot_table.h"
#include "persistent_item_system.h"
#include "asw_gamerules.h"
#include "asw_alien.h"
#include "asw_util_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CASW_Loot_Manager* g_pASWLootManager = NULL;

CASW_Loot_Manager* ASWLootManager( void )
{
	if ( !g_pASWLootManager )
	{
		g_pASWLootManager = new CASW_Loot_Manager();
		g_pASWLootManager->LoadLootDrops();
	}
	return g_pASWLootManager;
}

CASW_Loot_Manager::CASW_Loot_Manager()
{
	
}

CASW_Loot_Manager::~CASW_Loot_Manager()
{
	m_LootTables.PurgeAndDeleteElements();
	m_TableSelections.PurgeAndDeleteElements();
}

void CASW_Loot_Manager::LoadLootDrops()
{
	KeyValues *pFileKV = new KeyValues( "LootDrops" );

	if ( !ItemSystem()->DecryptItemFiles( pFileKV, "scripts/items/loot_drops" ) )
	{
		pFileKV->deleteThis();
		return;
	}

	// Read all the loot tables
	for ( KeyValues *pKV = pFileKV->GetFirstSubKey(); pKV; pKV = pKV->GetNextKey() )
	{
		if ( !Q_stricmp( pKV->GetName(), "TABLE" ) )
		{
			CASW_Loot_Table *pTable = new CASW_Loot_Table();
			pTable->LoadFromKeyValues( pKV );
			m_LootTables.AddToTail( pTable );
		}
	}
	// link up other loot table references
	for ( int i = 0; i < m_LootTables.Count(); i++ )
	{
		m_LootTables[ i ]->LinkLootTableReferences();
	}

	// Read loot selections
	for ( KeyValues *pKV = pFileKV->GetFirstSubKey(); pKV; pKV = pKV->GetNextKey() )
	{
		if ( !Q_stricmp( pKV->GetName(), "LootSelection" ) )
		{
			CASW_Loot_Table_Selection *pSelection = new CASW_Loot_Table_Selection();
			pSelection->LoadFromKeyValues( pKV );
			m_TableSelections.AddToTail( pSelection );
		}
	}
	pFileKV->deleteThis();
}

CASW_Loot_Table* CASW_Loot_Manager::FindLootTable( const char *szTableName )
{
	int nTables = m_LootTables.Count();
	for ( int i = 0; i < nTables; i++ )
	{
		if ( !Q_stricmp( m_LootTables[i]->GetTableName(), szTableName ) )
		{
			return m_LootTables[i];
		}
	}
	return NULL;
}

void CASW_Loot_Manager::SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info, const char *pszSourceClass, ENPCQuality_t quality )
{
	if ( !pSource )
		return;

	// find loot selection for this entity
	int iDifficulty = ASWGameRules() ? ASWGameRules()->GetMissionDifficulty() : 5;
	if ( quality == NPC_QUALITY_NONE )
	{
		if ( IsAlienClass( pSource->Classify() ) )
		{
			CASW_Alien *pAlien = static_cast<CASW_Alien*>( pSource );
			quality = pAlien->GetAlienQuality();
		}
		else
		{
			quality = NPC_QUALITY_NORMAL;
		}
	}
	if ( !pszSourceClass )
	{
		pszSourceClass = pSource->GetClassname();
	}

	int iSelections = m_TableSelections.Count();
	CASW_Loot_Table_Selection *pBestSelection = NULL;
	for ( int i = 0; i < iSelections; i++ )
	{
		CASW_Loot_Table_Selection *pSelection = m_TableSelections[i];
		if ( iDifficulty >= pSelection->m_iMinDifficulty && iDifficulty <= pSelection->m_iMaxDifficulty
			&& !Q_stricmp( pSelection->m_pszEntityClass, pszSourceClass ) )
		{
			if ( pSelection->m_NPCQuality == NPC_QUALITY_ANY || pSelection->m_NPCQuality == quality )
			{
				pBestSelection = pSelection;
				break;
			}
		}
	}
	if ( pBestSelection && pBestSelection->m_pLootTable )
	{
		for ( int k = 0; k < pBestSelection->m_iPicks; k++ )
		{
			pBestSelection->m_pLootTable->SpawnLoot( pSource, info );
		}
	}
}

// =======================================

CASW_Loot_Table_Selection::CASW_Loot_Table_Selection()
{
	m_pszEntityClass = NULL;
	m_NPCQuality = NPC_QUALITY_ANY;
	m_iMinDifficulty = 1;
	m_iMaxDifficulty = 100;

	m_pLootTable = NULL;
	m_iPicks = 1;
}

CASW_Loot_Table_Selection::~CASW_Loot_Table_Selection()
{

}

void CASW_Loot_Table_Selection::LoadFromKeyValues( KeyValues *pKeys )
{
	m_pszEntityClass = ASW_AllocString( pKeys->GetString( "EntityClass" ) );
	m_NPCQuality = NPCQualityFromString( pKeys->GetString( "NPCQuality" ) );
	m_iMinDifficulty = pKeys->GetInt( "MinDifficulty", 1 );
	m_iMaxDifficulty = pKeys->GetInt( "MaxDifficulty", 100 );

	m_iPicks = pKeys->GetInt( "NumPicks", 1 );
	m_pLootTable = ASWLootManager()->FindLootTable( pKeys->GetString( "LootTableName" ) );
}

