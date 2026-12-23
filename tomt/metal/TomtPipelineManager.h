#ifndef TOMT_METAL_PIPELINE_MANAGER_H
#define TOMT_METAL_PIPELINE_MANAGER_H

namespace MTL
{
class DepthStencilState;
class Device;
class RenderPipelineDescriptor;
class RenderPipelineState;
class SamplerState;
}

struct TomtPipelineKey;
struct TomtDepthStencilKey;
struct GLMTexSamplingParams;

// Centralized, hash-indexed Metal pipeline, depth-stencil, and sampler state manager.
class TomtPipelineManager
{
public:
	static TomtPipelineManager &Instance();

	// Hash-indexed PSO lookup/creation keyed by (descriptor, TomtPipelineKey).
	// Updates TomtPerf compile counters on cache miss.
	MTL::RenderPipelineState *GetOrCreatePipelineState(
		MTL::Device *device,
		MTL::RenderPipelineDescriptor *descriptor,
		const TomtPipelineKey &key,
		const char *vsName,
		const char *fsName );

	// Release all cached PSOs associated with |descriptor| (call from SetProgramPair / ~CGLMShaderPair).
	void ReleasePipelinesForDescriptor( MTL::RenderPipelineDescriptor *descriptor );

	// Hash-indexed MTL::DepthStencilState cache.
	MTL::DepthStencilState *GetOrCreateDepthStencilState(
		MTL::Device *device,
		const TomtDepthStencilKey &key );

	// Hash-indexed MTL::SamplerState cache.
	MTL::SamplerState *GetOrCreateSamplerState(
		MTL::Device *device,
		const GLMTexSamplingParams &params );

	void OnFramePresented() {}

	// Release all cached Metal state objects.
	void Shutdown();

private:
	TomtPipelineManager() = default;
	~TomtPipelineManager() = default;
	TomtPipelineManager( const TomtPipelineManager & ) = delete;
	TomtPipelineManager &operator=( const TomtPipelineManager & ) = delete;
};

#endif // TOMT_METAL_PIPELINE_MANAGER_H
