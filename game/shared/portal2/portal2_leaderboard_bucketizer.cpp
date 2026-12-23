//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: Sort leaderboard data into buckets
//
//=============================================================================
#include "cbase.h"

#include "portal2_leaderboard_bucketizer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define DEFAULT_NUM_BUCKETS		( LEADERBOARD_MAX_PORTAL_COUNT + 1 )

CLeaderboardBucketizer::CLeaderboardBucketizer() : m_nMin(0), m_nMax(0), m_unLeaderboardID(0), m_unNumEntries(0)
{
}


CLeaderboardBucketizer::~CLeaderboardBucketizer()
{
	m_buckets.Purge();
}


void CLeaderboardBucketizer::CopyData( const LeaderboardBuckets_t& data )
{
	m_buckets.Purge();
	m_buckets.CopyArray( data.Base(), data.Count() );
}


void CLeaderboardBucketizer::Init( uint32 unLeaderboardID, uint32 unNumEntries )
{
	m_unLeaderboardID = unLeaderboardID;
	m_unNumEntries = unNumEntries;
}


void CLeaderboardBucketizer::SetRange( int32 nMin, int32 nMax )
{
	m_buckets.RemoveAll();

	m_nMin = nMin;
	m_nMax = nMax;

	const uint32 unNumBuckets = MIN( m_nMax - m_nMin + 1, DEFAULT_NUM_BUCKETS );
	m_buckets.SetCount( unNumBuckets );
	m_buckets.FillWithValue( 0 );
}


void CLeaderboardBucketizer::ProcessLeaderboardEntries( KeyValues *pKVLeaderboardEntries )
{
	const uint32 unTotalEntriesCount = pKVLeaderboardEntries->GetInt( "totalLeaderBoardEntryCount", 0 );
	KeyValues *pKVEntries = pKVLeaderboardEntries->FindKey( "leaderboardEntries" );
	KeyValues *pKVEntry = pKVEntries->GetFirstTrueSubKey();
	for ( uint32 i=0; i<unTotalEntriesCount && pKVEntry != NULL; ++i, pKVEntry = pKVEntry->GetNextKey() )
	{
		const uint32 unScore = pKVEntry->GetInt( "score", 0 );
		BucketizeScore( unScore );
	}
}


void CLeaderboardBucketizer::BucketizeScore( uint32 unScore )
{
	// if score is too bad, don't record them in the graph
	if ( unScore > m_nMax )
	{
		return;
	}

	const uint32 unNumBuckets = m_buckets.Count();
	if ( unNumBuckets )
	{
		uint32 unBucketID = RemapValClamped( unScore, m_nMin, m_nMax, 0, unNumBuckets - 1 );

		++m_buckets[ unBucketID ];
	}
}


bool CLeaderboardBucketizer::GetKeyValues( KeyValues* pKV )
{
	if ( !pKV )
		return false;

	const uint32 unNumBuckets = m_buckets.Count();
	if ( unNumBuckets == 0 )
		return false;

	pKV->SetInt( "bucketCount", unNumBuckets );
	pKV->SetInt( "min", m_nMin );
	pKV->SetInt( "max", m_nMax );
	pKV->SetInt( "numEntries", m_unNumEntries );
	
	KeyValues* pKVBuckets = new KeyValues( "buckets" );
	for ( uint32 i=0; i<unNumBuckets; ++i )
	{
		char name[8];
		Q_snprintf( name, sizeof( name ), "%d", i );
		KeyValues* pKVBucket = new KeyValues( name );
		pKVBucket->SetInt( "playerCount", m_buckets[i] );

		pKVBuckets->AddSubKey( pKVBucket );
	}
	
	pKV->AddSubKey( pKVBuckets );

	KeyValuesDumpAsDevMsg( pKV );

	return true;
}

void CLeaderboardBucketizer::SmoothValues( void )
{
	int nNumBuckets = m_buckets.Count();
	if ( nNumBuckets == 0 )
		return;

	// Calculate the average
	int nLowestBucket = 0;
	int nAverageBucket = 0;

	for ( int i = 0; i < nNumBuckets; ++i )
	{
		nAverageBucket += m_buckets[ i ] * i;

		if ( nLowestBucket == 0 && m_buckets[ i ] > 0 )
		{
			nLowestBucket = i;
		}
	}

	nAverageBucket = nAverageBucket / m_unNumEntries;

	int nHalfBucketsPastLowest = nLowestBucket + ( nNumBuckets / 4 );

	if ( nAverageBucket < nHalfBucketsPastLowest )
	{
		nAverageBucket = nHalfBucketsPastLowest;
	}

	int nSmoothedPlayerCount = 0;

	const float fPi2 = M_PI * 0.5f;
	const float fPi3_4 = M_PI * 0.75f;
	const float fLowestToAverage = nAverageBucket - nLowestBucket;

	for ( int i = 0; i < nNumBuckets; ++i )
	{
		int nBucketValue = 0;

		if ( i >= nLowestBucket )
		{
			float fRad = fPi2 * ( static_cast< float >( i - nLowestBucket ) / fLowestToAverage );

			if ( fRad >= fPi2 )
			{
				fRad = fPi2 + ( fRad - fPi2 ) * 0.6f;
			}

			if ( fRad >= fPi3_4 )
			{
				fRad = fPi3_4 + ( fRad - fPi3_4 ) * 0.4f;
			}

			if ( fRad >= M_PI )
			{
				fRad = 0.0f;
			}

			nBucketValue = sinf( fRad ) * 50.0f;
		}

		m_buckets[i] = nBucketValue;

		nSmoothedPlayerCount += nBucketValue;
	}

	m_unNumEntries = nSmoothedPlayerCount;
}