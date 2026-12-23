//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//=============================================================================//
#include "cbase.h"
#include "c_portal_beam_helper.h"
#include "c_portal_base2d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

C_PortalBeamHelper::C_PortalBeamHelper() : m_pBeamTemplate( NULL )
{
}

C_PortalBeamHelper::~C_PortalBeamHelper()
{
	m_pBeamTemplate = NULL;

	// Remove beam ent
	for ( int i=0; i<m_beams.Count(); ++i )
	{
		m_beams[i]->Remove();
		m_beams[i] = NULL;
	}
	m_beams.Purge();
}


void C_PortalBeamHelper::Init( CBeam* pBeamTemplate )
{
	AssertMsg( pBeamTemplate, "Invalid beam template" );
	AssertMsg( !m_pBeamTemplate, "Already initialized C_PortalBeamHelper");
	m_pBeamTemplate = pBeamTemplate;
	m_beams.AddToTail( pBeamTemplate );
}


void C_PortalBeamHelper::TurnOn()
{
	for ( int i=0; i<m_beams.Count(); ++i )
	{
		m_beams[i]->RemoveEffects( EF_NODRAW );
	}
}


void C_PortalBeamHelper::TurnOff()
{
	for ( int i=0; i<m_beams.Count(); ++i )
	{
		m_beams[i]->AddEffects( EF_NODRAW );
	}
}


CBeam* C_PortalBeamHelper::CreateBeam()
{
	AssertMsg( m_pBeamTemplate, "Did not initialized C_PortalBeamHelper" );

	CBeam *pBeam = (CBeam *) CBeam::BeamCreate( m_pBeamTemplate->GetModelName(), m_pBeamTemplate->GetWidth() );

	// init all beams
	pBeam->SetType( m_pBeamTemplate->GetType() );
	pBeam->SetBeamFlags( m_pBeamTemplate->GetBeamFlags() );
	pBeam->SetHaloScale( m_pBeamTemplate->GetHaloScale() );
	pBeam->SetWidth( m_pBeamTemplate->GetWidth() );
	pBeam->SetEndWidth( m_pBeamTemplate->GetEndWidth() );
	pBeam->SetFadeLength( m_pBeamTemplate->GetFadeLength() );
	pBeam->SetNoise( m_pBeamTemplate->GetNoise() );
	pBeam->SetColor( m_pBeamTemplate->GetRenderColorR(), m_pBeamTemplate->GetRenderColorG(), m_pBeamTemplate->GetRenderColorB() );
	pBeam->SetBrightness( m_pBeamTemplate->GetBrightness() );
	pBeam->SetFrame( m_pBeamTemplate->GetFrame() );
	pBeam->SetScrollRate( m_pBeamTemplate->GetScrollRate() );
	pBeam->SetHDRColorScale( m_pBeamTemplate->GetHDRColorScale() );

	return pBeam;
}


void C_PortalBeamHelper::UpdatePoints( const Vector& vStartPoint, const Vector& vEndPoint, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t* tr )
{
	Vector vStart = vStartPoint;
	Vector vDir = vEndPoint - vStartPoint;
	vDir.NormalizeInPlace();

	bool bHittingPortal = true;
	bool bHittingPaint = false;
	int nBeams = 0;
	trace_t tempTrace;

	while ( ( bHittingPaint || bHittingPortal ) && nBeams < MAX_BEAM_ENTS )
	{
		// create more beam if neeeded
		if ( nBeams == m_beams.Count() )
		{
			m_beams.AddToTail();
			m_beams[nBeams] = CreateBeam();
		}
		CBeam *pBeam = m_beams[nBeams];

		// if beam went through portal, always do full width
		if ( nBeams > 0 )
		{
			pBeam->SetWidth( m_pBeamTemplate->GetEndWidth() );
			pBeam->SetEndWidth( m_pBeamTemplate->GetEndWidth() );
		}

		Ray_t ray;
		ray.Init( vStart, vStart + MAX_TRACE_LENGTH * vDir );
		UTIL_ClearTrace( tempTrace );
		UTIL_TraceRay( ray, fMask, pTraceFilter, &tempTrace );

		C_Portal_Base2D *pPortal;
		bHittingPaint = false;
		bHittingPortal = UTIL_DidTraceTouchPortals( ray, tempTrace, &pPortal ) && pPortal && pPortal->IsActivedAndLinked();
		if ( bHittingPortal )
		{
			pBeam->SetHaloTexture( 0 );
			pBeam->PointsInit( vStart, tempTrace.endpos );
			pBeam->SetAbsOrigin( vStart );
			pBeam->TurnOff();

			// Transform start point and direction into the new portal's space
			Ray_t rayTransformed;
			UTIL_Portal_RayTransform( pPortal->MatrixThisToLinked(), ray, rayTransformed );
			vDir = rayTransformed.m_Delta;
			VectorNormalize( vDir );
			UTIL_Portal_PointTransform( pPortal->MatrixThisToLinked(), tempTrace.endpos, vStart );
		}
		else
		{
			pBeam->PointsInit( vStart, tempTrace.endpos );
			pBeam->SetAbsOrigin( vStart );
			pBeam->TurnOff();

			bHittingPaint = UTIL_Paint_Reflect( tempTrace, vStart, vDir );
		}

		++nBeams;
	}

	// remove beams
	int nNumRemoved = m_beams.Count() - nBeams;
	for ( int i=m_beams.Count()-1, j=nNumRemoved; i >= 0 && j > 0; --i, --j )
	{
		m_beams[i]->Remove();
		m_beams[i] = NULL;
	}
	m_beams.RemoveMultipleFromTail( nNumRemoved );

	if ( tr )
	{
		*tr = tempTrace;
	}
}

void C_PortalBeamHelper::UpdatePointDirection( const Vector& vStartPoint, const Vector& vDirection, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t* tr )
{
	Vector vEndPoint = vStartPoint + MAX_TRACE_LENGTH * vDirection;
	UpdatePoints( vStartPoint, vEndPoint, fMask, pTraceFilter, tr );
}


CBeam* C_PortalBeamHelper::GetBeam( int i )
{ 
	Assert( i >= 0 && i < m_beams.Count() );
	return m_beams[i];
}


CBeam* C_PortalBeamHelper::GetFirstBeam()
{
	return ( m_beams.Count() ) ? m_beams[0] : NULL;
}


CBeam* C_PortalBeamHelper::GetLastBeam()
{
	return ( m_beams.Count() ) ? GetBeam( m_beams.Count() - 1 ) : NULL;
}
