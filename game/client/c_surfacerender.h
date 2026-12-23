//========= Copyright © 1996-2007, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_SURFACERENDER_H
#define C_SURFACERENDER_H

#if defined( _WIN32 )
#pragma once
#endif

#ifdef USE_BLOBULATOR

#include "../../common/blobulator/implicit/impdefines.h"
#include "../../common/blobulator/implicit/imprenderer.h"
#include "../../common/blobulator/implicit/imptiler.h"
#include "../../common/blobulator/implicit/userfunctions.h"

void Surface_Draw( IClientRenderable *pClientRenderable, const Vector &vecRenderOrigin, IMaterial *pMaterial, float flCubeWidth, bool bSurfaceNoParticleCull = false );

void Surface_SafeLightCubeUpdate( const Vector &vecRenderOrigin, Vector4D *cachedCubeColours );


extern CUtlVector< ImpParticleWithFourInterpolants, CUtlMemoryAligned< ImpParticleWithFourInterpolants, 16 > > g_SurfaceRenderParticles;
extern const QAngle g_SurfaceRenderAnglesAngles;

#endif


#endif // C_SURFACERENDER_H
