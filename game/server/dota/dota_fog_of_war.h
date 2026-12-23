//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef DOTA_FOG_OF_WAR_H
#define DOTA_FOG_OF_WAR_H
#ifdef _WIN32
#pragma once
#endif


#include "fow/fow.h"
#include "dota_shareddefs.h"


class CDOTA_BaseNPC;


#define FOW_ID_NEW_VIEWER		-1
#define FOW_ID_REMOVE_VIEWER	-2


typedef struct STempFoWViewer
{
	int		nViewerID;
	float	flEndTime;
} TTempFoWViewer;


class CDOTAFogOfWarSystem : public CAutoGameSystemPerFrame
{
public:
	CDOTAFogOfWarSystem( );

	CFoW			*GetFoW( ) { return &m_FoW; }

	virtual bool	Init( );
	virtual void	Shutdown( );
	virtual void	LevelInitPreEntity( );
	virtual void	LevelInitPostEntity( );
	virtual void	FrameUpdatePostEntityThink( void );

	void			RemoveNPC( CDOTA_BaseNPC *pNPC );
	void			AddTempViewer( int nTeamID, const Vector &vLocation, float flRadius, float flDuration );

	// debugging
	void			SetDebugInfo( );
	void			SetDebugVisibility( bool bVisible );
	void			EnableDebugFlags( unsigned nFlags );
	void			DisableDebugFlags( unsigned nFlags );
	void			GenerateMap( );

	int				FindHeightLevelForEntity( CBaseEntity *pEntity );
	int				FindHeightLevel( const Vector &vLocation );
	bool			CanBeSeenByTeam( CDOTA_BaseNPC *pUnit, int iTeam );

private:
	CFoW							m_FoW;
	float							m_flHeightLevels[ DOTA_FOW_MAX_HEIGHT_LEVELS ];
	CUtlVector< TTempFoWViewer >	m_TempViewers;
};


extern CDOTAFogOfWarSystem g_DOTAFogOfWarSystem;


#endif // DOTA_FOG_OF_WAR_H
