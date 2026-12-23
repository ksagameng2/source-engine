// Cache hint compatibility for code imported from newer Source branches.
#ifndef TIER0_CACHE_HINTS_H
#define TIER0_CACHE_HINTS_H

#ifndef CACHE_LINE_SIZE
#define CACHE_LINE_SIZE 128
#endif

#ifndef PREFETCH_128
#define PREFETCH_128( base, offset ) __builtin_prefetch( (const char *)(base) + (offset), 0, 3 )
#endif

#ifndef PREZERO_128
#include <stdint.h>
#include <string.h>
#define PREZERO_128( POINTER, OFFSET )										\
	{																		\
		intptr_t __tempPtr__ = (intptr_t)((char *)(POINTER) + (OFFSET));	\
		__tempPtr__ &= -128;												\
		memset((void*)__tempPtr__, 0, 128);									\
	}
#endif

#endif // TIER0_CACHE_HINTS_H
