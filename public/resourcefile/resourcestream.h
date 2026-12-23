//===== Copyright c 1996-2008, Valve Corporation, All rights reserved. ======//
//
// Purpose:
//
// $NoKeywords: $
//===========================================================================//

#include "resourcefile/schema.h"

#ifndef RESOURCESTREAM_H
#define RESOURCESTREAM_H


#ifdef COMPILER_MSVC
#pragma once
#endif

#include "tier0/platform.h"
#include "tier0/basetypes.h"
#include "tier0/dbg.h"
#include "tier1/strtools.h"


template < uint nAlignment = 1, uint nCookie = 0 >
struct ResourceClassProperties_t
{
	enum {kDataAlignment = nAlignment};
	enum {kDataCookie = nCookie};// 0 means no cookie
};

template <typename T>
struct ResourceClassPropertiesSelector_t : public ResourceClassProperties_t < sizeof( T )&1 ? 1 : sizeof( T )&3 ? 2 : 4 > // heuristic: 1-, 2- and 4-byte aligned type size calls for 1-, 2- and 4-byte alignment by default
{
};



//#define DATALINKER_ALIGNMENT(ALIGNMENT) enum {kDataAlignment = ALIGNMENT}


#define RESOURCE_CLASS_ALIGNMENT(CLASS, ALIGNMENT) template <> struct ResourceClassPropertiesSelector_t<CLASS> {enum {kDataAlignment = ALIGNMENT};}

RESOURCE_CLASS_ALIGNMENT( float, 4 );
RESOURCE_CLASS_ALIGNMENT( int32, 4 );
RESOURCE_CLASS_ALIGNMENT( int16, 2 );
RESOURCE_CLASS_ALIGNMENT( int8, 1 );
RESOURCE_CLASS_ALIGNMENT( uint32, 4 );
RESOURCE_CLASS_ALIGNMENT( uint16, 2 );
RESOURCE_CLASS_ALIGNMENT( uint8, 1 );

inline byte *ResolveOffset( int32 *pOffset )
{
	int offset = *pOffset;
	return offset ? ( ( byte* )pOffset ) + offset : NULL;
}

inline byte *ResolveOffsetFast( const int32 *pOffset )
{
	int offset = *pOffset;
	Assert( offset != 0 );
	return ( ( byte* )pOffset ) + offset;
}


template <typename T>
class CLockedResource
{
private:
	T *m_pData;
	uint m_nCount; // number of allocated data elements
	//uint m_nStride; // normally sizeof(T), but may be not
	uint m_nClassCRC;
public:
	CLockedResource(): m_pData( NULL ), m_nCount( 0 )  {}
	CLockedResource( T *pData, uint nCount ): m_pData( pData ), m_nCount( nCount )  {}

	// emulates pointer arithmetics
	CLockedResource<T> operator + ( int nOffset ) { Assert( m_nCount <= (uint)nOffset); return CLockedResource<T>( m_pData + nOffset, m_nCount - (uint)nOffset ); }

	operator const T* ()const { return m_pData; }
	operator T* (){ return m_pData; }
	uint Count()const{return m_nCount;}
};




// AT RUN-TIME ONLY the offset converts automatically into pointers to the appropritate type
// at tool-time, you should use LinkSource_t and LinkTarget_t
class CResourcePointerBase
{
protected:
	int32 m_nOffset;
public:
	bool operator == ( int zero )const
	{
		Assert( zero == 0 );
		return m_nOffset == zero;
	}

	bool IsNull()const
	{
		return m_nOffset == 0;
	}

	int32 NotNull()const
	{
		return m_nOffset;
	}

	int32 GetOffset() const
	{
		return m_nOffset;
	}

	const byte* GetRawPtr() const
	{
		return ResolveOffsetFast( &m_nOffset );
	}

	byte* GetRawPtr()
	{
		return ResolveOffsetFast( &m_nOffset );
	}

	void SetRawPtr( const void* p )
	{
		intp nOffset = ( intp )p - ( intp )&m_nOffset;
		m_nOffset = ( int32 )nOffset;
		Assert( m_nOffset == nOffset );
	}
};

template <typename T>
class CResourcePointer: public CResourcePointerBase
{
public:
	const T* GetPtr()const
	{
		// validate
		byte *ptr = ResolveOffsetFast( &m_nOffset );
		return ( const T* )ptr;
	}
	T* GetPtr()
	{
		// validate
		byte *ptr = ResolveOffsetFast( &m_nOffset );
		return ( T* )ptr;
	}
	//const T* GetPtrFast()const {return (const T*)ResolveOffsetFast(&m_nOffset);}
	operator const T* ()const
	{
		return GetPtr();
	}
	const T* operator ->() const
	{
		return GetPtr();
	}

	void operator = ( const T* pT )
	{
		SetPtr(pT);
	}
	void SetPtr( const T* pT )
	{
		SetRawPtr( pT );
	}
};

// never construct this - only the Resource stream may construct or load data that contains ResourceArray or ResourcePointer; use LockedResource or naked pointer or CUtlBuffer or something like that instead

class CResourceArrayBase
{
public:
	CResourceArrayBase()
	{
		m_nOffset = 0;
		m_nCount = 0;
	}

	bool operator == ( int zero )const
	{
		Assert( zero == 0 );
		return m_nOffset == zero;
	}

	bool IsNull()const
	{
		return m_nOffset == 0;
	}

	int32 NotNull()const
	{
		return m_nOffset;
	}

	const byte* GetRawPtr() const
	{
		// validate
		return ResolveOffsetFast( &m_nOffset );
	}

	byte* GetRawPtr()
	{
		// validate
		return ResolveOffsetFast( &m_nOffset );
	}

	int Count() const
	{
		return m_nCount;
	}

	void WriteDirect( int nCount, void *pData )
	{
		m_nOffset = ((intp)pData) - (intp)&m_nOffset;
		m_nCount = nCount;
	}

private:
	CResourceArrayBase(const CResourceArrayBase&rThat ){} // private: we don't want to recompute offsets every time we copy a structure
protected:
	int32 m_nOffset;
	uint32 m_nCount;
};

template < typename T >
class CResourceArray: public CResourceArrayBase
{
public:
	CResourceArray(): CResourceArrayBase() {}

private:
	CResourceArray( const CResourceArray<T>&rThat ){} // private: we don't want to recompute offsets every time we copy a structure
public:
	const T& operator []( int nIndex ) const
	{
		Assert( (uint)nIndex < m_nCount );
		return this->GetPtr()[nIndex];
	}

	T& operator []( int nIndex ) 
	{
		Assert( (uint)nIndex < m_nCount );
		return this->GetPtr()[nIndex];
	}

	CResourceArray<T>& operator = ( const CLockedResource<T> & lockedResource )
	{
		m_nOffset = ((intp)(const T*)lockedResource) - (intp)&m_nOffset;
		m_nCount = lockedResource.Count();
		return *this;
	}

	const T* GetPtr() const
	{
		return ( const T* )GetRawPtr();
	}

	T* GetPtr()
	{
		return ( T* )GetRawPtr();
	}

	operator CLockedResource<T> () {return CLockedResource<T>( GetPtr(), Count() ) ; }
};

//////////////////////////////////////////////////////////////////////////
// this class may be useful at runtime to use fast serialize interface (without data linking)
//
class CResourceStream
{
public:
	// Constructor, destructor
	CResourceStream( uint nReserveSize = 16*1024*1024 );
	~CResourceStream();

	// Methods used to allocate space in the stream
	// just use Allocate<uint8>(100) to simply allocate 100 bytes of crap
	void *AllocateBytes( uint nCount );
	template <typename T> CLockedResource<T> Allocate( uint count = 1 ); 

	// Methods that write data into the stream
	template <typename T> CLockedResource<T> Write( const T &x );
	CLockedResource<float> WriteFloat( float x );
	CLockedResource<uint32> WriteU32( uint32 x );
	CLockedResource<uint16> WriteU16( uint16 x );
	CLockedResource<uint8> WriteByte( byte x );
	CLockedResource<char> WriteString( const char *pString );

	// Methods to force alignment of the next data written into the stream
	void Align( uint nAlignment, int nOffset = 0 );
	void AlignPointer();

	// How much data have we written into the stream?
	uint32 Tell() const;
	const void *TellPtr() const;

	void* Compile( );
	uint GetTotalSize() const;
	void Barrier() {} // no pointers crossing barriers allowed! all pointers are invalidated
	void PrintStats();
	void ClearStats();

	// This is the max alignment ever used within the stream
	uint GetStreamAlignment() const;

protected:
	enum 
	{ 
		COMMIT_STEP = 64*1024
	};

protected:
	void EnsureAvailable( uint addCapacity );

protected:
	uint8 *m_pData;       // the reserved virtual address space address
	uint m_nReserved; // the reserved virtual address space for the block of data
	uint m_nCommitted; // how much memory was already committed
	uint m_nUsed;   // this is the amount of currently used/allocated data, in bytes; may be unaligned

	uint m_nAlignBits; // the ( max alignment - 1 ) of the current block of data
	uint m_nMaxAlignment;
};

//-----------------------------------------------------------------------------
// Specialization for strings
//-----------------------------------------------------------------------------

class CResourceString: public CResourcePointer<char>
{
public:
	CResourceString& operator = ( const CLockedResource<char> & lockedCharResource )
	{
		SetPtr( (const char*)lockedCharResource );
		return *this;
	}
};

//-----------------------------------------------------------------------------
// Inline methods
//-----------------------------------------------------------------------------
template <typename T>
inline CLockedResource<T> CResourceStream::Allocate( uint nCount )
{
	// TODO: insert reflection code here
	uint nAlignment = ResourceClassPropertiesSelector_t<T>::kDataAlignment;
	Align( nAlignment );
	return CLockedResource<T>( ( T* )AllocateBytes( nCount * sizeof( T ) ), nCount );
}

inline void CResourceStream::AlignPointer()
{
	Align( sizeof( intp ) );
}

template <typename T>
inline CLockedResource<T> CResourceStream::Write( const T &x )
{
	CLockedResource<T> memory = Allocate<T>();
	*memory = x;
	return memory;
}

inline CLockedResource<float> CResourceStream::WriteFloat( float x )
{
	return Write( x );
}

inline CLockedResource<uint32> CResourceStream::WriteU32( uint32 x )
{
	return Write( x );
}

inline CLockedResource<uint16> CResourceStream::WriteU16( uint16 x )
{
	return Write( x );
}

inline CLockedResource<uint8> CResourceStream::WriteByte( byte x )
{
	return Write( x );
}

inline CLockedResource<char> CResourceStream::WriteString( const char *pString )
{
	int nLength = Q_strlen( pString );
	CLockedResource<char> memory = Allocate<char>(nLength+1);
	memcpy( (char*)memory, pString, nLength );
	return memory;
}

inline uint32 CResourceStream::Tell() const
{
	return m_nUsed;
}

inline const void *CResourceStream::TellPtr() const
{
	return m_pData + m_nUsed; 
}

inline void* CResourceStream::Compile( )
{
	return m_pData;
}

inline uint CResourceStream::GetTotalSize() const
{
	return m_nUsed;
}

inline uint CResourceStream::GetStreamAlignment() const
{
	return m_nMaxAlignment;
}

#endif // RESOURCESTREAM_H
