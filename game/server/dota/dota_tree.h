//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef __DOTA_TREE_H
#define __DOTA_TREE_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_binary_object_system.h"


#define DOTA_TREE_USE_FOW	1


struct ObstructionRecord_t;


class CDOTA_Tree : public CDOTA_BinaryObject
{
public:
	DECLARE_CLASS( CDOTA_Tree, CDOTA_BinaryObject );
//	DECLARE_SERVERCLASS();
	//DECLARE_ENT_SCRIPTDESC();

	virtual void Spawn( void );

	virtual void SetActive( bool bActive, bool bCheckDirty = true );
	virtual void Precache( void );

private:
#ifdef DOTA_TREE_USE_FOW
	int	m_nOccluderIndex;
#endif // #ifdef DOTA_TREE_USE_FOW

	CountdownTimer m_TimerRespawn;

	ObstructionRecord_t * m_pObstructionRecord;
};

#endif	// __DOTA_TREE_H
