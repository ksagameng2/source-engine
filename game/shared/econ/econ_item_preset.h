//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
//===================================================================

#ifndef ECONITEMPRESET_H
#define ECONITEMPRESET_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/protobufsharedobject.h"
#include "gcsdk/gcclientsdk.h"
#include "base_gcmessages.h"

#include "econ/econ_item_constants.h"

namespace GCSDK
{
	class CSQLAccess;
	class CColumnSet;
#ifdef GC_DLL
	class CWebAPIValues;
#endif
};

#ifdef GC_DLL
class CSchItemPresetInstance;
class CEconSharedObjectCache;
#endif

class CSOEconItemPresetInstance;

typedef uint8	equipped_preset_t;

// --------------------------------------------------------------------------
// Purpose: 
// --------------------------------------------------------------------------
class CEconItemPresetInstance : public GCSDK::CSharedObject
{
#ifdef GC_DLL
	DECLARE_CLASS_MEMPOOL( CEconItemPresetInstance );
#endif

public:
	typedef GCSDK::CSharedObject BaseClass;

	const static int k_nTypeID = k_EEconTypeItemPresetInstance;
	virtual int GetTypeID() const { return k_nTypeID; }

	CEconItemPresetInstance( uint32 unAccountID = 0, uint32 unPresetID = 0, uint32 unClassID = 0, uint32 unSlotID = 0, itemid_t ulItemID = 0L );

	CEconItemPresetInstance &operator=( const CEconItemPresetInstance& rhs );

	virtual bool BIsKeyLess( const CSharedObject& soRHS ) const;

#ifdef GC
	virtual bool BYieldingAddInsertToTransaction( GCSDK::CSQLAccess &sqlAccess );
	virtual bool BYieldingAddWriteToTransaction( GCSDK::CSQLAccess &sqlAccess, const CUtlVector< int > &fields );
	virtual bool BYieldingAddRemoveToTransaction( GCSDK::CSQLAccess &sqlAccess );
	virtual bool BAddFullCreateToMessage( CUtlBuffer & bufCreate ) const;
	virtual bool BAddCreateToMessage( CUtlBuffer & bufCreate ) const;
	virtual bool BAddUpdateToMessage( CUtlBuffer & bufUpdate, const CUtlVector< int > &fields ) const;
	virtual bool BAddDestroyToMessage( CUtlBuffer & bufDestroy ) const;

	void WriteToRecord( CSchItemPresetInstance *pItemPresetInstance );
	void ReadFromRecord( const CSchItemPresetInstance &record );
#endif

	virtual bool BParseCreateFromMessage( const CUtlBuffer & bufCreate );
	virtual bool BUpdateFromNetwork( const CSharedObject & objUpdate,  const CUtlBuffer & bufUpdate );
	virtual void Copy( const CSharedObject & soRHS );
	virtual void Dump() const;

	void SerializeToProtoBufItem( CSOEconItemPresetInstance &msgPresetInstance ) const;
	void DeserializeFromProtoBufItem( const CSOEconItemPresetInstance &msgPresetIntance );

	uint32		m_unAccountID;
	uint16		m_unPresetID : 3;		// Allow for 8 presets
	uint16		m_unClassID : 9;		// Allow for 512 classes
	uint16		m_unSlotID : 4;			// Allow for 16 slots
	itemid_t	m_ulItemID;
};

//---------------------------------------------------------------------------------
// Purpose: 
//---------------------------------------------------------------------------------
class CSelectedItemPreset : public GCSDK::CProtoBufSharedObject< CSOSelectedItemPreset, k_EEconTypeSelectedItemPreset >
{
#ifdef GC
	DECLARE_CLASS_MEMPOOL( CSelectedItemPreset );
#endif

public:
	CSelectedItemPreset() {}
	CSelectedItemPreset( uint32 unAccountID, uint16 unClassIndex, uint8 ubPresetIndex = ~0 );

	virtual bool BIsKeyLess( const CSharedObject& soRHS ) const;

#ifdef GC
	virtual bool BYieldingAddInsertToTransaction( GCSDK::CSQLAccess &sqlAccess );
	virtual bool BYieldingAddWriteToTransaction( GCSDK::CSQLAccess &sqlAccess, const CUtlVector< int > &fields );
	virtual bool BYieldingAddRemoveToTransaction( GCSDK::CSQLAccess &sqlAccess );

	virtual void WriteToRecord( CSchSelectedItemPreset *pSelectedItemPreset );
	virtual void ReadFromRecord( const CSchSelectedItemPreset &code );
#endif
};

#endif // ECONITEMPRESET_H
