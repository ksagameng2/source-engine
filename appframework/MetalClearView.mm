#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include "MetalClearView.h"

// Keep metal-cpp's implementation in a C++ translation unit.
void DrawMetalProbeQuad( void *encoder, const void *indices );

@interface TOMTClearSubview : NSView
@end

@implementation TOMTClearSubview

- (CALayer *)makeBackingLayer
{
	return [CAMetalLayer layer];
}

- (NSView *)hitTest:(NSPoint)point
{
	// Leave mouse input with SDL's content view.
	return nil;
}

- (void)layout
{
	[super layout];
	const NSSize size = [self convertSizeToBacking:self.bounds.size];
	CAMetalLayer *layer = (CAMetalLayer *)self.layer;
	layer.drawableSize = CGSizeMake( size.width, size.height );
}

- (void)viewDidChangeBackingProperties
{
	[super viewDidChangeBackingProperties];
	[self setNeedsLayout:YES];
}

@end

struct MetalClearView
{
	TOMTClearSubview *view;
	CAMetalLayer *layer;
	id<MTLCommandQueue> queue;
	id<MTLRenderPipelineState> pipeline;
	id<MTLBuffer> vertices;
	id<MTLBuffer> indices;
	id<MTLTexture> texture;
	bool submitted;
};

static bool CreateQuadResources( MetalClearView *surface, id<MTLDevice> device )
{
	static const char source[] = R"MSL(
#include <metal_stdlib>
using namespace metal;
struct Vertex { float2 position; float2 uv; };
struct Varyings { float4 position [[position]]; float2 uv; };

vertex Varyings quadVertex( const device Vertex *vertices [[buffer(0)]], uint index [[vertex_id]] )
{
	return { float4(vertices[index].position, 0.0, 1.0), vertices[index].uv };
}

fragment float4 quadFragment( Varyings in [[stage_in]], texture2d<float> image [[texture(0)]] )
{
	constexpr sampler nearest(filter::nearest, address::clamp_to_edge);
	return image.sample(nearest, in.uv);
}
)MSL";

	NSError *error = nil;
	id<MTLLibrary> library = [device newLibraryWithSource:[NSString stringWithUTF8String:source]
		options:nil error:&error];
	if ( !library )
	{
		NSLog( @"TOMT quad shader compilation failed: %@", error );
		return false;
	}

	MTLRenderPipelineDescriptor *descriptor = [[[MTLRenderPipelineDescriptor alloc] init] autorelease];
	descriptor.vertexFunction = [[library newFunctionWithName:@"quadVertex"] autorelease];
	descriptor.fragmentFunction = [[library newFunctionWithName:@"quadFragment"] autorelease];
	descriptor.colorAttachments[0].pixelFormat = surface->layer.pixelFormat;
	surface->pipeline = [device newRenderPipelineStateWithDescriptor:descriptor error:&error];
	[library release];
	if ( !surface->pipeline )
	{
		NSLog( @"TOMT quad pipeline creation failed: %@", error );
		return false;
	}

	static const float vertices[][4] = {
		{ -0.7f,  0.7f, 0.f, 0.f },
		{  0.7f,  0.7f, 1.f, 0.f },
		{  0.7f, -0.7f, 1.f, 1.f },
		{ -0.7f, -0.7f, 0.f, 1.f },
	};
	static const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };
	surface->vertices = [device newBufferWithBytes:vertices length:sizeof( vertices ) options:MTLResourceStorageModeShared];
	surface->indices = [device newBufferWithBytes:indices length:sizeof( indices ) options:MTLResourceStorageModeShared];

	// Different corner colors make a flipped UV axis immediately visible.
	static const uint8_t pixels[4][4][4] = {
		{{255, 64, 64, 255}, {32, 32, 32, 255}, {236, 236, 236, 255}, {64, 255, 64, 255}},
		{{ 32, 32, 32, 255}, {236,236,236, 255}, {32, 32, 32, 255}, {236,236,236,255}},
		{{236,236,236,255}, {32, 32, 32, 255}, {236,236,236,255}, {32,32,32,255}},
		{{ 64, 96,255,255}, {236,236,236,255}, {32, 32, 32,255}, {255,230,64,255}},
	};
	MTLTextureDescriptor *texture = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
		width:4 height:4 mipmapped:NO];
	texture.storageMode = MTLStorageModeShared;
	texture.usage = MTLTextureUsageShaderRead;
	surface->texture = [device newTextureWithDescriptor:texture];
	if ( !surface->vertices || !surface->indices || !surface->texture )
		return false;

	[surface->texture replaceRegion:MTLRegionMake2D( 0, 0, 4, 4 ) mipmapLevel:0
		withBytes:pixels bytesPerRow:sizeof( pixels[0] )];
	return true;
}

MetalClearView *CreateMetalClearView( SDL_Window *window, bool drawQuad )
{
	@autoreleasepool
	{
		SDL_SysWMinfo info = {};
		SDL_VERSION( &info.version );
		if ( !SDL_GetWindowWMInfo( window, &info ) || info.subsystem != SDL_SYSWM_COCOA )
			return nullptr;

		id<MTLDevice> device = MTLCreateSystemDefaultDevice();
		id<MTLCommandQueue> queue = [device newCommandQueue];
		if ( !queue )
		{
			[device release];
			return nullptr;
		}

		NSView *content = info.info.cocoa.window.contentView;
		TOMTClearSubview *view = [[TOMTClearSubview alloc] initWithFrame:content.bounds];
		view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
		view.wantsLayer = YES;
		CAMetalLayer *layer = (CAMetalLayer *)view.layer;
		layer.device = device;
		layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
		layer.opaque = YES;
		// The quad test reads a few pixels from its first drawable.
		layer.framebufferOnly = !drawQuad;
		[content addSubview:view positioned:NSWindowAbove relativeTo:nil];
		[view setNeedsLayout:YES];
		[view layoutSubtreeIfNeeded];
		MetalClearView *surface = new MetalClearView{ view, layer, queue, nil, nil, nil, nil, false };
		const bool ready = !drawQuad || CreateQuadResources( surface, device );
		[device release];
		if ( !ready )
		{
			DestroyMetalClearView( surface );
			return nullptr;
		}
		return surface;
	}
}

void DestroyMetalClearView( MetalClearView *surface )
{
	[surface->view removeFromSuperview];
	[surface->view release];
	[surface->texture release];
	[surface->indices release];
	[surface->vertices release];
	[surface->pipeline release];
	[surface->queue release];
	delete surface;
}

bool PresentMetalClearView( MetalClearView *surface )
{
	@autoreleasepool
	{
		id<CAMetalDrawable> drawable = [surface->layer nextDrawable];
		if ( !drawable )
			return false;

		MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
		MTLRenderPassColorAttachmentDescriptor *color = pass.colorAttachments[0];
		color.texture = drawable.texture;
		color.loadAction = MTLLoadActionClear;
		color.storeAction = MTLStoreActionStore;
		color.clearColor = MTLClearColorMake( 0.08, 0.35, 0.75, 1.0 );

		id<MTLCommandBuffer> commands = [surface->queue commandBuffer];
		id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
		if ( !encoder )
			return false;
		if ( surface->pipeline )
		{
			[encoder setRenderPipelineState:surface->pipeline];
			[encoder setVertexBuffer:surface->vertices offset:0 atIndex:0];
			[encoder setFragmentTexture:surface->texture atIndex:0];
			DrawMetalProbeQuad( (__bridge void *)encoder, (__bridge const void *)surface->indices );
		}
		[encoder endEncoding];

		id<MTLBuffer> readback = nil;
		const NSUInteger sampleStride = 256;
		if ( surface->pipeline && !surface->submitted )
		{
			id<MTLTexture> target = drawable.texture;
			readback = [[target.device newBufferWithLength:4 * sampleStride
				options:MTLResourceStorageModeShared] autorelease];
			id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
			if ( readback && blit )
			{
				for ( NSUInteger corner = 0; corner < 4; ++corner )
				{
					const NSUInteger x = ( corner & 1 ) ? target.width * 3 / 4 : target.width / 4;
					const NSUInteger y = ( corner & 2 ) ? target.height * 3 / 4 : target.height / 4;
					[blit copyFromTexture:target sourceSlice:0 sourceLevel:0
						sourceOrigin:MTLOriginMake( x, y, 0 ) sourceSize:MTLSizeMake( 1, 1, 1 )
						toBuffer:readback destinationOffset:corner * sampleStride
						destinationBytesPerRow:sampleStride destinationBytesPerImage:sampleStride];
				}
			}
			[blit endEncoding];
		}

		[commands presentDrawable:drawable];
		[commands commit];

		if ( surface->submitted )
			return false;

		// Check the first submission. Later frames leave completion to the GPU.
		[commands waitUntilCompleted];
		surface->submitted = commands.status == MTLCommandBufferStatusCompleted;
		if ( surface->submitted && readback )
		{
			const uint8_t expected[4][3] = {{255, 64, 64}, {64, 255, 64}, {64, 96, 255}, {255, 230, 64}};
			const auto *bytes = static_cast<const uint8_t *>( readback.contents );
			bool matches = true;
			for ( NSUInteger corner = 0; corner < 4; ++corner )
			{
				const auto *bgra = bytes + corner * sampleStride;
				matches &= bgra[2] == expected[corner][0] && bgra[1] == expected[corner][1] &&
					bgra[0] == expected[corner][2] && bgra[3] == 255;
			}
			NSLog( @"TOMT: Quad drawable corner pixels %@.", matches ? @"matched" : @"did not match" );
		}
		return surface->submitted;
	}
}
