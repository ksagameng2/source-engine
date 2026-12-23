//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: CEconItem, a shared object for econ items
//
//=============================================================================

#ifndef ECONITEM_H
#define ECONITEM_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/gcclientsdk.h"
#include "base_gcmessages.h"

#include "econ_item_constants.h"
#include "econ_item_interface.h"

#ifdef GC_DLL
class CSchItem;
class CEconSharedObjectCache;
#endif

namespace GCSDK
{
	class CColumnSet;
#ifdef GC_DLL
	class CWebAPIValues;
#endif
};

class CSOEconItem;
class CEconItemCustomData;

typedef	uint16	equipped_class_t;
typedef uint16	equipped_slot_t;
typedef uint8	equipped_preset_t;

#define INVALID_EQUIPPED_SLOT	((equipped_slot_t)-1)
#define INVALID_STYLE_INDEX		((style_index_t)-1)
#define INVALID_PRESET_INDEX	((equipped_preset_t)-1)

class CEconItem : public GCSDK::CSharedObject, public IEconItemInterface
{
#ifdef GC_DLL
	DECLARE_CLASS_MEMPOOL( CEconItem );
#endif

public:
	typedef GCSDK::CSharedObject BaseClass;

	struct attribute_t
	{
		attrib_definition_index_t	m_unDefinitionIndex;
		union
		{
			float asFloat;
			uint32 asUint32;
		} m_value;
	};

	// Set only the top 16 bits for field ID types! These will be or'd into the index of
	// the field itself and then pulled apart later.
	enum
	{
		kUpdateFieldIDType_FieldID				= 0x00000000,	// this must stay as 0 for legacy code
		kUpdateFieldIDType_FloatAttributeID		= 0x00010000,
		kUpdateFieldIDType_IntAttributeID		= 0x00020000,
	};

	const static int k_nTypeID = k_EEconTypeItem;
	virtual int GetTypeID() const { return k_nTypeID; }

	CEconItem();
	virtual ~CEconItem();

	CEconItem &operator=( const CEconItem& rhs );

	// IEconItemInterface interface.
	const GameItemDefinition_t *GetItemDefinition() const;
private:
	bool FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const;
public:

	virtual void IterateAttributes( class IEconItemAttributeIterator *pIterator ) const;
	
	// Accessors/Settors
	uint64 GetItemID() const { return m_ulID; }
	void SetItemID( uint64 ulID );

	uint64 GetOriginalID() const;
	void SetOriginalID( uint64 ulOriginalID );

	uint32 GetAccountID() const { return m_unAccountID; }
	void SetAccountID( uint32 unAccountID ) { m_unAccountID = unAccountID; }

	uint32 GetDefinitionIndex() const { return m_unDefIndex; }
	void SetDefinitionIndex( uint32 unDefinitionIndex ) { m_unDefIndex = unDefinitionIndex; }

	uint32 GetItemLevel() const { return m_unLevel; }
	void SetItemLevel( uint32 unItemLevel ) { m_unLevel = unItemLevel; }

	int32 GetQuality() const { return m_nQuality; }
	void SetQuality( int32 nQuality ) { m_nQuality = nQuality; }

	uint32 GetInventoryToken() const { return m_unInventory; }
	void SetInventoryToken( uint32 unToken ) { m_unInventory = unToken; }

	int GetQuantity() const;
	void SetQuantity( uint16 unQuantity );

	uint8 GetFlags() const { return m_unFlags; }
	void SetFlags( uint8 unFlags ) { m_unFlags = unFlags; }

	void SetFlag( uint8 unFlag ) { m_unFlags |= unFlag; }
	void ClearFlag( uint8 unFlag ) { m_unFlags &= ~unFlag; }
	bool CheckFlags( uint8 unFlags ) const { return ( m_unFlags & unFlags ) != 0; } 

	eEconItemOrigin GetOrigin() const { return (eEconItemOrigin)m_unOrigin; }
	void SetOrigin( eEconItemOrigin unOrigin ) { m_unOrigin = unOrigin; Assert( m_unOrigin == unOrigin ); }
	bool IsForeign() const { return m_unOrigin == kEconItemOrigin_Foreign; }

	style_index_t GetStyle() const { return m_unStyle; }
	void SetStyle( uint8 unStyle ) { m_unStyle = unStyle; }

	const char *GetCustomName() const;
	void SetCustomName( const char *pName );

	const char *GetCustomDesc() const;
	void SetCustomDesc( const char *pDesc );

	bool IsEquipped() const;
	bool IsEquippedForClass( equipped_class_t unClass ) const;
	equipped_slot_t GetEquippedPositionForClass( equipped_class_t unClass ) const;
	void UpdateEquippedState( equipped_class_t unClass, equipped_slot_t unSlot );

	// This should really only used for the WebAPIs, debugging, etc. Data manipulation during gameplay should use
	// the above functions.
	int GetEquippedInstanceCount() const;
	void GetEquippedInstance( int iIdx, equipped_class_t *out_punClass, equipped_slot_t *out_punSlot ) const;

	virtual bool GetInUse() const;
	void SetInUse( bool bInUse );

	bool IsTradable() const;
	bool IsUsableInCrafting() const;

	const CUtlVector<attribute_t> &CustomAttributes() const;
	void AddCustomAttribute( uint16 usDefinitionIndex, float flValue );
	void AddCustomIntAttribute( uint16 usDefinitionIndex, uint32 unValue );
	void AddOrSetCustomAttribute( uint16 usDefinitionIndex, float flValue );
	void AddOrSetCustomIntAttribute( uint16 usDefinitionIndex, uint32 unValue );
	bool HasAttribute( uint16 usDefinitionIndex, const CEconItemSchema &pschema, float *pflValue = NULL ) const;
	bool HasCustomAttribute( uint16 usDefinitionIndex, float *pflValue = NULL ) const;
	bool HasCustomIntAttribute( uint16 usDefinitionIndex, uint32 *punValue = NULL ) const;
	void RemoveCustomAttribute( uint16 usDefinitionIndex );

	void Compact();

	void SerializeToKV( KeyValues *pKV, const CEconItemSchema &pschema ) const;
	bool BDeserializeFromKV( KeyValues *pKVItem, const CEconItemSchema &pschema, CUtlVector<CUtlString> *pVecErrors = NULL, bool bStrictValidate = true );

#ifdef GC_DLL
	void ExportToAPI( GCSDK::CWebAPIValues *pValues ) const;
	bool BImportFromAPI( GCSDK::CWebAPIValues *pValues );
#endif // GC_DLL


	// these are overridden to handle attributes
#ifdef GC_DLL
	virtual bool BYieldingAddInsertToTransaction( GCSDK::CSQLAccess & sqlAccess );
	virtual bool BYieldingAddWriteToTransaction( GCSDK::CSQLAccess & sqlAccess, const CUtlVector< int > &fields );
	virtual bool BYieldingAddRemoveToTransaction( GCSDK::CSQLAccess & sqlAccess );
	virtual bool BAddCreateToMessage( CUtlBuffer & bufCreate ) const;
	virtual bool BAddFullCreateToMessage( CUtlBuffer & bufCreate ) const;

	void SerializeToSchemaItem( CSchItem &item ) const;
	void DeserializeFromSchemaItem( const CSchItem &item );

	bool BYieldingLoadInteriorItem() const;
	void SetInteriorItem( CEconItem* pInteriorItem );
#endif // GC_DLL
	virtual bool BAddUpdateToMessage( CUtlBuffer & bufUpdate, const CUtlVector< int > &fields ) const;
	virtual bool BAddDestroyToMessage( CUtlBuffer & bufDestroy ) const;
	virtual bool BParseCreateFromMessage( const CUtlBuffer & bufCreate );
	virtual bool BUpdateFromNetwork( const CSharedObject & objUpdate,  const CUtlBuffer & bufUpdate );
	virtual bool BIsKeyLess( const CSharedObject & soRHS ) const ;
	virtual void Copy( const CSharedObject & soRHS );
	virtual void Dump() const;

	bool BYieldingSerializeFromDatabase( uint64 ulItemID );

	void SerializeToProtoBufItem( CSOEconItem &msgItem ) const;
	void DeserializeFromProtoBufItem( const CSOEconItem &msgItem );

	uint64 GetInteriorItemId() const;
	CEconItem* GetInteriorItem();
	const CEconItem* GetInteriorItem() const { return const_cast<CEconItem *>(this)->GetInteriorItem(); }

	const CEconItemCustomData* GetCustomData() const { return m_pCustomData; }

	void OnTraded();

protected:
	// CSharedObject
	// adapted from CSchemaSharedObject
	void GetDirtyColumnSet( const CUtlVector< int > &fields, GCSDK::CColumnSet &cs ) const;

	void EnsureCustomDataExists();

	struct dirty_bits_t
	{
		// other
		uint8 m_bInUse : 1;
	};

	// optional data (custom name, attributes, etc.)
	CEconItemCustomData *m_pCustomData;

	// data that is most commonly changed
	uint64 m_ulID;							// Item ID
	uint32 m_unAccountID;					// Item Owner
	uint32 m_unInventory;					// App managed int representing inventory placement
	item_definition_index_t m_unDefIndex;	// Item definition index
	uint8 m_unLevel;						// Item Level
	uint8 m_nQuality;						// Item quality (rarity)
	uint8 m_unFlags;						// Flags
	uint8 m_unOrigin;						// Origin (eEconItemOrigin)
	style_index_t m_unStyle;				// Style

	dirty_bits_t m_dirtyBits;	// dirty bits
};

//-----------------------------------------------------------------------------
// Purpose: Storage for data that is not commonly changed in CEconItem, primarily
// as a memory savings mechanism.
//-----------------------------------------------------------------------------
class CEconItemCustomData
{
public:
	CEconItemCustomData()
		: m_pInteriorItem( NULL )
		, m_ulOriginalID( 0 )
		, m_unQuantity( 1 )
		, m_vecAttributes( /* grow size: */ 1, /* init size: */ 0 )
		, m_vecEquipped( /* grow size: */ 1, /* init size: */ 0 )
	{}

	~CEconItemCustomData()
	{
		if ( m_pInteriorItem )
		{
			delete m_pInteriorItem;
		}
	}

	CUtlConstString m_sCustomName;
	CUtlConstString m_sCustomDesc;
	CUtlVector< CEconItem::attribute_t > m_vecAttributes;
	CEconItem* m_pInteriorItem;
	uint64 m_ulOriginalID;	// Original Item ID
	uint16 m_unQuantity;	// Consumable stack count (ammo, money, etc)	

	struct EquippedInstance
	{
		equipped_class_t m_unEquippedClass;
		equipped_slot_t m_unEquippedSlot;
	};
	CUtlVector<EquippedInstance> m_vecEquipped;

#ifdef GC_DLL
	DECLARE_CLASS_MEMPOOL( CEconItemCustomData );
#endif
};

#ifdef GC_DLL
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CEconEquipInstance : public GCSDK::CSchemaSharedObject< CSchEquipInstance, k_EEconTypeEquipInstance >
{
public:
	static void AssignItemToSlot( uint32 unSteamID, CEconSharedObjectCache *pSOCache, CEconItem *pItem, equipped_class_t unClass, equipped_slot_t unSlot, CEconUserSession *pOptionalSession = NULL );

	static void TransferEquippedState( uint32 unSteamID, CEconUserSession *pSession, CEconItem *pOldItem, CEconItem *pNewItem );
};
#endif // GC_DLL

void YieldingAddAuditRecord( GCSDK::CSQLAccess *sqlAccess, CEconItem *pItem, uint32 unOwnerID, EItemAction eAction, uint32 unData );
void YieldingAddAuditRecord( GCSDK::CSQLAccess *sqlAccess, uint64 ulItemID, uint32 unOwnerID, EItemAction eAction, uint32 unData );
bool YieldingAddItemToDatabase( CEconItem *pItem, const CSteamID & steamID, EItemAction eAction, uint32 unData );

#endif // ECONITEM_H
