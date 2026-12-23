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
// cglmfbo.cpp
//
//===============================================================================

#include "appframework/MetalRenderer.h"
#include "metal/TomtRenderPassPlanner.h"
#include "togl/rendermechanism.h"
#include "convar.h"

// memdbgon -must- be the last include file in a .cpp file.
#include "tier0/memdbgon.h"
#include "tomt/linuxwin/cglmtex.h"

CGLMFBO::CGLMFBO( GLMContext *ctx )
{
	m_ctx = ctx;
	m_ctx->CheckCurrent();
	
	m_name = MTL::RenderPassDescriptor::alloc()->init();	
	m_bSRGBViewsDirty = true;
	
	memset( m_attach, 0, sizeof( m_attach ) );
}


CGLMFBO::~CGLMFBO( )
{
	m_ctx->CheckCurrent();

	// detach all known attached textures first... necessary ?
	for( int index = 0; index < kAttCount; index++)
	{
		if (m_attach[ index ].m_tex)
		{
			TexDetach( (EGLMFBOAttachment)index );
		}
	}
	
	m_name->release();
	
	m_name = NULL;
	m_ctx = NULL;
}

static ConVar tomt_tbdr_msaa_resolve_only( "tomt_tbdr_msaa_resolve_only", "0", 0, "Use StoreActionMultisampleResolve instead of StoreAndMultisampleResolve for MSAA color attachments (unsafe when a render pass breaks on an MSAA FBO)" );
static ConVar tomt_tbdr_depth_dontcare( "tomt_tbdr_depth_dontcare", "0", 0, "Use StoreActionDontCare for depth/stencil attachments (experimental TBDR test; may break multi-pass depth/portals)" );

void	CGLMFBO::TexAttach( GLMFBOTexAttachParams *params, EGLMFBOAttachment attachIndex, GLenum fboBindPoint )
{
	// force our parent context to be current
	m_ctx->MakeCurrent();

	// bind to context (will cause FBO object creation on first use)
	m_ctx->BindFBOToCtx( this, fboBindPoint );
	
	CGLMTex *tex = params->m_tex;
	TexDetach( attachIndex, fboBindPoint );
	if ( !tex )
		return;

	const bool multisampled = tex->m_rboName && fboBindPoint != GL_READ_FRAMEBUFFER_EXT;
	auto *attachmentTexture = multisampled ? tex->m_rboName : tex->m_texName;
	const MTL::StoreAction depthStencilStore = tomt_tbdr_depth_dontcare.GetBool() ? MTL::StoreActionDontCare : MTL::StoreActionStore;
	if ( attachIndex == kAttDepth || attachIndex == kAttDepthStencil )
	{
		auto *depth = m_name->depthAttachment();
		depth->setTexture( attachmentTexture );
		depth->setLoadAction( MTL::LoadActionLoad );
		depth->setStoreAction( depthStencilStore );
	}
	if ( attachIndex == kAttStencil || attachIndex == kAttDepthStencil )
	{
		auto *stencil = m_name->stencilAttachment();
		stencil->setTexture( attachmentTexture );
		stencil->setLoadAction( MTL::LoadActionLoad );
		stencil->setStoreAction( depthStencilStore );
	}
	if ( attachIndex >= kAttColor0 && attachIndex <= kAttColor3 )
	{
		auto *color = m_name->colorAttachments()->object( attachIndex );
		color->setTexture( attachmentTexture );
		color->setLevel( multisampled ? 0 : params->m_mip );
		color->setSlice( multisampled ? 0 : params->m_face );
		color->setDepthPlane( multisampled ? 0 : params->m_zslice );
		color->setLoadAction( MTL::LoadActionLoad );
		const MTL::StoreAction msaaStore = tomt_tbdr_msaa_resolve_only.GetBool()
			? MTL::StoreActionMultisampleResolve
			: MTL::StoreActionStoreAndMultisampleResolve;
		color->setStoreAction( multisampled ? msaaStore : MTL::StoreActionStore );
		color->setResolveTexture( multisampled ? tex->m_texName : nullptr );
	}

	// log the attached tex
	m_attach[ attachIndex ] = *params;
	m_bSRGBViewsDirty = true;
	
	// indicate that the tex has been bound to an RT
	tex->m_rtAttachCount++;
}

void	CGLMFBO::TexDetach( EGLMFBOAttachment attachIndex, GLenum fboBindPoint )
{
	// force our parent context to be current
	m_ctx->MakeCurrent();

	// bind to context (will cause FBO object creation on first use)
	m_ctx->BindFBOToCtx( this, fboBindPoint );

	if (m_attach[ attachIndex ].m_tex)
	{
		CGLMTex			*tex = m_attach[ attachIndex ].m_tex;
		if ( m_ctx->GetCurrentPassEncoder() )
			TomtRenderPassPlanner::RecordPassBreak( TomtPassBreakReason::Detach );
		m_ctx->EndRenderPass();
		TomtRenderPassPlanner::Instance().FlushPendingClear( g_pMetalRenderer->CommandBuffer(), m_name );
		if ( attachIndex == kAttDepth || attachIndex == kAttDepthStencil )
			m_name->depthAttachment()->setTexture( nullptr );
		if ( attachIndex == kAttStencil || attachIndex == kAttDepthStencil )
			m_name->stencilAttachment()->setTexture( nullptr );
		if ( attachIndex >= kAttColor0 && attachIndex <= kAttColor3 )
		{
			auto *color = m_name->colorAttachments()->object( attachIndex );
			color->setTexture( nullptr );
			color->setResolveTexture( nullptr );
		}

		// un-log the attached tex
		memset( &m_attach[ attachIndex ], 0, sizeof( m_attach[0] ) );
		m_bSRGBViewsDirty = true;
		
		// drop the RT attach count
		tex->m_rtAttachCount--;
	}
	else
	{
		//Debugger(); // odd, but not harmful - typ comes from D3D code passing NULL into SetRenderTarget
	}
}

void CGLMFBO::TexScrub( CGLMTex *tex )
{
	// see if it's attached anywhere
	for( int attachIndex = 0; attachIndex < kAttCount; attachIndex++ )
	{
		if (m_attach[ attachIndex ].m_tex == tex)
		{
			// blammo
			TexDetach( (EGLMFBOAttachment)attachIndex, GL_DRAW_FRAMEBUFFER_EXT );
		}
	}
}


bool	CGLMFBO::IsReady( void )
{
	bool result = false;
	
	// ensure our parent context is current
	m_ctx->CheckCurrent();
	
	// bind to context (will cause FBO object creation on first use)
	m_ctx->BindFBOToCtx( this );

	return true;
}
