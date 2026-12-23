START_SCHEMA( GC, cbase.h )

//-----------------------------------------------------------------------------
// DOTA Player Hero Data
//
//-----------------------------------------------------------------------------
START_TABLE( k_ESchemaCatalogMain, GameHeroStandingsTable, TABLE_PROP_NORMAL )
MEM_FIELD_BIN( unAccountID, AccountID,	uint32 )	// Account Id
MEM_FIELD_BIN( unHeroID, HeroID, uint32 )			// Hero Id
MEM_FIELD_BIN( unWins, Wins, uint32 )				// Number of wins with the hero
MEM_FIELD_BIN( unLosses, Losses, uint32 )			// Number of loses with this hero
PRIMARY_KEY_CLUSTERED( 100, unAccountID )
WIPE_TABLE_BETWEEN_TESTS( k_EWipePolicyWipeForAllTests )
ALLOW_WIPE_TABLE_IN_PRODUCTION( false )
END_TABLE

// NEED A CARRIAGE RETURN HERE!
//-------------------------