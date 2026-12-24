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
// cglmquery.cpp
//
//===============================================================================

#define DONT_DEFINE_BOOL
#include "dbg.h"
#include "togl/rendermechanism.h"
#include "metal/TomtPerf.h"
#include "metal/TomtRenderPassPlanner.h"
#include <cstring>
#include <deque>
#include <unordered_map>

namespace
{
static constexpr uint32_t kTomtVisBufferSlots = 1024;
static MTL::Buffer *s_sharedVisBuffer = nullptr;
static std::deque<uint32_t> s_freeVisSlots;
static std::unordered_map<CGLMQuery *, uint32_t> s_querySlots;
static std::unordered_map<CGLMQuery *, MTL::CommandBuffer *> s_queryCmdBuffers;
static CGLMQuery *s_activeVisQuery = nullptr;
static MTL::Buffer *s_activeVisBuffer = nullptr;
static NS::UInteger s_activeVisOffset = 0;

static MTL::Buffer *TomtEnsureSharedVisBuffer()
{
	if ( !s_sharedVisBuffer )
	{
		s_sharedVisBuffer = g_pMetalRenderer->GenBuffer(
			kTomtVisBufferSlots * sizeof( uint64_t ),
			MTL::ResourceStorageModeShared );
		if ( s_sharedVisBuffer )
		{
			memset( s_sharedVisBuffer->contents(), 0, kTomtVisBufferSlots * sizeof( uint64_t ) );
			s_freeVisSlots.clear();
			for ( uint32_t i = 0; i < kTomtVisBufferSlots; ++i )
				s_freeVisSlots.push_back( i );
		}
	}
	return s_sharedVisBuffer;
}

static bool TomtAllocVisSlot( CGLMQuery *query, uint32_t &outSlot )
{
	if ( !TomtEnsureSharedVisBuffer() || s_freeVisSlots.empty() )
		return false;
	outSlot = s_freeVisSlots.front();
	s_freeVisSlots.pop_front();
	s_querySlots[query] = outSlot;
	return true;
}

static void TomtFreeVisSlot( CGLMQuery *query )
{
	auto it = s_querySlots.find( query );
	if ( it != s_querySlots.end() )
	{
		// Push to the back of the FIFO to avoid reusing a slot while an earlier command buffer is in flight.
		s_freeVisSlots.push_back( it->second );
		s_querySlots.erase( it );
	}
}

static void TomtReleaseQueryCmdBuffer( CGLMQuery *query )
{
	auto it = s_queryCmdBuffers.find( query );
	if ( it != s_queryCmdBuffers.end() )
	{
		if ( it->second )
			it->second->release();
		s_queryCmdBuffers.erase( it );
	}
}
}

void TomtPrepareActiveOcclusionQueryForPass( MTL::RenderPassDescriptor *pass )
{
	if ( s_activeVisQuery && s_activeVisBuffer && pass && pass->visibilityResultBuffer() != s_activeVisBuffer )
		pass->setVisibilityResultBuffer( s_activeVisBuffer );
}

void TomtReapplyActiveOcclusionQuery( MTL::RenderCommandEncoder *encoder )
{
	if ( s_activeVisQuery && s_activeVisBuffer && encoder )
		encoder->setVisibilityResultMode( MTL::VisibilityResultModeCounting, s_activeVisOffset );
}

#ifndef _WIN32
	#include <unistd.h>
#endif

// memdbgon -must- be the last include file in a .cpp file.
#include "tier0/memdbgon.h"

//===============================================================================

// http://www.opengl.org/registry/specs/ARB/occlusion_query.txt
// Workaround for "Calling either GenQueriesARB or DeleteQueriesARB while any query of any target is active causes an INVALID_OPERATION error to be generated."
uint CGLMQuery::s_nTotalOcclusionQueryCreatesOrDeletes;

extern ConVar gl_errorcheckall;
extern ConVar gl_errorcheckqueries;
extern ConVar gl_errorchecknone;

// how many microseconds to wait after a failed query-available test
// presently on MTGL this doesn't happen, but it could change, keep this handy
ConVar  gl_nullqueries( "gl_nullqueries", "0" );


//===============================================================================

CGLMQuery::CGLMQuery( GLMContext *ctx, GLMQueryParams *params )
{
	m_ctx = ctx;
	m_params = *params;

	m_name				=	0;
	m_syncobj			=	0;

	m_started = m_stopped = m_done = false;
	m_nullQuery = false;

	switch(m_params.m_type)
	{
		case EOcclusion:
		{
			uint32_t slot = 0;
			if ( !TomtAllocVisSlot( this, slot ) )
			{
				// Fallback to a dedicated 8-byte buffer only if the shared pool is exhausted.
				m_name = g_pMetalRenderer->GenBuffer(sizeof(uint64_t), MTL::ResourceStorageModeShared);
			}
			s_nTotalOcclusionQueryCreatesOrDeletes++;
			GLMPRINTF(("-A-      CGLMQuery(OQ) created name %d", m_name));
		}
		break;

		case EFence:
			Assert(0);
		break;
	}
}

CGLMQuery::~CGLMQuery()
{
	GLMPRINTF(("-A-> ~CGLMQuery"));

	if ( s_activeVisQuery == this )
	{
		s_activeVisQuery = nullptr;
		s_activeVisBuffer = nullptr;
		s_activeVisOffset = 0;
	}

	TomtReleaseQueryCmdBuffer( this );

	switch(m_params.m_type)
	{
		case EOcclusion:
		{
			GLMPRINTF(("-A-      ~CGLMQuery(OQ) deleting name %d", m_name));
			TomtFreeVisSlot( this );
			if ( m_name )
				m_name->release();
			s_nTotalOcclusionQueryCreatesOrDeletes++;
		}
		break;

		case EFence:
		{
			Assert(0);
		}
		break;
	}

	m_name = 0;
	m_syncobj = 0;

	GLMPRINTF(("-A-< ~CGLMQuery"));
}

void	CGLMQuery::Start( void )		// "start counting"
{
	TomtReleaseQueryCmdBuffer( this );
	m_nullQuery = (gl_nullqueries.GetInt() != 0);	// latch value for remainder of query life

	m_started = true;
	m_stopped = false;
	m_done = false;

	switch(m_params.m_type)
	{
		case EOcclusion:
		{
			if (m_nullQuery)
			{
				// do nothing..
			}
			else
			{
				MTL::RenderPassDescriptor *pass = m_ctx->GetCurrentRenderPassDesc();
				if ( pass )
				{
					MTL::Buffer *visBuffer = nullptr;
					NS::UInteger visOffset = 0;

					auto slotIt = s_querySlots.find( this );
					if ( slotIt != s_querySlots.end() && s_sharedVisBuffer )
					{
						visBuffer = s_sharedVisBuffer;
						visOffset = static_cast<NS::UInteger>( slotIt->second ) * sizeof( uint64_t );
						static_cast<uint64_t *>( visBuffer->contents() )[slotIt->second] = 0;
					}
					else if ( m_name )
					{
						visBuffer = m_name;
						visOffset = 0;
						memset( m_name->contents(), 0, sizeof( uint64_t ) );
					}

					if ( visBuffer )
					{
						s_activeVisQuery = this;
						s_activeVisBuffer = visBuffer;
						s_activeVisOffset = visOffset;
						if ( pass->visibilityResultBuffer() != visBuffer )
						{
							if ( m_ctx->GetCurrentPassEncoder() )
								TomtRenderPassPlanner::RecordPassBreak( TomtPassBreakReason::Query );
							m_ctx->EndRenderPass();
							pass->setVisibilityResultBuffer( visBuffer );
						}
						if ( MTL::RenderCommandEncoder *encoder = m_ctx->BeginRenderPass() )
						{
							encoder->setVisibilityResultMode( MTL::VisibilityResultModeCounting, visOffset );
						}
						else
						{
							s_activeVisQuery = nullptr;
							s_activeVisBuffer = nullptr;
							s_activeVisOffset = 0;
							m_nullQuery = true;
						}
					}
					else
					{
						m_nullQuery = true;
					}
				}
				else
				{
					m_nullQuery = true;
				}
			}
		}
		break;

		case EFence:
			Assert(0);
		break;
	}
}

void	CGLMQuery::Stop( void )			// "stop counting"
{
	Assert(m_started);

	if ( m_stopped )
		return;

	switch(m_params.m_type)
	{
		case EOcclusion:
		{
			if (m_nullQuery)
			{
				// do nothing..
			}
			else
			{
				if ( s_activeVisQuery == this )
				{
					s_activeVisQuery = nullptr;
					s_activeVisBuffer = nullptr;
					s_activeVisOffset = 0;
				}
				if ( MTL::RenderCommandEncoder *encoder = m_ctx->GetCurrentPassEncoder() )
					encoder->setVisibilityResultMode( MTL::VisibilityResultModeDisabled, 0 );
				if ( MTL::CommandBuffer *cb = g_pMetalRenderer->CommandBuffer() )
				{
					TomtReleaseQueryCmdBuffer( this );
					s_queryCmdBuffers.emplace( this, cb->retain() );
				}
			}
		}
		break;

		case EFence:
			// nop - you don't "end" a fence, you just test it and/or finish it out in Complete
		break;
	}

	m_stopped = true;
}

bool	CGLMQuery::IsDone( void )
{
	Assert(m_started);
	Assert(m_stopped);

	if ( m_nullQuery )
		return true;

	auto it = s_queryCmdBuffers.find( this );
	if ( it != s_queryCmdBuffers.end() && it->second )
		return it->second->status() >= MTL::CommandBufferStatusCompleted;
	return true;
}

void	CGLMQuery::Complete( uint *result )
{
	uint64_t resultval = 0;

	// blocking call if not done
	Assert(m_started);
	Assert(m_stopped);

	switch(m_params.m_type)
	{
		case EOcclusion:
		{
			if (m_nullQuery)
			{
				m_done = true;
				resultval = 0;
			}
			else
			{
				auto it = s_queryCmdBuffers.find( this );
				if ( it != s_queryCmdBuffers.end() && it->second )
				{
					MTL::CommandBuffer *cb = it->second;
					if ( cb->status() == MTL::CommandBufferStatusCommitted || cb->status() == MTL::CommandBufferStatusScheduled )
					{
						++g_tomtPerf.queryWaitCount;
						TomtPerfScopeTimer qTimer( g_tomtPerf.queryWaitUs );
						cb->waitUntilCompleted();
					}
				}
				auto slotIt = s_querySlots.find( this );
				if ( slotIt != s_querySlots.end() && s_sharedVisBuffer )
				{
					resultval = static_cast<uint64_t *>( s_sharedVisBuffer->contents() )[slotIt->second];
				}
				else if ( m_name )
				{
					memcpy( &resultval, m_name->contents(), sizeof( uint64_t ) );
				}
				m_done = true;
			}
			TomtReleaseQueryCmdBuffer( this );
		}
		break;

		case EFence:
			m_done = false;
		break;
	}

	Assert( m_done );

	// reset state for re-use - i.e. you have to call Complete if you want to re-use the object
	m_started = m_stopped = m_done = false;

	if (result)	// caller may pass NULL if not interested in result, for example to clear a fence
	{
		*result = resultval;
	}
}

// accessors for the started/stopped state
bool	CGLMQuery::IsStarted	( void )
{
	return m_started;
}

bool	CGLMQuery::IsStopped	( void )
{
	return m_stopped;
}
