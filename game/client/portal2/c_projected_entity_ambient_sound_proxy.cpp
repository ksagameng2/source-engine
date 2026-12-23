//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Acts as a sound proxy for entities that project as multiple segments
//			through portals.
//
//=============================================================================//

#include "cbase.h"
#include "soundinfo.h"

#ifdef LINUX
#include <tier0/valve_minmax_off.h> // min max macros clash with gcc STL headers
#endif
#include <algorithm>

#include "c_baseprojector.h"
#include "c_baseprojectedentity.h"
#include "c_projected_entity_ambient_sound_proxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( ClientProjectedEntityAmbientSoundProxy, DT_ProjectedEntityAmbientSoundProxy, ProjectedEntityAmbientSoundProxy )
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( projected_entity_ambient_sound_proxy, ClientProjectedEntityAmbientSoundProxy );

bool ClientProjectedEntityAmbientSoundProxy::GetSoundSpatialization( SpatializationInfo_t& info )
{
	// Get the projector entity that this entity is a sound proxy for
	C_BaseProjector const* pProjector = assert_cast<C_BaseProjector const*>( GetMoveParent() );

	// If a sound origin was requested
	bool didFindOrigin = false;
	if( pProjector != NULL && info.pOrigin != NULL )
	{
		CUtlVector<Vector> soundOrigins;

		// Ensure enough space for three segments (the maximum in coop, assuming no recursion)
		soundOrigins.EnsureCapacity(3);

		for( C_BaseProjectedEntity const* pProjectedEntity = pProjector->GetFirstProjectedEntity();
			 pProjectedEntity != NULL;
			 pProjectedEntity = pProjectedEntity->m_hChildSegment )
		{
			// If the entity is in the PVS
			if( !pProjectedEntity->IsDormant() )
			{
				// Find the closest point and angles
				soundOrigins.AddToTail( ClosestPointOnProjectedEntityToPoint( pProjectedEntity, info.info.vListenerOrigin ) );
				didFindOrigin = true;
			}
		}

		if( didFindOrigin )
		{
			*info.pOrigin = soundOrigins.Head();

			if( info.m_pUtlVecMultiOrigins != NULL && soundOrigins.Count() > 1 )
			{
				Vector const* originsBase = soundOrigins.Base();
				int const originsCount = soundOrigins.Count();
				int const multiOriginsCount = info.m_pUtlVecMultiOrigins->Count();
				info.m_pUtlVecMultiOrigins->EnsureCount( multiOriginsCount + originsCount - 1 );
				std::copy( originsBase + 1, originsBase + originsCount, info.m_pUtlVecMultiOrigins->Base() + multiOriginsCount );
			}
		}
	}

	return didFindOrigin;
}

Vector const ClosestPointOnProjectedEntityToPoint( C_BaseProjectedEntity const* pProjected, Vector const& point )
{
	float t = 0.0f;
	Vector closest;
	Vector const& start = pProjected->GetStartPoint();
	Vector const& end = pProjected->GetEndPoint();

	CalcClosestPointOnLine( point, start, end, closest, &t ); 
	if( t <= 0.0f )
		closest = start;
	else if( t >= 1.0f )
		closest = end;

	return closest;
}
