//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: Hero Standing Data
//
//=============================================================================//
#ifndef DOTA_GAME_HERODATA_H
#define DOTA_GAME_HERODATA_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/schemasharedobject.h"
#include "dota_gcschema.h"

//---------------------------------------------------------------------------------
// Purpose: All the account-level information that the GC tracks for DOTA
//---------------------------------------------------------------------------------
class CDOTAHeroStandingsData : public GCSDK::CSchemaSharedObject<CSchGameHeroStandingsTable>
{
public:

	CDOTAHeroStandingsData() : GCSDK::CSchemaSharedObject<CSchGameHeroStandingsTable>() {}
	CDOTAHeroStandingsData( uint32 unAccountID ) : GCSDK::CSchemaSharedObject<CSchGameHeroStandingsTable>()
	{
		Obj().m_unAccountID = unAccountID;
		Obj().m_unHeroID = 0;
		Obj().m_unWins = 0;
		Obj().m_unLosses = 0;
	}

	// Accessors/Settors
	uint32 GetHeroID() const { return Obj().m_unHeroID; }
	void SetHeroID( uint32 ulID ) { Obj().m_unHeroID = ulID; }

	uint32 IncrementWins()		{ return Obj().m_unWins++; }
	uint32 GetWins()			{ return Obj().m_unWins; }
	uint32 IncrementLosses()	{ return Obj().m_unLosses++; }
	uint32 GetLosses()			{ return Obj().m_unLosses; }

	virtual bool BIsKeyLess( const CSharedObject &soRHS ) const
	{
		Assert( GetTypeID() == soRHS.GetTypeID() );
		const CDOTAHeroStandingsData &soHeroDataRHS = static_cast<const CDOTAHeroStandingsData&>( soRHS );

		if ( Obj().m_unHeroID > soHeroDataRHS.Obj().m_unHeroID )
			return true;

		return false;
	}
};

#endif // DOTA_GAME_HERODATA_H