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
#define CALL_ATTRIB_HOOK_INT( retval, hookName )																			\
	IHasAttributes *retval##_pAttribInterface = assert_cast<IHasAttributes *>( (IHasAttributes *)this );						\
	retval = retval##_pAttribInterface->GetAttributeManager()->ApplyAttributeInt( retval, (CBaseEntity *)this, #hookName );	\

#define CALL_ATTRIB_HOOK_INT_ON_OTHER( owner, retval, hookName )																			\
	if ( owner ) { \
	IHasAttributes *retval##_pAttribInterface = dynamic_cast<IHasAttributes *>( owner );				\
	CAttributeManager *retval##_pManager = retval##_pAttribInterface->GetAttributeManager();							\
	retval = retval##_pManager->ApplyAttributeInt( retval, (CBaseEntity *)owner, #hookName ); }							

#define CALL_ATTRIB_HOOK_FLOAT( retval, hookName )																				\
	IHasAttributes *retval##_pAttribInterface = assert_cast<IHasAttributes *>( (IHasAttributes *)this );							\
	retval = retval##_pAttribInterface->GetAttributeManager()->ApplyAttributeFloatWrapper( retval, (CBaseEntity *)this, #hookName );	\

#define CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( owner, retval, hookName )	\
	if ( owner ) { \
	IHasAttributes *retval##_pAttribInterface = dynamic_cast<IHasAttributes *>( owner );							\
	retval = retval##_pAttribInterface->GetAttributeManager()->ApplyAttributeFloatWrapper( retval, (CBaseEntity *)owner, #hookName ); }	\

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
	virtual float	ApplyAttributeFloatWrapper( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook );
	virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING );
	virtual int		ApplyAttributeInt( int iValue, CBaseEntity *pInitiator, const char *pszAttribHook );

	//--------------------------------------------------------
	// Networking
#ifdef CLIENT_DLL
	virtual void	OnDataChanged( DataUpdateType_t updateType );
#endif

	//--------------------------------------------------------
	// memory handling
	void *operator new( size_t stAllocateBlock );
	void *operator new( size_t stAllocateBlock, int nBlockUse, const char *pFileName, int nLine );

protected:
	CUtlVector<EHANDLE>							m_Providers;
	CNetworkVarForDerived( bool,				m_bDirtyProviders );
	CNetworkVarForDerived( EHANDLE,				m_hOuter );
	bool										m_bPreventLoopback;
	CNetworkVarForDerived( attributeprovidertypes_t,	m_ProviderType );

protected:
	void	ClearCache( void );

private:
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
	// Data received from the server
	bool						m_bClientDirtyProviders;
	CUtlVector< int >			m_aProvidersFromServer;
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
	virtual float	ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook = NULL_STRING );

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
