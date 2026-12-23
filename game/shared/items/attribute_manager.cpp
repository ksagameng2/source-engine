//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "attribute_manager.h"
#include "gamestringpool.h"
#include "saverestore.h"
#include "saverestore_utlvector.h"
#include "fmtstr.h"
#include "KeyValues.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"



//==================================================================================================================
// ATTRIBUTE MANAGER SAVE/LOAD & NETWORKING
//===================================================================================================================
BEGIN_DATADESC_NO_BASE( CAttributeManager )
	DEFINE_UTLVECTOR( m_Providers,			FIELD_EHANDLE ),
	DEFINE_FIELD( m_bDirtyProviders,		FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hOuter,					FIELD_EHANDLE ),
	// DEFINE_FIELD( m_bPreventLoopback,	FIELD_BOOLEAN ),		// Don't need to save
	DEFINE_FIELD( m_ProviderType,			FIELD_INTEGER ),
END_DATADESC()

BEGIN_DATADESC( CAttributeContainer )
	DEFINE_EMBEDDED( m_Item ),
END_DATADESC()

#ifndef CLIENT_DLL
EXTERN_SEND_TABLE( DT_ScriptCreatedItem );
#else
EXTERN_RECV_TABLE( DT_ScriptCreatedItem );
#endif

BEGIN_NETWORK_TABLE_NOBASE( CAttributeManager, DT_AttributeManager )
#ifndef CLIENT_DLL
	SendPropEHandle( SENDINFO(m_hOuter) ),
	SendPropInt( SENDINFO(m_ProviderType), 4, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO(m_bDirtyProviders) ),
#else
	RecvPropEHandle( RECVINFO(m_hOuter) ),
	RecvPropInt( RECVINFO(m_ProviderType) ),
	RecvPropBool( RECVINFO(m_bDirtyProviders) ),
#endif
END_NETWORK_TABLE()

BEGIN_NETWORK_TABLE_NOBASE( CAttributeContainer, DT_AttributeContainer )
#ifndef CLIENT_DLL
	SendPropEHandle( SENDINFO(m_hOuter) ),
	SendPropInt( SENDINFO(m_ProviderType), 4, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO(m_bDirtyProviders) ),
	SendPropDataTable(SENDINFO_DT(m_Item), &REFERENCE_SEND_TABLE(DT_ScriptCreatedItem)),
#else
	RecvPropEHandle( RECVINFO(m_hOuter) ),
	RecvPropInt( RECVINFO(m_ProviderType) ),
	RecvPropBool( RECVINFO(m_bDirtyProviders) ),
	RecvPropDataTable(RECVINFO_DT(m_Item), 0, &REFERENCE_RECV_TABLE(DT_ScriptCreatedItem)),
#endif
END_NETWORK_TABLE()

template< class T > T AttributeConvertFromFloat( float flValue )
{
	return static_cast<T>( flValue );
}

template<> float AttributeConvertFromFloat<float>( float flValue )
{
	return flValue;
}

template<> int AttributeConvertFromFloat<int>( float flValue )
{
	return RoundFloatToInt( flValue );
}

// NOTE: This has to be the last file included!
#include "tier0/memdbgoff.h"

//-----------------------------------------------------------------------------
// All fields in the object are all initialized to 0.
//-----------------------------------------------------------------------------
void *CAttributeManager::operator new( size_t stAllocateBlock )
{
	// call into engine to get memory
	Assert( stAllocateBlock != 0 );
	void *pMem = malloc( stAllocateBlock );
	memset( pMem, 0, stAllocateBlock );
	return pMem;
};

void *CAttributeManager::operator new( size_t stAllocateBlock, int nBlockUse, const char *pFileName, int nLine )
{
	// call into engine to get memory
	Assert( stAllocateBlock != 0 );				
	void *pMem = malloc( stAllocateBlock );
	memset( pMem, 0, stAllocateBlock );
	return pMem;
}

#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeManager::OnDataChanged( DataUpdateType_t updateType )
{
	// Rebuild the providers list
	if ( m_bDirtyProviders.Get() != m_bClientDirtyProviders )		// TODO: Figure out why m_bDirtyProviders isn't getting networked to the client
	{
		RebuildProviderList();

		m_bClientDirtyProviders = m_bDirtyProviders.Get();
	}
}
void CAttributeManager::RebuildProviderList()
{
	// derived classes handle rebuilding provider list
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Call this inside your entity's Spawn()
//-----------------------------------------------------------------------------
void CAttributeManager::InitializeAttributes( CBaseEntity *pEntity )
{
	Assert( dynamic_cast<IHasAttributes*>( pEntity ) );
	m_hOuter = pEntity;
	m_bPreventLoopback = false;
}

//=====================================================================================================
// ATTRIBUTE PROVIDERS
//=====================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeManager::AddProvider( CBaseEntity *pProvider )
{
	// Make sure he's not already in our list, and prevent circular provision
	//Assert( !IsBeingProvidedToBy(pProvider) );
	//Assert( !IsProvidingTo(pProvider) );
	if ( IsBeingProvidedToBy(pProvider) || IsProvidingTo(pProvider) )
		return;

	// Ensure he's allowed to provide
	Assert( dynamic_cast<IHasAttributes *>(pProvider) );

	m_bDirtyProviders = !m_bDirtyProviders.Get();
	m_Providers.AddToTail( pProvider );

	ClearCache();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeManager::RemoveProvider( CBaseEntity *pProvider )
{
	if ( m_Providers.FindAndRemove( pProvider ) )
	{
		m_bDirtyProviders = !m_bDirtyProviders.Get();
	}

	ClearCache();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeManager::ClearCache( void )
{
	if ( m_bPreventLoopback )
		return;

	m_CachedResults.Purge();

	m_bPreventLoopback = true;

	// Tell all providers relying on me that they need to wipe their cache too
	int iCount = m_Providers.Count();
	for ( int iHook = 0; iHook < iCount; iHook++ )
	{
		IHasAttributes *pAttribInterface = dynamic_cast<IHasAttributes *>(m_Providers[iHook].Get());
		if ( pAttribInterface )
		{
			pAttribInterface->GetAttributeManager()->ClearCache();
		}
	}

	// Tell our owner that he needs to clear his too, in case he has attributes affecting him
	IHasAttributes *pMyAttribInterface = dynamic_cast<IHasAttributes *>( m_hOuter.Get().Get() );
	if ( pMyAttribInterface )
	{
		pMyAttribInterface->GetAttributeManager()->ClearCache();
	}

	m_bPreventLoopback = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseEntity *CAttributeManager::GetProvider( int iIndex )
{ 
	Assert( iIndex >= 0 && iIndex < m_Providers.Count() );
	return m_Providers[iIndex]; 
}

//-----------------------------------------------------------------------------
// Purpose: Return true if this entity is providing attributes to the specified entity
//-----------------------------------------------------------------------------
bool CAttributeManager::IsProvidingTo( CBaseEntity *pEntity )
{
	IHasAttributes *pAttribInterface = dynamic_cast<IHasAttributes *>(pEntity);
	if ( pAttribInterface )
	{
		if ( pAttribInterface->GetAttributeManager()->IsBeingProvidedToBy( GetOuter() ) )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if this entity is being provided attributes by the specified entity
//-----------------------------------------------------------------------------
bool CAttributeManager::IsBeingProvidedToBy( CBaseEntity *pEntity )
{
	return ( m_Providers.Find( pEntity ) != m_Providers.InvalidIndex() );
}

//=====================================================================================================
// ATTRIBUTE HOOKS
//=====================================================================================================

//-----------------------------------------------------------------------------
// Purpose: Wrapper that checks to see if we've already got the result in our cache
//-----------------------------------------------------------------------------
float CAttributeManager::ApplyAttributeFloatWrapper( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, CUtlVector<CBaseEntity*> *pItemList )
{
	// For fast lookup
	// This should already be in the string pool.
	string_t iszAttribHook = AllocPooledString(pszAttribHook);

	int iCount = m_CachedResults.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_CachedResults[i].iAttribHook == iszAttribHook )
		{
			if ( m_CachedResults[i].flIn == flValue )
				return m_CachedResults[i].flOut;

			// We've got a cached result for a different flIn value. Remove the cached result to
			// prevent stacking up entries for different requests (i.e. crit chance)
			m_CachedResults.Remove(i);
		}
	}

	// Wasn't in cache. Do the work.
	float flResult = ApplyAttributeFloat( flValue, pInitiator, pszAttribHook, iszAttribHook, pItemList );

	// Add it to our cache
	int iIndex = m_CachedResults.AddToTail();
	m_CachedResults[iIndex].flIn = flValue;
	m_CachedResults[iIndex].flOut = flResult;
	m_CachedResults[iIndex].iAttribHook = iszAttribHook;

	return flResult;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CAttributeManager::ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook, CUtlVector<CBaseEntity*> *pItemList )
{
	if ( m_bPreventLoopback || !GetOuter() )
		return flValue;

	// We need to prevent loopback between two items both providing to the same entity.
	m_bPreventLoopback = true;

	// See if we have any providers. If we do, tell them to apply.
	int iCount = m_Providers.Count();
	for ( int iHook = 0; iHook < iCount; iHook++ )
	{
		if ( m_Providers[iHook].Get() == pInitiator )
			continue;

		// Don't allow weapons to provide to other weapons being carried by the same person
		IHasAttributes *pAttribInterface = dynamic_cast<IHasAttributes *>(m_Providers[iHook].Get());
		if ( pAttribInterface )
		{
			if ( pInitiator && pAttribInterface->GetAttributeManager()->GetProviderType() == PROVIDER_WEAPON )
			{
				IHasAttributes *pInitiatorAttribInterface = dynamic_cast<IHasAttributes *>(pInitiator);
				if ( pInitiatorAttribInterface->GetAttributeManager()->GetProviderType() == PROVIDER_WEAPON )
					continue;
			}

			flValue = pAttribInterface->GetAttributeManager()->ApplyAttributeFloat( flValue, pInitiator, pszAttribHook, iszAttribHook, pItemList );
		}
	}

	// Then see if our owner has any attributes he wants to apply as well.
	// i.e. An aura is providing attributes to this weapon's carrier.
	IHasAttributes *pMyAttribInterface = dynamic_cast<IHasAttributes *>( m_hOuter.Get().Get() );
	if ( pMyAttribInterface->GetAttributeOwner() )
	{
		IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( pMyAttribInterface->GetAttributeOwner() );
		if ( pOwnerAttribInterface )
		{
			flValue = pOwnerAttribInterface->GetAttributeManager()->ApplyAttributeFloat( flValue, pInitiator, pszAttribHook, iszAttribHook, pItemList );
		}
	}

	m_bPreventLoopback = false;

	return flValue;
}

//=====================================================================================================
// ATTRIBUTE CONTAINER
//=====================================================================================================

//-----------------------------------------------------------------------------
// Purpose: Call this inside your entity's Spawn()
//-----------------------------------------------------------------------------
void CAttributeContainer::InitializeAttributes( CBaseEntity *pEntity )
{
	BaseClass::InitializeAttributes( pEntity );

#ifndef CLIENT_DLL
	if ( !m_Item.IsValid() )
	{
		Warning("Item '%s' not setup correctly. Attempting to create attributes on an unitialized item.\n", m_hOuter.Get()->GetDebugName() );
	}
#endif

	ClearCache();
}

#define ATTRIBUTE_SAVE_BLOCKNAME	"CAttributeManager"
#define ATTRIBUTE_SAVE_VERSION		2

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CAttributeContainer::Save( ISave &save )				
{ 
	if ( !save.WriteAll( this, GetDataDescMap() ) )
		return false;

	// Write out our attributes
	save.StartBlock( ATTRIBUTE_SAVE_BLOCKNAME );
	short temp = ATTRIBUTE_SAVE_VERSION;
	save.WriteShort( &temp );
	temp = (short)m_Item.GetNumAttributes();
	save.WriteShort( &temp );

	for ( int i = 0; i < temp; i++ )
	{
		save.StartBlock();
		CScriptCreatedAttribute *pAttribute = m_Item.GetAttribute(i);
		pAttribute->Save( save );
		save.EndBlock();
	}

	save.EndBlock();

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CAttributeContainer::Restore( IRestore &restore )
{ 
	if ( !restore.ReadAll( this, GetDataDescMap() ) )
		return false;

	// Read in our attributes
	char szBlockName[SIZE_BLOCK_NAME_BUF];
	restore.StartBlock( szBlockName );
	if ( strcmp( szBlockName, ATTRIBUTE_SAVE_BLOCKNAME ) == 0 )
	{
		short version;
		restore.ReadShort( &version );
		if ( version == ATTRIBUTE_SAVE_VERSION )
		{
			short nToRestore;
			restore.ReadShort( &nToRestore );

			m_Item.DestroyAllAttributes();

			for ( int i = 0; i < nToRestore; i++ )
			{
				restore.StartBlock();
				// Make the attribute
				CScriptCreatedAttribute *pAttribute = new CScriptCreatedAttribute(0);
				pAttribute->Restore( restore );
				// Add to our list
				m_Item.AddAttribute( pAttribute );

				restore.EndBlock();
			}
		}
	}
	restore.EndBlock();

	return true; 
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CAttributeContainer::ApplyAttributeFloat( float flValue, CBaseEntity *pInitiator, const char *pszAttribHook, string_t iszAttribHook, CUtlVector<CBaseEntity*> *pItemList )
{
	if ( m_bPreventLoopback || !GetOuter() )
		return flValue;

	// We need to prevent loopback between two items both providing to the same entity.
	m_bPreventLoopback = true;

	// Apply all the attributes within this manager
	int iAttributes = m_Item.GetNumAttributes();
	for ( int i = 0; i < iAttributes; i++ )
	{
		CScriptCreatedAttribute *pAttribute = m_Item.GetAttribute(i);
		attribute_scriptfile_data *pData = pAttribute->GetStaticData();

		// The first time we try to compare to an attribute, we alloc this for faster future lookup
		if ( pData->m_iszAttributeClass == NULL_STRING && pData->m_pszAttributeClass )
		{
			pData->m_iszAttributeClass = AllocPooledString( pData->m_pszAttributeClass );
		}

		if ( pData->m_iszAttributeClass == iszAttribHook )
		{
			// If we are keep track (ie. pItemList != NULL), then put the item in the list.
			if ( pItemList )
			{
				if ( pItemList->Find( GetOuter() ) == -1 )
				{
					pItemList->AddToTail( GetOuter() );
				}
			}

			switch ( pData->m_iDescriptionFormat )
			{
			case ATTDESCFORM_VALUE_IS_PERCENTAGE:
			case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
				{
					flValue *= pAttribute->GetValue();
				}
				break;

			case ATTDESCFORM_VALUE_IS_ADDITIVE:
			case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
				{
					flValue += pAttribute->GetValue();
				}
				break;

			case ATTDESCFORM_VALUE_IS_OR:
				{
					int iTmp = flValue;
					iTmp |= (int)pAttribute->GetValue();
					flValue = iTmp;
				}
				break;

			default:
				// Unknown value format. 
				Assert( 0 );
				break;
			}
		}
	}

	m_bPreventLoopback = false;

	return BaseClass::ApplyAttributeFloat( flValue, pInitiator, pszAttribHook, iszAttribHook, pItemList );
}

