//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef ECON_ITEM_CONSTANTS_H
#define ECON_ITEM_CONSTANTS_H
#ifdef _WIN32
#pragma once
#endif

#include "game_item_schema.h"
#include "econ_item_constants.h"
#include "localization_provider.h"
#include "econ_item_interface.h"

#if defined(CLIENT_DLL)
#include "iclientrenderable.h"
#endif

#if defined(TF_DLL)
#include "tf_item_schema.h"
#endif

#if !defined(CLIENT_DLL) && !defined(GAME_DLL)
#define CNetworkVar( vartype, varname )			vartype varname;
#endif

#if defined(CLIENT_DLL) 
#define CEconItemView C_EconItemView
#endif

#define RGB_INT_RED  12073019
#define RGB_INT_BLUE 5801378

class CEconItemAttribute;
class CAttributeManager;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CAttributeList
{
	friend class CEconItemView;
	friend class CTFPlayer;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS_NOBASE( CAttributeList );
public:
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_DATADESC();
#endif

public:

	CAttributeList();
	CAttributeList&	operator=( const CAttributeList &src );

	void					Init();

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	void					SetManager( CAttributeManager *pManager );
#endif

	// Remove all attributes on this item
	void					DestroyAllAttributes( void );

	// Prevent clients from modifying attributes directly from this list. They should do it from the CEconItemView.
private:
	// Add an attribute to this item
	void					AddAttribute( CEconItemAttribute *pAttribute );
	void					SetOrAddAttributeValueByName( const char *pszAttribDefName, float flValue );

	// Remove an attribute by name
	void					RemoveAttribute( const char *pszAttribDefName );
	void					RemoveAttributeByIndex( int iIndex );

public:
	// Returns the attribute that matches the attribute defname
	CEconItemAttribute		*GetAttributeByName( const char *pszAttribDefName );

	// Returns the attribute matching the specified class, carried by this entity, if it exists.
	CEconItemAttribute		*GetAttributeByClass( const char *szAttribClass );
	const CEconItemAttribute *GetAttributeByClass( const char *szAttribClass ) const;

	// Returns the attribute that matches the attribute id
	CEconItemAttribute		*GetAttributeByID( int iAttributeID );

	// Attribute accessing
	int						GetNumAttributes( void ) const { return m_Attributes.Count(); }
	CEconItemAttribute		*GetAttribute( int iIndex ) { Assert( iIndex >= 0 && iIndex < m_Attributes.Count()); return &m_Attributes[iIndex]; }
	const CEconItemAttribute *GetAttribute( int iIndex ) const { Assert( iIndex >= 0 && iIndex < m_Attributes.Count()); return &m_Attributes[iIndex]; }

	// The only way to set the value of an attribute after its creation is through the attribute list 
	// that contains it. This way the matching attribute manager is told one of its attributes has changed.
	void					SetValue( CEconItemAttribute *pAttrib, float flValue );
	void					SetIntValue( CEconItemAttribute *pAttrib, uint32 unValue );

	void					UpdateManagerCache( void );

//protected:

	// Our list of attributes
	CUtlVector<CEconItemAttribute>		m_Attributes;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	CAttributeManager		*m_pManager;
#endif
};

//-----------------------------------------------------------------------------
// Purpose: An attribute that knows how to read itself from a datafile, describe itself to the user,
//			and serialize itself between Servers, Clients, and Steam.
//			Unlike the attributes created in the Game DLL, this attribute doesn't know how to actually
//			do anything in the game, it just knows how to describe itself.
//-----------------------------------------------------------------------------
class CEconItemAttribute
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS_NOBASE( CEconItemAttribute );
public:
	DECLARE_EMBEDDED_NETWORKVAR();
#endif

public:

	CEconItemAttribute( const attrib_definition_index_t iAttributeIndex, float flValue );
	CEconItemAttribute( const attrib_definition_index_t iAttributeIndex, uint32 unValue );

	CEconItemAttribute & operator=( const CEconItemAttribute &val );

	// Get the index of this attribute's definition inside the script file
	attrib_definition_index_t			GetAttribIndex( void ) const { return m_iAttributeDefinitionIndex; }
	void			SetAttribIndex( attrib_definition_index_t iIndex ) { m_iAttributeDefinitionIndex = iIndex; }

	// Get the static data contained in this attribute's definition
	CEconItemAttributeDefinition *GetStaticData( void ) const;

	// Get the float value of this attribute.
	float			GetValue( void ) const;

	// Get the value of this attribute as an unsigned integer.
	uint32			GetIntValue( void ) const;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	float			GetInitialValue( void ) const { return m_flInitialValue; }
	int				GetRefundableCurrency( void ) const { return m_nRefundableCurrency; }
	void			AddRefundableCurrency( int nAdd ) { m_nRefundableCurrency += nAdd; }
	void			RemovedRefundableCurrency( int nSubtract ) { m_nRefundableCurrency -= nSubtract; }
#endif

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	// Get & Set the setbonus flag. Allowed to set it here because it doesn't affect attribute caches.
	bool			GetSetBonus( void ) { return m_bSetBonus; }
	void			SetSetBonus( bool bBonus ) { m_bSetBonus = bBonus; }
#endif

private:
	// The only way to set the value of an attribute after its creation is through the attribute list 
	// that contains it. This way the matching attribute manager is told one of its attributes has changed.

	// Set the float value of this attribute.
	// Note that the value must be stored as a float!
	void			SetValue( float flValue );
	void			SetToRandomValue( void );

	// Set the value of this attribute as an unsigned integer.
	// Note that the value must be stored as an integer!
	// See CEconItemAttributeDefinition
	void			SetIntValue( uint32 unValue );

	friend class CAttributeList;
	friend class CEconItemSystem;

	void			Init( void );

	//--------------------------------------------------------
private:
	// This is the index of the attribute into the attributes read from the data files
	CNetworkVar( attrib_definition_index_t, m_iAttributeDefinitionIndex );

	// This is the value of the attribute. Used to modify the item's variables.
	CNetworkVar( float,	m_flValue );

	// This is the value that the attribute was first set to by an item definition
	CNetworkVar( float, m_flInitialValue );
	CNetworkVar( int, m_nRefundableCurrency );

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	CNetworkVar( bool,	m_bSetBonus );	// Attribute has been generated by a set bonus.
#endif

public:
	// Used for copy constructor only
	CEconItemAttribute( void );
};

//-----------------------------------------------------------------------------
// Purpose: An item that knows how to read itself from a datafile, describe itself to the user,
//			and serialize itself between Servers, Clients, and Steam.
//
//			In the client DLL, we derive it from CDefaultClientRenderable so that
//			it can be passed in the pProxyData parameter of material proxies.
//-----------------------------------------------------------------------------
#if defined(CLIENT_DLL)
class CEconItemView : public CDefaultClientRenderable, public IEconItemInterface
#else
class CEconItemView : public IEconItemInterface
#endif
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS_NOBASE( CEconItemView );
public:
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_DATADESC();
#endif

public:
	CEconItemView();
	CEconItemView( const CEconItemView &src );
	~CEconItemView();
	CEconItemView&	operator=( const CEconItemView &src );
	bool 				operator==( const CEconItemView &other ) const;
	bool				operator!=( const CEconItemView &other ) const	{ return !operator==( other ); }

	virtual const GameItemDefinition_t *GetItemDefinition() const
	{
		return GetStaticData();
	}

private:
	virtual bool FindAttributeInternal( const CEconItemAttributeDefinition *pAttrDef, float *out_pValue ) const;
public:

	// IEconItemInterface implementation.
	virtual int32			GetQuality() const;
	virtual style_index_t	GetStyle() const;
	virtual uint8			GetFlags() const;
	virtual eEconItemOrigin GetOrigin() const;
	virtual int				GetQuantity() const;

	virtual const char	   *GetCustomName() const;
	virtual const char	   *GetCustomDesc() const;

	virtual bool			GetInUse() const { return GetSOCData() ? GetSOCData()->GetInUse() : false; }

	virtual void IterateAttributes( class IEconItemAttributeIterator *pIterator ) const;

	bool					IsValid( void ) const { return m_bInitialized; }
	void					Invalidate( void ) { m_bInitialized = false; m_iItemDefinitionIndex = m_iItemID = 0; }

	// Initialize from the specified data
	// client will load SO cache as needed
	void					Init( int iDefIndex, int iQuality, int iLevel, bool bGenerateAttributes, uint32 iAccountID = 0 );
	void					SetInitialized( bool bInit ) { m_bInitialized = bInit; }

	// Get the static data contained in this item's definition
	GameItemDefinition_t	*GetStaticData( void ) const;

	void					SetNonSOEconItem( CEconItem* pItem ) { m_pNonSOEconItem = pItem; }

	// Generate attributes on this item
	void					GenerateAttributes( void );

private:
	void					EnsureDescriptionIsBuilt( void ) const;
	void					MarkDescriptionDirty( void );
public:
	void					SetGrayedOutReason( const char *pszGrayedOutReason );

	// Set & Get the index of this item's definition inside the script file
	void					SetItemIndex( item_definition_index_t iIndex ) { m_iItemDefinitionIndex = iIndex; MarkDescriptionDirty(); }
	item_definition_index_t	GetItemIndex( void ) const { return m_iItemDefinitionIndex; }

	// Set & Get the quality & level of this item.
	void					SetItemQuality( int iQuality ) { m_iEntityQuality = iQuality; MarkDescriptionDirty(); }
	int						GetItemQuality( void ) const { return m_iEntityQuality; }
	void					SetItemLevel( uint32 unLevel ) { m_iEntityLevel = unLevel; MarkDescriptionDirty(); }
	uint32					GetItemLevel( void ) const { return m_iEntityLevel; }

	int						GetItemQuantity() const;
#ifdef CLIENT_DLL
	void					SetIsTradeItem( bool bIsTradeItem ) { m_bIsTradeItem = bIsTradeItem; MarkDescriptionDirty(); }
	void					SetItemQuantity( int iQuantity ) { m_iEntityQuantity = iQuantity; MarkDescriptionDirty(); }
	void					SetClientItemFlags( uint8 unFlags );

	void					SetItemStyleOverride( style_index_t unNewStyleOverride );
#endif
	style_index_t			GetItemStyle() const;

	// Access the worldwide global index of this item
	void					SetItemID( itemid_t iIdx ) { m_iItemID = iIdx; m_iItemIDHigh = (m_iItemID >> 32); m_iItemIDLow = (m_iItemID & 0xFFFFFFFF); }
#ifdef CLIENT_DLL
	// On the client, we need to rebuild it from the high & low networked pieces
	itemid_t			GetItemID( void ) const { uint64 iTmp = ((((int64)m_iItemIDHigh)<<32) | m_iItemIDLow); return (itemid_t)iTmp; }
#else
	itemid_t			GetItemID( void ) const { return m_iItemID; }
#endif
	uint32					GetItemIDHigh( void ) const { return m_iItemIDHigh; }
	uint32					GetItemIDLow( void )  const { return m_iItemIDLow; }

	uint32					GetAccountID( void ) const { return m_iAccountID; }

	// Access the inventory position of this item
	void					SetInventoryPosition( uint32 iPosition ) { m_iInventoryPosition = iPosition; }
	const uint32			GetInventoryPosition( void ) const { return m_iInventoryPosition; } 

	// Return the model to use for model panels containing this item
	const char				*GetInventoryModel( void );
	// Return the image to use for model panels containing this item
	const char				*GetInventoryImage( void );
	bool					GetInventoryImageData( int *iPosition, int *iSize );
	const char				*GetInventoryOverlayImage( int idx );
	int						GetInventoryOverlayImageCount( void );

	// Return the model to use when displaying this model on the player character model, if any
	const char				*GetPlayerDisplayModel( int iClass = 0 ) const;

	// Return the model to use when displaying this model in the world. See the notes on this in econ_item_schema.h
	const char				*GetWorldDisplayModel();
	const char				*GetExtraWearableModel();

	// Return the load-out slot that this item must be placed into
	int						GetAnimationSlot( void );
	
	// Return an int that indicates whether the item should be dropped from a dead owner.
	int						GetDropType( void );

	// Remove all attributes on this item
	void					DestroyAllAttributes( void );

	// Add an attribute to this item
	void					AddAttribute( CEconItemAttribute *pAttribute );
	void					SetOrAddAttributeValueByName( const char *pszAttribDefName, float flValue );

	// Remove an attribute by name
	void					RemoveAttribute( const char *pszAttribDefName );

	// Returns the attribute matching the specified class, carried by this entity, if it exists.
	CEconItemAttribute		*GetAttributeByClass( const char *szAttribClass );
	const CEconItemAttribute *GetAttributeByClass( const char *szAttribClass ) const;
	// Returns the attribute that matches the attribute def index, if it exists
	CEconItemAttribute		*GetAttributeByDefIndex( int iAttributeDefIndex );
	// Returns the attribute that matches the def name, if it exists
	CEconItemAttribute		*GetAttributeByName( const char *pszAttribDefName );

	// Attribute accessing
	int						  GetNumAttributes( void ) const { return m_AttributeList.GetNumAttributes(); }
	CEconItemAttribute		 *GetAttribute( int iIndex ) { return m_AttributeList.GetAttribute( iIndex ); }
	const CEconItemAttribute *GetAttribute( int iIndex ) const { return m_AttributeList.GetAttribute( iIndex ); }
	int						  GetStaticAttribValue( const char* pAttribName ) const;
	CAttributeList			 *GetAttributeList( void ) { return &m_AttributeList; }

	// Items that have attributes that modify their RGB values
	int						GetModifiedRGBValue( bool bAltColor=false );

	// Returns true if subject is a part of this item's collection set and is not yet collected.
	bool					CanCollect( CEconItemView &subject );

	// Returns the UGC file ID of the custom texture assigned to this item.  If non-zero, then it has a custom texture.
	uint64					GetCustomUserTextureID();

	CEconItem				*GetSOCData( void ) const;

	bool					IsEquipped( void ) const { return GetSOCData() && GetSOCData()->IsEquipped(); }
	bool					IsEquippedForClass( equipped_class_t unClass ) const { return GetSOCData() && GetSOCData()->IsEquippedForClass( unClass ); }
	void					UpdateEquippedState( equipped_class_t unClass, equipped_slot_t unSlot ) { if ( GetSOCData() ) { GetSOCData()->UpdateEquippedState( unClass, unSlot ); } }
	equipped_slot_t			GetEquippedPositionForClass( equipped_class_t unClass ) const { return GetSOCData() ? GetSOCData()->GetEquippedPositionForClass( unClass ) : INVALID_EQUIPPED_SLOT; }

	// Attached particle systems
	int						GetQualityParticleType() const;

	int						GetSkin( int iTeam ) const;

protected:
	// Index of the item definition in the item script file.
	CNetworkVar( item_definition_index_t,	m_iItemDefinitionIndex );	

	// The quality of this item.
	CNetworkVar( int,		m_iEntityQuality );

	// The level of this item.
	CNetworkVar( uint32,	m_iEntityLevel );

	// The global index of this item, worldwide.
	itemid_t			m_iItemID;
	CNetworkVar( uint32,	m_iItemIDHigh );
	CNetworkVar( uint32,	m_iItemIDLow );

	// Account ID of the person who has this in their inventory
	CNetworkVar( uint32,	m_iAccountID );

	// Position inside the player's inventory
	CNetworkVar( uint32,	m_iInventoryPosition );

	// This is an alternate source of data, if this item models something that isn't in the SO cache.
	CEconItem*		m_pNonSOEconItem;

#if defined( CLIENT_DLL )
	// exist on the client only
	bool					m_bIsTradeItem;
	int						m_iEntityQuantity;
	uint8					m_unClientFlags;
	
	// clients have the ability to force a style on an item view -- this is used for store previews,
	// character panels, etc.
	style_index_t			m_unOverrideStyle;
#endif

	CNetworkVar( bool,		m_bInitialized );

#ifdef CLIENT_DLL		// we avoid using "BUILD_ITEM_NAME_AND_DESC" to prevent everything depending on the CEconItemDescription
public:
	// Return the single-line name of this item.
	const wchar_t			*GetItemName( void ) const;

	// Return the full structure with all of our description lines.
	const class CEconItemDescription *GetDescription() const { EnsureDescriptionIsBuilt(); return m_pDescription; }

private:
	mutable class CEconItemDescription	*m_pDescription;
	mutable char *m_pszGrayedOutReason;
#endif

#if defined(CLIENT_DLL)
	// IClientRenderable
	virtual const Vector&	GetRenderOrigin( void ) { return vec3_origin; }
	virtual const QAngle&	GetRenderAngles( void ) { return vec3_angle; }
	virtual bool			ShouldDraw( void ) { return false; }
	virtual bool			IsTransparent( void ) { return false;}
	virtual const matrix3x4_t &RenderableToWorldTransform() { static matrix3x4_t mat; SetIdentityMatrix( mat ); return mat; }
	virtual void			GetRenderBounds( Vector& mins, Vector& maxs ) { return; }
#endif

private:
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	CNetworkVarEmbedded( CAttributeList,	m_AttributeList );
#else
	CAttributeList	m_AttributeList;
#endif
};

#endif // ECON_ITEM_CONSTANTS_H
