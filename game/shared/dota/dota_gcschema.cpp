// -------------------------------------------------------
// DO NOT EDIT
//   This file was generated from dota\dota_gcschema.sch by SchemaCompiler.EXE
//		on Thu Feb 18 11:38:54 2010
// -------------------------------------------------------

#include "cbase.h"
#include "dota_gcschema.h"

CSchGameHeroStandingsTable::CSchGameHeroStandingsTable()
{
	memset( PubRecordFixed(), 0, CubRecordFixed() );
}
int CSchGameHeroStandingsTable::GetITable() const { return k_iTable; }
CSchGameHeroStandingsTable::CSchGameHeroStandingsTable( const CSchGameHeroStandingsTable &that ) { *this = that; }
void CSchGameHeroStandingsTable::operator=( const CSchGameHeroStandingsTable &that ) { CRecordBase::operator =( that ); }


// statics for index IDs

int CSchGameHeroStandingsTable::m_nPrimaryKeyID;

// other initializers


// run-time initializer

namespace DOTA_GCSCHEMA
{
void GenerateIntrinsicSQLSchema( GCSDK::CSchemaFull &schemaFull )
{
	GCSDK::CSchema *pSchema;
	pSchema = schemaFull.AddNewSchema();
	schemaFull.SetITable( pSchema, CSchGameHeroStandingsTable::k_iTable ); // 0
	pSchema->SetESchemaCatalog( GCSDK::k_ESchemaCatalogMain );
	pSchema->SetName( "GameHeroStandingsTable" );
	pSchema->EnsureFieldCount( CSchGameHeroStandingsTable::k_iFieldMax );
	pSchema->SetReportingInterval( 0 );
	pSchema->AddField( "unAccountID", "AccountID", k_EGCSQLType_int32, sizeof( uint32 ), 0, true, 0 );
	pSchema->AddField( "unHeroID", "HeroID", k_EGCSQLType_int32, sizeof( uint32 ), 0, true, 0 );
	pSchema->AddField( "unWins", "Wins", k_EGCSQLType_int32, sizeof( uint32 ), 0, true, 0 );
	pSchema->AddField( "unLosses", "Losses", k_EGCSQLType_int32, sizeof( uint32 ), 0, true, 0 );
	CSchGameHeroStandingsTable::m_nPrimaryKeyID = pSchema->PrimaryKey( true, 100, "unAccountID" );
	pSchema->SetTestWipePolicy( GCSDK::k_EWipePolicyWipeForAllTests );
	pSchema->SetBAllowWipeTableInProd( false );
	pSchema->CalcOffsets();
	schemaFull.CheckSchema( pSchema, CSchGameHeroStandingsTable::k_iFieldMax, sizeof( CSchGameHeroStandingsTable ) - sizeof( GCSDK::CRecordBase ) );
	pSchema->PrepareForUse();


	schemaFull.FinishInit();
}
} // namespace 