//======= Copyright © 1996-2009, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef __DOTA_BINARY_OBJECT_SYSTEM_H
#define __DOTA_BINARY_OBJECT_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "vcollide_parse.h"
#include "mapentities_shared.h"
#include "igamesystem.h"


#define MAX_BINARY_OBJECT_ID		4095	// maximum number of objects = MAX_BINARY_OBJECT_ID - 1
#define MAX_BINARY_OBJECT_ID_BITS	13


#ifdef DOTA_SERVER_DLL

class CDOTA_BinaryObject : public CBaseEntity
{
public:
	DECLARE_CLASS( CDOTA_BinaryObject, CBaseEntity );

	CDOTA_BinaryObject( );

	virtual void Spawn( void );

	bool			IsActive( ) { return m_bActive; }
	virtual void	SetActive( bool bActive, bool bCheckDirty = true );

	bool		WasActive( ) { return m_bLastActive; }
	
	bool		IsDirty( ) { return m_bDirty; }
	void		SetDirty( ) { m_bDirty = true; }
	void		ClearDirty( ) { m_bDirty = false; m_bLastActive = m_bActive; }

	void		SetBinaryID( unsigned nBinaryID ) { m_nBinaryID = nBinaryID; }
	unsigned	GetBinaryID( ) { return m_nBinaryID; }

private:
	bool		m_bActive;
	bool		m_bDirty;
	bool		m_bLastActive;
	unsigned	m_nBinaryID;
};

class CDOTA_BinaryObjectSystem : public CAutoGameSystemPerFrame
{
public:
	// GameSystem: Level post
	virtual bool Init();
	virtual void LevelInitPreEntity();
	virtual void LevelInitPostEntity();
//	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePostEntityThink();

	// locals
	CDOTA_BinaryObjectSystem();

	static void			ParseAllEntities(const char *pMapData);
	static const char	*ParseEntity( const char *pEntData );

	void	AreaOfEffect( bool bActive, int nCount, Vector *vPositions );

	int		RegisterServerObject( CDOTA_BinaryObject *pEntity );
	void	SetServerObjectDirty( CDOTA_BinaryObject *pEntity );
	void	InitialUpdate( CBasePlayer *pPlayer );
	void	DirtyUpdate( );

	virtual void FrameUpdatePreEntityThink();

	void	ActivateIn( CDOTA_BinaryObject *pEntity, float fTime );

	int GetNumBinaryObjects() { return m_BinaryObjects.Count(); }
	CDOTA_BinaryObject *GetBinaryObject( int index ) { return m_BinaryObjects[ index ]; }

private:
	typedef struct SDOTA_AreaOfEffect
	{
		bool	m_bActive;
		int		m_nCount;
		Vector	m_vPositions[ 1 ];
	} TDOTA_AreaOfEffect;

	typedef struct SDOTA_PendingActivate
	{
		EHANDLE hEntity;
		float   fTime;
	} TDOTA_PendingActivate;

	CUtlVector< CDOTA_BinaryObject * >	m_BinaryObjects;
	CUtlVector< CDOTA_BinaryObject * >	m_DirtyServerObjects;
	CUtlVector< TDOTA_AreaOfEffect * >	m_AOE;

	CUtlVector< TDOTA_PendingActivate > m_PendingActivates;

	unsigned int m_nNextID;
};

#else

class C_DOTA_BinaryObject : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_DOTA_BinaryObject, C_BaseAnimating );

	virtual void Spawn( void );

	bool			IsActive( ) { return m_bActive; }
	virtual void	SetActive( bool bActive, bool bCheckDirty = true ) { m_bActive = bActive; }

	void		SetBinaryID( unsigned nBinaryID ) { m_nBinaryID = nBinaryID; }
	unsigned	GetBinaryID( ) { return m_nBinaryID; }

private:
	bool		m_bActive;
	unsigned	m_nBinaryID;
};

class CDOTA_BinaryObjectSystem : public CAutoGameSystem
{
public:
	// GameSystem: Level post
	virtual bool Init();
	virtual void LevelInitPreEntity();
	virtual void LevelInitPostEntity();
	//	virtual void LevelShutdownPostEntity();

	// locals
	CDOTA_BinaryObjectSystem();

	static void			ParseAllEntities(const char *pMapData);
	static const char	*ParseEntity( const char *pEntData );

	void	AreaOfEffect( bool bActive, int nCount, Vector *vPositions );

	int		RegisterClientObject( C_DOTA_BinaryObject *pEntity );
	void	InitialUpdate( bf_read &msg );
	void	DirtyUpdate( bf_read &msg );

	int GetNumBinaryObjects() { return m_BinaryObjects.Count(); }
	C_DOTA_BinaryObject *GetBinaryObject( int index ) { return m_BinaryObjects[ index ]; }

private:
	CUtlVector< C_DOTA_BinaryObject * >	m_BinaryObjects;
	bool								m_GotInitalUpdate;

	unsigned int m_nNextID;
};

#endif	// #ifdef DOTA_SERVER_DLL


extern CDOTA_BinaryObjectSystem g_CDOTA_BinaryObjectSystem;


#endif	// __DOTA_BINARY_OBJECT_SYSTEM_H
