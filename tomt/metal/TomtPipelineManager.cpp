#include "metal/TomtPipelineManager.h"

#include "metal/TomtPerf.h"
#include "togl/rendermechanism.h"
#include "Metal/MTLDepthStencil.hpp"
#include "Metal/MTLDevice.hpp"
#include "Metal/MTLRenderPipeline.hpp"
#include "Metal/MTLSampler.hpp"
#include "Foundation/NSError.hpp"
#include "Foundation/NSString.hpp"
#include "tier0/dbg.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>

// memdbgon -must- be the last include file in a .cpp file.
#include "tier0/memdbgon.h"

namespace
{
static inline size_t Fnv1aHashBytes( const void *data, size_t len )
{
	const auto *bytes = static_cast<const uint8_t *>( data );
	uint64_t hash = 14695981039346656037ULL;
	size_t i = 0;
	for ( ; i + 8 <= len; i += 8 )
	{
		uint64_t word = 0;
		memcpy( &word, bytes + i, 8 );
		hash ^= word;
		hash *= 1099511628211ULL;
	}
	for ( ; i < len; ++i )
	{
		hash ^= static_cast<uint64_t>( bytes[i] );
		hash *= 1099511628211ULL;
	}
	return static_cast<size_t>( hash );
}

struct PipelineKeyHash
{
	size_t operator()( const TomtPipelineKey &k ) const noexcept
	{
		return Fnv1aHashBytes( &k, sizeof( k ) );
	}
};

struct DepthStencilKeyHash
{
	size_t operator()( const TomtDepthStencilKey &k ) const noexcept
	{
		return Fnv1aHashBytes( &k, sizeof( k ) );
	}
};

struct SamplerKeyHash
{
	size_t operator()( const GLMTexSamplingParams &p ) const noexcept
	{
		uint64_t data[2] = { static_cast<uint64_t>( p.m_bits ), static_cast<uint64_t>( p.m_borderColor ) };
		return Fnv1aHashBytes( data, sizeof( data ) );
	}
};

struct SamplerKeyEqual
{
	bool operator()( const GLMTexSamplingParams &a, const GLMTexSamplingParams &b ) const noexcept
	{
		return a == b;
	}
};

using PipelineSubCache = std::unordered_map<TomtPipelineKey, MTL::RenderPipelineState *, PipelineKeyHash>;

static std::unordered_map<MTL::RenderPipelineDescriptor *, PipelineSubCache> s_pipelineCaches;
static std::unordered_map<TomtDepthStencilKey, MTL::DepthStencilState *, DepthStencilKeyHash> s_depthStencilCache;
static std::unordered_map<GLMTexSamplingParams, MTL::SamplerState *, SamplerKeyHash, SamplerKeyEqual> s_samplerCache;

static MTL::BlendFactor GLToMTLBlendFactor( uint32 factor )
{
	switch ( factor )
	{
	case GL_ZERO: return MTL::BlendFactorZero;
	case GL_ONE: return MTL::BlendFactorOne;
	case GL_SRC_COLOR: return MTL::BlendFactorSourceColor;
	case GL_ONE_MINUS_SRC_COLOR: return MTL::BlendFactorOneMinusSourceColor;
	case GL_SRC_ALPHA: return MTL::BlendFactorSourceAlpha;
	case GL_ONE_MINUS_SRC_ALPHA: return MTL::BlendFactorOneMinusSourceAlpha;
	case GL_DST_COLOR: return MTL::BlendFactorDestinationColor;
	case GL_ONE_MINUS_DST_COLOR: return MTL::BlendFactorOneMinusDestinationColor;
	case GL_DST_ALPHA: return MTL::BlendFactorDestinationAlpha;
	case GL_ONE_MINUS_DST_ALPHA: return MTL::BlendFactorOneMinusDestinationAlpha;
	case GL_SRC_ALPHA_SATURATE: return MTL::BlendFactorSourceAlphaSaturated;
	case GL_CONSTANT_COLOR: return MTL::BlendFactorBlendColor;
	case GL_ONE_MINUS_CONSTANT_COLOR: return MTL::BlendFactorOneMinusBlendColor;
	case GL_CONSTANT_ALPHA: return MTL::BlendFactorBlendAlpha;
	case GL_ONE_MINUS_CONSTANT_ALPHA: return MTL::BlendFactorOneMinusBlendAlpha;
	default: return MTL::BlendFactorOne;
	}
}

static MTL::BlendOperation GLToMTLBlendOp( uint32 op )
{
	switch ( op )
	{
	case GL_FUNC_ADD: return MTL::BlendOperationAdd;
	case GL_FUNC_SUBTRACT: return MTL::BlendOperationSubtract;
	case GL_FUNC_REVERSE_SUBTRACT: return MTL::BlendOperationReverseSubtract;
	case GL_MIN: return MTL::BlendOperationMin;
	case GL_MAX: return MTL::BlendOperationMax;
	default: return MTL::BlendOperationAdd;
	}
}

static MTL::SamplerAddressMode GLToMTLAddressMode( uint32 mode )
{
	switch ( mode )
	{
	case D3DTADDRESS_CLAMP: return MTL::SamplerAddressModeClampToEdge;
	case D3DTADDRESS_BORDER: return MTL::SamplerAddressModeClampToBorderColor;
	case D3DTADDRESS_WRAP:
	default:
		return MTL::SamplerAddressModeRepeat;
	}
}

static MTL::CompareFunction GLToMTLCompareFunc( GLenum func )
{
	switch ( func )
	{
	case GL_NEVER: return MTL::CompareFunctionNever;
	case GL_LESS: return MTL::CompareFunctionLess;
	case GL_EQUAL: return MTL::CompareFunctionEqual;
	case GL_LEQUAL: return MTL::CompareFunctionLessEqual;
	case GL_GREATER: return MTL::CompareFunctionGreater;
	case GL_NOTEQUAL: return MTL::CompareFunctionNotEqual;
	case GL_GEQUAL: return MTL::CompareFunctionGreaterEqual;
	case GL_ALWAYS:
	default:
		return MTL::CompareFunctionAlways;
	}
}

static MTL::StencilOperation GLToMTLStencilOp( GLenum op )
{
	switch ( op )
	{
	case GL_ZERO: return MTL::StencilOperationZero;
	case GL_REPLACE: return MTL::StencilOperationReplace;
	case GL_INCR: return MTL::StencilOperationIncrementClamp;
	case GL_INCR_WRAP: return MTL::StencilOperationIncrementWrap;
	case GL_DECR: return MTL::StencilOperationDecrementClamp;
	case GL_DECR_WRAP: return MTL::StencilOperationDecrementWrap;
	case GL_INVERT: return MTL::StencilOperationInvert;
	case GL_KEEP:
	default:
		return MTL::StencilOperationKeep;
	}
}
} // namespace

TomtPipelineManager &TomtPipelineManager::Instance()
{
	static TomtPipelineManager s_instance;
	return s_instance;
}

MTL::RenderPipelineState *TomtPipelineManager::GetOrCreatePipelineState(
	MTL::Device *device,
	MTL::RenderPipelineDescriptor *descriptor,
	const TomtPipelineKey &key,
	const char *vsName,
	const char *fsName )
{
	if ( !device || !descriptor )
		return nullptr;

	PipelineSubCache &subCache = s_pipelineCaches[descriptor];
	auto it = subCache.find( key );
	if ( it != subCache.end() )
		return it->second;

	MTL::VertexDescriptor *vertexDesc = MTL::VertexDescriptor::vertexDescriptor();
	bool streamUsed[4] = { false, false, false, false };
	for ( int nIndex = 0; nIndex < 16; ++nIndex )
	{
		const MTL::VertexFormat fmt = static_cast<MTL::VertexFormat>( key.vertexAttrFormat[nIndex] );
		if ( fmt == MTL::VertexFormatInvalid )
			continue;
		const uint nStreamIndex = key.vertexAttrBuffer[nIndex];
		if ( nStreamIndex >= 4 )
			continue;
		auto *attr = vertexDesc->attributes()->object( nIndex );
		attr->setFormat( fmt );
		attr->setOffset( key.vertexAttrOffset[nIndex] );
		attr->setBufferIndex( nStreamIndex );
		streamUsed[nStreamIndex] = true;
	}
	for ( uint s = 0; s < 4; ++s )
	{
		if ( !streamUsed[s] )
			continue;
		auto *layout = vertexDesc->layouts()->object( s );
		layout->setStride( key.vertexStride[s] );
		layout->setStepFunction( MTL::VertexStepFunctionPerVertex );
	}

	descriptor->setVertexDescriptor( vertexDesc );
	descriptor->setSampleCount( key.sampleCount ? key.sampleCount : 1 );
	descriptor->setAlphaToCoverageEnabled( key.alphaToCoverage );
	descriptor->setDepthAttachmentPixelFormat( key.depthFormat );
	descriptor->setStencilAttachmentPixelFormat( key.stencilFormat );

	const MTL::BlendFactor srcFactor = GLToMTLBlendFactor( key.blendSrcFactor );
	const MTL::BlendFactor dstFactor = GLToMTLBlendFactor( key.blendDstFactor );
	const MTL::BlendOperation blendOp = GLToMTLBlendOp( key.blendEquation );

	for ( unsigned i = 0; i < 4; ++i )
	{
		auto *att = descriptor->colorAttachments()->object( i );
		att->setPixelFormat( key.colorFormats[i] );
		att->setWriteMask( key.colorWriteMasks[i] );
		if ( key.colorFormats[i] != MTL::PixelFormatInvalid )
		{
			att->setBlendingEnabled( key.blendEnable );
			att->setRgbBlendOperation( blendOp );
			att->setAlphaBlendOperation( blendOp );
			att->setSourceRGBBlendFactor( srcFactor );
			att->setDestinationRGBBlendFactor( dstFactor );
			att->setSourceAlphaBlendFactor( srcFactor );
			att->setDestinationAlphaBlendFactor( dstFactor );
		}
	}

	NS::Error *error = nullptr;
	MTL::RenderPipelineState *state = nullptr;
	{
		++g_tomtPerf.pipeCompileCount;
		TomtPerfScopeTimer pipeTimer( g_tomtPerf.pipeCompileUs );
		state = device->newRenderPipelineState( descriptor, &error );
	}

	if ( !state )
	{
		Warning( "TOMT: Failed to create pipeline state (%s + %s): %s\n",
			vsName ? vsName : "?",
			fsName ? fsName : "?",
			error ? error->localizedDescription()->utf8String() : "unknown error" );
	}

	subCache.emplace( key, state );
	return state;
}

void TomtPipelineManager::ReleasePipelinesForDescriptor( MTL::RenderPipelineDescriptor *descriptor )
{
	if ( !descriptor )
		return;
	auto it = s_pipelineCaches.find( descriptor );
	if ( it == s_pipelineCaches.end() )
		return;
	for ( auto &kv : it->second )
	{
		if ( kv.second )
			kv.second->release();
	}
	s_pipelineCaches.erase( it );
}

MTL::DepthStencilState *TomtPipelineManager::GetOrCreateDepthStencilState(
	MTL::Device *device,
	const TomtDepthStencilKey &key )
{
	if ( !device )
		return nullptr;

	auto it = s_depthStencilCache.find( key );
	if ( it != s_depthStencilCache.end() )
		return it->second;

	MTL::DepthStencilDescriptor *desc = MTL::DepthStencilDescriptor::alloc()->init();
	desc->setDepthCompareFunction( key.depthTestEnable ? GLToMTLCompareFunc( key.depthFunc ) : MTL::CompareFunctionAlways );
	desc->setDepthWriteEnabled( key.depthTestEnable && key.depthMask != 0 );

	if ( key.stencilTestEnable )
	{
		MTL::StencilDescriptor *front = MTL::StencilDescriptor::alloc()->init();
		front->setStencilCompareFunction( GLToMTLCompareFunc( key.frontStencilFunc ) );
		front->setStencilFailureOperation( GLToMTLStencilOp( key.frontSFail ) );
		front->setDepthFailureOperation( GLToMTLStencilOp( key.frontDPFail ) );
		front->setDepthStencilPassOperation( GLToMTLStencilOp( key.frontDPPass ) );
		front->setReadMask( key.stencilReadMask );
		front->setWriteMask( key.stencilWriteMask );
		desc->setFrontFaceStencil( front );
		front->release();

		MTL::StencilDescriptor *back = MTL::StencilDescriptor::alloc()->init();
		back->setStencilCompareFunction( GLToMTLCompareFunc( key.backStencilFunc ) );
		back->setStencilFailureOperation( GLToMTLStencilOp( key.backSFail ) );
		back->setDepthFailureOperation( GLToMTLStencilOp( key.backDPFail ) );
		back->setDepthStencilPassOperation( GLToMTLStencilOp( key.backDPPass ) );
		back->setReadMask( key.stencilReadMask );
		back->setWriteMask( key.stencilWriteMask );
		desc->setBackFaceStencil( back );
		back->release();
	}

	MTL::DepthStencilState *state = device->newDepthStencilState( desc );
	desc->release();
	s_depthStencilCache.emplace( key, state );
	return state;
}

MTL::SamplerState *TomtPipelineManager::GetOrCreateSamplerState(
	MTL::Device *device,
	const GLMTexSamplingParams &params )
{
	if ( !device )
		return nullptr;

	auto it = s_samplerCache.find( params );
	if ( it != s_samplerCache.end() )
		return it->second;

	MTL::SamplerDescriptor *desc = MTL::SamplerDescriptor::alloc()->init();
	desc->setSAddressMode( GLToMTLAddressMode( params.m_packed.m_addressU ) );
	desc->setTAddressMode( GLToMTLAddressMode( params.m_packed.m_addressV ) );
	desc->setRAddressMode( GLToMTLAddressMode( params.m_packed.m_addressW ) );
	desc->setMinFilter( params.m_packed.m_minFilter >= D3DTEXF_LINEAR ? MTL::SamplerMinMagFilterLinear : MTL::SamplerMinMagFilterNearest );
	desc->setMagFilter( params.m_packed.m_magFilter >= D3DTEXF_LINEAR ? MTL::SamplerMinMagFilterLinear : MTL::SamplerMinMagFilterNearest );
	switch ( params.m_packed.m_mipFilter )
	{
	case D3DTEXF_POINT: desc->setMipFilter( MTL::SamplerMipFilterNearest ); break;
	case D3DTEXF_LINEAR:
	case D3DTEXF_ANISOTROPIC: desc->setMipFilter( MTL::SamplerMipFilterLinear ); break;
	case D3DTEXF_NONE:
	default: desc->setMipFilter( MTL::SamplerMipFilterNotMipmapped ); break;
	}
	desc->setMaxAnisotropy( params.m_packed.m_maxAniso > 0 ? params.m_packed.m_maxAniso : 1 );
	desc->setLodMinClamp( static_cast<float>( params.m_packed.m_minLOD ) );
	if ( params.m_packed.m_compareMode )
		desc->setCompareFunction( MTL::CompareFunctionLessEqual );

	MTL::SamplerState *state = device->newSamplerState( desc );
	desc->release();
	s_samplerCache.emplace( params, state );
	return state;
}

void TomtPipelineManager::Shutdown()
{
	for ( auto &sub : s_pipelineCaches )
	{
		for ( auto &kv : sub.second )
		{
			if ( kv.second )
				kv.second->release();
		}
	}
	s_pipelineCaches.clear();

	for ( auto &kv : s_depthStencilCache )
	{
		if ( kv.second )
			kv.second->release();
	}
	s_depthStencilCache.clear();

	for ( auto &kv : s_samplerCache )
	{
		if ( kv.second )
			kv.second->release();
	}
	s_samplerCache.clear();
}
