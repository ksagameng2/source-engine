//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//=============================================================================//
#ifndef C_PORTAL_BEAM_HELPER_H
#define C_PORTAL_BEAM_HELPER_H
#ifdef _WIN32
#pragma once
#endif

#include "beam_shared.h"

class C_PortalBeamHelper
{
public:
	DECLARE_CLASS_NOBASE( C_PortalBeamHelper );

	C_PortalBeamHelper();
	~C_PortalBeamHelper();

	void Init( CBeam* pBeamTemplate );

	void TurnOn();
	void TurnOff();

	int BeamCount() const { return m_beams.Count(); }
	CBeam* GetBeam( int i );
	CBeam* GetFirstBeam();
	CBeam* GetLastBeam();

	void UpdatePoints( const Vector& vStartPoint, const Vector& vEndPoint, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t* tr = NULL );
	void UpdatePointDirection( const Vector& vStartPoint, const Vector& vDirection, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t* tr = NULL );
private:
	CBeam* m_pBeamTemplate;

	CBeam* CreateBeam();
	CUtlVector< CBeam* > m_beams;
};


#endif
