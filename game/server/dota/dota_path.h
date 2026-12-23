// dota_path.h

#ifndef DOTA_PATH_H
#define DOTA_PATH_H

class CDOTA_BaseNPC;

class CGridNavPath
{
public:

	CGridNavPath();

	void Build( const Vector& vStart, const Vector& vGoal, EHANDLE &entity );

	void Rebuild( const Vector& vPos, EHANDLE &entity );

	void Update( CDOTA_BaseNPC *npc );

	inline bool IsValid() const;
	inline void Invalidate();

	inline const Vector& GetFurthestPathPoint() const; // This is the furthest path point currently calculated. May not be the end of the path in the case of a partial path.

	inline bool IsPathEndReached( const Vector &entityPos ); // This doesn't necessarily mean that entityPos has reached the path goal (m_vGoalPos), because the goal may not be reachable and the path might only lead to a nearby point.
	inline bool IsPathCurrentlyExhausted( const Vector &entityPos ); // Tests for reaching the end of the path or being unable to get closer due to obstructions.

private:

	inline const Vector& GetFurthestShortPathPoint() const;

	bool TrySkipAhead( EHANDLE &entity );

	void ComputeShortPath( EHANDLE &entity );

	float ComputePathLength( const Vector &vMyPos, CUtlVector< Vector > &path, int nStartIndex = 0 );

	CUtlVector< Vector > m_Positions;
	int m_nCurPositionIndex;

	CountdownTimer m_SkipAheadRecheckTimer;

	bool m_bPartial;
	Vector m_vGoalPos;

	CUtlVector< Vector > m_ShortPath;
	int m_nCurShortPathIndex;
	float m_flShortPathRecomputeDistance;
	CountdownTimer m_ShortPathRecentlyComputedTimer;
	bool m_bShortPathEndedEarly;

	CountdownTimer m_RebuildTimer;
};


///////////////


const Vector& CGridNavPath::GetFurthestPathPoint() const
{
	Assert( m_Positions.Count() > 0 );
	return m_Positions[ m_Positions.Count() - 1 ];
}


const Vector& CGridNavPath::GetFurthestShortPathPoint() const
{
	Assert( m_ShortPath.Count() > 0 );
	return m_ShortPath[ m_ShortPath.Count() - 1 ];
}


bool CGridNavPath::IsValid() const
{
	return m_Positions.Count() > 0;
}


void CGridNavPath::Invalidate()
{
	m_Positions.RemoveAll();
}


bool CGridNavPath::IsPathCurrentlyExhausted( const Vector &entityPos )
{
	return IsPathEndReached( entityPos ) || ( m_bShortPathEndedEarly && ( GetFurthestShortPathPoint() - entityPos ).Length2DSqr() < 2.0f );
}


bool CGridNavPath::IsPathEndReached( const Vector &entityPos )
{
	return ( !m_bPartial && ( GetFurthestPathPoint() - entityPos ).Length2DSqr() < 2.0f );
}


#endif // DOTA_PATH_H
