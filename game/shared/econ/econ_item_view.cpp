//====== Copyright � 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "econ_item_view.h"
#include "econ_item_system.h"
#include "econ_item_description.h"
#include "econ_item_inventory.h"

#include "rtime.h"
#include "econ_gcmessages.h"
#include "gamestringpool.h"

// For localization
#include "tier3/tier3.h"
#include "vgui/ilocalize.h"
#include "vstdlib/vstrtools.h"

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "isaverestore.h"
#include "dt_utlvector_send.h"
#include "dt_utlvector_recv.h"
#include <vgui_controls/panel.h>
#endif

#ifdef CLIENT_DLL
#ifndef DEDICATED
#include "vgui/ischeme.h"
#endif
#endif

#if defined(TF_CLIENT_DLL)
#include "tf_duel_summary.h"
#include "econ_contribution.h"
#include "tf_player_info.h"
#include "tf_gcmessages.h"
#include "c_tf_freeaccount.h"
#endif

#include "activitylist.h"

#ifdef CLIENT_DLL
#include "gc_clientsystem.h"
#endif // CLIENT_DLL

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined(CLIENT_DLL) || defined(GAME_DLL)
// Networking tables for attributes
BEGIN_NETWORK_TABLE_NOBASE( CEconItemAttribute, DT_ScriptCreatedAttribute )

	// Note: we are networking the value as an int, even though it's a "float", because really it isn't
	// a float.  It's 32 raw bits.

#ifndef CLIENT_DLL
	SendPropInt( SENDINFO(m_iAttributeDefinitionIndex), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO_NAME(m_flValue, m_iRawValue32), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO_NAME(m_flInitialValue, m_iRawInitialValue32), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO(m_nRefundableCurrency), -1, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO(m_bSetBonus) ),
#else
	RecvPropInt( RECVINFO(m_iAttributeDefinitionIndex) ),
	RecvPropInt( RECVINFO_NAME(m_flValue, m_iRawValue32) ),
	RecvPropFloat( RECVINFO(m_flValue), SPROP_NOSCALE ), // for demo compatibility only
	RecvPropInt( RECVINFO_NAME(m_flInitialValue, m_iRawInitialValue32) ),
	RecvPropInt( RECVINFO(m_nRefundableCurrency) ),
	RecvPropBool( RECVINFO(m_bSetBonus) ),
#endif
END_NETWORK_TABLE()
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemAttribute::CEconItemAttribute( void )
{
 	Init();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemAttribute::Init( void )
{
	m_iAttributeDefinitionIndex = 0;
	m_flValue = 0;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_flInitialValue = 0;
	m_nRefundableCurrency = 0;

	m_bSetBonus = false;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemAttribute & CEconItemAttribute::operator=( const CEconItemAttribute &val )
{
	m_iAttributeDefinitionIndex = val.m_iAttributeDefinitionIndex;
	m_flValue = val.m_flValue;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_flInitialValue = m_flValue;

	m_bSetBonus = val.m_bSetBonus;
#endif
	return *this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemAttribute::CEconItemAttribute( const attrib_definition_index_t iAttributeIndex, float flValue )
{
	Init();

	m_iAttributeDefinitionIndex = iAttributeIndex;
	SetValue( flValue );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_flInitialValue = m_flValue;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemAttribute::CEconItemAttribute( const attrib_definition_index_t iAttributeIndex, uint32 unValue )
{
	Init();

	m_iAttributeDefinitionIndex = iAttributeIndex;
	SetIntValue( unValue );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_flInitialValue = m_flValue;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Calculate a random value
//-----------------------------------------------------------------------------
void CEconItemAttribute::SetToRandomValue( void )
{
	CEconItemAttributeDefinition *pData = GetStaticData();
	if ( !pData )
		return;

	m_flValue = ClampToMsec( pData->GenerateRandomValue() );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_flInitialValue = m_flValue;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemAttribute::SetValue( float flValue )
{
//	Assert( GetStaticData() && GetStaticData()->IsStoredAsFloat() );
	m_flValue = flValue;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CEconItemAttribute::GetValue( void ) const
{
//	Assert( GetStaticData() && GetStaticData()->IsStoredAsFloat() );
	return m_flValue;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemAttribute::SetIntValue( uint32 unValue )
{
	// @note we don't check the storage type here, because this is how it is set from the data file
	m_flValue = *(float*)&unValue;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
uint32 CEconItemAttribute::GetIntValue( void ) const
{
//	Assert( GetStaticData() && GetStaticData()->IsStoredAsInteger() );
	return *(uint32*)&m_flValue;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition *CEconItemAttribute::GetStaticData( void ) const
{ 
	return GetItemSchema()->GetAttributeDefinition( m_iAttributeDefinitionIndex ); 
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
BEGIN_NETWORK_TABLE_NOBASE( CAttributeList, DT_AttributeList )
#if !defined( CLIENT_DLL )
SendPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_ITEM, DT_ScriptCreatedAttribute ),
#else
RecvPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_ITEM, DT_ScriptCreatedAttribute ),
#endif // CLIENT_DLL
END_NETWORK_TABLE()

BEGIN_DATADESC_NO_BASE( CAttributeList )
END_DATADESC()
#endif

//===========================================================================================================================
// SCRIPT CREATED ITEMS
//===========================================================================================================================
#if defined(CLIENT_DLL) || defined(GAME_DLL)
BEGIN_NETWORK_TABLE_NOBASE( CEconItemView, DT_ScriptCreatedItem )
#if !defined( CLIENT_DLL )
	SendPropInt( SENDINFO( m_iItemDefinitionIndex ), 20, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iEntityLevel ), 8 ),
	//SendPropInt( SENDINFO( m_iItemID ), 64, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iItemIDHigh ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iItemIDLow ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iAccountID ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iEntityQuality ), 5 ),
	SendPropBool( SENDINFO( m_bInitialized ) ),
	SendPropDataTable(SENDINFO_DT(m_AttributeList), &REFERENCE_SEND_TABLE(DT_AttributeList)),
#else
	RecvPropInt( RECVINFO( m_iItemDefinitionIndex ) ),
	RecvPropInt( RECVINFO( m_iEntityLevel ) ),
	//RecvPropInt( RECVINFO( m_iItemID ) ),
	RecvPropInt( RECVINFO( m_iItemIDHigh ) ),
	RecvPropInt( RECVINFO( m_iItemIDLow ) ),
	RecvPropInt( RECVINFO( m_iAccountID ) ),
	RecvPropInt( RECVINFO( m_iEntityQuality ) ),
	RecvPropBool( RECVINFO( m_bInitialized ) ),
	RecvPropDataTable(RECVINFO_DT(m_AttributeList), 0, &REFERENCE_RECV_TABLE(DT_AttributeList)),
#endif // CLIENT_DLL
END_NETWORK_TABLE()

BEGIN_DATADESC_NO_BASE( CEconItemView )
	DEFINE_FIELD( m_iItemDefinitionIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_iEntityQuality, FIELD_INTEGER ),
	DEFINE_FIELD( m_iEntityLevel, FIELD_INTEGER ),
	DEFINE_FIELD( m_iItemID, FIELD_INTEGER ),
	//	DEFINE_FIELD( m_wszItemName, FIELD_STRING ),		Regenerated post-save
	//	DEFINE_FIELD( m_szItemName, FIELD_STRING ),		Regenerated post-save
	//	DEFINE_FIELD( m_szAttributeDescription, FIELD_STRING ),		Regenerated post-save
	//  m_AttributeLineColors	// Regenerated post-save
	//  m_Attributes			// Custom handling in Save()/Restore()
	DEFINE_FIELD( m_bInitialized, FIELD_BOOLEAN ),
	DEFINE_EMBEDDED( m_AttributeList ),
END_DATADESC()
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView::CEconItemView( void )
{
	m_iItemDefinitionIndex = 0;
	m_iEntityQuality = (int)AE_UNDEFINED;
	m_iEntityLevel = 0;
	SetItemID(0);
	m_iInventoryPosition = 0;
	m_bInitialized = false;
	m_iAccountID = 0;
	m_pNonSOEconItem = NULL;
#if defined( CLIENT_DLL )
	m_bIsTradeItem = false;
	m_iEntityQuantity = 1;
	m_unClientFlags = 0;
	m_unOverrideStyle = INVALID_STYLE_INDEX;
#endif
#if BUILD_ITEM_NAME_AND_DESC
	m_pDescription = NULL;
	m_pszGrayedOutReason = NULL;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView::~CEconItemView( void )
{
	DestroyAllAttributes();

#if BUILD_ITEM_NAME_AND_DESC
	delete m_pDescription;
	free( m_pszGrayedOutReason );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView::CEconItemView( const CEconItemView &src )
{
#if BUILD_ITEM_NAME_AND_DESC
	m_pDescription = NULL;
	m_pszGrayedOutReason = NULL;
#endif

	*this = src;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::Init( int iDefIndex, int iQuality, int iLevel, bool bGenerateAttributes, uint32 iAccountID )
{
	m_AttributeList.Init();

	m_iItemDefinitionIndex = iDefIndex;
	CEconItemDefinition *pData = GetStaticData();
	if ( !pData )
	{
		// We've got an item that we don't have static data for.
		return;
	}

	SetItemID(0);
	m_bInitialized = true;
	m_iAccountID = iAccountID;

	if ( iQuality == AE_USE_SCRIPT_VALUE )
	{
		m_iEntityQuality = pData->GetQuality();

		// Kyle says: this is a horrible hack because AE_UNDEFINED will get stuffed into a uint8 when
		// loaded into the item definition, but then read back out into a regular int here.
		if ( m_iEntityQuality == (uint8)AE_UNDEFINED )
		{
			m_iEntityQuality = (int)AE_NORMAL;
		}
	}
	else if ( iQuality == k_unItemQuality_Any )
	{
		m_iEntityQuality = (int)AE_RARITY1;
	}
	else
	{
		m_iEntityQuality = iQuality;
	}

	if ( iLevel == AE_USE_SCRIPT_VALUE )
	{
		m_iEntityLevel = pData->RollItemLevel();
	}
	else
	{
		m_iEntityLevel = iLevel;
	}

	if ( bGenerateAttributes )
	{
		GenerateAttributes();
	}

	// We made changes to quality, level, etc. so mark the description as dirty.
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView& CEconItemView::operator=( const CEconItemView& src )
{
	m_iItemDefinitionIndex = src.m_iItemDefinitionIndex;
	m_iEntityQuality = src.m_iEntityQuality;
	m_iEntityLevel = src.m_iEntityLevel;
	SetItemID( src.GetItemID() );
	m_iInventoryPosition = src.m_iInventoryPosition;
	m_bInitialized = src.m_bInitialized;
	m_iAccountID = src.m_iAccountID;
	m_pNonSOEconItem = src.m_pNonSOEconItem;
#if defined( CLIENT_DLL )
	m_bIsTradeItem = src.m_bIsTradeItem;
	m_iEntityQuantity = src.m_iEntityQuantity;
	m_unClientFlags = src.m_unClientFlags;
	m_unOverrideStyle = src.m_unOverrideStyle;
#endif

	DestroyAllAttributes();

	m_AttributeList = src.m_AttributeList;

	// TODO: Copying the description pointer and refcounting it would work also.
	MarkDescriptionDirty();
	return *this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconItemView::operator==( const CEconItemView &other ) const
{
	if ( IsValid() != other.IsValid() )
		return false;
	if ( (GetItemID() > 0 || other.GetItemID() > 0) && GetItemID() != other.GetItemID() )
		return false;
	if ( GetItemIndex() != other.GetItemIndex() )
		return false;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
GameItemDefinition_t *CEconItemView::GetStaticData( void ) const
{ 
	CEconItemDefinition	 *pRet		= GetItemSchema()->GetItemDefinition( m_iItemDefinitionIndex );
	GameItemDefinition_t *pTypedRet = dynamic_cast<GameItemDefinition_t *>( pRet );

	AssertMsg( pRet == pTypedRet, "Item definition of inappropriate type." );

	return pTypedRet;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconItemView::FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const
{
	if ( !pAttrDef )
		return false;

	const CEconItemAttribute* pAttr = GetAttributeByClass( pAttrDef->GetAttributeClass() );
	if ( !pAttr )
	{
		// Try our static attributes.
		int static_value = GetStaticAttribValue( pAttrDef->GetAttributeClass() );
		if ( static_value > 0 && out_pValue )
		{
			if( out_pValue )
			{
				*out_pValue = static_value;
			}
			return true;
		}

		return false;
	}

	if ( out_pValue )
	{
		*out_pValue = pAttr->GetValue();
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int32 CEconItemView::GetQuality() const
{
	return GetSOCData()
		 ? GetSOCData()->GetQuality()
#ifdef TF_CLIENT_DLL
		 : GetFlags() & kEconItemFlagClient_StoreItem
		 ? AE_UNIQUE
#endif
		 : AE_NORMAL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
style_index_t CEconItemView::GetStyle() const
{
	return GetItemStyle();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
uint8 CEconItemView::GetFlags() const
{
	uint8 unSOCFlags = GetSOCData() ? GetSOCData()->GetFlags() : 0;

#if !defined( GAME_DLL )
	return unSOCFlags | m_unClientFlags;
#else // defined( GAME_DLL )
	return unSOCFlags;
#endif // !defined( GAME_DLL )
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
eEconItemOrigin CEconItemView::GetOrigin() const
{
	return GetSOCData() ? GetSOCData()->GetOrigin() : kEconItemOrigin_Invalid;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconItemView::GetQuantity() const
{
	return GetItemQuantity();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CEconItemView::GetCustomName() const
{
	return GetSOCData() ? GetSOCData()->GetCustomName() : NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CEconItemView::GetCustomDesc() const
{
	return GetSOCData() ? GetSOCData()->GetCustomDesc() : NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::IterateAttributes( class IEconItemAttributeIterator *pIterator ) const
{
	Assert( pIterator );

	// custom attributes?
	for ( int i = 0; i < GetNumAttributes(); i++ )
	{
		const CEconItemAttribute *pAttrInst = GetAttribute(i);
		Assert( pAttrInst );

		const CEconItemAttributeDefinition *pAttrDef = pAttrInst->GetStaticData();
		if ( pAttrDef && pIterator->PassesFilter( pAttrDef ) )
		{
			uint32 unValue = pAttrInst->GetIntValue();
			pIterator->Callback( pAttrDef, *(attrib_value_t *)&unValue );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Generate attributes on this item
//-----------------------------------------------------------------------------
void CEconItemView::GenerateAttributes( void )
{
	m_AttributeList.Init();

	if ( !GetStaticData() )
		return;

	KeyValues *pKVData = GetStaticData()->GetRawDefinition();
	if ( !pKVData )
		return;

	// Generate any specific attributes specified in the keyvalues data (for uniques, etc)
	KeyValues *pKVAttribKey = pKVData->FindKey( "attributes" );
	if ( pKVAttribKey )
	{
		KeyValues *pKVKey = pKVAttribKey->GetFirstSubKey();
		while ( pKVKey )
		{
			// Don't generate attributes that force the GC to generate them, because the backend will have already done that
			if ( pKVKey->GetInt( "force_gc_to_generate", 0 ) == 0 )
			{
				// Create the attribute & add it to the item
				CEconItemAttribute *pAttribute = ItemSystem()->GenerateAttribute( pKVKey );
				
				if ( pAttribute )
				{
					AddAttribute( pAttribute );
					delete pAttribute;
				}
			}

			pKVKey = pKVKey->GetNextKey();
		}
	}

	// We don't generate random attributes, because the item server's done that on the backend.
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::EnsureDescriptionIsBuilt() const
{
#if BUILD_ITEM_NAME_AND_DESC
	if ( m_pDescription )
	{
		return;
	}

	//Msg( "****Building description %p %i %i %s\n", this, this->GetAccountID(), this->GetItemDefinition()->GetDefinitionIndex(), this->GetItemDefinition()->GetDefinitionName() );
	m_pDescription = new CEconItemDescription;

	IEconItemDescription::YieldingFillOutEconItemDescription( m_pDescription, GLocalizationProvider(), this );

	// We use the empty string to mean "grey out but don't specify a user-facing reason".
	if ( m_pszGrayedOutReason && m_pszGrayedOutReason[0] )
	{
		m_pDescription->AddEmptyDescLine();
		m_pDescription->LocalizedAddDescLine( GLocalizationProvider(), m_pszGrayedOutReason, ATTRIB_COL_NEGATIVE, kDescLineFlag_Misc );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::MarkDescriptionDirty()
{
#if BUILD_ITEM_NAME_AND_DESC
	if ( m_pDescription )
	{
		delete m_pDescription;
		m_pDescription = NULL;
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::SetGrayedOutReason( const char *pszGrayedOutReason )
{
#if BUILD_ITEM_NAME_AND_DESC
	if ( m_pszGrayedOutReason )
	{
		free( m_pszGrayedOutReason );
		m_pszGrayedOutReason = NULL;
	}

	if ( pszGrayedOutReason )
	{
		m_pszGrayedOutReason = strdup(pszGrayedOutReason);
	}

	MarkDescriptionDirty();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconItemView::GetItemQuantity() const
{
	CEconItem *pSOCData = GetSOCData();
	if ( pSOCData )
	{
		return pSOCData->GetQuantity();
	}
#ifdef CLIENT_DLL
	return m_iEntityQuantity;
#else
	return 1;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
style_index_t CEconItemView::GetItemStyle() const
{
#ifdef CLIENT_DLL
	// Are we overriding the backing store style?
	if ( m_unOverrideStyle != INVALID_STYLE_INDEX )
		return m_unOverrideStyle;
#endif // CLIENT_DLL

	CEconItem *pSOCData = GetSOCData();
	if ( pSOCData )
		return pSOCData->GetStyle();

	return INVALID_STYLE_INDEX;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::SetClientItemFlags( uint8 unFlags )
{
	// Generally speaking, we have two uses for client flags:
	//
	//		- we don't have a backing store (a real CEconItem) but want to pretend we do
	//		  for purposes of generating tooltips, graying out icons, etc.
	//
	//		- we may or may not have a backing store but want to shove client-specific
	//		  information into the structure -- things like "this is the item being
	//		  actively previewed", etc.
	//
	// If neither of these two cases is true, then we're going to get unexpected
	// behavior where the GC and the client disagree about the item flags and then
	// Terrible Things happen. We assert to make sure we're in one of the above cases.
	Assert( !GetSOCData() || (unFlags & kEconItemFlags_CheckFlags_AllGCFlags) == 0 );

	m_unClientFlags = unFlags;
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::SetItemStyleOverride( style_index_t unNewStyleOverride )
{
	// We should only ever override the style on items that don't have a real
	// backing store or we'll start getting disagreements about what the client
	// wants to happen and what's being stored on the GC. Unfortunately we can't
	// assert on this because we do it sometimes when previewing items.
	//Assert( !GetSOCData() );

	m_unOverrideStyle = unNewStyleOverride;
	MarkDescriptionDirty();
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItem *CEconItemView::GetSOCData( void ) const
{
	if ( m_pNonSOEconItem )
		return m_pNonSOEconItem;

#ifdef CLIENT_DLL
	// We need to find the inventory that contains this item. If we're not connected 
	// to a server, and the owner is the same as the local player, use the local inventory.
	// We need to do this for trading, since we are subscribed to the other person's cache.
	if ( !engine->IsInGame() && InventoryManager()->GetLocalInventory()->GetOwner().GetAccountID() == m_iAccountID )
		return InventoryManager()->GetLocalInventory()->GetSOCDataForItem( GetItemID() );
#endif // CLIENT_DLL

	// We're in-game. Find the inventory with our account ID.
	CPlayerInventory *pInventory = InventoryManager()->GetInventoryForAccount( m_iAccountID );
	if ( pInventory )
		return pInventory->GetSOCDataForItem( GetItemID() );

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Return the model to use for model panels containing this item
//-----------------------------------------------------------------------------
const char *CEconItemView::GetInventoryModel( void )
{
	if ( !GetStaticData() )
		return NULL;
	return GetStaticData()->GetInventoryModel();
}

//-----------------------------------------------------------------------------
// Purpose: Return the image to use for model panels containing this item
//-----------------------------------------------------------------------------
const char *CEconItemView::GetInventoryImage( void )
{
	if ( !GetStaticData() )
		return NULL;
	return GetStaticData()->GetInventoryImage();
}

//-----------------------------------------------------------------------------
// Purpose: Return the drawing data for the image to use for model panels containing this item
//-----------------------------------------------------------------------------
bool CEconItemView::GetInventoryImageData( int *iPosition, int *iSize )
{
	if ( !GetStaticData() )
		return false;
	for ( int i = 0; i < 2; i++ )
	{
		iPosition[i] = GetStaticData()->GetInventoryImagePosition(i);
		iSize[i] = GetStaticData()->GetInventoryImageSize(i);
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Return the image to use for model panels containing this item
//-----------------------------------------------------------------------------
const char *CEconItemView::GetInventoryOverlayImage( int idx )
{
	if ( !GetStaticData() )
		return NULL;
	return GetStaticData()->GetInventoryOverlayImage( idx );
}

int	CEconItemView::GetInventoryOverlayImageCount( void )
{
	if ( !GetStaticData() )
		return 0;
	return GetStaticData()->GetInventoryOverlayImageCount();
}

//-----------------------------------------------------------------------------
// Purpose: Return the model to use when displaying this model on the player character model, if any
//-----------------------------------------------------------------------------
const char *CEconItemView::GetPlayerDisplayModel( int iClass ) const
{
	const CEconItemDefinition *pBaseDef = GetStaticData();
	if ( !pBaseDef )
		return NULL;

	// If we have styles, give the style system a chance to change the mesh used for this
	// player class.
	if ( pBaseDef->GetNumStyles() )
	{
		const CEconStyleInfo *pStyle = pBaseDef->GetStyleInfo( GetItemStyle() );

		// It's possible to get back a NULL pStyle if GetItemStyle() returns INVALID_STYLE_INDEX.
		if ( pStyle )
		{
#if defined( TF_DLL ) || defined( TF_CLIENT_DLL )
			// TF styles support per-class models.
			const CTFStyleInfo *pTFStyle = assert_cast<const CTFStyleInfo *>( pStyle );
			if ( pTFStyle->GetPlayerDisplayModel( iClass ) )
				return pTFStyle->GetPlayerDisplayModel( iClass );
#endif // defined( TF_DLL ) || defined( TF_CLIENT_DLL )

			if ( pStyle->GetBasePlayerDisplayModel() )
				return pStyle->GetBasePlayerDisplayModel();
		}
	}

#if defined( TF_DLL ) || defined( TF_CLIENT_DLL ) || defined( PORTAL2 )
	// If we don't have a style, we still a couple potential overrides.
	if ( iClass >= 0 && iClass < LOADOUT_COUNT )
	{
		// We don't support overriding meshes in the visuals section, but we might still be overriding 
		// the model for each class at the schema level.
#if defined(TF_DLL) || defined(TF_CLIENT_DLL)
	const CTFItemDefinition *pDef = dynamic_cast< const CTFItemDefinition *>( pBaseDef );
#elif  defined(PORTAL2)
	const CPortal2ItemDefinition *pDef = dynamic_cast< const CPortal2ItemDefinition *>( pBaseDef );
#endif
		if ( pDef )	
		{
			const char *pszModel = pDef->GetPlayerDisplayModel( iClass );
			if ( pszModel && pszModel[0] )
				return pszModel;
		}
	}
#endif // defined(TF_DLL) || defined(TF_CLIENT_DLL) || defined(PORTAL2)

	return pBaseDef->GetBasePlayerDisplayModel();
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconItemView::GetSkin( int iTeam ) const
{
#ifndef CSTRIKE_DLL
	// Immediately abort if we're out of range.
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS )
		return 0;

	// Do we have a style set?
	if ( GetStaticData()->GetNumStyles() )
		return GetStaticData()->GetStyleSkin( GetItemStyle(), iTeam );
		
	iTeam = GetStaticData()->GetBestVisualTeamData( iTeam );
	if ( iTeam < 0 || iTeam >= TEAM_VISUAL_SECTIONS )
		return -1;

	// Do we have per-team skins set?
	const perteamvisuals_t *pVisData = GetStaticData()->GetPerTeamVisual( iTeam );
	if ( pVisData )
		return pVisData->iSkin;
#endif

	// Fallback case.
	return -1;
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CEconItemView::GetWorldDisplayModel()
{
	CEconItemDefinition *pData = GetStaticData();
	if ( !pData )
		return NULL;

	return pData->GetWorldDisplayModel();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CEconItemView::GetExtraWearableModel()
{
	CEconItemDefinition *pData = GetStaticData();
	if ( !pData )
		return NULL;

	return pData->GetExtraWearableModel();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconItemView::GetQualityParticleType() const
{
	static CSchemaParticleHandle pSparkleSystem( "community_sparkle" );
	
	CEconItem* pItem = GetSOCData();
	if ( !pItem )
		return 0;

	if( GetSOCData()->GetQuality() == AE_SELFMADE || GetSOCData()->GetQuality() == AE_COMMUNITY )
		return pSparkleSystem ? pSparkleSystem->nSystemID : 0;
	else
		return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Return the animation set that this item wants the player to use (ie., melee, item1, pda)
//-----------------------------------------------------------------------------
int CEconItemView::GetAnimationSlot( void )
{
	if ( !GetStaticData() )
		return -1;

#if defined( CSTRIKE_DLL ) || defined( DOTA_DLL )
	return -1;
#else
	return GetStaticData()->GetAnimSlot();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Return an int that indicates whether the item should be dropped from a dead owner.
//-----------------------------------------------------------------------------
int CEconItemView::GetDropType( void )
{
	if ( !GetStaticData() )
		return 0;
	return GetStaticData()->GetDropType();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::DestroyAllAttributes( void )
{
	m_AttributeList.DestroyAllAttributes();
	NetworkStateChanged();
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemView::AddAttribute( CEconItemAttribute *pAttribute )
{
#ifdef CLIENT_DLL
	CEconItemAttributeDefinition *pData = pAttribute->GetStaticData();
	if ( pData && pData->GetDescriptionFormat() == ATTDESCFORM_VALUE_IS_ACCOUNT_ID )
	{
		InventoryManager()->PersonaName_Precache( pAttribute->GetIntValue() );
	}
#endif
	m_AttributeList.AddAttribute( pAttribute );
	NetworkStateChanged();
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: Remove an attribute by name
//-----------------------------------------------------------------------------
void CEconItemView::SetOrAddAttributeValueByName( const char *pszAttribDefName, float flValue )
{
	m_AttributeList.SetOrAddAttributeValueByName( pszAttribDefName, flValue );
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: Remove an attribute by name
//-----------------------------------------------------------------------------
void CEconItemView::RemoveAttribute( const char *pszAttribDefName )
{
	m_AttributeList.RemoveAttribute( pszAttribDefName );
	MarkDescriptionDirty();
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute matching the specified class, carried by this entity, if it exists.
//-----------------------------------------------------------------------------
CEconItemAttribute *CEconItemView::GetAttributeByClass( const char *szAttribClass )
{
	return m_AttributeList.GetAttributeByClass( szAttribClass );
}
const CEconItemAttribute *CEconItemView::GetAttributeByClass( const char *szAttribClass ) const
{
	return m_AttributeList.GetAttributeByClass( szAttribClass );
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute that matches the attribute def index, if it exists
//-----------------------------------------------------------------------------
CEconItemAttribute *CEconItemView::GetAttributeByDefIndex( int iAttributeDefIndex )
{
	return m_AttributeList.GetAttributeByID( iAttributeDefIndex );
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute that matches the def name, if it exists
//-----------------------------------------------------------------------------
CEconItemAttribute *CEconItemView::GetAttributeByName( const char *pszAttribDefName )
{
	return m_AttributeList.GetAttributeByName( pszAttribDefName );
}

extern const char *g_EffectTypes[NUM_EFFECT_TYPES];

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
const wchar_t *CEconItemView::GetItemName() const
{
	static const wchar_t *pwzDefaultName = L"";

	const CEconItemDescription *pDescription = GetDescription();
	if ( !pDescription )
		return pwzDefaultName;

	const econ_item_description_line_t *pNameDescLine = pDescription->GetFirstLineWithMetaType( kDescLineFlag_Name );
	if ( !pNameDescLine )
		return pwzDefaultName;

	return pNameDescLine->sText.Get();
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Get RGB modifying attribute value
//-----------------------------------------------------------------------------
int CEconItemView::GetModifiedRGBValue( bool bAltColor )
{
	enum
	{
		kPaintConstant_Default = 0,
		kPaintConstant_OldTeamColor = 1,
	};

	static CSchemaAttributeDefHandle pAttr_Paint( "set item tint rgb" );
	static CSchemaAttributeDefHandle pAttr_Paint2( "set item tint rgb 2" );

	// If we have no base paint color we don't do anything special.
	float fRGB;
	if ( !FindAttribute( pAttr_Paint, &fRGB ) )
		return kPaintConstant_Default;

	// See if we also have a secondary paint color.
	uint32 unRGB = (uint32)fRGB,
		   unRGBAlt;
	float fRGBAlt;

	// Backwards compatibility for old team colored items.
	if ( unRGB == kPaintConstant_OldTeamColor )
	{
		unRGB = RGB_INT_RED;
		unRGBAlt = RGB_INT_BLUE;
	}
	else if ( FindAttribute( pAttr_Paint2, &fRGBAlt ) )
	{
		unRGBAlt = (uint32)fRGBAlt;
	}
	else
	{
		// By default our secondary color will match our primary if we can't find a replacement.
		unRGBAlt = unRGB;
	}

	return bAltColor ? unRGBAlt : unRGB;
}

//-----------------------------------------------------------------------------
// Purpose: Access static attribs.
//-----------------------------------------------------------------------------
int	CEconItemView::GetStaticAttribValue( const char* pAttribName ) const
{
	string_t iszAttribHook = AllocPooledString( pAttribName );

	if ( GetStaticData() )
	{
		const CUtlVector<static_attrib_t> &vecStaticAttribs = GetStaticData()->GetStaticAttributes();
		FOR_EACH_VEC( vecStaticAttribs, i )
		{
			const static_attrib_t &attrib = vecStaticAttribs[i];
			if ( attrib.bForceGCToGenerate )
				continue;
			CEconItemAttributeDefinition *pAttributeDef = GetItemSchema()->GetAttributeDefinition( attrib.iDefIndex );
			if ( pAttributeDef->GetCachedClass() == iszAttribHook )
				return (int)attrib.flValue;
		}
	}

	return 0;
}

bool CEconItemView::CanCollect( CEconItemView &subject )
{
	if ( GetStaticData()->GetItemSetIndex() < 0 )
		return false;

	CEconItemSchema *pSchema = GetItemSchema();
	if ( !pSchema )
		return false;

	const CEconItemSetDefinition *pItemSet = pSchema->GetItemSetByIndex( GetStaticData()->GetItemSetIndex() );
	if ( !pItemSet )
		return false;

	if ( !pItemSet->m_bIsCollection )
		return false;

	// Check and see if subject is in our item set.
	for ( int i=0; i<pItemSet->m_iItemDefs.Count(); i++ )
	{
		unsigned int iIndex = pItemSet->m_iItemDefs[i];

		const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( iIndex );
		if ( !pItemDef )
			continue;

		if ( subject.GetStaticData()->GetDefinitionIndex() != pItemDef->GetDefinitionIndex() )
			continue;

		// Check and see if this item is already collected.
		CEconItem* pItem = GetSOCData();
		if ( !pItem )
			continue;

		CEconItemAttributeDefinition* pCollectionAttrib = GetItemSchema()->GetAttributeDefinitionByName( "collection bits" );
		if ( !pCollectionAttrib )
			continue;

		float flValue = 0;
		pItem->HasCustomAttribute( pCollectionAttrib->GetDefinitionIndex(), &flValue );
		uint32 iCollectionBits = *(int *) &flValue;

		if ( iCollectionBits & (1 << i) )
		{
			return false;
		}
		else
		{
			return true;
		}
	}

	return false;
}

uint64 CEconItemView::GetCustomUserTextureID()
{
	static CSchemaAttributeDefHandle pAttr_CustomTextureLo( "custom texture lo" );
	static CSchemaAttributeDefHandle pAttr_CustomTextureHi( "custom texture hi" );

	uint32 unLowVal, unHighVal;
	const bool bHasLowVal = FindAttribute( pAttr_CustomTextureLo, &unLowVal ),
			   bHasHighVal = FindAttribute( pAttr_CustomTextureHi, &unHighVal );

	// We should have both, or neither.  We should never have just one
	Assert( bHasLowVal == bHasHighVal );

	if ( bHasLowVal && bHasHighVal )
	{
		return ((uint64)unHighVal << 32) | (uint64)unLowVal;
	}

	// No attribute set
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CAttributeList::CAttributeList()
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_pManager = NULL;
#endif
	m_Attributes.Purge();
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::SetManager( CAttributeManager *pManager )
{
	m_pManager = pManager;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::Init()
{
	m_Attributes.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::DestroyAllAttributes( void )
{
	if ( m_Attributes.Count() )
	{
		m_Attributes.Purge();
		UpdateManagerCache();
		NetworkStateChanged();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::AddAttribute( CEconItemAttribute *pAttribute )
{
	Assert( pAttribute );

	// Only add attributes to the attribute list if they have a definition we can
	// pull data from.
	if ( !pAttribute->GetStaticData() )
		return;

	int iIdx = -1;

	// sort attributes by index
	for ( int i = 0; i < m_Attributes.Count(); i++ )
	{
		// Sort by type first (neutral -> positive -> negative)
		bool bBefore = false;
		if ( pAttribute->GetStaticData()->GetEffectType() < m_Attributes[i].GetStaticData()->GetEffectType() ) 
		{
			bBefore = true;
		}
		else if ( pAttribute->GetStaticData()->GetEffectType() == m_Attributes[i].GetStaticData()->GetEffectType() )
		{
			// If we have scores, sort by score
			if ( pAttribute->GetStaticData()->GetScore() )
			{
				bBefore = ( m_Attributes[i].GetStaticData()->GetScore() < pAttribute->GetStaticData()->GetScore() );
			}
			else
			{
				// Fall back to attrib index
				bBefore = ( m_Attributes[i].GetAttribIndex() > pAttribute->GetAttribIndex() );
			}
		}

		if ( bBefore )
		{
			iIdx = m_Attributes.InsertBefore( i );
			break;
		}
	}

	if ( iIdx == -1 )
	{
		iIdx = m_Attributes.AddToTail();
	}

	m_Attributes[iIdx] = *pAttribute;
	NetworkStateChanged();

	UpdateManagerCache();
}

//-----------------------------------------------------------------------------
// Purpose: Remove an attribute by name
//-----------------------------------------------------------------------------
void CAttributeList::SetOrAddAttributeValueByName( const char *pszAttribDefName, float flValue )
{
	// This should already be in the string table
	CEconItemAttributeDefinition *pDef = GetItemSchema()->GetAttributeDefinitionByName( pszAttribDefName );
	if ( !pDef )
		return;

	int iAttributes = GetNumAttributes();
	for ( int i = 0; i < iAttributes; i++ )
	{
		CEconItemAttribute *pAttribute = GetAttribute(i);

#if defined(CLIENT_DLL) || defined(GAME_DLL)
		// Never combine into set bonus attributes, they're recreated regularly
		if ( pAttribute->m_bSetBonus )
			continue;
#endif

		if ( (int32)pAttribute->GetAttribIndex() == pDef->GetDefinitionIndex() )
		{
			pAttribute->SetValue( flValue );
			return;
		}
	}

	// Didn't find it. Add a new one.
	CEconItemAttribute attribute( pDef->GetDefinitionIndex(), flValue );
	AddAttribute( &attribute );
}

//-----------------------------------------------------------------------------
// Purpose: Remove an attribute by name
//-----------------------------------------------------------------------------
void CAttributeList::RemoveAttribute( const char *pszAttribDefName )
{
	int iAttributes = m_Attributes.Count();
	for ( int i = 0; i < iAttributes; i++ )
	{
		if ( !V_stricmp( m_Attributes[i].GetStaticData()->GetDefinitionName(), pszAttribDefName ) )
		{
			m_Attributes.Remove( i );
			UpdateManagerCache();
			return;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Remove an attribute by index
//-----------------------------------------------------------------------------
void CAttributeList::RemoveAttributeByIndex( int iIndex )
{
	if ( iIndex < 0 || iIndex >= GetNumAttributes() )
		return;

	m_Attributes.Remove( iIndex );
	UpdateManagerCache();
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute matching the specified class, carried by this entity, if it exists.
//-----------------------------------------------------------------------------
template < typename tAttributeList, typename tAttribute >
tAttribute *GetAttributeByClass_Helper( tAttributeList *pAttrList, const char *szAttribClass )
{
	int iAttributes = pAttrList->GetNumAttributes();
	for ( int i = 0; i < iAttributes; i++ )
	{
		tAttribute *pAttr = pAttrList->GetAttribute( i );
		Assert( pAttr && pAttr->GetStaticData() );
		if ( pAttr && pAttr->GetStaticData() && !V_strcmp( pAttr->GetStaticData()->GetAttributeClass(), szAttribClass ) )
			return pAttr;
	}

	return NULL;
}

CEconItemAttribute *CAttributeList::GetAttributeByClass( const char *szAttribClass )
{
	return GetAttributeByClass_Helper<CAttributeList, CEconItemAttribute>( this, szAttribClass );
}

const CEconItemAttribute *CAttributeList::GetAttributeByClass( const char *szAttribClass ) const
{
	return GetAttributeByClass_Helper<const CAttributeList, const CEconItemAttribute>( this, szAttribClass );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEconItemAttribute *CAttributeList::GetAttributeByID( int iAttributeID )
{
	int iAttributes = m_Attributes.Count();
	for ( int i = 0; i < iAttributes; i++ )
	{
		if ( m_Attributes[i].GetStaticData()->GetDefinitionIndex() == iAttributeID )
			return &m_Attributes[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEconItemAttribute *CAttributeList::GetAttributeByName( const char *pszAttribDefName )
{
	CEconItemAttributeDefinition *pDef = GetItemSchema()->GetAttributeDefinitionByName( pszAttribDefName );
	if ( !pDef )
		return NULL;

	int iAttributes = m_Attributes.Count();
	for ( int i = 0; i < iAttributes; i++ )
	{
		if ( m_Attributes[i].GetStaticData()->GetDefinitionIndex() == pDef->GetDefinitionIndex() )
			return &m_Attributes[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CAttributeList&	CAttributeList::operator=( const CAttributeList& src )
{
	m_Attributes = src.m_Attributes;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	// HACK: We deliberately don't copy managers, because attributelists are contained inside 
	// CEconItemViews, which we duplicate inside CItemModelPanels all the time. If the manager
	// is copied, copies will mess with the attribute caches of the copied item.
	// Our manager will be setup properly by the CAttributeManager itself if we have an associated entity.
	m_pManager = NULL;
#endif

	return *this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::SetValue( CEconItemAttribute *pAttrib, float flValue )
{
#ifdef DEBUG
	FOR_EACH_VEC( m_Attributes, i )
	{
		if ( &m_Attributes[i] == pAttrib )
		{
			pAttrib->SetValue( flValue );
			return;
		}
	}
	// Someone's not being honest, and setting an attribute's value via a CAttributeList that doesn't contain it.
	Assert( 0 );
#else
	pAttrib->SetValue( flValue );
	UpdateManagerCache();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::SetIntValue( CEconItemAttribute *pAttrib, uint32 unValue )
{
#ifdef DEBUG
	FOR_EACH_VEC( m_Attributes, i )
	{
		if ( &m_Attributes[i] == pAttrib )
		{
			pAttrib->SetIntValue( unValue );
			return;
		}
	}
	// Someone's not being honest, and setting an attribute's value via a CAttributeList that doesn't contain it.
	Assert( 0 );
#else
	pAttrib->SetIntValue( unValue );
	UpdateManagerCache();
#endif

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAttributeList::UpdateManagerCache( void ) 
{ 
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	if ( m_pManager ) 
	{
		m_pManager->ClearCache();
	}
#endif
}
