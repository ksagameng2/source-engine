//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Acts as a sound proxy for entities that project as multiple segments
//			through portals.
//
//=============================================================================//
#ifndef CLIENT_PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H
#define CLIENT_PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H

class C_BaseProjectedEntity;

class ClientProjectedEntityAmbientSoundProxy : public C_BaseEntity
{
	DECLARE_CLASS( ClientProjectedEntityAmbientSoundProxy, C_BaseEntity );
	DECLARE_CLIENTCLASS();

public:
	virtual bool GetSoundSpatialization( SpatializationInfo_t& info );
};

Vector const ClosestPointOnProjectedEntityToPoint( C_BaseProjectedEntity const* pProjected, Vector const& point );

#endif // ifndef CLIENT_PROJECTED_ENTITY_AMBIENT_SOUND_PROXY_H
