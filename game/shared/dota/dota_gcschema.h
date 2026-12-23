// -------------------------------------------------------
// DO NOT EDIT
//   This file was generated from dota\dota_gcschema.sch by SchemaCompiler.EXE
//		on Thu Feb 18 11:38:54 2010
// -------------------------------------------------------
#ifndef DOTA_GCSCHEMA_H
#define DOTA_GCSCHEMA_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/gcschema.h"
#pragma pack(push, 1)

//-----------------------------------------------------------------------------
// DOTA Player Hero Data
//
//-----------------------------------------------------------------------------

class CSchGameHeroStandingsTable : public GCSDK::CRecordBase
{
public:
	const static int k_iTable = 0;
	CSchGameHeroStandingsTable();
	int GetITable() const;
	CSchGameHeroStandingsTable( const CSchGameHeroStandingsTable &that );
	void operator=( const CSchGameHeroStandingsTable &that );

	uint32 m_unAccountID;	// Account Id
	uint32 m_unHeroID;	// Hero Id
	uint32 m_unWins;	// Number of wins with the hero
	uint32 m_unLosses;	// Number of loses with this hero

	static int m_nPrimaryKeyID;

	const static int k_iField_unAccountID = 0;
	const static int k_iField_unHeroID = 1;
	const static int k_iField_unWins = 2;
	const static int k_iField_unLosses = 3;
	const static int k_iFieldMax = 4;
};

namespace DOTA_GCSCHEMA
{
// ITABLE_STATS_BEGIN is the number of the first stats table;
// this should be one more than the number of the last data table.
const int ITABLE_STATS_BEGIN = 1;

const int k_iTableStatsFirst = -1;
const int k_iTableStatsMax = -1;
const int NUM_BASE_STATS_TABLES = 0;

extern void GenerateIntrinsicSQLSchema( GCSDK::CSchemaFull &schemaFull );

}
#pragma pack(pop)
#endif // DOTA_GCSCHEMA_H
