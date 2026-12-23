//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef PROPWALLPROJECTOR_H
#define PROPWALLPROJECTOR_H
#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "baseprojector.h"
#include "projectedwallentity.h"	// a list of these make up the projected walls
#include "projected_entity_ambient_sound_proxy.h"

// Fires out CProjectedWallEntitys from its initial position and angles. If these hit a portal,
// it creates a new CProjectedWallEntity and fires it out the other side of a the linked portal.
class CPropWallProjector : public CBaseProjector
{
public:
	DECLARE_CLASS( CPropWallProjector, CBaseProjector );
	DECLARE_DATADESC();

	CPropWallProjector();
	~CPropWallProjector();
	
	virtual void Spawn( void );
	virtual void Precache( void );

	virtual void Project();
	virtual void Shutdown();

protected:
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void );

private:
	CSoundPatch* m_pAmbientSound;
	CSoundPatch* m_pAmbientMusic;
	CHandle< ProjectedEntityAmbientSoundProxy > m_hAmbientSoundProxy;
	static char s_AmbientBridgeMusic[64];
};

#endif // PROPWALLPROJECTOR_H