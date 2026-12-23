//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: CEconItem, a shared object for econ items
//
//=============================================================================

#ifndef ECONITEMINTERFACE_H
#define ECONITEMINTERFACE_H

#ifdef _WIN32
#pragma once
#endif

class CEconItemDefinition;
class CEconItemAttributeDefinition;

//-----------------------------------------------------------------------------
// Purpose: A compile-time check to verify that the static type of the variable
//			that we're passing in to FindAttribute() to hold the attribute value
//			output is an attribute type we at least kind of understand. If an
//			invalid type is passed in, the compiler will fail to find a valid
//			function to call.
//-----------------------------------------------------------------------------

template < typename T >
struct IsValidAttributeType { };

template < >
struct IsValidAttributeType<float> { enum { value = 1 }; };

template < >
struct IsValidAttributeType<uint32> { enum { value = 1 }; };

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------

class IEconItemInterface
{
public:
	virtual ~IEconItemInterface() { }

	// Is an attribute present? We neither know nor care anything about the attribute
	// value stored.
	bool FindAttribute( const CEconItemAttributeDefinition *pAttrDef ) const
	{
		return FindAttributeInternal( pAttrDef, NULL );
	}

	// If an attribute is present, it will copy the value into out_pValue and return true.
	// If the attribute is not present, it will return false and not touch the value in
	// out_pValue. If a T is passed in that is not a type the attribute system understands,
	// this function will fail to compile.
	template < typename T >
	bool FindAttribute( const CEconItemAttributeDefinition *pAttrDef, T *out_pValue ) const
	{
		Assert( IsValidAttributeType<T>::value );
		Assert( sizeof( T ) >= sizeof( float ) );

		return FindAttributeInternal( pAttrDef, (float *)out_pValue );
	}

	// IEconItemInterface common implementation.
	virtual bool IsTradable() const;
	virtual bool IsUsableInCrafting() const;

	// IEconItemInterface interface.
	virtual const GameItemDefinition_t *GetItemDefinition() const = 0;

	virtual uint32			GetAccountID() const = 0;
	virtual int32			GetQuality() const = 0;
	virtual style_index_t	GetStyle() const = 0;
	virtual uint8			GetFlags() const = 0;
	virtual eEconItemOrigin GetOrigin() const = 0;
	virtual int				GetQuantity() const = 0;
	virtual uint32			GetItemLevel() const = 0;
	virtual bool			GetInUse() const = 0;			// is this item in use somewhere in the backend? (ie., cross-game trading)

	virtual const char	   *GetCustomName() const = 0;		// get a user-generated name, if present, otherwise NULL; return value is UTF8
	virtual const char	   *GetCustomDesc() const = 0;		// get a user-generated flavor text, if present, otherwise NULL; return value is UTF8

	// IEconItemInterface attribute iteration interface. This is not meant to be used for
	// attribute lookup! This is meant for anything that requires iterating over the full
	// attribute list.
	virtual void IterateAttributes( class IEconItemAttributeIterator *pIterator ) const = 0;

private:
	virtual bool FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const = 0;
};

class IEconItemAttributeIterator
{
public:
	virtual ~IEconItemAttributeIterator ( ) { }

	virtual bool PassesFilter ( const CEconItemAttributeDefinition *pAttrDef ) const { return true; }
	virtual void Callback ( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value ) = 0;
};

#endif // ECONITEMINTERFACE_H