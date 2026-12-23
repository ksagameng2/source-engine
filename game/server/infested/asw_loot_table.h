#ifndef _INCLUDED_ASW_LOOT_TABLE_H
#define _INCLUDED_ASW_LOOT_TABLE_H

#include "steam/ISteamGameServerItems.h"

class CASW_Loot_Manager;
class CASW_Loot_Table;

// type of loot drop (determines which code runs for creating the item)
enum CASW_Loot_Drop_t
{
	LD_NONE = 0,

	LD_CRYSTAL = 1,				// health/power/money crystal
	LD_PERSISTENT_ITEM,			// randomly generated steam item
	LD_NON_PERSISTENT_ITEM,		// locally generated random item
	LD_OTHER_LOOT_TABLE,		// reference to another loot table
};

// an entry in the loot drop table
class CASW_Loot_Entry
{
public:
	CASW_Loot_Entry();
	~CASW_Loot_Entry();

	void LoadFromKeyValues( KeyValues *pKeys );
	void SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info );
	float GetPickWeight() { return m_flPickWeight; }
	bool IsEnabled() { return m_bEnabled; }

	void LinkLootTableReference();
	
protected:
	void SpawnCrystals( CBaseEntity *pSource, const CTakeDamageInfo &info );
	void SpawnPersistentItems( CBaseEntity *pSource, const CTakeDamageInfo &info );
	void SpawnPersistentItem( CBaseEntity *pSource, const CTakeDamageInfo &info );

	void SpawnNonPersistentItems( CBaseEntity *pSource, const CTakeDamageInfo &info );
	void SpawnNonPersistentItem( CBaseEntity *pSource, const CTakeDamageInfo &info );

	CASW_Loot_Drop_t m_DropType;
	CUtlVector<const char *> m_pRequiredItemTypes;
	const char *m_pszItemClass;
	float m_flPickWeight;					// weight for randomly picking this loot entry
	int	m_iMinQuantity;
	int m_iMaxQuantity;
	int m_iMinRelativeLevel;
	int m_iMaxRelativeLevel;
	EItemQuality m_MinQuality;
	EItemQuality m_MaxQuality;
	bool m_bEnabled;

	// if loot entry is a reference to another 
	CASW_Loot_Table *m_pOtherLootTable;
	const char *m_pszOtherLootTableName;
};

// table contains a list of loot entries.  X of these entries are picked to spawn loot when a creature dies
class CASW_Loot_Table
{
public:
	CASW_Loot_Table();
	virtual ~CASW_Loot_Table();

	void LoadFromKeyValues( KeyValues *pKeys );
	void SpawnLoot( CBaseEntity *pSource, const CTakeDamageInfo &info );			// randomly pick an entry in our loot table and spawn it
	const char *GetTableName() { return m_pzsLootTableName; }

	void LinkLootTableReferences();

private:
	const char *m_pzsLootTableName;
	CUtlVector<CASW_Loot_Entry*> m_LootEntries;
	float m_flTotalWeight;
};

#endif // _INCLUDED_ASW_LOOT_TABLE_H