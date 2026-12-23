#ifndef TOMT_METAL_PERF_H
#define TOMT_METAL_PERF_H

#include <chrono>
#include <cstdint>

struct TomtPerfCounters
{
	// Draws & render passes
	uint32_t draws;
	uint32_t beginPass;
	uint32_t endPass;
	uint32_t srgbBreaks;
	uint32_t clearBreaks;
	uint32_t blitBreaks;
	uint32_t fboBreaks;
	uint32_t queryBreaks;
	uint32_t detachBreaks;
	uint32_t resolveBreaks;
	uint32_t presentBreaks;

	// State binding
	uint32_t pipeBinds;
	uint32_t pipeSkips;

	// Compilation (count + microseconds)
	uint32_t shaderCompileCount;
	uint64_t shaderCompileUs;
	uint32_t pipeCompileCount;
	uint64_t pipeCompileUs;

	// Dynamic allocations & texture uploads
	uint32_t bufAllocCount;
	uint64_t bufAllocBytes;
	uint32_t texUploadCount;
	uint64_t texUploadBytes;

	// CPU synchronization & hot-path cost
	uint32_t queryWaitCount;
	uint64_t queryWaitUs;
	uint64_t flushCpuUs;
};

extern TomtPerfCounters g_tomtPerf;

struct TomtPerfScopeTimer
{
	uint64_t &m_accumUs;
	std::chrono::steady_clock::time_point m_start;

	explicit TomtPerfScopeTimer( uint64_t &accumUs )
		: m_accumUs( accumUs ), m_start( std::chrono::steady_clock::now() )
	{
	}

	~TomtPerfScopeTimer()
	{
		const auto elapsed = std::chrono::steady_clock::now() - m_start;
		m_accumUs += static_cast<uint64_t>(
			std::chrono::duration_cast<std::chrono::microseconds>( elapsed ).count() );
	}
};

#endif // TOMT_METAL_PERF_H
