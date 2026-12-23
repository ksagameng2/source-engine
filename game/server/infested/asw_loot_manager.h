#ifndef _INCLUDED_ASW_LOOT_MANAGER_H
#define _INCLUDED_ASW_LOOT_MANAGER_H

class CASW_Loot_Table;
class CASW_Loot_Table_Selection;

// stores the list of loot tables and decides which loot table to use for spawning loot when a creature dies
class CASW_Loot_Manager
{
public:
	CASW_Loot_Manager();
	virtual ~CASW_Loot_Manager();

	void LoadLootDrops();
	CASW_Loot_Table* FindLootTable( const char *szTableName );
	void SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info, const char *pszSourceClass = NULL, ENPCQuality_t quality = NPC_QUALITY_NONE );

private:
	CUtlVector<CASW_Loot_Table*> m_LootTables;
	CUtlVector<CASW_Loot_Table_Selection*> m_TableSelections;
};

CASW_Loot_Manager* ASWLootManager();

// ======================================

class CASW_Loot_Table_Selection
{
public:
	CASW_Loot_Table_Selection();
	~CASW_Loot_Table_Selection();
	void LoadFromKeyValues( KeyValues *pKeys );

	// criteria
	const char *m_pszEntityClass;	
	ENPCQuality_t m_NPCQuality;
	int m_iMinDifficulty;
	int m_iMaxDifficulty;

	CASW_Loot_Table* m_pLootTable;		// loot table to use when the above criteria are matched	
	int m_iPicks;						// number of picks from the loot table
};



#endif // _INCLUDED_ASW_LOOT_MANAGER_H