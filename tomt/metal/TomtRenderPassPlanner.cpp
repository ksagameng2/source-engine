#include "metal/TomtRenderPassPlanner.h"
#include "metal/TomtPerf.h"

#include <Metal/Metal.hpp>

TomtRenderPassPlanner &TomtRenderPassPlanner::Instance()
{
	static TomtRenderPassPlanner s_instance;
	return s_instance;
}

void TomtRenderPassPlanner::QueueFullClear( MTL::RenderPassDescriptor *pass,
	bool color, unsigned long colorValue,
	bool depth, float depthValue,
	bool stencil, unsigned int stencilValue )
{
	if ( !pass || !( color || depth || stencil ) )
		return;

	if ( m_pending.pass != pass )
	{
		m_pending.Reset();
		m_pending.pass = pass;
	}

	if ( color )
	{
		const double scale = 1.0 / 255.0;
		m_pending.color = true;
		m_pending.colorValue[0] = ( ( colorValue >> 16 ) & 255 ) * scale;
		m_pending.colorValue[1] = ( ( colorValue >> 8 ) & 255 ) * scale;
		m_pending.colorValue[2] = ( colorValue & 255 ) * scale;
		m_pending.colorValue[3] = ( ( colorValue >> 24 ) & 255 ) * scale;
	}
	if ( depth )
	{
		m_pending.depth = true;
		m_pending.depthValue = depthValue;
	}
	if ( stencil )
	{
		m_pending.stencil = true;
		m_pending.stencilValue = stencilValue;
	}
}

bool TomtRenderPassPlanner::ApplyPendingClear( MTL::RenderPassDescriptor *pass )
{
	if ( !pass || !m_pending.HasAny() || m_pending.pass != pass )
		return false;

	m_savedValid = true;
	for ( unsigned i = 0; i < 4; ++i )
	{
		auto *att = pass->colorAttachments()->object( i );
		m_savedColorLoad[i] = static_cast<int>( att->loadAction() );
		if ( m_pending.color && att->texture() )
		{
			att->setClearColor( MTL::ClearColor(
				m_pending.colorValue[0],
				m_pending.colorValue[1],
				m_pending.colorValue[2],
				m_pending.colorValue[3] ) );
			att->setLoadAction( MTL::LoadActionClear );
		}
	}

	auto *depthAtt = pass->depthAttachment();
	m_savedDepthLoad = static_cast<int>( depthAtt->loadAction() );
	if ( m_pending.depth && depthAtt->texture() )
	{
		depthAtt->setClearDepth( m_pending.depthValue );
		depthAtt->setLoadAction( MTL::LoadActionClear );
	}

	auto *stencilAtt = pass->stencilAttachment();
	m_savedStencilLoad = static_cast<int>( stencilAtt->loadAction() );
	if ( m_pending.stencil && stencilAtt->texture() )
	{
		stencilAtt->setClearStencil( m_pending.stencilValue );
		stencilAtt->setLoadAction( MTL::LoadActionClear );
	}

	m_pending.Reset();
	return true;
}

void TomtRenderPassPlanner::RestoreLoadActions( MTL::RenderPassDescriptor *pass )
{
	if ( !pass || !m_savedValid )
		return;

	for ( unsigned i = 0; i < 4; ++i )
		pass->colorAttachments()->object( i )->setLoadAction( static_cast<MTL::LoadAction>( m_savedColorLoad[i] ) );
	pass->depthAttachment()->setLoadAction( static_cast<MTL::LoadAction>( m_savedDepthLoad ) );
	pass->stencilAttachment()->setLoadAction( static_cast<MTL::LoadAction>( m_savedStencilLoad ) );
	m_savedValid = false;
}

void TomtRenderPassPlanner::FlushPendingClear( MTL::CommandBuffer *cmdBuf, MTL::RenderPassDescriptor *pass )
{
	if ( !cmdBuf || !pass || !HasPendingClearFor( pass ) )
		return;

	bool hasAttachment = pass->depthAttachment()->texture() != nullptr || pass->stencilAttachment()->texture() != nullptr;
	for ( unsigned i = 0; i < 4 && !hasAttachment; ++i )
	{
		if ( pass->colorAttachments()->object( i )->texture() != nullptr )
			hasAttachment = true;
	}
	if ( !hasAttachment )
	{
		m_pending.Reset();
		return;
	}

	if ( ApplyPendingClear( pass ) )
	{
		auto *pool = NS::AutoreleasePool::alloc()->init();
		if ( auto *encoder = cmdBuf->renderCommandEncoder( pass ) )
		{
			encoder->endEncoding();
			++g_tomtPerf.beginPass;
			++g_tomtPerf.endPass;
		}
		pool->release();
		RestoreLoadActions( pass );
	}
}

void TomtRenderPassPlanner::FlushAnyPendingClear( MTL::CommandBuffer *cmdBuf )
{
	if ( cmdBuf && m_pending.HasAny() && m_pending.pass )
		FlushPendingClear( cmdBuf, m_pending.pass );
}

void TomtRenderPassPlanner::InvalidatePass( MTL::RenderPassDescriptor *pass )
{
	if ( m_pending.pass == pass )
		m_pending.Reset();
}

void TomtRenderPassPlanner::RecordPassBreak( TomtPassBreakReason reason )
{
	switch ( reason )
	{
	case TomtPassBreakReason::SRGB:    ++g_tomtPerf.srgbBreaks; break;
	case TomtPassBreakReason::Clear:   ++g_tomtPerf.clearBreaks; break;
	case TomtPassBreakReason::Blit:    ++g_tomtPerf.blitBreaks; break;
	case TomtPassBreakReason::FBO:     ++g_tomtPerf.fboBreaks; break;
	case TomtPassBreakReason::Query:   ++g_tomtPerf.queryBreaks; break;
	case TomtPassBreakReason::Detach:  ++g_tomtPerf.detachBreaks; break;
	case TomtPassBreakReason::Resolve: ++g_tomtPerf.resolveBreaks; break;
	case TomtPassBreakReason::Present: ++g_tomtPerf.presentBreaks; break;
	case TomtPassBreakReason::None:
	default:
		break;
	}
}
