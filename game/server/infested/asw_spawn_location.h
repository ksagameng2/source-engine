#ifndef ASWSPAWNLOCATION_H
#define ASWSPAWNLOCATION_H
#ifdef _WIN32
#pragma once
#endif

#define ASW_SPAWN_GRID_MAX					2
#define ASW_SPAWN_GRID_SIZE					( ASW_SPAWN_GRID_MAX * 2 + 1 )
#define ASW_NUM_SPAWN_OFFSETS				( ASW_SPAWN_GRID_SIZE * ASW_SPAWN_GRID_SIZE )
#if ASW_SPAWN_GRID_SIZE != 5
#error ASW_SPAWN_GRID_SIZE should be 5
#endif
#if ASW_NUM_SPAWN_OFFSETS > 32
#error ASW_NUM_SPAWN_OFFSETS exceeds 32 bits
#endif

class CASW_Spawn_Location
{
public:
	CASW_Spawn_Location()
	{
		Init();
	}

	void Init()
	{
		m_vecPosition.Zero();
		m_ValidSpawns = 0;
	}

	static void CreateSpawnOffsets();

	void SetPosition( const Vector &vecPosition, int iHull );	// NOTE: does expensive testing to find locations
	void SetNode( CAI_Node *pNode, int iHull );				// NOTE: does expensive testing to find locations
	bool CanSpawnAtLocation( int iLocation ) const { Assert( iLocation < ASW_NUM_SPAWN_OFFSETS ); return ( ( m_ValidSpawns & ( 1 << iLocation ) ) != 0 ); }
	bool IsValidSpawnLocation() const { return ( m_ValidSpawns != 0 ); }
	bool IsCoveredSpawn( void ) const { return m_bCoverSpawn; }
	Vector GetPosition(int iLocation = 0) const;

private:
	static Vector gm_vecSpawnOffsets[ ASW_NUM_SPAWN_OFFSETS ];

	Vector	m_vecPosition;
	uint32	m_ValidSpawns;	// 5x5 bits representing valid spawn positions in 5x5 grid
	bool	m_bCoverSpawn;
	int		m_iHull;

private:
	uint32 FindValidSpawnLocations( const Vector &vecPosition ) const;
	bool LineBlockedByGeometry( const Vector &vecSrc, const Vector &vecEnd ) const;
	bool ValidSpawnPoint( const Vector &vecPosition, const Vector &vecMins, const Vector &vecMaxs, bool bCheckGround ) const;
};

#endif // ASWSPAWNLOCATION_H
