#ifndef TOMT_METAL_RENDER_PASS_PLANNER_H
#define TOMT_METAL_RENDER_PASS_PLANNER_H

#include <cstdint>

namespace MTL
{
class CommandBuffer;
class RenderPassDescriptor;
class RenderCommandEncoder;
}

enum class TomtPassBreakReason : uint8_t
{
	None = 0,
	SRGB,
	Clear,
	Blit,
	FBO,
	Query,
	Detach,
	Resolve,
	Present
};

struct TomtPendingClear
{
	MTL::RenderPassDescriptor *pass = nullptr;
	bool color = false;
	bool depth = false;
	bool stencil = false;
	double colorValue[4] = { 0.0, 0.0, 0.0, 0.0 };
	double depthValue = 1.0;
	uint32_t stencilValue = 0;

	bool HasAny() const { return color || depth || stencil; }
	void Reset()
	{
		pass = nullptr;
		color = false;
		depth = false;
		stencil = false;
	}
};

// Coordinates Metal render pass lifecycle, deferred full-target clears (folding clears
// into the next draw pass's loadAction = Clear), and Apple Silicon / iOS TBDR policies.
class TomtRenderPassPlanner
{
public:
	static TomtRenderPassPlanner &Instance();

	// Record a full-attachment clear to be folded into the next BeginRenderPass() on |pass|.
	void QueueFullClear( MTL::RenderPassDescriptor *pass,
		bool color, unsigned long colorValue,
		bool depth, float depthValue,
		bool stencil, unsigned int stencilValue );

	// Apply any pending clear targeting |pass| before creating a render command encoder.
	// Returns true if loadActions were modified (caller should call RestoreLoadActions after
	// creating the encoder so the descriptor returns to LoadActionLoad for subsequent passes).
	bool ApplyPendingClear( MTL::RenderPassDescriptor *pass );
	void RestoreLoadActions( MTL::RenderPassDescriptor *pass );

	// Flush a queued clear immediately with an empty pass (used before Present/Blit/Detach
	// when no draw followed the clear).
	void FlushPendingClear( MTL::CommandBuffer *cmdBuf, MTL::RenderPassDescriptor *pass );
	void FlushAnyPendingClear( MTL::CommandBuffer *cmdBuf );

	// Drop any pending clear targeting |pass| (e.g. when the FBO is destroyed).
	void InvalidatePass( MTL::RenderPassDescriptor *pass );

	// Count a render pass break caused by |reason| (only when an encoder was actually open).
	static void RecordPassBreak( TomtPassBreakReason reason );

	bool HasPendingClearFor( const MTL::RenderPassDescriptor *pass ) const
	{
		return m_pending.HasAny() && m_pending.pass == pass;
	}

private:
	TomtPendingClear m_pending;

	// Saved load actions while ApplyPendingClear() is active for a single renderCommandEncoder() call.
	bool m_savedValid = false;
	int m_savedColorLoad[4] = {};
	int m_savedDepthLoad = 0;
	int m_savedStencilLoad = 0;
};

#endif // TOMT_METAL_RENDER_PASS_PLANNER_H
