//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Acts as a sound proxy for entities that project as multiple segments
//			through portals.
//
//=============================================================================//

#include "cbase.h"
#include "projected_entity_ambient_sound_proxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( projected_entity_ambient_sound_proxy, ProjectedEntityAmbientSoundProxy );

IMPLEMENT_SERVERCLASS_ST( ProjectedEntityAmbientSoundProxy, DT_ProjectedEntityAmbientSoundProxy )
END_SEND_TABLE()

ProjectedEntityAmbientSoundProxy* ProjectedEntityAmbientSoundProxy::Create( CBaseEntity* pAttachTo )
{
	ProjectedEntityAmbientSoundProxy* pProxy = assert_cast<ProjectedEntityAmbientSoundProxy*>( CreateEntityByName( "projected_entity_ambient_sound_proxy" ) );
	if( pProxy )
		pProxy->AttachToEntity( pAttachTo );

	return pProxy;
}

int ProjectedEntityAmbientSoundProxy::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void ProjectedEntityAmbientSoundProxy::AttachToEntity( CBaseEntity* pAttachTo )
{
	SetParent( pAttachTo );
	SetLocalOrigin( vec3_origin );
	SetLocalAngles( vec3_angle );
}
