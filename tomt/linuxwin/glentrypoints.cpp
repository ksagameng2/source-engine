//========= Copyright Valve Corporation, All rights reserved. ============//
//                       TOGL CODE LICENSE
//
//  Copyright 2011-2014 Valve Corporation
//  All Rights Reserved.
//
//  Permission is hereby granted, free of charge, to any person obtaining a copy
//  of this software and associated documentation files (the "Software"), to deal
//  in the Software without restriction, including without limitation the rights
//  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//  copies of the Software, and to permit persons to whom the Software is
//  furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//  THE SOFTWARE.
//
// glentrypoints.cpp
//
//=============================================================================//
// Immediately include gl.h, etc. here to avoid compilation warnings.

#include "../appframework/MetalRenderer.h"
#include "filesystem.h"
#include "tier1.h"
#include "tier2/tier2.h"
#include "togl/rendermechanism.h"

#if (defined(_LINUX) || defined(PLATFORM_BSD)) && !defined(__ANDROID__)
#include <GL/glx.h>
#endif

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

#if !defined(DX_TO_GL_ABSTRACTION)
#error
#endif

#if defined(APPLE) || defined(LINUX) || (defined (WIN32) && defined( DX_TO_GL_ABSTRACTION )) || defined(PLATFORM_BSD)
	#include "appframework/ilaunchermgr.h"
	ILauncherMgr *g_pLauncherMgr = NULL;
#endif

COpenGLEntryPoints *gGL = NULL;
GL_GetProcAddressCallbackFunc_t gGL_GetProcAddressCallback = NULL;

COpenGLEntryPoints *GetOpenGLEntryPoints(GL_GetProcAddressCallbackFunc_t callback)
{
	if (gGL == NULL)
	{
		gGL_GetProcAddressCallback = callback;
		gGL = new COpenGLEntryPoints();

	}
	return gGL;
}

void ClearOpenGLEntryPoints()
{
	if ( gGL )
	{
		gGL->ClearEntryPoints();
	}
}

COpenGLEntryPoints *ToGLConnectLibraries( CreateInterfaceFn factory )
{
	ConnectTier1Libraries( &factory, 1 );
	ConVar_Register();
	ConnectTier2Libraries( &factory, 1 );

	if ( !g_pFullFileSystem )
	{
		Warning( "ToGL was unable to access the required interfaces!\n" );
	}

	// NOTE! : Overbright is 1.0 so that Hammer will work properly with the white bumped and unbumped lightmaps.
	MathLib_Init( 2.2f, 2.2f, 0.0f, 2.0f );

	#if defined( USE_SDL )
		g_pLauncherMgr = (ILauncherMgr *)factory( SDLMGR_INTERFACE_VERSION, NULL );
	#endif

	return gGL;
}

void ToGLDisconnectLibraries()
{
	DisconnectTier2Libraries();
	ConVar_Unregister();
	DisconnectTier1Libraries();
}

void *VoidFnPtrLookup_GlMgr( const char *name, bool &okay, const bool required, void *fallback )
{
	if ( gGL_GetProcAddressCallback )
		return gGL_GetProcAddressCallback( name, okay, required, fallback );

	okay = fallback != nullptr;
	return fallback;
}

COpenGLEntryPoints::COpenGLEntryPoints()
	: m_nTotalGLCycles( 0 )
	, m_nTotalGLCalls( 0 )
	, m_nOpenGLVersionMajor( 0 )
	, m_nOpenGLVersionMinor( 0 )
	, m_nOpenGLVersionPatch( 0 )
	, m_bHave_OpenGL( false )
	, m_pGLDriverStrings{}
	, m_nDriverProvider( cGLDriverProviderUnknown )
#define GL_EXT(x,glmajor,glminor) , m_bHave_##x( false )
#define GL_FUNC(ext,req,ret,fn,arg,call) , fn( #fn, GLFunctionAvailability::Unavailable )
#define GL_FUNC_VOID(ext,req,fn,arg,call) , fn( #fn, GLFunctionAvailability::Unavailable )
#include "togl/glfuncs.inl"
#undef GL_FUNC_VOID
#undef GL_FUNC
#undef GL_EXT
{
    const char* metalTier = "Metal 2";
    if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyMetal4)) {
        metalTier = "Metal 4";
    } else if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyMetal3)) {
        metalTier = "Metal 3";
    }

    const char* family = "Legacy";
    if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyApple9))      family = "Apple9";
    else if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyApple8)) family = "Apple8";
    else if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyApple7)) family = "Apple7";
    else if (g_pMetalRenderer->GetDevice()->supportsFamily(MTL::GPUFamilyMac2))   family = "Mac2";

	Msg( "Metal: %s, %s\n", metalTier, family );
}

COpenGLEntryPoints::~COpenGLEntryPoints()
{
	//stub for now
}

void COpenGLEntryPoints::ClearEntryPoints()
{
#define GL_EXT(x,glmajor,glminor) m_bHave_##x = false;
#define GL_FUNC(ext,req,ret,fn,arg,call) fn.Reset();
#define GL_FUNC_VOID(ext,req,fn,arg,call) fn.Reset();
#include "togl/glfuncs.inl"
#undef GL_FUNC_VOID
#undef GL_FUNC
#undef GL_EXT
}
// Turn off memdbg macros (turned on up top) since this is included like a header
#include "tier0/memdbgoff.h"



