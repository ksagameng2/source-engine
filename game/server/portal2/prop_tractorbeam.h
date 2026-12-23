//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//

#ifndef PROPTRACTORBEAM_H
#define PROPTRACTORBEAM_H
#if defined ( COMPILER_MSVC )
#pragma once
#endif

#include "utlvector.h"				// vectors of projected walls
#include "portal_base2d.h"			// portal utils to redirect through portals
#include "baseprojector.h"
#include "projected_entity_ambient_sound_proxy.h"

// Fires out CProjectedWallEntitys from its initial position and angles. If these hit a portal,
// it creates a new CProjectedWallEntity and fires it out the other side of a the linked portal.
class CPropTractorBeamProjector : public CBaseProjector
{
public:
	DECLARE_CLASS( CPropTractorBeamProjector, CBaseProjector );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CPropTractorBeamProjector();
	~CPropTractorBeamProjector();

	virtual void Spawn( void );
	virtual void Precache( void );

	virtual void Project( void );

	float	GetLinearForce( void ) const { return m_flLinearForce; }
	bool IsReversed() const;

protected:
	virtual CBaseProjectedEntity *CreateNewProjectedEntity( void );
	void	InputSetLinearForce( inputdata_t &indata );
	virtual void Shutdown();

	CNetworkVar( float, m_flLinearForce );
	CNetworkVector( m_vEndPos );
	CNetworkVar( bool, m_bNoEmitterParticles );
	CNetworkVar( bool, bDisableAutoReprojection );

	bool m_bUse128Model;

private:
	CSoundPatch* m_sndMechanical;
	CSoundPatch* m_sndAmbientMusic;
	CSoundPatch* m_sndAmbientSound;

	CHandle< ProjectedEntityAmbientSoundProxy > m_hAmbientSoundProxy;
	static char s_AmbientBeamMusic[64];
};

#endif // PROPTRACTORBEAM_H