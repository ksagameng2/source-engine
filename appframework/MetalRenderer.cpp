#include "tier0/basetypes.h"
#define NS_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#include "metal-cpp/Foundation/Foundation.hpp"
#include "metal-cpp/QuartzCore/QuartzCore.hpp"
#include "metal-cpp/Metal/Metal.hpp"
#include "appframework/MetalRenderer.h"

MetalRenderer *g_pMetalRenderer = nullptr;

MetalRenderer::MetalRenderer( void *layer )
    : _pDevice( MTL::CreateSystemDefaultDevice() ),
      _pCommandQueue( _pDevice->newCommandQueue() ),
      _pMetalLayer( static_cast<CA::MetalLayer *>( layer ) ),
      _pCmdBuffer( nullptr )
{
    _pMetalLayer->setDevice( _pDevice );
    _pMetalLayer->setPixelFormat( MTL::PixelFormatBGRA8Unorm );
    _pMetalLayer->setFramebufferOnly( false );
}

MetalRenderer::~MetalRenderer()
{
    if ( _pCmdBuffer )
        _pCmdBuffer->release();
    _pCommandQueue->release();
    _pDevice->release();
}

MTL::CommandBuffer *MetalRenderer::CommandBuffer()
{
    if ( !_pCmdBuffer )
    {
        auto *pool = NS::AutoreleasePool::alloc()->init();
        _pCmdBuffer = _pCommandQueue->commandBuffer()->retain();
        pool->release();
    }
    return _pCmdBuffer;
}

void MetalRenderer::InitializeInitialFrame()
{
    Present( nullptr );
}

namespace
{
static const char kTomtPresentShaderSource[] = R"(
#include <metal_stdlib>
using namespace metal;

struct PresentOut {
    float4 position [[position]];
    float2 uv;
};

vertex PresentOut present_vs(uint vid [[vertex_id]]) {
    float2 pos[3] = { float2(-1.0, -1.0), float2(3.0, -1.0), float2(-1.0, 3.0) };
    PresentOut out;
    out.position = float4(pos[vid], 0.0, 1.0);
    // Flip Y from NDC (+Y up) to texture coords (+Y down).
    out.uv = float2(pos[vid].x * 0.5 + 0.5, 0.5 - pos[vid].y * 0.5);
    return out;
}

static inline float3 linear_to_srgb(float3 c) {
    c = clamp(c, 0.0, 1.0);
    float3 lo = c * 12.92;
    float3 hi = 1.055 * pow(c, float3(1.0 / 2.4)) - 0.055;
    return select(hi, lo, c <= 0.0031308);
}

fragment float4 present_fs(
    PresentOut in [[stage_in]],
    texture2d<float> src [[texture(0)]],
    sampler samp [[sampler(0)]],
    constant uint &encodeSRGB [[buffer(0)]])
{
    float4 color = src.sample(samp, in.uv);
    if (encodeSRGB != 0u)
        color.rgb = linear_to_srgb(color.rgb);
    return color;
}
)";

static bool IsSRGBPixelFormat( MTL::PixelFormat fmt )
{
    return fmt == MTL::PixelFormatRGBA8Unorm_sRGB || fmt == MTL::PixelFormatBGRA8Unorm_sRGB;
}

static MTL::RenderPipelineState *s_pPresentPipeline = nullptr;
static MTL::PixelFormat s_presentTargetFormat = MTL::PixelFormatInvalid;
static MTL::SamplerState *s_pPresentSampler = nullptr;

static bool EnsurePresentPipeline( MTL::Device *device, MTL::PixelFormat targetFormat )
{
    if ( s_pPresentPipeline && s_presentTargetFormat == targetFormat && s_pPresentSampler )
        return true;

    if ( s_pPresentPipeline )
    {
        s_pPresentPipeline->release();
        s_pPresentPipeline = nullptr;
    }

    NS::Error *error = nullptr;
    NS::String *src = NS::String::alloc()->init( kTomtPresentShaderSource, NS::StringEncoding::UTF8StringEncoding );
    MTL::Library *lib = device->newLibrary( src, nullptr, &error );
    src->release();
    if ( !lib )
    {
        fprintf( stderr, "TOMT Present shader compile failed\n" );
        return false;
    }

    NS::String *vsName = NS::String::string( "present_vs", NS::StringEncoding::UTF8StringEncoding );
    NS::String *fsName = NS::String::string( "present_fs", NS::StringEncoding::UTF8StringEncoding );
    MTL::Function *vs = lib->newFunction( vsName );
    MTL::Function *fs = lib->newFunction( fsName );

    MTL::RenderPipelineDescriptor *desc = MTL::RenderPipelineDescriptor::alloc()->init();
    desc->setVertexFunction( vs );
    desc->setFragmentFunction( fs );
    desc->colorAttachments()->object( 0 )->setPixelFormat( targetFormat );

    s_pPresentPipeline = device->newRenderPipelineState( desc, &error );
    s_presentTargetFormat = targetFormat;

    desc->release();
    if ( vs ) vs->release();
    if ( fs ) fs->release();
    lib->release();

    if ( !s_pPresentSampler )
    {
        MTL::SamplerDescriptor *sampDesc = MTL::SamplerDescriptor::alloc()->init();
        sampDesc->setMinFilter( MTL::SamplerMinMagFilterLinear );
        sampDesc->setMagFilter( MTL::SamplerMinMagFilterLinear );
        sampDesc->setSAddressMode( MTL::SamplerAddressModeClampToEdge );
        sampDesc->setTAddressMode( MTL::SamplerAddressModeClampToEdge );
        s_pPresentSampler = device->newSamplerState( sampDesc );
        sampDesc->release();
    }

    return s_pPresentPipeline != nullptr && s_pPresentSampler != nullptr;
}
// TEMPORARY capture instrumentation for regression testing (revert before completion).
static int s_tomtCaptureFrame = 0;
static bool TomtCaptureSurface( MTL::CommandBuffer *commands, MTL::Texture *surface, MTL::Drawable *drawable )
{
    if ( !surface )
        return false;
    ++s_tomtCaptureFrame;
    static const char *s_captureDir = getenv( "TOMT_CAPTURE_DIR" );
    if ( !s_captureDir || !*s_captureDir )
        return false;
    static const int s_captureEvery = []() {
        const char *everyEnv = getenv( "TOMT_CAPTURE_EVERY" );
        return everyEnv ? atoi( everyEnv ) : 60;
    }();
    const char *dir = s_captureDir;
    const int every = s_captureEvery;
    if ( every <= 0 || ( s_tomtCaptureFrame % every ) != 0 )
        return false;

    const uint32_t w = static_cast<uint32_t>( surface->width() );
    const uint32_t h = static_cast<uint32_t>( surface->height() );
    const uint32_t bytesPerRow = w * 4;
    const size_t totalBytes = static_cast<size_t>( bytesPerRow ) * h;
    MTL::Buffer *staging = g_pMetalRenderer->GetDevice()->newBuffer( totalBytes, MTL::ResourceStorageModeShared );
    if ( !staging )
        return false;
    if ( auto *blit = commands->blitCommandEncoder() )
    {
        blit->copyFromTexture( surface, 0, 0, MTL::Origin( 0, 0, 0 ), MTL::Size( w, h, 1 ),
            staging, 0, bytesPerRow, totalBytes );
        blit->endEncoding();
    }
    if ( drawable )
        commands->presentDrawable( drawable );
    commands->commit();
    commands->waitUntilCompleted();

    const uint8_t *pixels = static_cast<const uint8_t *>( staging->contents() );
    const MTL::PixelFormat fmt = surface->pixelFormat();
    const bool isBGRA = ( fmt == MTL::PixelFormatBGRA8Unorm_sRGB || fmt == MTL::PixelFormatBGRA8Unorm );
    char path[1024];
    snprintf( path, sizeof( path ), "%s/capture-%04d.ppm", dir, s_tomtCaptureFrame );
    if ( FILE *f = fopen( path, "wb" ) )
    {
        fprintf( f, "P6\n%u %u\n255\n", w, h );
        for ( uint32_t y = 0; y < h; ++y )
        {
            const uint8_t *row = pixels + static_cast<size_t>( y ) * bytesPerRow;
            for ( uint32_t x = 0; x < w; ++x )
            {
                const uint8_t *p = row + static_cast<size_t>( x ) * 4;
                const uint8_t rgb[3] = { isBGRA ? p[2] : p[0], p[1], isBGRA ? p[0] : p[2] };
                fwrite( rgb, 1, 3, f );
            }
        }
        fclose( f );
    }
    fprintf( stderr, "TOMT CAPTURE frame=%d %ux%u fmt=%d\n", s_tomtCaptureFrame, w, h, static_cast<int>( fmt ) );
    fflush( stderr );
    staging->release();
    return true;
}
} // namespace

void MetalRenderer::Present( MTL::Texture *surface )
{
    auto *pool = NS::AutoreleasePool::alloc()->init();
    auto *commands = CommandBuffer();

    if ( auto *drawable = _pMetalLayer->nextDrawable() )
    {
        auto *target = drawable->texture();
        const uint32_t tw = static_cast<uint32_t>( target->width() );
        const uint32_t th = static_cast<uint32_t>( target->height() );

        if ( surface && surface->pixelFormat() == target->pixelFormat() &&
            surface->width() == target->width() && surface->height() == target->height() )
        {
            auto *encoder = commands->blitCommandEncoder();
            encoder->copyFromTexture( surface, target );
            encoder->endEncoding();
        }
        else if ( surface && EnsurePresentPipeline( _pDevice, target->pixelFormat() ) )
        {
            auto *pass = MTL::RenderPassDescriptor::renderPassDescriptor();
            auto *color = pass->colorAttachments()->object( 0 );
            color->setTexture( target );
            color->setLoadAction( MTL::LoadActionDontCare );
            color->setStoreAction( MTL::StoreActionStore );
            if ( auto *enc = commands->renderCommandEncoder( pass ) )
            {
                const MTL::Viewport vp = { 0.0, 0.0, static_cast<double>( tw ), static_cast<double>( th ), 0.0, 1.0 };
                const uint32_t encodeSRGB = ( IsSRGBPixelFormat( surface->pixelFormat() ) && !IsSRGBPixelFormat( target->pixelFormat() ) ) ? 1u : 0u;
                enc->setViewport( vp );
                enc->setRenderPipelineState( s_pPresentPipeline );
                enc->setFragmentTexture( surface, 0 );
                enc->setFragmentSamplerState( s_pPresentSampler, 0 );
                enc->setFragmentBytes( &encodeSRGB, sizeof( encodeSRGB ), 0 );
                enc->drawPrimitives( MTL::PrimitiveTypeTriangle, NS::UInteger( 0 ), NS::UInteger( 3 ) );
                enc->endEncoding();
            }
        }
        else
        {
            auto *pass = MTL::RenderPassDescriptor::renderPassDescriptor();
            auto *color = pass->colorAttachments()->object( 0 );
            color->setTexture( target );
            color->setLoadAction( MTL::LoadActionClear );
            color->setStoreAction( MTL::StoreActionStore );
            color->setClearColor( MTL::ClearColor( 0, 0, 0, 1 ) );
            if ( auto *clearEnc = commands->renderCommandEncoder( pass ) )
                clearEnc->endEncoding();
        }
        if ( TomtCaptureSurface( commands, surface, drawable ) )
        {
            _pCmdBuffer->release();
            _pCmdBuffer = nullptr;
            pool->release();
            return;
        }
        commands->presentDrawable( drawable );
    }

    commands->commit();
    _pCmdBuffer->release();
    _pCmdBuffer = nullptr;
    pool->release();
}

void MetalRenderer::BlitBuffer(const MTL::Buffer* src, int srcoffset, const MTL::Buffer* dst, int dstoffset, int size) {
    MTL::BlitCommandEncoder* pBlitEncoder = CommandBuffer()->blitCommandEncoder();
    pBlitEncoder->copyFromBuffer( src, srcoffset, dst, dstoffset, size );
    pBlitEncoder->endEncoding();
}

MTL::Buffer *MetalRenderer::GenBuffer( uint size, MTL::ResourceOptions options ) {
    return _pDevice->newBuffer( size, options);
}

void MetalRenderer::FillBuffer( MTL::Buffer* buffer, uint offset, uint size, const void* data ) {
    // Metal buffers are immutable in size, so we can only fill within the existing buffer's capacity.
    if ( !buffer || !buffer->contents() || offset > buffer->length() || size > buffer->length() - offset )
        return;

    auto *destination = static_cast<unsigned char *>( buffer->contents() ) + offset;
    if ( data )
        memcpy( destination, data, size );
    else
        memset( destination, 0, size );
}

MTL::Texture* MetalRenderer::NewTexture( MTL::TextureDescriptor* descriptor ) {
    return _pDevice->newTexture( descriptor );
}

MTL::Library* MetalRenderer::CreateShader( const char* source, MTL::CompileOptions *options, NS::Error** errorptr ) {
    NS::String* sourceString = NS::String::alloc()->init(source, NS::StringEncoding::UTF8StringEncoding);

    MTL::Library *library = _pDevice->newLibrary( sourceString, options, errorptr );
    sourceString->release();
    return library;
}