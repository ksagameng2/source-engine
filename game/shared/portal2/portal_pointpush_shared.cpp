//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
	#include "c_portal_pointpush.h"
	#include "c_paintblob.h"
#else
	#include "portal_pointpush.h"
	#include "cpaintblob.h"
#endif

#include "portal_util_shared.h"
#include "portal_base2d_shared.h"
#include "debugoverlay_shared.h"
#include "paint_stream_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


ConVar portal_pointpush_think_rate( "portal_pointpush_think_rate", "0.05f", FCVAR_REPLICATED | FCVAR_CHEAT, "The amount of time between thinks for the portal_pointpush." );
ConVar portal_pointpush_debug( "portal_pointpush_debug", "0", FCVAR_REPLICATED | FCVAR_CHEAT, "Debug the portal_pointpush." );


void CPortal_PointPush::PushThink( void )
{
	//Extend the radius of the point_push through any portals
	PortalRadiusExtensionVector portalRadiusExtensions;
	ExtendRadiusThroughPortals( GetAbsOrigin(), GetAbsAngles(), m_flRadius, portalRadiusExtensions );
	//Push all the entities in the extended radius of the point_push
	for( int i = 0; i < portalRadiusExtensions.Count(); ++i )
	{
		PushAtPoint( portalRadiusExtensions[i].vecOrigin, portalRadiusExtensions[i].vecAngles, portalRadiusExtensions[i].pPortalFrom, portalRadiusExtensions[i].pPortalTo );
	}

#ifdef CLIENT_DLL
	// Set us up for the next think
	SetNextClientThink( gpGlobals->curtime + portal_pointpush_think_rate.GetFloat() );
#else
	// Set us up for the next think
	SetNextThink( gpGlobals->curtime + portal_pointpush_think_rate.GetFloat() );
#endif
}


void CPortal_PointPush::PushAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortalFrom, CPortal_Base2D *pPortalTo )
{
#ifndef CLIENT_DLL

	bool bDebugging = portal_pointpush_debug.GetBool();
	Color debugColor( 0, 255, 255 );
	if( pPortalFrom )
	{
		debugColor = Color( 255, 0, 255 );
	}

	if( bDebugging )
	{
		NDebugOverlay::Sphere( vecOrigin, m_flRadius, debugColor.r(), debugColor.g(), debugColor.b(), false, 0.1f );
		NDebugOverlay::Sphere( vecOrigin, 2.0f, debugColor.r(), debugColor.g(), debugColor.b(), false, 0.1f );
	}

	//Create vortex effects if pushing through a portal
	if( pPortalFrom )
	{
		CreatePortalVortexEffect( vecOrigin, pPortalTo );
	}

	PushEntitiesAtPoint( vecOrigin, vecAngles, pPortalTo );

#endif //!CLIENT_DLL

	PushPaintBlobsAtPoint( vecOrigin, vecAngles, pPortalTo );
}


bool CPortal_PointPush::TestWithinCone( const Vector &vecOrigin, const Vector &vecEndPos, const QAngle &vecAngles, float flMinAngle )
{
	//See if they're within our cone of influence
	Vector vecDirToTarget = ( vecEndPos - vecOrigin );
	VectorNormalize( vecDirToTarget );

	Vector vecDirection;
	AngleVectors( vecAngles, &vecDirection );

	// Test if it's within our cone of influence
	float flDot = DotProduct( vecDirToTarget, vecDirection );
	if ( flDot < flMinAngle )
	{
		return false;
	}

	return true;
}


void CPortal_PointPush::PushPaintBlobsAtPoint( const Vector &vecOrigin, const QAngle &vecAngles, CPortal_Base2D *pPortal )
{
	float flRadiusSqr = m_flRadius * m_flRadius;
	Vector vecPushPoint = vecOrigin;

	//For all the paint streams
	for ( int i = 0; i < IPaintStreamAutoList::AutoList().Count(); ++i )
	{
		//Get each paint stream
		CPaintStream* pStream = static_cast< CPaintStream* >( IPaintStreamAutoList::AutoList()[i] );

		if( pStream == NULL )
		{
			continue;
		}

		//Get all the blobs in the paint stream
		int numBlobs = pStream->GetBlobsCount();
		for( int j = 0; j < numBlobs; ++j )
		{
			CPaintBlob *pBlob = pStream->GetBlob( j );

			//Don't check this blob if
			if( pBlob == NULL || //the blob doesn't exist
				pBlob->IsStreaking() ) //the blob is streaking
			{
				continue;
			}

			//Check if the blob is within the range of this point_push
			Vector vecBlobPos = pBlob->GetPosition();
			float flDistSqr = vecBlobPos.DistToSqr( vecPushPoint );
			if( flDistSqr > flRadiusSqr )
			{
				continue;
			}

			//Check if the blob is within the cone of influence for the point_push
			if( m_flConeOfInfluence != 0.0f )
			{
				float flMinAngle = cos( DEG2RAD( m_flConeOfInfluence ) );
				if( !TestWithinCone( vecOrigin, vecBlobPos, vecAngles, flMinAngle ) )
					continue;
			}

			// Clip to our portal bounds if we're moving through one
			if( pPortal )
			{
				if( !TestWithinCone( pPortal->GetAbsOrigin(), vecBlobPos, pPortal->GetAbsAngles(), 0.0f ) )
					continue;
			}

			//Push this blob
			Vector vecOldBlobVelocity = pBlob->GetVelocity();
			Vector vecPushDir = vecBlobPos - vecPushPoint;
			float flDist = VectorNormalize( vecPushDir );

			float flFalloff = 1.0f;/*( HasSpawnFlags( SF_PUSH_NO_FALLOFF ) ) ? 1.0f :*/ RemapValClamped( flDist, m_flRadius, m_flRadius * 0.25f, 0.0f, 1.0f );

			Vector vecPushVelocity = m_flMagnitude * vecPushDir * flFalloff;
			pBlob->SetVelocity( vecOldBlobVelocity + vecPushVelocity );
		}
	}
}
