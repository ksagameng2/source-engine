#include "metal/TomtUploadRing.h"
#include "metal/TomtPerf.h"
#include "appframework/MetalRenderer.h"

#include <Metal/Metal.hpp>

TomtUploadRing &TomtUploadRing::Instance()
{
	static TomtUploadRing s_instance;
	return s_instance;
}

MTL::Buffer *TomtUploadRing::AcquireBuffer( size_t size )
{
	if ( size == 0 )
		return nullptr;

	auto it = m_freePool.find( size );
	if ( it != m_freePool.end() && !it->second.empty() )
	{
		MTL::Buffer *buf = it->second.back();
		it->second.pop_back();
		return buf;
	}

	MTL::Buffer *newBuf = g_pMetalRenderer->GenBuffer( static_cast<uint>( size ), MTL::ResourceStorageModeShared );
	if ( newBuf )
	{
		++g_tomtPerf.bufAllocCount;
		g_tomtPerf.bufAllocBytes += static_cast<uint64_t>( size );
	}
	return newBuf;
}

void TomtUploadRing::RetireBuffer( MTL::Buffer *buffer, size_t size )
{
	if ( !buffer )
		return;
	m_retired.push_back( { buffer, size, m_frameIndex } );
}

void TomtUploadRing::OnFramePresented()
{
	++m_frameIndex;

	size_t writeIdx = 0;
	for ( size_t i = 0; i < m_retired.size(); ++i )
	{
		const RetiredEntry &entry = m_retired[i];
		if ( m_frameIndex - entry.retireFrame >= kFramesInFlight )
		{
			auto &bucket = m_freePool[entry.size];
			if ( bucket.size() < kMaxPooledPerSize )
			{
				bucket.push_back( entry.buffer );
			}
			else
			{
				entry.buffer->release();
			}
		}
		else
		{
			if ( writeIdx != i )
				m_retired[writeIdx] = entry;
			++writeIdx;
		}
	}
	m_retired.resize( writeIdx );
}

void TomtUploadRing::Clear()
{
	for ( auto &entry : m_retired )
	{
		if ( entry.buffer )
			entry.buffer->release();
	}
	m_retired.clear();

	for ( auto &kv : m_freePool )
	{
		for ( MTL::Buffer *buf : kv.second )
		{
			if ( buf )
				buf->release();
		}
	}
	m_freePool.clear();
}
