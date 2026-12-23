#pragma once

#if defined( TOMT ) && !defined( __OBJC__ )
#include "tier0/basetypes.h"
#endif

#include "metal-cpp/Metal/MTLRenderCommandEncoder.hpp"

namespace Tomt
{
inline void DrawIndexed( MTL::RenderCommandEncoder *encoder, MTL::PrimitiveType primitive,
	NS::UInteger indexCount, MTL::IndexType indexType, const MTL::Buffer *indices,
	NS::UInteger indexOffset, NS::Integer baseVertex )
{
	encoder->drawIndexedPrimitives( primitive, indexCount, indexType, indices,
		indexOffset, 1, baseVertex, 0 );
}
}
