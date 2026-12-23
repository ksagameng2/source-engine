#ifndef TOMT_METAL_BLIT_AND_CLEAR_H
#define TOMT_METAL_BLIT_AND_CLEAR_H

#include <cstdint>

namespace MTL
{
class CommandBuffer;
class DepthStencilState;
class Device;
class RenderCommandEncoder;
class RenderPassDescriptor;
class RenderPipelineState;
class SamplerState;
class Texture;
}

// Manages Metal blit and scissored rectangular clear shaders, samplers, and
// hash-indexed pipeline caches (extracted from glmgr.cpp).
class TomtBlitAndClear
{
public:
	static TomtBlitAndClear &Instance();

	static bool IsDepthOrStencilFormat( uint32_t mtlPixelFormat );

	// Encode a textured quad blit into |cmdBuf|. Returns false if unsupported or failed.
	bool EncodeTexturedBlit(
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
		bool useLinear );

	// Encode a scissored rectangular clear inside an already-open |encoder|.
	// Returns false if the pipeline couldn't be created.
	bool EncodeRectClear(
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
		unsigned int stencilValue );

	void Shutdown();

private:
	TomtBlitAndClear() = default;
	~TomtBlitAndClear() = default;
	TomtBlitAndClear( const TomtBlitAndClear & ) = delete;
	TomtBlitAndClear &operator=( const TomtBlitAndClear & ) = delete;
};

#endif // TOMT_METAL_BLIT_AND_CLEAR_H
