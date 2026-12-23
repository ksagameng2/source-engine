//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Acts as a sound proxy for entities that project as multiple segments
//			through portals.
//
//=============================================================================//
#ifndef PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H
#define PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H

class CBaseProjector;

class ProjectedEntityAmbientSoundProxy : public CBaseEntity
{
	DECLARE_CLASS( ProjectedEntityAmbientSoundProxy, CBaseEntity );
	DECLARE_SERVERCLASS();

public:
	static ProjectedEntityAmbientSoundProxy* Create( CBaseEntity* pAttachTo );

	virtual int UpdateTransmitState();
	void AttachToEntity( CBaseEntity* pAttachTo );
};

#endif // ifndef PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H
