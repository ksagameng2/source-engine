#include "metal/TomtBlitAndClear.h"

#include "metal/TomtPerf.h"
#include "togl/rendermechanism.h"
#include "Metal/MTLCommandBuffer.hpp"
#include "Metal/MTLDepthStencil.hpp"
#include "Metal/MTLDevice.hpp"
#include "Metal/MTLLibrary.hpp"
#include "Metal/MTLRenderCommandEncoder.hpp"
#include "Metal/MTLRenderPass.hpp"
#include "Metal/MTLRenderPipeline.hpp"
#include "Metal/MTLSampler.hpp"
#include "Metal/MTLTexture.hpp"
#include "Foundation/NSError.hpp"
#include "Foundation/NSString.hpp"

#include <cstring>
#include <unordered_map>

// memdbgon -must- be the last include file in a .cpp file.
#include "tier0/memdbgon.h"

namespace
{
static const char kTomtBlitShaderSource[] = R"(
#include <metal_stdlib>
using namespace metal;

struct BlitOut {
    float4 position [[position]];
    float2 uv;
};

vertex BlitOut tomt_blit_vs(uint vid [[vertex_id]], constant float4 &uvRect [[buffer(0)]]) {
    float2 pos[3] = { float2(-1.0, -1.0), float2(3.0, -1.0), float2(-1.0, 3.0) };
    BlitOut out;
    out.position = float4(pos[vid], 0.0, 1.0);
    float2 t = float2(pos[vid].x * 0.5 + 0.5, 0.5 - pos[vid].y * 0.5);
    out.uv = mix(uvRect.xy, uvRect.zw, t);
    return out;
}

fragment float4 tomt_blit_fs(
    BlitOut in [[stage_in]],
    texture2d<float> src [[texture(0)]],
    sampler samp [[sampler(0)]])
{
    return src.sample(samp, in.uv);
}
)";

static const char kTomtRectClearMSL[] = R"MSL(
#include <metal_stdlib>
using namespace metal;
struct ClearParams { float4 color; float depth; float3 pad; };
struct ClearOut { float4 pos [[position]]; float4 color; };
vertex ClearOut tomt_rect_clear_vs(uint vid [[vertex_id]], constant ClearParams &p [[buffer(0)]]) {
    float2 pos[3] = { float2(-1.0, -1.0), float2(3.0, -1.0), float2(-1.0, 3.0) };
    ClearOut out;
    out.pos = float4(pos[vid], p.depth, 1.0);
    out.color = p.color;
    return out;
}
fragment float4 tomt_rect_clear_fs(ClearOut in [[stage_in]]) {
    return in.color;
}
)MSL";

struct RectClearKey
{
	MTL::PixelFormat colorFormats[4];
	MTL::PixelFormat depthFormat;
	MTL::PixelFormat stencilFormat;
	uint32_t sampleCount;
	uint32_t writeColor;

	bool operator==( const RectClearKey &o ) const noexcept
	{
		return memcmp( this, &o, sizeof( *this ) ) == 0;
	}
};

struct RectClearKeyHash
{
	size_t operator()( const RectClearKey &k ) const noexcept
	{
		const auto *bytes = reinterpret_cast<const uint8_t *>( &k );
		uint64_t hash = 14695981039346656037ULL;
		for ( size_t i = 0; i < sizeof( k ); ++i )
		{
			hash ^= static_cast<uint64_t>( bytes[i] );
			hash *= 1099511628211ULL;
		}
		return static_cast<size_t>( hash );
	}
};

static MTL::Library *s_pBlitLibrary = nullptr;
static MTL::SamplerState *s_pBlitSamplerNearest = nullptr;
static MTL::SamplerState *s_pBlitSamplerLinear = nullptr;
static std::unordered_map<uint64_t, MTL::RenderPipelineState *> s_blitPipelines;

static MTL::Library *s_pClearLibrary = nullptr;
static std::unordered_map<RectClearKey, MTL::RenderPipelineState *, RectClearKeyHash> s_clearPipelines;
static std::unordered_map<uint32_t, MTL::DepthStencilState *> s_clearDepthStencils;

static MTL::RenderPipelineState *GetOrCreateBlitPipeline( MTL::Device *device, MTL::PixelFormat dstFormat )
{
	const uint64_t key = static_cast<uint64_t>( dstFormat );
	auto it = s_blitPipelines.find( key );
	if ( it != s_blitPipelines.end() )
		return it->second;

	if ( !s_pBlitLibrary )
	{
		NS::Error *error = nullptr;
		NS::String *src = NS::String::alloc()->init( kTomtBlitShaderSource, NS::StringEncoding::UTF8StringEncoding );
		s_pBlitLibrary = device->newLibrary( src, nullptr, &error );
		src->release();
		if ( !s_pBlitLibrary )
			return nullptr;
	}

	if ( !s_pBlitSamplerNearest )
	{
		MTL::SamplerDescriptor *desc = MTL::SamplerDescriptor::alloc()->init();
		desc->setMinFilter( MTL::SamplerMinMagFilterNearest );
		desc->setMagFilter( MTL::SamplerMinMagFilterNearest );
		desc->setSAddressMode( MTL::SamplerAddressModeClampToEdge );
		desc->setTAddressMode( MTL::SamplerAddressModeClampToEdge );
		s_pBlitSamplerNearest = device->newSamplerState( desc );
		desc->release();
	}

	if ( !s_pBlitSamplerLinear )
	{
		MTL::SamplerDescriptor *desc = MTL::SamplerDescriptor::alloc()->init();
		desc->setMinFilter( MTL::SamplerMinMagFilterLinear );
		desc->setMagFilter( MTL::SamplerMinMagFilterLinear );
		desc->setSAddressMode( MTL::SamplerAddressModeClampToEdge );
		desc->setTAddressMode( MTL::SamplerAddressModeClampToEdge );
		s_pBlitSamplerLinear = device->newSamplerState( desc );
		desc->release();
	}

	MTL::Function *vs = s_pBlitLibrary->newFunction( NS::String::string( "tomt_blit_vs", NS::UTF8StringEncoding ) );
	MTL::Function *fs = s_pBlitLibrary->newFunction( NS::String::string( "tomt_blit_fs", NS::UTF8StringEncoding ) );

	MTL::RenderPipelineDescriptor *desc = MTL::RenderPipelineDescriptor::alloc()->init();
	desc->setVertexFunction( vs );
	desc->setFragmentFunction( fs );
	desc->colorAttachments()->object( 0 )->setPixelFormat( dstFormat );

	NS::Error *error = nullptr;
	MTL::RenderPipelineState *pipeline = nullptr;
	{
		++g_tomtPerf.pipeCompileCount;
		TomtPerfScopeTimer pipeTimer( g_tomtPerf.pipeCompileUs );
		pipeline = device->newRenderPipelineState( desc, &error );
	}
	desc->release();
	if ( vs ) vs->release();
	if ( fs ) fs->release();

	if ( pipeline )
		s_blitPipelines.emplace( key, pipeline );
	return pipeline;
}
} // namespace

TomtBlitAndClear &TomtBlitAndClear::Instance()
{
	static TomtBlitAndClear s_instance;
	return s_instance;
}

bool TomtBlitAndClear::IsDepthOrStencilFormat( uint32_t mtlPixelFormat )
{
	switch ( static_cast<MTL::PixelFormat>( mtlPixelFormat ) )
	{
	case MTL::PixelFormatDepth16Unorm:
	case MTL::PixelFormatDepth32Float:
	case MTL::PixelFormatStencil8:
	case MTL::PixelFormatDepth24Unorm_Stencil8:
	case MTL::PixelFormatDepth32Float_Stencil8:
		return true;
	default:
		return false;
	}
}

bool TomtBlitAndClear::EncodeTexturedBlit(
	MTL::Device *device,
	MTL::CommandBuffer *cmdBuf,
	MTL::Texture *srcTex,
	int srcFace,
	int srcMip,
	int srcMinX,
	int srcMinY,
	int srcMaxX,
	int srcMaxY,
	MTL::Texture *dstTex,
	int dstFace,
	int dstMip,
	int dstMinX,
	int dstMinY,
	int dstMaxX,
	int dstMaxY,
	bool useLinear )
{
	if ( !device || !cmdBuf || !srcTex || !dstTex )
		return false;

	const MTL::PixelFormat srcFmt = srcTex->pixelFormat();
	const MTL::PixelFormat dstFmt = dstTex->pixelFormat();
	MTL::RenderPipelineState *pipeline = GetOrCreateBlitPipeline( device, dstFmt );
	if ( !pipeline )
		return false;

	MTL::Texture *srcSampleTex = srcTex;
	MTL::Texture *tempView = nullptr;
	if ( srcSampleTex->textureType() != MTL::TextureType2D || srcFace != 0 || srcMip != 0 )
	{
		if ( srcSampleTex->textureType() == MTL::TextureTypeCube ||
			srcSampleTex->textureType() == MTL::TextureType2DArray ||
			srcSampleTex->textureType() == MTL::TextureType2D )
		{
			tempView = srcSampleTex->newTextureView( srcFmt, MTL::TextureType2D,
				NS::Range::Make( srcMip, 1 ), NS::Range::Make( srcFace, 1 ) );
			if ( tempView )
				srcSampleTex = tempView;
		}
	}

	const int srcMipW = ( srcTex->width() >> srcMip ) > 1 ? static_cast<int>( srcTex->width() >> srcMip ) : 1;
	const int srcMipH = ( srcTex->height() >> srcMip ) > 1 ? static_cast<int>( srcTex->height() >> srcMip ) : 1;
	const int dstMipW = ( dstTex->width() >> dstMip ) > 1 ? static_cast<int>( dstTex->width() >> dstMip ) : 1;
	const int dstMipH = ( dstTex->height() >> dstMip ) > 1 ? static_cast<int>( dstTex->height() >> dstMip ) : 1;

	const int dx0 = dstMinX < dstMaxX ? dstMinX : dstMaxX;
	const int dy0 = dstMinY < dstMaxY ? dstMinY : dstMaxY;
	const int dx1 = dstMinX > dstMaxX ? dstMinX : dstMaxX;
	const int dy1 = dstMinY > dstMaxY ? dstMinY : dstMaxY;
	const bool coversFullDst = ( dx0 <= 0 && dy0 <= 0 && dx1 >= dstMipW && dy1 >= dstMipH );

	float uvRect[4] = {
		static_cast<float>( srcMinX ) / static_cast<float>( srcMipW ),
		static_cast<float>( srcMinY ) / static_cast<float>( srcMipH ),
		static_cast<float>( srcMaxX ) / static_cast<float>( srcMipW ),
		static_cast<float>( srcMaxY ) / static_cast<float>( srcMipH )
	};

	auto *pass = MTL::RenderPassDescriptor::renderPassDescriptor();
	auto *color = pass->colorAttachments()->object( 0 );
	color->setTexture( dstTex );
	color->setLevel( dstMip );
	color->setSlice( dstFace );
	color->setLoadAction( coversFullDst ? MTL::LoadActionDontCare : MTL::LoadActionLoad );
	color->setStoreAction( MTL::StoreActionStore );

	bool encoded = false;
	if ( auto *enc = cmdBuf->renderCommandEncoder( pass ) )
	{
		MTL::Viewport vp = {
			static_cast<double>( dx0 ),
			static_cast<double>( dy0 ),
			static_cast<double>( dx1 - dx0 ),
			static_cast<double>( dy1 - dy0 ),
			0.0,
			1.0
		};
		enc->setViewport( vp );
		enc->setRenderPipelineState( pipeline );
		enc->setVertexBytes( uvRect, sizeof( uvRect ), 0 );
		enc->setFragmentTexture( srcSampleTex, 0 );
		enc->setFragmentSamplerState( useLinear ? s_pBlitSamplerLinear : s_pBlitSamplerNearest, 0 );
		enc->drawPrimitives( MTL::PrimitiveTypeTriangle, NS::UInteger( 0 ), NS::UInteger( 3 ) );
		enc->endEncoding();
		encoded = true;
	}

	if ( tempView )
		tempView->release();
	return encoded;
}

bool TomtBlitAndClear::EncodeRectClear(
	MTL::Device *device,
	MTL::RenderCommandEncoder *encoder,
	MTL::RenderPassDescriptor *pass,
	uint32_t rtWidth,
	uint32_t rtHeight,
	uint32_t sampleCount,
	uint32_t sx,
	uint32_t sy,
	uint32_t sw,
	uint32_t sh,
	bool color,
	unsigned long colorValue,
	bool depth,
	float depthValue,
	bool stencil,
	unsigned int stencilValue )
{
	if ( !device || !encoder || !pass )
		return false;

	MTL::PixelFormat colorFormats[4] = {};
	for ( unsigned i = 0; i < 4; ++i )
	{
		MTL::Texture *tex = pass->colorAttachments()->object( i )->texture();
		colorFormats[i] = tex ? tex->pixelFormat() : MTL::PixelFormatInvalid;
	}
	MTL::Texture *depthTex = pass->depthAttachment()->texture();
	MTL::Texture *stencilTex = pass->stencilAttachment()->texture();
	const MTL::PixelFormat depthFormat = depthTex ? depthTex->pixelFormat() : MTL::PixelFormatInvalid;
	const MTL::PixelFormat stencilFormat = stencilTex ? stencilTex->pixelFormat() : MTL::PixelFormatInvalid;

	const bool clearColor = color && ( colorFormats[0] != MTL::PixelFormatInvalid );
	const bool clearDepth = depth && ( depthFormat != MTL::PixelFormatInvalid );
	const bool clearStencil = stencil && ( stencilFormat != MTL::PixelFormatInvalid );
	if ( !clearColor && !clearDepth && !clearStencil )
		return false;

	if ( !s_pClearLibrary )
	{
		NS::Error *err = nullptr;
		NS::String *src = NS::String::alloc()->init( kTomtRectClearMSL, NS::StringEncoding::UTF8StringEncoding );
		s_pClearLibrary = device->newLibrary( src, nullptr, &err );
		src->release();
		if ( !s_pClearLibrary )
			return false;
	}

	RectClearKey key = {};
	for ( unsigned i = 0; i < 4; ++i ) key.colorFormats[i] = colorFormats[i];
	key.depthFormat = depthFormat;
	key.stencilFormat = stencilFormat;
	key.sampleCount = sampleCount;
	key.writeColor = clearColor ? 1u : 0u;

	MTL::RenderPipelineState *pso = nullptr;
	auto psoIt = s_clearPipelines.find( key );
	if ( psoIt != s_clearPipelines.end() )
	{
		pso = psoIt->second;
	}
	else
	{
		MTL::Function *vs = s_pClearLibrary->newFunction( NS::String::string( "tomt_rect_clear_vs", NS::UTF8StringEncoding ) );
		MTL::Function *fs = s_pClearLibrary->newFunction( NS::String::string( "tomt_rect_clear_fs", NS::UTF8StringEncoding ) );
		MTL::RenderPipelineDescriptor *desc = MTL::RenderPipelineDescriptor::alloc()->init();
		desc->setVertexFunction( vs );
		desc->setFragmentFunction( fs );
		desc->setSampleCount( sampleCount );
		desc->setDepthAttachmentPixelFormat( depthFormat );
		desc->setStencilAttachmentPixelFormat( stencilFormat );
		for ( unsigned i = 0; i < 4; ++i )
		{
			auto *att = desc->colorAttachments()->object( i );
			att->setPixelFormat( colorFormats[i] );
			att->setWriteMask( ( color && colorFormats[i] != MTL::PixelFormatInvalid ) ? MTL::ColorWriteMaskAll : MTL::ColorWriteMaskNone );
		}
		NS::Error *err = nullptr;
		{
			++g_tomtPerf.pipeCompileCount;
			TomtPerfScopeTimer pipeTimer( g_tomtPerf.pipeCompileUs );
			pso = device->newRenderPipelineState( desc, &err );
		}
		desc->release();
		if ( vs ) vs->release();
		if ( fs ) fs->release();
		if ( pso ) s_clearPipelines.emplace( key, pso );
	}
	if ( !pso )
		return false;

	const uint32_t dsKey = ( clearDepth ? 1u : 0u ) | ( clearStencil ? 2u : 0u );
	MTL::DepthStencilState *ds = nullptr;
	auto dsIt = s_clearDepthStencils.find( dsKey );
	if ( dsIt != s_clearDepthStencils.end() )
	{
		ds = dsIt->second;
	}
	else
	{
		MTL::DepthStencilDescriptor *dsd = MTL::DepthStencilDescriptor::alloc()->init();
		dsd->setDepthCompareFunction( MTL::CompareFunctionAlways );
		dsd->setDepthWriteEnabled( clearDepth );
		if ( clearStencil )
		{
			MTL::StencilDescriptor *sd = MTL::StencilDescriptor::alloc()->init();
			sd->setStencilCompareFunction( MTL::CompareFunctionAlways );
			sd->setStencilFailureOperation( MTL::StencilOperationReplace );
			sd->setDepthFailureOperation( MTL::StencilOperationReplace );
			sd->setDepthStencilPassOperation( MTL::StencilOperationReplace );
			sd->setReadMask( 0xFF );
			sd->setWriteMask( 0xFF );
			dsd->setFrontFaceStencil( sd );
			dsd->setBackFaceStencil( sd );
			sd->release();
		}
		ds = device->newDepthStencilState( dsd );
		dsd->release();
		if ( ds ) s_clearDepthStencils.emplace( dsKey, ds );
	}

	struct { float color[4]; float depth; float pad[3]; } params = {};
	const float scale = 1.0f / 255.0f;
	params.color[0] = ( ( colorValue >> 16 ) & 255 ) * scale;
	params.color[1] = ( ( colorValue >> 8 ) & 255 ) * scale;
	params.color[2] = ( colorValue & 255 ) * scale;
	params.color[3] = ( ( colorValue >> 24 ) & 255 ) * scale;
	params.depth = depthValue;

	MTL::Viewport vp = { 0.0, 0.0, static_cast<double>( rtWidth ), static_cast<double>( rtHeight ), 0.0, 1.0 };
	MTL::ScissorRect sc = { sx, sy, sw, sh };
	MTL::ScissorRect fullSc = { 0, 0, rtWidth, rtHeight };
	encoder->setViewport( vp );
	encoder->setScissorRect( sc );
	encoder->setCullMode( MTL::CullModeNone );
	encoder->setTriangleFillMode( MTL::TriangleFillModeFill );
	encoder->setDepthBias( 0.0f, 0.0f, 0.0f );
	encoder->setRenderPipelineState( pso );
	if ( ds ) encoder->setDepthStencilState( ds );
	if ( clearStencil ) encoder->setStencilReferenceValue( stencilValue );
	encoder->setVertexBytes( &params, sizeof( params ), 0 );
	encoder->drawPrimitives( MTL::PrimitiveTypeTriangle, NS::UInteger( 0 ), NS::UInteger( 3 ) );
	encoder->setScissorRect( fullSc );
	return true;
}

void TomtBlitAndClear::Shutdown()
{
	for ( auto &kv : s_blitPipelines )
		if ( kv.second ) kv.second->release();
	s_blitPipelines.clear();

	if ( s_pBlitSamplerNearest ) { s_pBlitSamplerNearest->release(); s_pBlitSamplerNearest = nullptr; }
	if ( s_pBlitSamplerLinear ) { s_pBlitSamplerLinear->release(); s_pBlitSamplerLinear = nullptr; }
	if ( s_pBlitLibrary ) { s_pBlitLibrary->release(); s_pBlitLibrary = nullptr; }

	for ( auto &kv : s_clearPipelines )
		if ( kv.second ) kv.second->release();
	s_clearPipelines.clear();

	for ( auto &kv : s_clearDepthStencils )
		if ( kv.second ) kv.second->release();
	s_clearDepthStencils.clear();

	if ( s_pClearLibrary ) { s_pClearLibrary->release(); s_pClearLibrary = nullptr; }
}
