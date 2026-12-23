#ifndef TOMT_METAL_UPLOAD_RING_H
#define TOMT_METAL_UPLOAD_RING_H

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace MTL
{
	class Buffer;
}

class TomtUploadRing
{
public:
	static constexpr uint64_t kFramesInFlight = 3;
	static constexpr size_t kMaxPooledPerSize = 16;

	static TomtUploadRing &Instance();

	// Acquires a retained shared MTL::Buffer of at least `size` bytes (exact-size pooled).
	MTL::Buffer *AcquireBuffer( size_t size );

	// Takes ownership of a retained buffer and defers reuse/release until GPU frames retire.
	void RetireBuffer( MTL::Buffer *buffer, size_t size );

	// Called once per Present() after committing the frame's command buffer.
	void OnFramePresented();

	// Releases all pooled and retired buffers (shutdown/cleanup).
	void Clear();

private:
	struct RetiredEntry
	{
		MTL::Buffer *buffer;
		size_t size;
		uint64_t retireFrame;
	};

	uint64_t m_frameIndex = 0;
	std::vector<RetiredEntry> m_retired;
	std::unordered_map<size_t, std::vector<MTL::Buffer *>> m_freePool;
};

#endif // TOMT_METAL_UPLOAD_RING_H
