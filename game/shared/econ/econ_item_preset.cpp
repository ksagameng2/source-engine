//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
//===================================================================

#include "cbase.h"
#include "econ_item_preset.h"
#include "tier1/generichash.h"

#ifdef GC_DLL
#include "gcsdk/sqlaccess/sqlaccess.h"
#endif

using namespace GCSDK;

#ifdef GC_DLL
IMPLEMENT_CLASS_MEMPOOL( CSelectedItemPreset, 10 * 1000, CUtlMemoryPool::GROW_SLOW );
IMPLEMENT_CLASS_MEMPOOL( CEconItemPresetInstance, 100 * 1000, CUtlMemoryPool::GROW_SLOW );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
CEconItemPresetInstance::CEconItemPresetInstance( uint32 unAccountID/*=0*/, uint32 unPresetID/*=0*/, uint32 unClassID/*=0*/, uint32 unSlotID/*=0*/, itemid_t ulItemID/*=0L*/ )
:	m_unAccountID( unAccountID ),
	m_unPresetID( unPresetID ),
	m_unClassID( unClassID ),
	m_unSlotID( unSlotID ),
	m_ulItemID( ulItemID )
{
}

CEconItemPresetInstance &CEconItemPresetInstance::operator=( const CEconItemPresetInstance& rhs )
{
	m_unAccountID = rhs.m_unAccountID;
	m_unPresetID = rhs.m_unPresetID;
	m_unClassID = rhs.m_unClassID;
	m_unSlotID = rhs.m_unSlotID;
	m_ulItemID = rhs.m_ulItemID;

	return *this;
}

void CEconItemPresetInstance::SerializeToProtoBufItem( CSOEconItemPresetInstance &msgPresetInstance ) const
{
	msgPresetInstance.set_preset_id( m_unPresetID );
	msgPresetInstance.set_class_id( m_unClassID );
	msgPresetInstance.set_slot_id( m_unSlotID );
	msgPresetInstance.set_item_id( m_ulItemID );
}

void CEconItemPresetInstance::DeserializeFromProtoBufItem( const CSOEconItemPresetInstance &msgPresetIntance )
{
	m_unPresetID = msgPresetIntance.preset_id();
	m_unClassID = msgPresetIntance.class_id();
	m_unSlotID = msgPresetIntance.slot_id();
	m_ulItemID = msgPresetIntance.item_id();
}

bool CEconItemPresetInstance::BIsKeyLess( const CSharedObject& soRHS ) const
{
	const CEconItemPresetInstance &soPresetInst = static_cast< const CEconItemPresetInstance & >( soRHS );
	return m_unPresetID < soPresetInst.m_unPresetID ||
		   m_unClassID < soPresetInst.m_unClassID ||
		   m_unSlotID < soPresetInst.m_unSlotID;
}

#ifdef GC
bool CEconItemPresetInstance::BYieldingAddInsertToTransaction( GCSDK::CSQLAccess &sqlAccess )
{
	CSchItemPresetInstance schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	return CSchemaSharedObjectHelper::BYieldingAddInsertToTransaction( sqlAccess, &schSelectedItemPreset );
}

bool CEconItemPresetInstance::BYieldingAddWriteToTransaction( GCSDK::CSQLAccess &sqlAccess, const CUtlVector< int > &fields )
{
	CSchItemPresetInstance schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	CColumnSet csDatabaseDirty( schSelectedItemPreset.GetPSchema()->GetRecordInfo() );
	csDatabaseDirty.MakeEmpty();
	if ( fields.HasElement( CSOEconItemPresetInstance::kItemIdFieldNumber ) )
	{
		csDatabaseDirty.BAddColumn( CSchItemPresetInstance::k_iField_ulItemID );
	}
	return CSchemaSharedObjectHelper::BYieldingAddWriteToTransaction( sqlAccess, &schSelectedItemPreset, csDatabaseDirty );
}

bool CEconItemPresetInstance::BYieldingAddRemoveToTransaction( GCSDK::CSQLAccess &sqlAccess )
{
	CSchItemPresetInstance schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	return CSchemaSharedObjectHelper::BYieldingAddRemoveToTransaction( sqlAccess, &schSelectedItemPreset );
}

// --------------------------------------------------------------------------
// Purpose: Adds the bits required to create a econ item to the message. 
//			Overloaded to include support for attributes.
// --------------------------------------------------------------------------
bool CEconItemPresetInstance::BAddCreateToMessage( CUtlBuffer & bufCreate ) const
{
	CSOEconItemPresetInstance msgPresetInstance;
	SerializeToProtoBufItem( msgPresetInstance );
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufCreate, msgPresetInstance );
}

bool CEconItemPresetInstance::BAddFullCreateToMessage( CUtlBuffer & bufCreate ) const
{
	return BAddCreateToMessage( bufCreate );
}

bool CEconItemPresetInstance::BAddUpdateToMessage( CUtlBuffer & bufUpdate, const CUtlVector< int > &fields ) const
{
	CSOEconItemPresetInstance msgPresetInstance;

	// This stuff will never change for this shared object
	msgPresetInstance.set_preset_id( m_unPresetID );
	msgPresetInstance.set_class_id( m_unClassID );
	msgPresetInstance.set_slot_id( m_unSlotID );
	
	// The item ID is the only thing that will ever change for an item preset instance
	Assert( fields.HasElement( CSOEconItemPresetInstance::kItemIdFieldNumber ) );
	msgPresetInstance.set_item_id( m_ulItemID );

	// NOTE: We are intentionally calling BAdd**CREATE**ToMessage() here, like we do in CEconItem::BAddUpdateToMessage().
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufUpdate, msgPresetInstance );
}

//----------------------------------------------------------------------------
// Purpose: Adds just the item ID to the message so that the client can find
//			which item to destroy
//----------------------------------------------------------------------------
bool CEconItemPresetInstance::BAddDestroyToMessage( CUtlBuffer & bufDestroy ) const
{
	CSOEconItemPresetInstance msgPresetInstance;
	msgPresetInstance.set_preset_id( m_unPresetID );
	msgPresetInstance.set_class_id( m_unClassID );
	msgPresetInstance.set_slot_id( m_unSlotID );
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufDestroy, msgPresetInstance );
}

void CEconItemPresetInstance::WriteToRecord( CSchItemPresetInstance *pItemPresetInstance )
{
	pItemPresetInstance->m_unAccountID = m_unAccountID;
	pItemPresetInstance->m_unPresetID = m_unPresetID;
	pItemPresetInstance->m_unClassID = m_unClassID;
	pItemPresetInstance->m_unSlotID = m_unSlotID;
	pItemPresetInstance->m_ulItemID = m_ulItemID;
}

void CEconItemPresetInstance::ReadFromRecord( const CSchItemPresetInstance &record )
{
	m_unAccountID = record.m_unAccountID;
	m_unPresetID = record.m_unPresetID;
	m_unClassID = record.m_unClassID;
	m_unSlotID = record.m_unSlotID;
	m_ulItemID = record.m_ulItemID;
}
#endif

bool CEconItemPresetInstance::BParseCreateFromMessage( const CUtlBuffer & bufCreate )
{
	CSOEconItemPresetInstance msgPresetInstance;
	if( !CProtoBufSharedObjectHelper::BParseCreateFromMessage( bufCreate, msgPresetInstance ) )
		return false;

	DeserializeFromProtoBufItem( msgPresetInstance );

	return true;
}

bool CEconItemPresetInstance::BUpdateFromNetwork( const CSharedObject & objUpdate,  const CUtlBuffer & bufUpdate )
{
	CSOEconItemPresetInstance msgPresetInstance;
	if( !CProtoBufSharedObjectHelper::BParseCreateFromMessage( bufUpdate, msgPresetInstance ) )
		return false;

	m_ulItemID = msgPresetInstance.item_id();

	return true;
}

void CEconItemPresetInstance::Copy( const CSharedObject & soRHS )
{
	*this = (const CEconItemPresetInstance &)soRHS;
}

void CEconItemPresetInstance::Dump() const
{
	EmitInfo( SPEW_GC, SPEW_ALWAYS, LOG_ALWAYS, "preset id=%d  class id=%d   slot id=%d  item id=%llu\n",
		m_unPresetID, m_unClassID, m_unSlotID, m_ulItemID );
}

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
CSelectedItemPreset::CSelectedItemPreset( uint32 unAccountID, uint16 unClassID, uint8 ubPresetIndex/*=~0*/ )
{
	Obj().set_account_id( unAccountID );
	Obj().set_class_id( unClassID );
	Obj().set_preset_id( ubPresetIndex );
}

bool CSelectedItemPreset::BIsKeyLess( const CSharedObject & soRHS ) const
{
	const CSelectedItemPreset &rhs = (CSelectedItemPreset &)soRHS;
	uint64 unKeyThis = ( (uint64)Obj().account_id() << 32 ) | Obj().class_id();
	uint64 unKeyRHS  = ( (uint64)rhs.Obj().account_id() << 32 ) | rhs.Obj().class_id();
	return unKeyRHS < unKeyThis;
}

#ifdef GC
bool CSelectedItemPreset::BYieldingAddInsertToTransaction( GCSDK::CSQLAccess &sqlAccess )
{
	CSchSelectedItemPreset schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	return CSchemaSharedObjectHelper::BYieldingAddInsertToTransaction( sqlAccess, &schSelectedItemPreset );
}

bool CSelectedItemPreset::BYieldingAddWriteToTransaction( GCSDK::CSQLAccess &sqlAccess, const CUtlVector< int > &fields )
{
	CSchSelectedItemPreset schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	CColumnSet csDatabaseDirty( schSelectedItemPreset.GetPSchema()->GetRecordInfo() );
	csDatabaseDirty.MakeEmpty();
	if ( fields.HasElement( CSOSelectedItemPreset::kPresetIdFieldNumber ) )
	{
		csDatabaseDirty.BAddColumn( CSchSelectedItemPreset::k_iField_unPresetID );
	}
	return CSchemaSharedObjectHelper::BYieldingAddWriteToTransaction( sqlAccess, &schSelectedItemPreset, csDatabaseDirty );
}

bool CSelectedItemPreset::BYieldingAddRemoveToTransaction( GCSDK::CSQLAccess &sqlAccess )
{
	CSchSelectedItemPreset schSelectedItemPreset;
	WriteToRecord( &schSelectedItemPreset );
	return CSchemaSharedObjectHelper::BYieldingAddRemoveToTransaction( sqlAccess, &schSelectedItemPreset );
}

void CSelectedItemPreset::WriteToRecord( CSchSelectedItemPreset *pSelectedItemPreset )
{
	pSelectedItemPreset->m_unAccountID = Obj().account_id();
	pSelectedItemPreset->m_unClassID = Obj().class_id();
	pSelectedItemPreset->m_unPresetID = Obj().preset_id();
}

void CSelectedItemPreset::ReadFromRecord( const CSchSelectedItemPreset &code )
{
	Obj().set_account_id( code.m_unAccountID );
	Obj().set_class_id( code.m_unClassID );
	Obj().set_preset_id( code.m_unPresetID );
}


#endif
