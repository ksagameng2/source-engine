//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: CEconItem, a shared object for econ items
//
//=============================================================================

#include "cbase.h"
#include "econ_item.h"
#include "econ_item_schema.h"
#include "rtime.h"
#include "gcsdk/enumutils.h"

#ifdef GC_DLL
#include "gcsdk/sqlaccess/sqlaccess.h"
#endif

using namespace GCSDK;

#ifdef GC_DLL
IMPLEMENT_CLASS_MEMPOOL( CEconItem, 100 * 1000, CUtlMemoryPool::GROW_SLOW );
IMPLEMENT_CLASS_MEMPOOL( CEconItemCustomData, 50 * 1000, CUtlMemoryPool::GROW_SLOW );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Utility function to convert datafile strings to ints.
//-----------------------------------------------------------------------------
int StringFieldToInt( const char *szValue, const char **pValueStrings, int iNumStrings, bool bDontAssert ) 
{
	if ( !szValue || !szValue[0] )
		return -1;

	for ( int i = 0; i < iNumStrings; i++ )
	{
		if ( !Q_stricmp(szValue, pValueStrings[i]) )
			return i;
	}

	if ( !bDontAssert )
	{
		Assert( !"Missing value in StringFieldToInt()!" );
	}
	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: Utility function to convert datafile strings to ints.
//-----------------------------------------------------------------------------
int StringFieldToInt( const char *szValue, const CUtlVector<const char *>& vecValueStrings, bool bDontAssert )
{
	return StringFieldToInt( szValue, (const char **)&vecValueStrings[0], vecValueStrings.Count(), bDontAssert );
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
CEconItem::CEconItem()
	: BaseClass( )
	, m_pCustomData( NULL )
	, m_ulID( 0 )
	, m_unStyle( 0 )

{
	memset( &m_dirtyBits, 0, sizeof( m_dirtyBits ) );

#ifdef GC
	// to set defaults
	CSchItem item;
	DeserializeFromSchemaItem( item );

	COMPILE_TIME_ASSERT( sizeof( m_ulID ) == sizeof( item.m_ulID ) );
	COMPILE_TIME_ASSERT( sizeof( m_unAccountID ) == sizeof( item.m_unAccountID ) );
	COMPILE_TIME_ASSERT( sizeof( m_unDefIndex ) == sizeof( item.m_unDefIndex ) );
	COMPILE_TIME_ASSERT( sizeof( m_unLevel ) == sizeof( item.m_unLevel ) );
	COMPILE_TIME_ASSERT( sizeof( m_nQuality ) == sizeof( item.m_nQuality ) );
	COMPILE_TIME_ASSERT( sizeof( m_unInventory ) == sizeof( item.m_unInventory ) );
	COMPILE_TIME_ASSERT( sizeof( m_unFlags ) == sizeof( item.m_unFlags ) );
	COMPILE_TIME_ASSERT( sizeof( m_unOrigin ) == sizeof( item.m_unOrigin ) );
	COMPILE_TIME_ASSERT( sizeof( m_unStyle ) == sizeof( item.m_unStyle ) );
	// @note (Tom Bui): we need to know about any new fields
	// Need to add new fields to:
	// CEconItem::operator=
	// CEconItem::SerializeToSchemaItem
	// CEconItem::DeserializeFromSchemaItem
	// CEconItem::SerializeToProtoBufItem
	// CEconItem::DeserializeFromProtoBufItem
	// CEconItem::SerializeToSchemaItem
	// CEconManager::BYieldingLoadSOCache
	// CEconGetPlayerItemsJob::BYieldingHandleGetPlayerItemsV001
	COMPILE_TIME_ASSERT( CSchItem::k_iFieldMax == 13 );
#endif
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
CEconItem::~CEconItem()
{
	if ( m_pCustomData )
	{
		delete m_pCustomData;
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
CEconItem &CEconItem::operator=( const CEconItem& rhs )
{
	m_dirtyBits = rhs.m_dirtyBits;
	m_ulID = rhs.m_ulID;
	SetOriginalID( rhs.GetOriginalID() );
	m_unAccountID = rhs.m_unAccountID;
	m_unDefIndex = rhs.m_unDefIndex;
	m_unLevel = rhs.m_unLevel;
	m_nQuality = rhs.m_nQuality;
	m_unInventory = rhs.m_unInventory;
	SetQuantity( rhs.GetQuantity() );
	m_unFlags = rhs.m_unFlags;
	m_unOrigin = rhs.m_unOrigin;
	m_unStyle = rhs.m_unStyle;
	m_dirtyBits.m_bInUse = rhs.m_dirtyBits.m_bInUse;

	if ( rhs.m_pCustomData == NULL )
	{
		delete m_pCustomData;
		m_pCustomData = NULL;
	}
	else
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomName = rhs.m_pCustomData->m_sCustomName;
		m_pCustomData->m_sCustomDesc = rhs.m_pCustomData->m_sCustomDesc;
		m_pCustomData->m_vecAttributes = rhs.m_pCustomData->m_vecAttributes;
	}

	return *this;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetItemID( uint64 ulID ) 
{
	uint64 ulOldID = m_ulID;
	m_ulID = ulID;
	// only overwrite if we don't have an original id currently and we are a new item cloned off an old item
	if ( ulOldID != 0 && ulOldID != ulID && ( m_pCustomData == NULL || m_pCustomData->m_ulOriginalID == 0 ) && ulID != INVALID_ITEM_ID && ulOldID != INVALID_ITEM_ID )
	{
		SetOriginalID( ulOldID );
	}
	
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
uint64 CEconItem::GetOriginalID() const
{
	if ( m_pCustomData != NULL && m_pCustomData->m_ulOriginalID != 0 )
		return m_pCustomData->m_ulOriginalID; 
	return m_ulID;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetOriginalID( uint64 ulOriginalID )
{
	if ( ulOriginalID != m_ulID )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_ulOriginalID = ulOriginalID;
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
int CEconItem::GetQuantity() const
{
	if ( m_pCustomData != NULL )
		return m_pCustomData->m_unQuantity;
	return 1;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetQuantity( uint16 unQuantity )
{
	if ( m_pCustomData )
	{
		m_pCustomData->m_unQuantity = unQuantity;
	}
	else if ( unQuantity > 1 )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_unQuantity = unQuantity;
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const char *CEconItem::GetCustomName() const
{
	if ( m_pCustomData && m_pCustomData->m_sCustomName.IsEmpty() == false )
	{
		return m_pCustomData->m_sCustomName.Get();
	}
	return NULL;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetCustomName( const char *pName )
{
	if ( pName != NULL )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomName.Set( pName );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomName.Set( NULL );
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::IsEquipped() const
{
	if ( m_pCustomData )
	{
		FOR_EACH_VEC( m_pCustomData->m_vecEquipped, i )
		{
			CEconItemCustomData::EquippedInstance &curEquipInstance = m_pCustomData->m_vecEquipped[i];
			if ( GetItemSchema()->IsValidClass( curEquipInstance.m_unEquippedClass ) &&
				 curEquipInstance.m_unEquippedSlot != INVALID_EQUIPPED_SLOT )
				return true;
		}
	}

	return false;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::IsEquippedForClass( equipped_class_t unClass ) const
{
	return GetEquippedPositionForClass( unClass ) != INVALID_EQUIPPED_SLOT;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
equipped_slot_t CEconItem::GetEquippedPositionForClass( equipped_class_t nClass ) const
{
	if ( m_pCustomData )
	{
		FOR_EACH_VEC( m_pCustomData->m_vecEquipped, i )
		{
			if ( m_pCustomData->m_vecEquipped[i].m_unEquippedClass == nClass )
				return m_pCustomData->m_vecEquipped[i].m_unEquippedSlot;
		}
	}

	return INVALID_EQUIPPED_SLOT;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::UpdateEquippedState( equipped_class_t unClass, equipped_slot_t unSlot )
{
	VPROF_BUDGET( "CEconItem::UpdateEquippedState()", VPROF_BUDGETGROUP_STEAM );
	if ( m_pCustomData )
	{
		FOR_EACH_VEC( m_pCustomData->m_vecEquipped, i )
		{
			if ( m_pCustomData->m_vecEquipped[i].m_unEquippedClass == unClass )
			{
				m_pCustomData->m_vecEquipped[i].m_unEquippedSlot = unSlot;
				return;
			}
		}
	}

	if ( unSlot == INVALID_EQUIPPED_SLOT )
		return;

	EnsureCustomDataExists();

	CEconItemCustomData::EquippedInstance inst;
	inst.m_unEquippedClass = unClass;
	inst.m_unEquippedSlot = unSlot;

	m_pCustomData->m_vecEquipped.AddToTail( inst );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
int CEconItem::GetEquippedInstanceCount() const
{
	return m_pCustomData
		 ? m_pCustomData->m_vecEquipped.Count()
		 : 0;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::GetEquippedInstance( int iIdx, equipped_class_t *out_punClass, equipped_slot_t *out_punSlot ) const
{
	Assert( iIdx >= 0 );
	Assert( iIdx < GetEquippedInstanceCount() );
	Assert( m_pCustomData );
	Assert( out_punClass );
	Assert( out_punSlot );

	*out_punClass = m_pCustomData->m_vecEquipped[iIdx].m_unEquippedClass;
	*out_punSlot = m_pCustomData->m_vecEquipped[iIdx].m_unEquippedSlot;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const char *CEconItem::GetCustomDesc() const
{
	if ( m_pCustomData && m_pCustomData->m_sCustomDesc.IsEmpty() == false )
	{
		return m_pCustomData->m_sCustomDesc.Get();
	}
	return NULL;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetCustomDesc( const char *pDesc )
{
	if ( pDesc != NULL )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomDesc.Set( pDesc );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomDesc.Set( NULL );
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::GetInUse() const
{
	return ( m_dirtyBits.m_bInUse ) != 0;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::SetInUse( bool bInUse )
{
	if ( bInUse )
	{
		m_dirtyBits.m_bInUse = 1;
	}
	else
	{
		m_dirtyBits.m_bInUse = 0;
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const GameItemDefinition_t *CEconItem::GetItemDefinition() const
{
	const CEconItemDefinition  *pRet	  = GetItemSchema()->GetItemDefinition( GetDefinitionIndex() );
	const GameItemDefinition_t *pTypedRet = dynamic_cast<const GameItemDefinition_t *>( pRet );

	AssertMsg( pRet == pTypedRet, "Item definition of inappropriate type." );

	return pTypedRet;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::IsTradable() const
{
	return !m_dirtyBits.m_bInUse
		&& IEconItemInterface::IsTradable();
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const
{
	return pAttrDef
		&& HasAttribute( pAttrDef->GetDefinitionIndex(), *GetItemSchema(), out_pValue );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::IterateAttributes( IEconItemAttributeIterator *pIterator ) const
{
	Assert( pIterator );

	// custom attributes?
	FOR_EACH_VEC( CustomAttributes(), i )
	{
		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( CustomAttributes()[i].m_unDefinitionIndex );
		if ( pAttrDef && pIterator->PassesFilter( pAttrDef ) )
		{
			pIterator->Callback( pAttrDef, *(attrib_value_t *)&(CustomAttributes()[i].m_value.asUint32) );
		}
	}

	// in static attributes?
	const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( GetDefinitionIndex() );
	if ( !pItemDef )
		return;

	FOR_EACH_VEC( pItemDef->GetStaticAttributes(), i )
	{
		const static_attrib_t& static_attrib = pItemDef->GetStaticAttributes()[i];
		
		// we skip over static attributes that the GC will turn into dynamic attributes because otherwise we'll have
		// the appearance of iterating over them twice
		if ( !static_attrib.bForceGCToGenerate )
		{
			const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( static_attrib.iDefIndex );
			if ( pAttrDef && pIterator->PassesFilter( pAttrDef ) )
			{
				pIterator->Callback( pAttrDef, *(attrib_value_t *)&(pItemDef->GetStaticAttributes()[i].flValue) );
			}
		}
	}
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::IsUsableInCrafting() const
{
	return !m_dirtyBits.m_bInUse
		&& IEconItemInterface::IsUsableInCrafting();
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
const CUtlVector<CEconItem::attribute_t> &CEconItem::CustomAttributes() const
{
	if ( m_pCustomData )
	{
		return m_pCustomData->m_vecAttributes; 
	}
	// so I don't have to change the interface...
	static CUtlVector<attribute_t> sEmptyVecAttributes;
	return sEmptyVecAttributes;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::AddCustomAttribute( uint16 usDefinitionIndex, float flValue )
{
	EnsureCustomDataExists();
	int iIndex = m_pCustomData->m_vecAttributes.AddToTail();
	m_pCustomData->m_vecAttributes[iIndex].m_unDefinitionIndex = usDefinitionIndex;
	m_pCustomData->m_vecAttributes[iIndex].m_value.asFloat = flValue;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::AddCustomIntAttribute( uint16 usDefinitionIndex, uint32 unValue )
{
	EnsureCustomDataExists();
	int iIndex = m_pCustomData->m_vecAttributes.AddToTail();
	m_pCustomData->m_vecAttributes[iIndex].m_unDefinitionIndex = usDefinitionIndex;
	m_pCustomData->m_vecAttributes[iIndex].m_value.asUint32 = unValue;
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::AddOrSetCustomAttribute( uint16 usDefinitionIndex, float flValue )
{
	EnsureCustomDataExists();
	FOR_EACH_VEC( m_pCustomData->m_vecAttributes, nAttr )
	{
		if ( m_pCustomData->m_vecAttributes[nAttr].m_unDefinitionIndex == usDefinitionIndex )
		{
			m_pCustomData->m_vecAttributes[nAttr].m_value.asFloat = flValue;
			return;
		}
	}

	AddCustomAttribute( usDefinitionIndex, flValue );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
void CEconItem::AddOrSetCustomIntAttribute( uint16 usDefinitionIndex, uint32 unValue )
{
	EnsureCustomDataExists();
	FOR_EACH_VEC( m_pCustomData->m_vecAttributes, nAttr )
	{
		if ( m_pCustomData->m_vecAttributes[nAttr].m_unDefinitionIndex == usDefinitionIndex )
		{
			m_pCustomData->m_vecAttributes[nAttr].m_value.asUint32 = unValue;
			return;
		}
	}

	AddCustomIntAttribute( usDefinitionIndex, unValue );
}

// --------------------------------------------------------------------------
// Purpose:
// --------------------------------------------------------------------------
bool CEconItem::HasAttribute( uint16 usDefinitionIndex, const CEconItemSchema &pschema, float *pflValue ) const
{
	// first search custom attributes
	if ( HasCustomAttribute( usDefinitionIndex, pflValue ) )
		return true;

	// in static attributes?
	const CEconItemDefinition *pItemDef = pschema.GetItemDefinition( GetDefinitionIndex() );
	if ( !pItemDef )
		return false;

	return pItemDef->HasStaticAttribute( usDefinitionIndex, pflValue );
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
template < typename T >
class AccessAttributeValueAs
{
public:
	static T& Get ( CEconItem::attribute_t& attr );
};

template < >
uint32& AccessAttributeValueAs<uint32>::Get( CEconItem::attribute_t& attr )
{
	return attr.m_value.asUint32;
}

template < >
float& AccessAttributeValueAs<float>::Get( CEconItem::attribute_t& attr )
{
	return attr.m_value.asFloat;
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
bool CEconItem::HasCustomAttribute( uint16 usDefinitionIndex, float *pflValue ) const
{
	// first search custom attributes
	if ( m_pCustomData )
	{
		for ( int i = 0; i < m_pCustomData->m_vecAttributes.Count(); i++ )
		{
			if ( m_pCustomData->m_vecAttributes[i].m_unDefinitionIndex == usDefinitionIndex )
			{
				if ( pflValue )
				{
					*pflValue = AccessAttributeValueAs<float>::Get( m_pCustomData->m_vecAttributes[i] );
				}
				return true;
			}
		}
	}
	return false;
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
bool CEconItem::HasCustomIntAttribute( uint16 usDefinitionIndex, uint32 *punValue ) const
{
	// first search custom attributes
	if ( m_pCustomData )
	{
		for ( int i = 0; i < m_pCustomData->m_vecAttributes.Count(); i++ )
		{
			if ( m_pCustomData->m_vecAttributes[i].m_unDefinitionIndex == usDefinitionIndex )
			{
				if ( punValue )
				{
					*punValue = AccessAttributeValueAs<uint32>::Get( m_pCustomData->m_vecAttributes[i] );
				}
				return true;
			}
		}
	}
	return false;
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::RemoveCustomAttribute( uint16 usDefinitionIndex )
{
	if ( m_pCustomData )
	{
		for ( int i = 0; i < m_pCustomData->m_vecAttributes.Count(); i++ )
		{
			if ( m_pCustomData->m_vecAttributes[i].m_unDefinitionIndex == usDefinitionIndex )
			{
				m_pCustomData->m_vecAttributes.FastRemove( i );
				return;
			}
		}
	}
}

// --------------------------------------------------------------------------
// Purpose: Frees any unused memory in the internal structures
// --------------------------------------------------------------------------
void CEconItem::Compact()
{
	if ( m_pCustomData )
	{
		m_pCustomData->m_vecAttributes.Compact();
	}
}

#ifdef GC_DLL
// --------------------------------------------------------------------------
// Purpose: Adds attribute inserts to the SQL insert for this object
// --------------------------------------------------------------------------
bool CEconItem::BYieldingAddInsertToTransaction( CSQLAccess & sqlAccess )
{
	// @note Tom Bui: This could be simplified greatly, but let's see if it is an issue
	CSchItem item;
	SerializeToSchemaItem( item );
	if( !CSchemaSharedObjectHelper::BYieldingAddInsertToTransaction( sqlAccess, &item ) )
		return false;

	if ( m_pCustomData )
	{
		CSchItemAttribute schAttr;
		FOR_EACH_VEC( m_pCustomData->m_vecAttributes, nAttr )
		{
			schAttr.m_ulItemID = GetItemID();
			// @note Tom Bui: we store the value as an unsigned integer in the DB, so just treat the field as a bunch of bits
			schAttr.m_unValue = m_pCustomData->m_vecAttributes[nAttr].m_value.asUint32;
			schAttr.m_unAttrDefIndex = m_pCustomData->m_vecAttributes[nAttr].m_unDefinitionIndex;
			if( !sqlAccess.BYieldingInsertRecord( &schAttr ) )
				return false;
		}
	}

	// add audit record for the create
	CEconItemDefinition *pItemDef = GEconManager()->GetItemSchema()->GetItemDefinition( GetDefinitionIndex() );
	if ( pItemDef )
	{
		const char* pDatabaseAuditTableName = pItemDef->GetDatabaseAuditTableName();
		if ( pDatabaseAuditTableName )
		{
			CFmtStr1024 sStatement;
			sStatement.sprintf( "INSERT INTO %s (ItemID) VALUES (%llu)", pDatabaseAuditTableName, m_ulID );
			uint32 nRows;
			bool bRet = sqlAccess.BYieldingExecute( sStatement, sStatement, &nRows );
			if ( bRet == false )
			{
				CSteamID steamID( m_unAccountID, GGCHost()->GetUniverse(), k_EAccountTypeIndividual );
				EmitError( SPEW_GC, "Failed to add item audit to table %s for %s and item %ul.\n", pDatabaseAuditTableName, steamID.Render(), m_ulID );
				return false;
			}
		}
	}

	return true;
}


//----------------------------------------------------------------------------
// Purpose: Writes the non-PK fields on the object to the database
//----------------------------------------------------------------------------
bool CEconItem::BYieldingAddWriteToTransaction( CSQLAccess & sqlAccess, const CUtlVector< int > &fields ) 
{
	if( IsForeign() )
	{
		CSchForeignItem schForeignItem;
		schForeignItem.m_ulID = GetItemID();
		schForeignItem.m_unInventory = GetInventoryToken();
		return CSchemaSharedObjectHelper::BYieldingAddWriteToTransaction( sqlAccess, &schForeignItem, CSET_1_COL( CSchForeignItem, k_iField_unInventory ) );
	}

	// Non-foreign items.
	CSchItem item;
	SerializeToSchemaItem( item );
	CColumnSet csDatabaseDirty( item.GetPRecordInfo() );
	GetDirtyColumnSet( fields, csDatabaseDirty );

	// Write out base item properties if any are dirty. It's possible to get here with only dirty attributes,
	// in which case we want to neither write to our item properties nor abort here if the write fails.
	if ( !csDatabaseDirty.IsEmpty() && !CSchemaSharedObjectHelper::BYieldingAddWriteToTransaction( sqlAccess, &item, csDatabaseDirty ) )
		return false;
	
	// Write out additional attribute properties?
	FOR_EACH_VEC( fields, i )
	{
		uint32 iFieldID		= fields[i] & 0x0000ffff,	// low 16 bits are the ID
			   iFieldIDType = fields[i] & 0xffff0000;	// high 16 bits are the ID type

		if ( iFieldIDType == kUpdateFieldIDType_FieldID )
		{
			// Most item field IDs will be updated above in SerializeToSchemaItem(). Anything that needs custom
			// writing behavior should handle it here.
		}
		else if ( iFieldIDType == kUpdateFieldIDType_FloatAttributeID ||
				  iFieldIDType == kUpdateFieldIDType_IntAttributeID )
		{
			uint32 iAttrValue;
			if ( iFieldIDType == kUpdateFieldIDType_IntAttributeID && HasCustomIntAttribute( iFieldID, &iAttrValue ) ||
				 iFieldIDType == kUpdateFieldIDType_FloatAttributeID && HasCustomAttribute( iFieldID, (float *)&iAttrValue ) )
			{
				CSchItemAttribute attribute;
				attribute.m_ulItemID	   = item.m_ulID;
				attribute.m_unAttrDefIndex = iFieldID;
				attribute.m_unValue		   = iAttrValue;		// new value

				if ( !sqlAccess.BYieldingUpdateRecord( attribute, CSET_2_COL( CSchItemAttribute, k_iField_ulItemID, k_iField_unAttrDefIndex ), CSET_1_COL( CSchItemAttribute, k_iField_unValue ) ) )
					return false;
			}
			else
			{
				// We got a iFieldID value that we don't understand. The list of fields is
				// built internally so this should never happen.
				AssertMsg( false, "Missing/invalid attribute for ID." );
			}
		}
		// Our field ID is something we don't recognize.
		else
		{
			AssertMsg( false, "Unknown field ID type in CEconItem::BYieldingAddWriteToTransaction()." );
		}
	}

	return true;
}


// --------------------------------------------------------------------------
// Purpose: "deletes" an object by setting its owner to 0.
// --------------------------------------------------------------------------
bool CEconItem::BYieldingAddRemoveToTransaction( CSQLAccess & sqlAccess )
{
	// we never remove econ items in the server
	sqlAccess.AddBindParam( GetItemID() );
	uint32 unRowsAffected;
	if( !sqlAccess.BYieldingExecute( NULL, "UPDATE Item SET AccountId = 0 WHERE ID = ?", &unRowsAffected ) )
		return false;

	Assert( sqlAccess.BInTransaction() || unRowsAffected == 1 );
	return ( sqlAccess.BInTransaction() || unRowsAffected == 1 );
}


// --------------------------------------------------------------------------
// Purpose: Adds the bits required to create a econ item to the message. 
//			Overloaded to include support for attributes.
// --------------------------------------------------------------------------
bool CEconItem::BAddCreateToMessage( CUtlBuffer & bufCreate )  const
{
	MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg" );
	CSOEconItem msgItem;
	{
		MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg - Serialize" );
		SerializeToProtoBufItem( msgItem );
	}
	{
		MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg - addcreate" );
		return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufCreate, msgItem, false );
	}
}

// --------------------------------------------------------------------------
// Purpose: Adds the bits required to create a econ item to the message. 
//			Overloaded to include support for attributes.
// --------------------------------------------------------------------------
bool CEconItem::BAddFullCreateToMessage( CUtlBuffer & bufCreate )  const
{
	MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg" );
	CSOEconItem msgItem;
	{
		MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg - Serialize" );
		SerializeToProtoBufItem( msgItem );
	}
	{
		MEM_ALLOC_CREDIT_( "StartPlaying - Item BuildMsg - addcreate" );
		return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufCreate, msgItem, true );
	}
}


// --------------------------------------------------------------------------
// Purpose: Load the interior item from the database.
// --------------------------------------------------------------------------
bool CEconItem::BYieldingLoadInteriorItem() const
{
	static CSchemaAttributeDefHandle pAttribLow( "referenced item id low" );
	static CSchemaAttributeDefHandle pAttribHigh( "referenced item id high" );

	if ( !m_pCustomData )
		return false;

	// see if it's already loaded
	if ( m_pCustomData->m_pInteriorItem )
		return true;

	float flValue = 0;

	bool bFoundLow = HasAttribute( pAttribLow->GetDefinitionIndex(), *GEconManager()->GetItemSchema(), &flValue );
	uint32 wrappedItemIdLow = *(int*) (&flValue);

	if ( !bFoundLow )
	{
		return false;
	}

	bool bFoundHigh = HasAttribute( pAttribHigh->GetDefinitionIndex(), *GEconManager()->GetItemSchema(), &flValue );
	uint32 wrappedItemIdHigh = *(int*) (&flValue);

	if ( !bFoundHigh )
	{
		wrappedItemIdHigh = 0;
	}

	uint64 wrappedItemId = ( uint64( wrappedItemIdHigh ) << 32 ) | uint64( wrappedItemIdLow );

	m_pCustomData->m_pInteriorItem = new CEconItem;
	bool bRet = m_pCustomData->m_pInteriorItem->BYieldingSerializeFromDatabase( wrappedItemId );

	return bRet;
}


// --------------------------------------------------------------------------
// Purpose: Directly set the interior item
// --------------------------------------------------------------------------
void CEconItem::SetInteriorItem( CEconItem* pInteriorItem )
{
	EnsureCustomDataExists();
	m_pCustomData->m_pInteriorItem = pInteriorItem;
}

#endif // GC_DLL

// --------------------------------------------------------------------------
// Purpose: Returns the id of an interior referenced object.
// --------------------------------------------------------------------------
uint64 CEconItem::GetInteriorItemId() const
{
	// if we no attributes we can't have an interior item
	if ( !m_pCustomData )
		return 0;

#ifdef GC_DLL
	if ( !m_pCustomData->m_pInteriorItem )
	{
		BYieldingLoadInteriorItem();
	}
#endif
	
	if( m_pCustomData->m_pInteriorItem )
	{
		return m_pCustomData->m_pInteriorItem->GetItemID();
	}

	return 0;
}

CEconItem* CEconItem::GetInteriorItem()
{
	return m_pCustomData?m_pCustomData->m_pInteriorItem:NULL;
}

// --------------------------------------------------------------------------
// Purpose: This item has been traded. Give it an opportunity to update any internal
//			properties in response.
// --------------------------------------------------------------------------
void CEconItem::OnTraded()
{
	for ( int i = 0; i < GetKillEaterAttrPairCount(); i++ )
	{
		const CEconItemAttributeDefinition *pAttrDef = GetKillEaterAttrPair_Score(i);

		// Skip over any attributes our schema doesn't understand. We ideally wouldn't ever
		// have this happen but if it does we don't want to ignore other valid attributes.
		if ( !pAttrDef )
			continue;

		// Ignore any attributes we don't have on this item.
		if ( !FindAttribute( pAttrDef ) )
			continue;

		// Zero out the value of this stat attribute.
		AddOrSetCustomIntAttribute( pAttrDef->GetDefinitionIndex(), 0 );
	}

	// Free accounts have the ability to trade any item out that they received in a trade.
	SetFlag( kEconItemFlag_CanBeTradedByFreeAccounts );
}

// --------------------------------------------------------------------------
// Purpose: Parses the bits required to create a econ item from the message. 
//			Overloaded to include support for attributes.
// --------------------------------------------------------------------------
bool CEconItem::BParseCreateFromMessage(  const CUtlBuffer & bufCreate ) 
{
	CSOEconItem msgItem;
	if( !CProtoBufSharedObjectHelper::BParseCreateFromMessage( bufCreate, msgItem ) )
		return false;

	if ( m_pCustomData )
	{
		delete m_pCustomData;
		m_pCustomData = NULL;
	}

	DeserializeFromProtoBufItem( msgItem );
	return true;
}


//----------------------------------------------------------------------------
// Purpose: Adds the relevant bits to update this object to the message. This
//			must include any relevant information about which fields are being
//			updated. This is called once for all subscribers.
//----------------------------------------------------------------------------
bool CEconItem::BAddUpdateToMessage( CUtlBuffer & bufUpdate, const CUtlVector< int > &fields ) const
{
	VPROF_BUDGET( "CEconItem::BAddUpdateToMessage", VPROF_BUDGETGROUP_STEAM );
	// StaticAssert( sizeof( int ) >= sizeof( uint32 ) );

	CSOEconItem msgItem;
	msgItem.set_id( GetItemID() );

	FOR_EACH_VEC( fields, i )
	{
		uint32 iFieldID		= fields[i] & 0x0000ffff,	// low 16 bits are the ID
			   iFieldIDType = fields[i] & 0xffff0000;	// high 16 bits are the ID type

		// Our field ID maps directly to a field in the protobuf.
		if ( iFieldIDType == kUpdateFieldIDType_FieldID )
		{
			switch ( iFieldID )
			{
			case CSOEconItem::kInventoryFieldNumber:		msgItem.set_inventory( m_unInventory );			break;
			case CSOEconItem::kQuantityFieldNumber:			msgItem.set_quantity( GetQuantity() );			break;
			case CSOEconItem::kStyleFieldNumber:			msgItem.set_style( m_unStyle );					break;
			case CSOEconItem::kInUseFieldNumber:			msgItem.set_in_use( m_dirtyBits.m_bInUse );		break;
			case CSOEconItem::kEquippedStateFieldNumber:
				msgItem.set_contains_equipped_state( true );
				if ( m_pCustomData )
				{
					FOR_EACH_VEC( m_pCustomData->m_vecEquipped, i )
					{
						CSOEconItemEquipped *pMsgEquipped = msgItem.add_equipped_state();
						pMsgEquipped->set_new_class( m_pCustomData->m_vecEquipped[i].m_unEquippedClass );
						pMsgEquipped->set_new_slot( m_pCustomData->m_vecEquipped[i].m_unEquippedSlot );
					}
				}
				break;
			}
		}
		// Our field maps to an attribute ID.
		else if ( iFieldIDType == kUpdateFieldIDType_FloatAttributeID ||
				  iFieldIDType == kUpdateFieldIDType_IntAttributeID )
		{
			uint32 iAttrValue;
			float fAttrValue;
			if ( iFieldIDType == kUpdateFieldIDType_IntAttributeID && HasCustomIntAttribute( iFieldID, &iAttrValue ) )
			{
				CSOEconItemAttribute *pMsgAttr = msgItem.add_attribute();
				pMsgAttr->set_def_index( iFieldID );
				pMsgAttr->set_value( iAttrValue );
			}
			else if ( iFieldIDType == kUpdateFieldIDType_FloatAttributeID && HasCustomAttribute( iFieldID, &fAttrValue ) )
			{
				CSOEconItemAttribute *pMsgAttr = msgItem.add_attribute();
				pMsgAttr->set_def_index( iFieldID );
				pMsgAttr->set_value( *(uint32 *)&fAttrValue );				// send the bits across the wire packed into an int; this is to avoid making a separate protobuff message type
			}
			else
			{
				// We got a iFieldID value that we don't understand. The list of fields is
				// built internally so this should never happen.
				AssertMsg( false, "Missing/invalid attribute for ID." );
			}
		}
		// Our field ID is something we don't recognize.
		else
		{
			AssertMsg( false, "Unknown field ID type in CEconItem::BAddUpdateToMessage()." );
		}
	}

	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufUpdate, msgItem );
}


//----------------------------------------------------------------------------
// Purpose: Reads the bits for an update of this object from the message. This
//			is called on the client/gameserver when an object has changed on 
//			the GC and the update is being broadcast to all subscribers.
//----------------------------------------------------------------------------
bool CEconItem::BUpdateFromNetwork( const CSharedObject & objUpdate,  const CUtlBuffer & bufUpdate ) 
{
	CSOEconItem msgItem;
	if( !CProtoBufSharedObjectHelper::BParseCreateFromMessage( bufUpdate, msgItem ) )
		return false;

	// only a few fields can update
	if( msgItem.has_inventory() )
		m_unInventory = msgItem.inventory();
	if( msgItem.has_quantity() )
		SetQuantity( msgItem.quantity() );
	if( msgItem.has_style() )
		m_unStyle = msgItem.style();
	if( msgItem.has_in_use() )
		m_dirtyBits.m_bInUse = msgItem.in_use();

	// certain attributes can also update their values
	for ( int i = 0; i < msgItem.attribute_size(); i++ )
	{
		// note: this always assigns an integer value, but the value passed over
		//		 the wire may be a floating point number encoded as an int; it's
		//		 messy but the bits wind up in the right place
		AddOrSetCustomIntAttribute( msgItem.attribute(i).def_index(),
									msgItem.attribute(i).value() );
	}

	// update our inventory state
	if ( msgItem.has_contains_equipped_state() && msgItem.contains_equipped_state() )
	{
		if ( m_pCustomData )
		{
			m_pCustomData->m_vecEquipped.Purge();
		}

		if ( msgItem.equipped_state_size() > 0 )
		{
			EnsureCustomDataExists();
			
			for ( int i = 0; i < msgItem.equipped_state_size(); i++ )
			{
				CEconItemCustomData::EquippedInstance inst;
				inst.m_unEquippedClass = msgItem.equipped_state(i).new_class();
				inst.m_unEquippedSlot  = msgItem.equipped_state(i).new_slot();

				m_pCustomData->m_vecEquipped.AddToTail( inst );
			}
		}
	}

	return true;
}


//----------------------------------------------------------------------------
// Purpose: Adds just the item ID to the message so that the client can find
//			which item to destroy
//----------------------------------------------------------------------------
bool CEconItem::BAddDestroyToMessage( CUtlBuffer & bufDestroy ) const
{
	CSOEconItem msgItem;
	msgItem.set_id( GetItemID() );
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufDestroy, msgItem );
}


//----------------------------------------------------------------------------
// Purpose: Returns true if this is less than than the object in soRHS. This
//			comparison is deterministic, but it may not be pleasing to a user
//			since it is just going to compare raw memory. If you need a sort 
//			that is user-visible you will need to do it at a higher level that
//			actually knows what the data in these objects means.
//----------------------------------------------------------------------------
bool CEconItem::BIsKeyLess( const CSharedObject & soRHS ) const
{
	Assert( GetTypeID() == soRHS.GetTypeID() );
	const CEconItem & soSchemaRHS = (const CEconItem &)soRHS;

	return m_ulID < soSchemaRHS.m_ulID;
}

//----------------------------------------------------------------------------
// Purpose: Copy the data from the specified schema shared object into this. 
//			Both objects must be of the same type.
//----------------------------------------------------------------------------
void CEconItem::Copy( const CSharedObject & soRHS )
{
	*this = (const CEconItem &)soRHS;
}

//----------------------------------------------------------------------------
// Purpose: Dumps diagnostic information about the shared object
//----------------------------------------------------------------------------
void CEconItem::Dump() const
{
	CSOEconItem msgItem;
	SerializeToProtoBufItem( msgItem );
	CProtoBufSharedObjectHelper::Dump( msgItem );
}

//-----------------------------------------------------------------------------
// Purpose: Serializes an item to a KV format
// Input:	pKV - Pointer to the KV structure to fill in
//-----------------------------------------------------------------------------
void CEconItem::SerializeToKV( KeyValues *pKV, const CEconItemSchema &pschema ) const
{
	Assert( NULL != pKV );
	if ( NULL == pKV )
		return;

	// The basic properties
	pKV->SetUint64( "ID", GetItemID() );
	//pKV->SetString( "OwnerID", CSteamID( GetAccountID(), GGCHost()->GetUniverse(), k_EAccountTypeIndividual ).Render() );
	pKV->SetInt( "Level", GetItemLevel() );
	pKV->SetInt( "Quantity", GetQuantity() );
	pKV->SetInt( "InventoryPos", GetInventoryToken() );

	// Human readable names for things defined in schema
	const CEconItemQualityDefinition *pQuality = pschema.GetQualityDefinition( GetQuality() );
	const CEconItemDefinition *pItemDef = pschema.GetItemDefinition( GetDefinitionIndex() );

	if ( NULL != pItemDef )
	{
		pKV->SetString( "DefName", pItemDef->GetDefinitionName() );
	}
	else
	{
		pKV->SetString( "DefName", CFmtStr( "unknown (%u)", GetDefinitionIndex() ) );
	}

	if ( NULL != pQuality )
	{
		pKV->SetString( "QualityName", pQuality->GetName() );
	}
	else
	{
		pKV->SetString( "QualityName", CFmtStr( "unknown (%u)", GetQuality() ) );
	}

	// flags
	if( GetFlags() & kEconItemFlag_CannotTrade )
	{
		pKV->SetInt( "flag_cannot_trade", 1 );
	}
	if( GetFlags() & kEconItemFlag_CannotBeUsedInCrafting )
	{
		pKV->SetInt( "flag_cannot_craft", 1 );
	}
	if( GetFlags() & kEconItemFlag_NonEconomy )
	{
		pKV->SetInt( "flag_non_economy", 1 );
	}

	// Attributes
	if ( CustomAttributes().Count() > 0 )
	{
		KeyValues *pKVAttributes = pKV->FindKey( "Attributes", true );

		FOR_EACH_VEC( CustomAttributes(), i )
		{
			KeyValues *pKVAttribute = pKVAttributes->CreateNewKey();
			pKVAttribute->SetInt( "Value", CustomAttributes()[i].m_value.asUint32 );

			// Again, provide the human readable name for the index
			const CEconItemAttributeDefinition *pAttrDef = pschema.GetAttributeDefinition( CustomAttributes()[i].m_unDefinitionIndex );
			if ( NULL != pAttrDef )
			{
				pKVAttribute->SetString( "DefName", pAttrDef->GetDefinitionName() );
			}
			else
			{
				pKVAttribute->SetString( "DefName", CFmtStr( "unknown (%u)", CustomAttributes()[i].m_unDefinitionIndex ) );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Deserializes an item from a KV object
// Input:	pKVItem - Pointer to the KV structure that represents an item
//			schema - Econ item schema used for decoding human readable names
//			pVecErrors - Pointer to a vector where human readable errors will
//				be added
// Output:	True if the item deserialized successfully, false otherwise
//-----------------------------------------------------------------------------
bool CEconItem::BDeserializeFromKV( KeyValues *pKVItem, const CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors, bool bStrictValidate )
{
	Assert( NULL != pKVItem );
	if ( NULL == pKVItem )
		return false;

	// The basic properties
	SetItemID( pKVItem->GetUint64( "ID", INVALID_ITEM_ID ) );
	//CSteamID steamID( pKVItem->GetString( "OwnerID" ) );
	//SetAccountID( steamID.GetAccountID() );
	SetInventoryToken( pKVItem->GetInt( "InventoryPos", GetUnacknowledgedPositionFor(UNACK_ITEM_DROPPED) ) );	// Start by assuming it's a drop
	SetQuantity( pKVItem->GetInt( "Quantity", 1 ) );

	// Look up the following properties based on names from the schema
	const CEconItemQualityDefinition *pQuality = NULL;
	const CEconItemDefinition *pItemDef = NULL;

	const char *pchDefName = pKVItem->GetString( "DefName" );
	pItemDef = pschema.GetItemDefinitionByName( pchDefName );
	if( !pItemDef )
	{
		if ( pVecErrors )
		{
			pVecErrors->AddToTail( CUtlString( CFmtStr( "Item definition \"%s\" not found", pchDefName ) ) );
		}

		// we can't do any reasonable validation with no item def, so just stop here
		return false;
	}

	SetDefinitionIndex( pItemDef->GetDefinitionIndex() );

	const char *pchQualityName = pKVItem->GetString( "QualityName" );
	if( !pchQualityName || ! *pchQualityName )
	{
		// set the default quality for the definition
		if( pItemDef->GetQuality() == k_unItemQuality_Any )
		{
			if ( NULL == pVecErrors )
				return false;
			pVecErrors->AddToTail( CUtlString( CFmtStr( "Quality was not specified and this item def doesn't define one either." ) ) );
		}
		else
		{
			SetQuality( pItemDef->GetQuality() );
		}
	}
	else if ( !pschema.BGetItemQualityFromName( pchQualityName, &m_nQuality ) || k_unItemQuality_Any == GetQuality() )
	{
		if ( NULL == pVecErrors )
			return false;
		pVecErrors->AddToTail( CUtlString( CFmtStr( "Quality \"%s\" not found", pchQualityName ) ) );
	}
	else
	{
		pQuality = pschema.GetQualityDefinition( GetQuality() );
	}

	// make sure the level is sane
	SetItemLevel( pKVItem->GetInt( "Level", pItemDef->GetMinLevel() ) );
	if ( bStrictValidate )
	{
		// Check that the quality and level are valid for this item
		if ( GetItemLevel() < pItemDef->GetMinLevel() || GetItemLevel() > pItemDef->GetMaxLevel() )
		{
			if ( NULL == pVecErrors )
				return false;
			pVecErrors->AddToTail( CUtlString( CFmtStr( "Level (%u) is out of range for definition %s", GetItemLevel(), pItemDef->GetDefinitionName() ) ) );
		}

		if ( NULL != pQuality && !pQuality->CanSupportSet() && (
			( pItemDef->GetQuality() != k_unItemQuality_Any && pItemDef->GetQuality() != GetQuality() ) ||
			( pItemDef->GetQuality() == k_unItemQuality_Any && pQuality->GetRequiresExplicitMatches() ) ) )
		{
			if ( NULL == pVecErrors )
				return false;
			pVecErrors->AddToTail( CUtlString( CFmtStr( "Quality (%s) is not valid for definition %s", pchQualityName, pItemDef->GetDefinitionName() ) ) );
		}
	}

	// read the flags
	uint8 unFlags = GetFlags();
	if( pKVItem->GetInt( "flag_cannot_trade", 0 ) )
	{
		unFlags |= kEconItemFlag_CannotTrade;
	}
	else
	{
		unFlags = unFlags & ~kEconItemFlag_CannotTrade;
	}
	if( pKVItem->GetInt( "flag_cannot_craft", 0 ) )
	{
		unFlags |= kEconItemFlag_CannotBeUsedInCrafting;
	}
	else
	{
		unFlags = unFlags & ~kEconItemFlag_CannotBeUsedInCrafting;
	}
	if( pKVItem->GetInt( "flag_non_economy", 0 ) )
	{
		unFlags |= kEconItemFlag_NonEconomy;
	}
	else
	{
		unFlags = unFlags & ~kEconItemFlag_NonEconomy;
	}
	SetFlag( unFlags );

	// Deserialize the attributes
	KeyValues *pKVAttributes = pKVItem->FindKey( "Attributes" );
	if ( NULL != pKVAttributes )
	{
		FOR_EACH_TRUE_SUBKEY( pKVAttributes, pKVAttr )
		{
			const CEconItemAttributeDefinition *pAttrDef = NULL;
			const char *pchAttrName = pKVAttr->GetString( "DefName" );
			FOR_EACH_MAP_FAST( pschema.GetAttributeDefinitionMap(), i )
			{
				if ( 0 == Q_stricmp( pchAttrName, pschema.GetAttributeDefinitionMap()[i].GetDefinitionName() ) )
				{
					pAttrDef = &pschema.GetAttributeDefinitionMap()[i];
					break;
				}
			}

			if ( NULL == pAttrDef )
			{
				if ( NULL == pVecErrors )
					return false;
				pVecErrors->AddToTail( CUtlString( CFmtStr( "Attribute Definition \"%s\" not found", pchAttrName ) ) );
			}
			else
			{
				bool bIsValueInvalid = true;
				if( pKVAttr->FindKey( "value", false ) )
				{
					int iValue = pKVAttr->GetInt( "value" );
					AddCustomIntAttribute( pAttrDef->GetDefinitionIndex(), iValue );
					bIsValueInvalid = pAttrDef->IsValueInvalid( iValue );
				}
				else if( pKVAttr->FindKey( "float_value", false ) )
				{
					float fValue = pKVAttr->GetFloat( "float_value" );
					AddCustomAttribute( pAttrDef->GetDefinitionIndex(), fValue );
					bIsValueInvalid = pAttrDef->IsValueInvalid( fValue );
				}

				if ( bStrictValidate )
				{
					// Check to see if the value is in range
					// TF currently depends on the fact that the min value can be greater than the max value
					if ( bIsValueInvalid )
					{
						if ( NULL == pVecErrors )
							return false;
						pVecErrors->AddToTail( CUtlString( CFmtStr( "Attribute value is out of range on Attribute \"%s\"", pchAttrName ) ) );
					}

					// Check to see if this attribute is the right level for this item
					if ( GetItemLevel() < pAttrDef->GetMinLevel() || GetItemLevel() > pAttrDef->GetMaxLevel() )
					{
						if ( NULL == pVecErrors )
							return false;
						pVecErrors->AddToTail( CUtlString( CFmtStr( "Attribute \"%s\" is not valid on items of level %u", pchAttrName, GetItemLevel() ) ) );
					}
				}
			}
		}

		if ( bStrictValidate && NULL != pQuality && m_pCustomData && (uint32)m_pCustomData->m_vecAttributes.Count() > pQuality->GetMaxAttributes() )
		{
			if ( NULL == pVecErrors )
				return false;
			pVecErrors->AddToTail( CUtlString( CFmtStr( "Too many attributes. Quality \"%s\" can only take %u attributes", pQuality->GetName(), pQuality->GetMaxAttributes() ) ) );
		}
	}

	// TODO: There should really be a max attribute check here, but since TF is ignoring that now it would just break things
	// Add it in once the item systems are split

	return ( NULL == pVecErrors || 0 == pVecErrors->Count() );
}


#ifdef GC
// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
bool CEconItem::BYieldingSerializeFromDatabase( uint64 ulItemID )
{
	CSQLAccess sqlAccess;

	// Get our db schema.
	static const CColumnSet csetItem = CSET_FULL( CSchItem );
	CSchItem schItem;
	schItem.m_ulID = ulItemID;
	if ( sqlAccess.BYieldingReadRecordWithWhereColumns( &schItem, csetItem, CSET_1_COL( CSchItem, k_iField_ulID ) ),
		k_EResultFail, CFmtStr( "Unable to find asset %llu", ulItemID ) )
	{
		// Serialize from this db schema.
		DeserializeFromSchemaItem( schItem );

		// Now read the attributes for this item.
		sqlAccess.AddBindParam( ulItemID );
		CUtlVector<CSchItemAttribute> vecAttrs;
		sqlAccess.BYieldingReadRecordsWithWhereClause( &vecAttrs, "ItemID = ?", CSET_2_COL( CSchItemAttribute, k_iField_unAttrDefIndex, k_iField_unValue ) );

		// And put these attributes on our new item.
		FOR_EACH_VEC( vecAttrs, nAttr )
		{
			AddOrSetCustomIntAttribute( vecAttrs[nAttr].m_unAttrDefIndex, vecAttrs[nAttr].m_unValue );
		}
		return true;
	}
	else
	{
		return false;
	}
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::SerializeToSchemaItem( CSchItem &item ) const
{
	VPROF_BUDGET( "CEconItem::SerializeToSchemaItem()", VPROF_BUDGETGROUP_STEAM );

	item.m_ulID = m_ulID;
	item.m_ulOriginalID = GetOriginalID();
	item.m_unAccountID = m_unAccountID;
	item.m_unDefIndex = m_unDefIndex;
	item.m_unLevel = m_unLevel;
	item.m_nQuality = m_nQuality;
	item.m_unInventory = m_unInventory;	
	item.m_unQuantity = GetQuantity();
	item.m_unFlags = m_unFlags;
	item.m_unOrigin = m_unOrigin;
	item.m_unStyle = m_unStyle;
	// set name if any
	if ( m_pCustomData )
	{
		if ( m_pCustomData->m_sCustomName.IsEmpty() == false )
		{
			WRITE_VAR_CHAR_FIELD( item, m_VarCharCustomName, m_pCustomData->m_sCustomName.Get() );
		}		
		if ( m_pCustomData->m_sCustomDesc.IsEmpty() == false )
		{
			WRITE_VAR_CHAR_FIELD( item, m_VarCharCustomDesc, m_pCustomData->m_sCustomDesc.Get() );
		}		
	}
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::DeserializeFromSchemaItem( const CSchItem &item )
{
	VPROF_BUDGET( "CEconItem::DeserializeFromSchemaItem()", VPROF_BUDGETGROUP_STEAM );

	m_ulID = item.m_ulID;
	SetOriginalID( item.m_ulOriginalID ? item.m_ulOriginalID : item.m_ulID );
	m_unAccountID = item.m_unAccountID;
	m_unDefIndex = item.m_unDefIndex;
	m_unLevel = item.m_unLevel;
	m_nQuality = item.m_nQuality;
	m_unInventory = item.m_unInventory;
	SetQuantity( item.m_unQuantity );
	m_unFlags = item.m_unFlags;
	m_unOrigin = item.m_unOrigin;
	m_unStyle = item.m_unStyle;

	// set name if any
	const char *name = READ_VAR_CHAR_FIELD( item, m_VarCharCustomName );
	if ( name != NULL && name[0] != NULL )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomName.Set( name );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomName.Set( NULL );
	}

	// set desc if any
	const char *desc = READ_VAR_CHAR_FIELD( item, m_VarCharCustomDesc );
	if ( desc != NULL && desc[0] != NULL )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomDesc.Set( desc );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomDesc.Set( NULL );
	}
/*
	if ( GetInteriorItemId() != 0 )
	{
		if ( !m_pCustomData->m_pInteriorItem )
		{
			m_pCustomData->m_pInteriorItem = new CEconItem;
			m_pCustomData->m_pInteriorItem->BYieldingSerializeFromDatabase( GetInteriorItemId() );
			//m_pCustomData->m_pInteriorItem->SetItemID( interiorItemId );
		}
	}
	*/
}
#endif // GC


// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::SerializeToProtoBufItem( CSOEconItem &msgItem ) const
{
	VPROF_BUDGET( "CEconItem::SerializeToProtoBufItem()", VPROF_BUDGETGROUP_STEAM );

	msgItem.set_id( m_ulID );
	if( m_ulID != GetOriginalID() )
		msgItem.set_original_id( GetOriginalID() );
	msgItem.set_account_id( m_unAccountID );
	msgItem.set_def_index( m_unDefIndex );
	msgItem.set_level( m_unLevel );
	msgItem.set_quality( m_nQuality );
	msgItem.set_inventory( m_unInventory );	
	msgItem.set_quantity( GetQuantity() );
	msgItem.set_flags( m_unFlags );
	msgItem.set_origin( m_unOrigin );
	msgItem.set_style( m_unStyle );
	msgItem.set_in_use( m_dirtyBits.m_bInUse );

	if ( m_pCustomData )
	{
		FOR_EACH_VEC( m_pCustomData->m_vecAttributes, nAttr )
		{
			const attribute_t & attr = m_pCustomData->m_vecAttributes[nAttr];
			CSOEconItemAttribute *pMsgAttr = msgItem.add_attribute();
			pMsgAttr->set_def_index( attr.m_unDefinitionIndex );
			pMsgAttr->set_value( attr.m_value.asUint32 );
		}

		if ( m_pCustomData->m_sCustomName.IsEmpty() == false )
		{
			msgItem.set_custom_name( m_pCustomData->m_sCustomName.Get() );
		}		
		if ( m_pCustomData->m_sCustomDesc.IsEmpty() == false )
		{
			msgItem.set_custom_desc( m_pCustomData->m_sCustomDesc.Get() );
		}		

		if ( GetInteriorItemId() != 0 )
		{
			const CEconItem *pInteriorItem = GetInteriorItem();
			if ( pInteriorItem )
			{
				CSOEconItem *pMsgInteriorItem = msgItem.mutable_interior_item();
				pInteriorItem->SerializeToProtoBufItem( *pMsgInteriorItem );
			}
		}

		msgItem.set_contains_equipped_state( true );
		FOR_EACH_VEC( m_pCustomData->m_vecEquipped, i )
		{
			CSOEconItemEquipped *pMsgEquipped = msgItem.add_equipped_state();
			pMsgEquipped->set_new_class( m_pCustomData->m_vecEquipped[i].m_unEquippedClass );
			pMsgEquipped->set_new_slot( m_pCustomData->m_vecEquipped[i].m_unEquippedSlot );
		}
	}
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::DeserializeFromProtoBufItem( const CSOEconItem &msgItem )
{
	VPROF_BUDGET( "CEconItem::DeserializeFromProtoBufItem()", VPROF_BUDGETGROUP_STEAM );

	m_ulID = msgItem.id();
	SetOriginalID( msgItem.has_original_id() ? msgItem.original_id() : m_ulID );
	m_unAccountID = msgItem.account_id();
	m_unDefIndex = msgItem.def_index();
	m_unLevel = msgItem.level();
	m_nQuality = msgItem.quality();
	m_unInventory = msgItem.inventory();
	SetQuantity( msgItem.quantity() );
	m_unFlags = msgItem.flags();
	m_unOrigin = msgItem.origin();
	m_unStyle = msgItem.style();

	m_dirtyBits.m_bInUse = msgItem.in_use() ? 1 : 0;

	// set name if any
	if( msgItem.has_custom_name() )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomName.Set( msgItem.custom_name().c_str() );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomName.Set( NULL );
	}

	// set desc if any
	if( msgItem.has_custom_desc() )
	{
		EnsureCustomDataExists();
		m_pCustomData->m_sCustomDesc.Set( msgItem.custom_desc().c_str() );
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_sCustomDesc.Set( NULL );
	}

	// read the attributes
	for( int nAttr = 0; nAttr < msgItem.attribute_size(); nAttr++ )
	{
		EnsureCustomDataExists();

		attribute_t attr;
		attr.m_unDefinitionIndex = msgItem.attribute( nAttr ).def_index();
		attr.m_value.asUint32 = msgItem.attribute( nAttr ).value();

		m_pCustomData->m_vecAttributes.AddToTail( attr );
	}

	// Check to see if the item has an interior object.
	if ( msgItem.has_interior_item() )
	{
		EnsureCustomDataExists();

		m_pCustomData->m_pInteriorItem = new CEconItem();
		m_pCustomData->m_pInteriorItem->DeserializeFromProtoBufItem( msgItem.interior_item() );
	}

	// update equipped state
	if ( msgItem.has_contains_equipped_state() && msgItem.contains_equipped_state() )
	{
		EnsureCustomDataExists();
		for ( int i = 0; i < msgItem.equipped_state_size(); i++ )
		{
			UpdateEquippedState( msgItem.equipped_state(i).new_class(), msgItem.equipped_state(i).new_slot() );
		}
	}
	else if ( m_pCustomData )
	{
		m_pCustomData->m_vecEquipped.Purge();
	}
}

#ifdef GC
// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::GetDirtyColumnSet( const CUtlVector< int > &fields, CColumnSet &cs ) const
{
	cs.MakeEmpty();
	/* @note Tom Bui: We know only the inventory/position field and the quantity field can be dirty...
	for ( int nField = 0; nField < CSchItem::k_iFieldMax; ++nField )
	{
		if ( bDatabase ? BIsFieldDatabaseDirty( nField ) : BIsFieldNetworkDirty( nField ) )
		{
			cs.BAddColumn( nField );
		}
	}
	*/
	if( fields.HasElement( CSOEconItem::kInventoryFieldNumber ) )
		cs.BAddColumn( CSchItem::k_iField_unInventory );
	if( fields.HasElement( CSOEconItem::kQuantityFieldNumber ) )
		cs.BAddColumn( CSchItem::k_iField_unQuantity );
	if( fields.HasElement( CSOEconItem::kStyleFieldNumber ) )
		cs.BAddColumn( CSchItem::k_iField_unStyle );
}


// --------------------------------------------------------------------------
// Purpose: Exports the item for use in another app
// --------------------------------------------------------------------------
void CEconItem::ExportToAPI( CWebAPIValues *pValues ) const
{
	pValues->CreateChildObject( "id" )->SetUInt64Value( m_ulID );
	pValues->CreateChildObject( "def_index" )->SetUInt32Value( m_unDefIndex );
	pValues->CreateChildObject( "level" )->SetUInt32Value( m_unLevel );
	pValues->CreateChildObject( "quality" )->SetInt32Value( m_nQuality );

	if( GetCustomName() )
		pValues->CreateChildObject( "custom_name" )->SetStringValue( GetCustomName() );
	if( GetCustomDesc() )
		pValues->CreateChildObject( "custom_desc" )->SetStringValue( GetCustomDesc() );
}


// --------------------------------------------------------------------------
// Purpose: Imports a view of the item from another app
// --------------------------------------------------------------------------
bool CEconItem::BImportFromAPI( CWebAPIValues *pValues )
{
	m_unLevel = pValues->GetChildUInt32Value( "level", 1 );
	m_nQuality = pValues->GetChildUInt32Value( "quality", AE_UNIQUE );

	CUtlString sValue;
	pValues->GetChildStringValue( sValue, "custom_name", "" );
	if( !sValue.IsEmpty() )
		SetCustomName( sValue );
	pValues->GetChildStringValue( sValue, "custom_desc", "" );
	if( !sValue.IsEmpty() )
		SetCustomDesc( sValue );

	return true;
}

#endif

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
void CEconItem::EnsureCustomDataExists()
{
	if ( m_pCustomData == NULL )
	{
		m_pCustomData = new CEconItemCustomData();
	}
}

#ifdef GC_DLL
// --------------------------------------------------------------------------
// Purpose: Adds an audit record to the DB for an item
// --------------------------------------------------------------------------
void YieldingAddAuditRecord( GCSDK::CSQLAccess *sqlAccess, CEconItem *pItem, uint32 unOwnerID, EItemAction eAction, uint32 unData )
{
	YieldingAddAuditRecord( sqlAccess, pItem->GetItemID(), unOwnerID, eAction, unData );
}


// --------------------------------------------------------------------------
// Purpose: Adds an audit record to the DB for an item
// --------------------------------------------------------------------------
void YieldingAddAuditRecord( GCSDK::CSQLAccess *sqlAccess, uint64 ulItemID, uint32 unOwnerID, EItemAction eAction, uint32 unData )
{
	CEconUserSession *pUserSession = GGCGameBase()->FindEconUserSession( CSteamID( unOwnerID, GGCHost()->GetUniverse(), k_EAccountTypeIndividual ) );
	CGCGSSession *pGSSession = pUserSession && pUserSession->GetSteamIDGS().IsValid() ? GGCEcon()->FindGSSession( pUserSession->GetSteamIDGS() ) : NULL;

	// Prepare the audit record
	CSchItemAudit schItemAudit;
	schItemAudit.m_ulItemID = ulItemID;	
	schItemAudit.m_RTime32Stamp = CRTime::RTime32TimeCur();
	schItemAudit.m_eAction = eAction;
	schItemAudit.m_unOwnerID = unOwnerID;
	schItemAudit.m_unData = unData;
	schItemAudit.m_unServerIP = pGSSession ? pGSSession->GetAddr() : 0;
	schItemAudit.m_usServerPort = pGSSession ? pGSSession->GetPort() : 0;

	DbgVerify( sqlAccess->BYieldingInsertRecord( &schItemAudit ) );

	if( pUserSession )
	{
		pUserSession->RecordAuditRecord( schItemAudit );
	}

	//m_pAM->m_StatsAM.m_cItemCreate++;
}


// --------------------------------------------------------------------------
// Purpose: Adds an item to the DB
// --------------------------------------------------------------------------
bool YieldingAddItemToDatabase( CEconItem *pItem, const CSteamID & steamID, EItemAction eAction, uint32 unData )
{
	CSQLAccess sqlAccess;
	sqlAccess.BBeginTransaction( "YieldingAddItemToDatabase" );

	pItem->SetAccountID( steamID.GetAccountID() );
	if( !pItem->BYieldingAddInsertToTransaction( sqlAccess ) )
	{
		sqlAccess.RollbackTransaction();
		return false;
	}

	YieldingAddAuditRecord( &sqlAccess, pItem, steamID.GetAccountID(), eAction, unData );

	// commit the item and audit record
	if( !sqlAccess.BCommitTransaction() )
	{
		EmitError( SPEW_GC, "Failed to add item for %s\n", steamID.Render() );
		return false;
	}

	return true;
}

//----------------------------------------------------------------------------
// Purpose:
//----------------------------------------------------------------------------
CEconItem *FindEquippedItemForClassAndSlot( CEconSharedObjectCache *pSOCache, equipped_class_t unClass, equipped_slot_t unSlot, CEconEquipInstance **out_pEquipInstance )
{
	VPROF_BUDGET( "FindEquippedItemForClassAndSlot()", VPROF_BUDGETGROUP_STEAM );
	Assert( pSOCache );
	Assert( out_pEquipInstance );

	CGCSharedObjectTypeCache *pEquipInstanceTypeCache = pSOCache->GetTypeCache( k_EEconTypeEquipInstance );

	uint32 unCount = pEquipInstanceTypeCache ? pEquipInstanceTypeCache->GetCount() : 0;
	for ( uint32 i = 0; i < unCount; i++ )
	{
		CEconEquipInstance *pEquipInstance = (CEconEquipInstance *)pEquipInstanceTypeCache->GetObject( i );
		Assert( pEquipInstance );

		if ( pEquipInstance->Obj().m_unClassID == unClass &&
			 pEquipInstance->Obj().m_unSlotID == unSlot )
		{
			*out_pEquipInstance = pEquipInstance;

			CEconItem soIndex;
			soIndex.SetItemID( pEquipInstance->Obj().m_ulItemID );
			return (CEconItem *)pSOCache->FindSharedObject( soIndex );
		}
	}

	*out_pEquipInstance = NULL;
	return NULL;
}

equipped_slot_t FindEquippedSlotForClassAndItem( CEconSharedObjectCache *pSOCache, CEconItem *pItem, equipped_class_t unClass, CEconEquipInstance **out_pEquipInstance )
{
	Assert( pSOCache );
	Assert( pItem );
	Assert( out_pEquipInstance );

	CGCSharedObjectTypeCache *pEquipInstanceTypeCache = pSOCache->GetTypeCache( k_EEconTypeEquipInstance );

	uint32 unCount = pEquipInstanceTypeCache ? pEquipInstanceTypeCache->GetCount() : 0;
	for ( uint32 i = 0; i < unCount; i++ )
	{
		CEconEquipInstance *pEquipInstance = (CEconEquipInstance *)pEquipInstanceTypeCache->GetObject( i );
		Assert( pEquipInstance );

		if ( pEquipInstance->Obj().m_unClassID == unClass &&
			 pEquipInstance->Obj().m_ulItemID == pItem->GetItemID() )
		{
			*out_pEquipInstance = pEquipInstance;
			return pEquipInstance->Obj().m_unSlotID;
		}
	}

	*out_pEquipInstance = NULL;
	return INVALID_EQUIPPED_SLOT;
}

/*static*/ void CEconEquipInstance::AssignItemToSlot( uint32 unSteamID, CEconSharedObjectCache *pSOCache, CEconItem *pItem, equipped_class_t unClass, equipped_slot_t unSlot, CEconUserSession *pOptionalSession /* = NULL */ )
{
	VPROF_BUDGET( "CEconEquipInstance::AssignItemToSlot()", VPROF_BUDGETGROUP_STEAM );
	// do we already have an item equipped in this slot for this class? if so, remove
	// the "I'm equipped here" state from that item
	CEconEquipInstance *pEquipInstance;
	CEconItem *pPreviousEquippedItem = FindEquippedItemForClassAndSlot( pSOCache, unClass, unSlot, &pEquipInstance );

	// internal sanity checking
	if ( pPreviousEquippedItem )
	{
		Assert( pEquipInstance );
		Assert( pEquipInstance->Obj().m_ulItemID == INVALID_ITEM_ID							// is this an "empty" slot?
			  ? pPreviousEquippedItem == NULL												// if so make sure we don't think something is there
			  : pEquipInstance->Obj().m_ulItemID == pPreviousEquippedItem->GetItemID() );	// if not, make sure the item we think is in this slot also thinks it itself is in this slot
	}
	else
	{
		// we'd like to assert on this but we can't because between external forces (support, cross-game
		// trading, etc.) can remove an item from an SO cache without updating the equip list
		//Assert( !pEquipInstance );
	}

	// skip out on expensive work if we're going to equip the item that's already in that slot
	if ( pItem == pPreviousEquippedItem )
		return;

	// do we have an item to unequip first
	if ( pPreviousEquippedItem )
	{
		pPreviousEquippedItem->UpdateEquippedState( unClass, INVALID_EQUIPPED_SLOT );
		pSOCache->DirtyObjectField( pPreviousEquippedItem, CSOEconItem::kEquippedStateFieldNumber );
		GGCBase()->AddCacheToWritebackQueue( pSOCache );

		const bool bPreviousItemIsNowEquipped = pPreviousEquippedItem->IsEquipped();

		if ( pOptionalSession && !bPreviousItemIsNowEquipped )
		{
			pOptionalSession->OnEquippedStateChange( pPreviousEquippedItem, false );
		}
	}

	// notify the session, in case it wants to do anything; the default implementation
	// will update the equipped state on the item but other types may have additional
	// behavior
	const bool bItemWasEquipped = pItem->IsEquipped();

	pItem->UpdateEquippedState( unClass, unSlot );
	pSOCache->DirtyObjectField( pItem, CSOEconItem::kEquippedStateFieldNumber );
	GGCBase()->AddCacheToWritebackQueue( pSOCache );

	const bool bItemIsEquipped = pItem->IsEquipped();

	// did our equipped state change? this can happen if we assign this item to slot
	// INVALID_EQUIPPED_SLOT, or have equipped ourself for the first time for this
	// account. Keep in mind that this can be either a "is newly-equipped" or a "was
	// equipped but is now not" state transition.
	if ( pOptionalSession && (bItemWasEquipped != bItemIsEquipped) )
	{
		pOptionalSession->OnEquippedStateChange( pItem, bItemIsEquipped );
	}

	// at this point the data we send to the clients (the equipped data attached to individual items)
	// is up-to-date so we send it
	pSOCache->SendAllNetworkUpdates();

	// never write "attached to invalid slot" entries to the database -- these are basically just
	// "unequipped" messages
	if ( unSlot == INVALID_EQUIPPED_SLOT )
	{
		// did we have an item equipped in this slot previously? if not, we don't have anything to
		// do, but if so we want to tag the database as "nothing equipped"
		CEconEquipInstance *pPreviousEquipInstance;
#ifdef DBGFLAG_ASSERT
		const equipped_slot_t unPreviousSlot = 
#endif
			FindEquippedSlotForClassAndItem( pSOCache, pItem, unClass, &pPreviousEquipInstance );

		Assert( (unPreviousSlot == INVALID_EQUIPPED_SLOT) == (pPreviousEquipInstance == NULL) );

		if ( pPreviousEquipInstance )
		{
			pPreviousEquipInstance->Obj().m_ulItemID = INVALID_ITEM_ID;

			pSOCache->DirtyObjectField( pPreviousEquipInstance, CSchEquipInstance::k_iField_ulItemID );
			GGCBase()->AddCacheToWritebackQueue( pSOCache );
		}
	}
	// if this is the first time we've ever equipped anything into this slot for this cache we'll
	// need to make a new object/database row to hold the data
	else if ( !pEquipInstance )
	{
		Assert( unSlot != INVALID_EQUIPPED_SLOT );

		CEconEquipInstance *psoEquipInst = new CEconEquipInstance;

		psoEquipInst->Obj().m_unAccountID = unSteamID;
		psoEquipInst->Obj().m_ulItemID	  = pItem->GetItemID();
		psoEquipInst->Obj().m_unClassID	  = unClass;
		psoEquipInst->Obj().m_unSlotID	  = unSlot;

		pSOCache->AddObject( psoEquipInst );
		psoEquipInst->BYieldingAddToDatabase();
	}
	// update our internal structure that we use to track state and tag ourselves so that we'll
	// write it to the database as soon as we can
	else
	{
		Assert( unSlot != INVALID_EQUIPPED_SLOT );

		pEquipInstance->Obj().m_ulItemID = pItem->GetItemID();

		pSOCache->DirtyObjectField( pEquipInstance, CSchEquipInstance::k_iField_ulItemID );
		GGCBase()->AddCacheToWritebackQueue( pSOCache );
	}
}

//----------------------------------------------------------------------------
// Purpose:
//----------------------------------------------------------------------------
/*static*/ void CEconEquipInstance::TransferEquippedState( uint32 unSteamID, CEconUserSession *pSession, CEconItem *pOldItem, CEconItem *pNewItem )
{
	Assert( pSession );
	Assert( pOldItem );
	Assert( pNewItem );
	Assert( pOldItem != pNewItem );

	// This code depends on the behavior where removal of an item from a slot where it's currently equipped
	// will not affect the equipped instance count, but will instead just change one of the internal equipped
	// instances to point at an invalid class/slot combo.
	for ( int i = 0; i < pOldItem->GetEquippedInstanceCount(); i++ )
	{
		equipped_class_t unClass;
		equipped_slot_t unSlot;
		pOldItem->GetEquippedInstance( i, &unClass, &unSlot );

		AssignItemToSlot( unSteamID, pSession->GetEconSOCache(), pNewItem, unClass, unSlot, pSession );
	}
}

#define ITEM_ACTION( x ) { x, #x }

ENUMSTRINGS_START( EItemAction )
	ITEM_ACTION( k_EItemActionGSCreate ),
	ITEM_ACTION( k_EItemActionUnpurchase ),
	ITEM_ACTION( k_EItemActionDelete ),
	ITEM_ACTION( k_EItemActionAwardAchievement ),
	ITEM_ACTION( k_EItemActionBanned ),
	ITEM_ACTION( k_EItemActionQuantityChanged ),
	ITEM_ACTION( k_EItemActionRestored ),
	ITEM_ACTION( k_EItemActionAwardTime ),
	ITEM_ACTION( k_EItemActionManualCreate ),
	ITEM_ACTION( k_EItemActionDrop ),
	ITEM_ACTION( k_EItemActionPickUp ),
	ITEM_ACTION( k_EItemActionCraftDestroy ),
	ITEM_ACTION( k_EItemActionCraftCreate ),
	ITEM_ACTION( k_EItemActionLimitExceeded ),
	ITEM_ACTION( k_EItemActionPurchase ),
	ITEM_ACTION( k_EItemActionNameChanged_Add ),
	ITEM_ACTION( k_EItemActionUnlockCrate_Add ),
	ITEM_ACTION( k_EItemActionPaintItem_Add ),
	ITEM_ACTION( k_EItemActionAutoGrantItem ),
	ITEM_ACTION( k_EItemActionCrossGameAchievement ),
	ITEM_ACTION( k_EItemActionAddItemToSocket_Add ),
	ITEM_ACTION( k_EItemActionAddSocketToItem_Add ),
	ITEM_ACTION( k_EItemActionRemoveSocketItem_Add ),
	ITEM_ACTION( k_EItemActionCustomizeItemTexture_Add ),
	ITEM_ACTION( k_EItemActionItemTraded_Add ),
	ITEM_ACTION( k_EItemActionUseItem ),
	ITEM_ACTION( k_EItemActionAwardGift_Receiver ),
	ITEM_ACTION( k_EItemActionNameChanged_Remove ),
	ITEM_ACTION( k_EItemActionUnlockCrate_Remove ),
	ITEM_ACTION( k_EItemActionPaintItem_Remove ),
	ITEM_ACTION( k_EItemActionAddItemToSocket_Remove ),
	ITEM_ACTION( k_EItemActionAddSocketToItem_Remove ),
	ITEM_ACTION( k_EItemActionRemoveSocketItem_Remove ), 
	ITEM_ACTION( k_EItemActionCustomizeItemTexture_Remove ),
	ITEM_ACTION( k_EItemActionItemTraded_Remove ),
	ITEM_ACTION( k_EItemActionUnpackItemBundle ),
	ITEM_ACTION( k_EItemActionCreateItemFromBundle ),
	ITEM_ACTION( k_EItemActionAwardStorePromotionItem ),
	ITEM_ACTION( k_EItemActionConvertItem ),
	ITEM_ACTION( k_EItemActionEarnedItem ),
	ITEM_ACTION( k_EItemActionAwardGift_Giver ),
	ITEM_ACTION( k_EItemActionRefundedItem ),
	ITEM_ACTION( k_EItemActionAwardThirdPartyPromo ),
	ITEM_ACTION( k_EItemActionRemoveItemName_Remove ),
	ITEM_ACTION( k_EItemActionRemoveItemName_Add ),
	ITEM_ACTION( k_EItemActionRemoveItemPaint_Remove ),
	ITEM_ACTION( k_EItemActionRemoveItemPaint_Add ),
	ITEM_ACTION( k_EItemActionHalloweenDrop ),
	ITEM_ACTION( k_EItemActionSteamWorkshopContributor ),

	ITEM_ACTION( k_EItemActionSupportDelete ),
	ITEM_ACTION( k_EItemActionSupportCreatedByUndo ),
	ITEM_ACTION( k_EItemActionSupportDeletedByUndo ),
	ITEM_ACTION( k_EItemActionSupportQuantityChangedByUndo ),
	ITEM_ACTION( k_EItemActionSupportRename_Add ),
	ITEM_ACTION( k_EItemActionSupportRename_Remove ),
	ITEM_ACTION( k_EItemActionSupportDescribe_Add ),
	ITEM_ACTION( k_EItemActionSupportDescribe_Remove ),

	ITEM_ACTION( k_EItemActionDev_ClientLootListRoll ),

	ITEM_ACTION( k_EItemActionPeriodicScoreReward_Add ),
	ITEM_ACTION( k_EItemActionPeriodicScoreReward_Remove ),

	ITEM_ACTION( k_EItemActionGiftWrap_Add ),
	ITEM_ACTION( k_EItemActionGiftWrap_Remove ),
	ITEM_ACTION( k_EItemActionGiftDelivery_Add ),
	ITEM_ACTION( k_EItemActionGiftDelivery_Remove ),
	ITEM_ACTION( k_EItemActionGiftUnwrap_Add ),
	ITEM_ACTION( k_EItemActionGiftUnwrap_Remove ),
	ITEM_ACTION( k_EItemActionPackageItem ),
	ITEM_ACTION( k_EItemActionPackageItem_Revoked ),
	ITEM_ACTION( k_EItemActionHandleMapToken ),
	ITEM_ACTION( k_EItemActionCafeOrSchoolItem_Remove ),
	ITEM_ACTION( k_EItemActionVACBanned_Remove ),
	ITEM_ACTION( k_EItemActionUpgradeThirdPartyPromo ),
	ITEM_ACTION( k_EItemActionExpired ),
	ITEM_ACTION( k_EItemActionTradeRollback_Add ),
	ITEM_ACTION( k_EItemActionTradeRollback_Remove ),
	ITEM_ACTION( k_EItemActionCDKeyGrant ),
	ITEM_ACTION( k_EItemActionCDKeyRevoke ),
	ITEM_ACTION( k_EItemActionWeddingRing_Add ),
	ITEM_ACTION( k_EItemActionWeddingRing_Remove ),

	ITEM_ACTION( k_EItemActionEconSetUnowned ),
	ITEM_ACTION( k_EItemActionEconSetOwned ),

	ITEM_ACTION( k_EItemActionRemoveItemCraftIndex_Remove ),
	ITEM_ACTION( k_EItemActionRemoveItemCraftIndex_Add ),
	ITEM_ACTION( k_EItemActionRemoveItemMakersMark_Remove ),
	ITEM_ACTION( k_EItemActionRemoveItemMakersMark_Add ),

	ITEM_ACTION( k_EItemActionCollectItem_RemoveCollection ),
	ITEM_ACTION( k_EItemActionCollectItem_UpdateCollection ),
	ITEM_ACTION( k_EItemActionCollectItem_CollectedItem ),
	ITEM_ACTION( k_EItemActionCollectItem_RedeemReward ),

	ITEM_ACTION( k_EItemActionPreviewItem_BeginPreviewPeriod ),
	ITEM_ACTION( k_EItemActionPreviewItem_EndPreviewPeriodExpired ),
	ITEM_ACTION( k_EItemActionPreviewItem_EndPreviewPeriodItemBought ),
ENUMSTRINGS_END( EItemAction )

#define ITEM_ACTION_FRIENDLY( eItemAction, friendlyName )
const char *PchFriendlyNameFromEItemAction( EItemAction eItemAction )
{
	switch( eItemAction )
	{
		
		case  k_EItemActionGSCreate: return "Created by Gameserver";
		case  k_EItemActionUnpurchase: return "Unpurchase";
		case  k_EItemActionDelete: return "Deleted by Owner";
		case  k_EItemActionAwardAchievement: return "Achievement Award";
		case  k_EItemActionBanned: return "Banned";
		case  k_EItemActionQuantityChanged: return "Quantity Changed";
		case  k_EItemActionRestored: return "Restored";
		case  k_EItemActionAwardTime: return "Timed Drop";
		case  k_EItemActionManualCreate: return "Created by Support";
		case  k_EItemActionDrop: return "Dropped";
		case  k_EItemActionPickUp: return "Picked up";
		case  k_EItemActionCraftDestroy: return "Crafted";
		case  k_EItemActionCraftCreate: return "Crafted";
		case  k_EItemActionLimitExceeded: return "Destroyed by Backpack Limit";
		case  k_EItemActionPurchase: return "Purchase";
		case  k_EItemActionNameChanged_Add: return "Added by Name Change";
		case  k_EItemActionUnlockCrate_Add: return "Added by Crate Unlock";
		case  k_EItemActionPaintItem_Add: return "Added by Paint";
		case  k_EItemActionAutoGrantItem: return "Autogrant";
		case  k_EItemActionCrossGameAchievement: return "Cross-Game Achievement Award";
		case  k_EItemActionAddItemToSocket_Add: return "Added to Socket";
		case  k_EItemActionAddSocketToItem_Add: return "Added by Socket";
		case  k_EItemActionRemoveSocketItem_Add: return "Removed by Socket";
		case  k_EItemActionCustomizeItemTexture_Add: return "Added by Custom Texture";
		case  k_EItemActionItemTraded_Add: return "Trade";
		case  k_EItemActionUseItem: return "Used";
		case  k_EItemActionAwardGift_Receiver: return "Gift Received";
		case  k_EItemActionNameChanged_Remove: return "Removed by Name Change";
		case  k_EItemActionUnlockCrate_Remove: return "Removed by Crate Unlock";
		case  k_EItemActionPaintItem_Remove: return "Removed by Paint";
		case  k_EItemActionAddItemToSocket_Remove: return "Removed from Socket";
		case  k_EItemActionAddSocketToItem_Remove: return "Removed by Socket";
		case  k_EItemActionRemoveSocketItem_Remove: return "Removed Socket Item"; 
		case  k_EItemActionCustomizeItemTexture_Remove: return "Removed by Custom Texture";
		case  k_EItemActionItemTraded_Remove: return "Trade";
		case  k_EItemActionUnpackItemBundle: return "Unpacked Bundle";
		case  k_EItemActionCreateItemFromBundle: return "Added from Bundle";
		case  k_EItemActionAwardStorePromotionItem: return "Store Promo Item";
		case  k_EItemActionConvertItem: return "Converted";
		case  k_EItemActionEarnedItem: return "Earned";
		case  k_EItemActionAwardGift_Giver: return "Gift Sent";
		case  k_EItemActionRefundedItem: return "Item Refunded";
		case  k_EItemActionAwardThirdPartyPromo: return "Third-Party Promo";
		case  k_EItemActionRemoveItemName_Remove: return "Removed by Name Removal";
		case  k_EItemActionRemoveItemName_Add: return "Added by Name Removal";
		case  k_EItemActionRemoveItemPaint_Remove: return "Removed by Paint Removal";
		case  k_EItemActionRemoveItemPaint_Add: return "Added by Paint Removal";
		case  k_EItemActionHalloweenDrop: return "Halloween Drop";
		case  k_EItemActionSteamWorkshopContributor: return "Steam Workshop Contributor";

		case  k_EItemActionSupportDelete: return "Deleted by Support";
		case  k_EItemActionSupportCreatedByUndo: return "Created by Undo";
		case  k_EItemActionSupportDeletedByUndo: return "Deleted by Undo";
		case  k_EItemActionSupportQuantityChangedByUndo: return "Quantity Changed by Undo";
		case  k_EItemActionSupportRename_Add: return "Added by Support Rename";
		case  k_EItemActionSupportRename_Remove: return "Removed by Support Rename";
		case  k_EItemActionSupportDescribe_Add: return "Added by Support Describe";
		case  k_EItemActionSupportDescribe_Remove: return "Removed by Support Describe";

		case  k_EItemActionDev_ClientLootListRoll: return "Dev: Client Loot List Roll";

		case  k_EItemActionPeriodicScoreReward_Add: return "Periodic Score System Reward Grant Add";
		case  k_EItemActionPeriodicScoreReward_Remove: return "Periodic Score System Reward Remove";

		case  k_EItemActionGiftWrap_Add: return "Wrapped Gift - Added";
		case  k_EItemActionGiftWrap_Remove: return "Wrapped Gift - Remove";
		case  k_EItemActionGiftDelivery_Add: return "Gift Delivered - Add";
		case  k_EItemActionGiftDelivery_Remove: return "Gift Delivered - Remove";
		case  k_EItemActionGiftUnwrap_Add: return "Unwrapped Gift - Added";
		case  k_EItemActionGiftUnwrap_Remove: return "Unwrapped Gift - Remove";
		case  k_EItemActionPackageItem: return "Added by Steam Purchase";
		case  k_EItemActionPackageItem_Revoked: return "Revoked by Steam Purchase";
		case  k_EItemActionHandleMapToken: return "Map Token Applied";
		case  k_EItemActionCafeOrSchoolItem_Remove: return "Cafe or School Removal";
		case  k_EItemActionVACBanned_Remove: return "VAC Ban removal";
		case  k_EItemActionUpgradeThirdPartyPromo: return "Third-Party Promo Upgrade";
		case  k_EItemActionExpired: return "Expired";
		case  k_EItemActionTradeRollback_Add: return "Trade Rollback";
		case  k_EItemActionTradeRollback_Remove: return "Trade Rollback";
		case  k_EItemActionCDKeyGrant: return "CD Key Grant";
		case  k_EItemActionCDKeyRevoke: return "CD Key Rollback";
		case  k_EItemActionWeddingRing_Add: return "Wedding Key Add";
		case  k_EItemActionWeddingRing_Remove: return "Wedding Key Remove";

		case  k_EItemActionEconSetUnowned: return "Econ SetUnowned";
		case  k_EItemActionEconSetOwned: return "Econ SetOwned";

		case  k_EItemActionRemoveItemCraftIndex_Remove: return "Removed by Craft Index Removal";
		case  k_EItemActionRemoveItemCraftIndex_Add: return "Added by Craft Index Removal";
		case  k_EItemActionRemoveItemMakersMark_Remove: return "Removed by Maker's Mark Removal";
		case  k_EItemActionRemoveItemMakersMark_Add: return "Added by Maker's Mark Removal";

		case  k_EItemActionCollectItem_CollectedItem: return "Item Collection: Added to a Collection";
		case  k_EItemActionCollectItem_RemoveCollection: return "Item Collection: Removed Old Collection Item";
		case  k_EItemActionCollectItem_UpdateCollection: return "Item Collection: Created New Collection Item";
		case  k_EItemActionCollectItem_RedeemReward: return "Item Collection: Redeemed Reward";

		case k_EItemActionPreviewItem_BeginPreviewPeriod: return "Item Preview: Begin Preview Period";
		case k_EItemActionPreviewItem_EndPreviewPeriodExpired: return "Item Preview: End Preview Period by Expiration";
		case k_EItemActionPreviewItem_EndPreviewPeriodItemBought: return "Item Preview: End Preview Period by Item Purchase";

	default:
		return PchNameFromEItemAction( eItemAction );
	}

}

ENUMSTRINGS_START( eEconItemOrigin )
{ 	kEconItemOrigin_Drop, "Timed Drop" },
{ 	kEconItemOrigin_Achievement, "Achievement" },
{ 	kEconItemOrigin_Purchased, "Purchased" },
{ 	kEconItemOrigin_Traded, "Traded" },
{ 	kEconItemOrigin_Crafted, "Crafted" },
{ 	kEconItemOrigin_StorePromotion, "Store Promotion" },
{ 	kEconItemOrigin_Gifted, "Gifted" },
{ 	kEconItemOrigin_SupportGranted, "Support Granted" },
{ 	kEconItemOrigin_FoundInCrate, "Found in Crate" },
{ 	kEconItemOrigin_Earned, "Earned" },
{ 	kEconItemOrigin_ThirdPartyPromotion, "Third-Party Promotion" },
{ 	kEconItemOrigin_GiftWrapped, "Wrapped Gift" },
{ 	kEconItemOrigin_HalloweenDrop, "Halloween Drop" },
{ 	kEconItemOrigin_PackageItem, "Steam Purchase" },
{ 	kEconItemOrigin_Foreign, "Foreign Item" },
{ 	kEconItemOrigin_CDKey, "CD Key" },
{	kEconItemOrigin_CollectionReward, "Collection Reward" },
{	kEconItemOrigin_PreviewItem, "Preview Item" },
{	kEconItemOrigin_SteamWorkshopContribution, "Steam Workshop Contribution" },
{	kEconItemOrigin_PeriodicScoreReward, "Periodic Score Reward" },
ENUMSTRINGS_END( eEconItemOrigin )

#endif
