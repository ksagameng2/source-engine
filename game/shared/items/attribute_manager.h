//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: Attributable entities contain one of these, which handles game specific handling:
//				- Save / Restore
//				- Networking
//				- Attribute providers
//				- Application of attribute effects
//
//=============================================================================

#ifndef ATTRIBUTE_MANAGER_H
#define ATTRIBUTE_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "persistent_items.h"

// Provider types
enum attributeprovidertypes_t
{
	PROVIDER_GENERIC,
	PROVIDER_WEAPON,
};

//-----------------------------------------------------------------------------
// Macros for hooking the application of attributes
#define CALL_ATTRIB_HOOK_INT( retval, hookName )																\
	retval = CAttributeManager::AttribHookValue<int>( retval, #hookName, ( CBaseEntity* )this ); \

#define CALL_ATTRIB_HOOK_INT_ON_OTHER( owner, retval, hookName )												 \
	retval = CAttributeManager::AttribHookValue<int>( retval, #hookName, ( CBaseEntity* )owner ); \

#define CALL_ATTRIB_HOOK_FLOAT( retval, hookName )																  \
	retval = CAttributeManager::AttribHookValue<float>( retval, #hookName, ( CBaseEntity* )this ); \

#define CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( owner, retval, hookName )												   \
	retval = CAttributeManager::AttribHookValue<float>( retval, #hookName, ( CBaseEntity* )owner ); \

template< class T > T AttributeConvertFromFloat( float flValue );
template<> float AttributeConvertFromFloat<float>( float flValue );
template<> int AttributeConvertFromFloat<int>( float flValue );

//-----------------------------------------------------------------------------
// Purpose: Base Attribute manager.
//			This class knows how to apply attribute effects that have been
//			provided to its owner by other entities, but doesn't contain attributes itself.
//-----------------------------------------------------------------------------
class CAttributeManager
{
	DECLARE_CLASS_NOBASE( CAttributeManager );
public:
	DECLARE_DATADESC();
	DECLARE_EMBEDDED_NETWORKVAR();

	// Call this inside your entity's Spawn()
	virtual void InitializeAttributes( CBaseEntity *pEntity );

	CBaseEntity *GetOuter( void ) { return m_hOuter.Get(); }

	//--------------------------------------------------------
	// Attribute providers.
	// Other entities that are providing attributes to this entity (i.e. weapons being carried by a player)
	void AddProvider( CBaseEntity *pProvider );
	void RemoveProvider( CBaseEntity *pProvider );
	int  GetNumProviders( void ) { return m_Providers.Count(); }
	CBaseEntity *GetProvider( int iIndex );

	// Return true if this entity is providing attributes to the specified entity
	bool IsProvidingTo( CBaseEntity *pEntity );

	// Return true if this entity is being provided attributes by the specified entity
	bool IsBeingProvidedToBy( CBaseEntity *pEntity );

	// Provider types are used to prevent specified providers supplying to certain initiators
	void SetProviderType( attributeprovidertypes_t tType ) { m_ProviderType = tType; }
	attributeprovidertypes_t GetProviderType( void ) { return m_ProviderType; }

	//--------------------------------------------------------
	// Attribute hook. Use the CALL_ATTRIB_HOOK macros above.
	template <class T> static T AttribHookValue( T TValue, const char *pszAttribHook, CBaseEntity *pEntity, CUtlVector<CBaseEntity*> *pItemList = NULL )
	{
		// Do we have a hook?
		if ( pszAttribHook == NULL || pszAttribHook[0] == '\0' )
			return TValue;

		// Verify that we have an entity, at least as "this"
		if ( pEntity == NULL )
			return TValue;

		IHasAttributes *pAttribInterface = dynamic_cast<IHasAttributes*>( pEntity );
		Assert(pAttribInterface);	// If you hit this, you've probably got a hook incorrectly setup, because the entity it's hooking on doesn't know about attributes.
		if ( pAttribInterface )
		{
			float flValue = pAttribInterface->GetAttributeManager()->ApplyAttributeFloatWrapper( static_cast<float>( TValue ), pEntity, pszAttribHook, pItemList );
			TValue = AttributeConvertFromFloat<T>( flValue );
		}

		return TValue;
	}
	virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING, CUtlVector<CBaseEntity*> *pItemList = NULL );

	//--------------------------------------------------------
	// Attribute hook. Use the CALL_ATTRIB_HOOK macros above.
	//virtual float	ApplyAttributeFloatWrapper( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook );
	//virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING );
	//virtual int		ApplyAttributeInt( int iValue, CBaseEntity *pInitiator, const char *pszAttribHook );

	//--------------------------------------------------------
	// Networking
#ifdef CLIENT_DLL
	virtual void	RebuildProviderList();
	virtual void	OnDataChanged( DataUpdateType_t updateType );
#endif

	//--------------------------------------------------------
	// memory handling
	void *operator new( size_t stAllocateBlock );
	void *operator new( size_t stAllocateBlock, int nBlockUse, const char *pFileName, int nLine );

protected:
	CUtlVector<EHANDLE>							m_Providers;
	CNetworkVar( bool,				m_bDirtyProviders );
	CNetworkVar( EHANDLE,				m_hOuter );	
	CNetworkVar( attributeprovidertypes_t,	m_ProviderType );
	bool										m_bPreventLoopback;

protected:
	void	ClearCache( void );

private:
	virtual float	ApplyAttributeFloatWrapper( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, CUtlVector<CBaseEntity*> *pItemList = NULL );

	// Cached attribute results
	// We cache off requests for data, and wipe the cache whenever our providers change.
	struct cached_attribute_float_t
	{
		float		flIn;
		string_t	iAttribHook;
		float		flOut;
	};
	CUtlVector<cached_attribute_float_t>	m_CachedResults;

#ifdef CLIENT_DLL
public:		
	bool						m_bClientDirtyProviders;
#endif
};

//-----------------------------------------------------------------------------
// Purpose: This is an attribute manager that also knows how to contain attributes.
//-----------------------------------------------------------------------------
class CAttributeContainer : public CAttributeManager
{
public:
	DECLARE_DATADESC();
	DECLARE_CLASS( CAttributeContainer, CAttributeManager );
	DECLARE_EMBEDDED_NETWORKVAR();

	virtual void InitializeAttributes( CBaseEntity *pEntity );

	//--------------------------------------------------------
	// Attribute hook. Use the CALL_ATTRIB_HOOK macros above.
	virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING, CUtlVector<CBaseEntity*> *pItemList = NULL );


	CScriptCreatedItem *GetItem( void ) { return &m_Item; }
	void		SetItem( CScriptCreatedItem *pItem ) { m_Item.CopyFrom( *pItem ); }
	int	Save( ISave &save );
	int	Restore( IRestore &restore );

private:
	CNetworkVarEmbedded( CScriptCreatedItem,	m_Item );
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_AttributeManager );
EXTERN_RECV_TABLE( DT_AttributeContainer );
#else
EXTERN_SEND_TABLE( DT_AttributeManager );
EXTERN_SEND_TABLE( DT_AttributeContainer );
#endif

#endif // ATTRIBUTE_MANAGER_H
