//===== Copyright c 1996-2008, Valve Corporation, All rights reserved. ======//
//
// Purpose: Decode VFONT1 resources for FreeType
//
//===========================================================================//

#ifndef COMMON_VALVE_FONT
#define COMMON_VALVE_FONT

#include "tier1/utlbuffer.h"

namespace ValveFont
{
inline bool DecodeFont( CUtlBuffer &buffer )
{
	static const char tag[] = "VFONT1";
	const int size = buffer.TellPut() - ( sizeof( tag ) - 1 );
	unsigned char *data = static_cast<unsigned char *>( buffer.Base() );
	if ( size <= 0 || memcmp( data + size, tag, sizeof( tag ) - 1 ) )
		return false;

	// The final byte before the tag counts the salt, including the count byte.
	const int saltSize = data[size - 1];
	if ( saltSize == 0 || saltSize >= size )
		return false;

	const int fontSize = size - saltSize;
	unsigned char key = 0xA7;
	for ( int i = fontSize; i < size - 1; ++i )
		key ^= static_cast<unsigned char>( data[i] + 0xA7 );

	for ( int i = 0; i < fontSize; ++i )
	{
		const unsigned char encoded = data[i];
		data[i] ^= key;
		key = static_cast<unsigned char>( encoded + 0xA7 );
	}

	buffer.SeekPut( CUtlBuffer::SEEK_HEAD, fontSize );
	return true;
}
}

#endif // COMMON_VALVE_FONT
