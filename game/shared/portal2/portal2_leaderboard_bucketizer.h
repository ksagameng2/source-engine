//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: A big ole singleton to hold all sorts of portal2 leaderboard data on the GC
//
//=============================================================================

#ifndef LEADERBOARD_BUCKETIZER_H
#define LEADERBOARD_BUCKETIZER_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"

typedef CUtlVector< uint32 > LeaderboardBuckets_t;

#define LEADERBOARD_MAX_PORTAL_COUNT		40
// 6 minutes in hundred second unit
#define LEADERBOARD_MAX_COMPLETE_TIME		36000

class CLeaderboardBucketizer
{
public:
	CLeaderboardBucketizer();
	~CLeaderboardBucketizer();

	void CopyData( const LeaderboardBuckets_t& data );
	void Init( uint32 unLeaderboardID, uint32 unNumEntries );
	void SetRange( int32 nMin, int32 nMax );

	uint32 GetLeaderboardID() const { return m_unLeaderboardID; }
	uint32 GetNumEntries() const { return m_unNumEntries; }

	const LeaderboardBuckets_t& GetBuckets() { return m_buckets; }

	uint32 GetMin() const { return m_nMin; }
	uint32 GetMax() const { return m_nMax; }

	void ProcessLeaderboardEntries( KeyValues *pKVLeaderboardEntries );
	void BucketizeScore( uint32 unScore );

	bool GetKeyValues( KeyValues* pKV );
	void SmoothValues( void );

private:
	LeaderboardBuckets_t m_buckets;
	uint32 m_nMin, m_nMax;

	// GC only
	uint32 m_unLeaderboardID;
	uint32 m_unNumEntries;
};

#endif // LEADERBOARD_BUCKETIZER_H
