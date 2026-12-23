#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#include "metal-cpp/Foundation/Foundation.hpp"
#include "metal-cpp/Metal/Metal.hpp"
#include "tomt/MetalIndexedDraw.h"

void DrawMetalProbeQuad( void *encoder, const void *indices )
{
	Tomt::DrawIndexed( static_cast<MTL::RenderCommandEncoder *>( encoder ),
		MTL::PrimitiveTypeTriangle, 6, MTL::IndexTypeUInt16,
		static_cast<const MTL::Buffer *>( indices ), 0, 0 );
}
