//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Procedurally generate Portal2 puzzles
//
//=====================================================================================//

#ifndef PORTAL_PROCEDURAL_GENERATOR_H
#define PORTAL_PROCEDURAL_GENERATOR_H
#ifdef _WIN32
#pragma once
#endif

struct CellInfo;

class CProceduralGenerator : public CPointEntity
{
public:
	DECLARE_CLASS( CProceduralGenerator, CPointEntity );

	CProceduralGenerator();
	virtual ~CProceduralGenerator();

	virtual void Spawn( void );

	bool IsValid( void ) const	{ return m_isValid; }
	void Reset( void );

	void ShowSolution( void );

private:
	CellInfo *TraceToCell( const trace_t &result ) const;

	Vector m_laserThruCubeSpot;			// where emitted laser bounces through reflector cube
	Vector m_laserEmitterSpot;
	Vector m_laserEmitterDirection;
	Vector m_reflectedLaserDirection;	// direction of laser after passing through reflector cube
	Vector m_intoPortalSpot;			// world position where laser enters portal
	Vector m_exitPortalSpot;			// world position where laser exits portal
	Vector m_exitPortalLaserDirection;	// direction of laser after passing through portals
	Vector m_laserCatcherSpot;
	Vector m_laserCatcherDirection;

	CBaseEntity *m_laserEmitter;
	CBaseEntity *m_laserCatcher;
	CBaseEntity *m_firstRelay;
	CBaseEntity *m_secondRelay;

	CellInfo *m_reflectorCubeCell;		// where the reflector cube has to be to solve puzzle
	CellInfo *m_laserEmitterImpactCell;	// where unobstructed laser emitter hits 
	CellInfo *m_enterPortalCell;		// where enter portal must be to solve puzzle
	CellInfo *m_exitPortalCell;			// where exit portal must be to solve puzzle
	CellInfo *m_firstRelayCell;			// cell containing relay #1
	CellInfo *m_secondRelayCell;		// cell containing relay #2

	bool m_isValid;						// true if puzzle is complete
};

#endif // PORTAL_PROCEDURAL_GENERATOR_H
