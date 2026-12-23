//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: Holds the CTradingSession object
//
// $NoKeywords: $
//=============================================================================//

#ifndef TRADING_SESSION_H
#define TRADING_SESSION_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "econ_item_inventory.h"
#endif

#define		MAX_ITEMS_PER_TRADE				8
#define		MAX_SHOWCASE_ITEMS_PER_TRADE	1

#define		MODIFICATION_CONFIRM_TIMEOUT	3			// Seconds after a change is made before a trader can accept the trade

/**
 * Represents a trade request
 */
struct TradeRequest_t
{
	CSteamID steamIDPartyA;
	CSteamID steamIDPartyB;
	RTime32 rtExpireTimestamp;
};

/**
 * An item in a trade
 */
struct TradeItem_t
{
	itemid_t m_iItemIdx;
	uint8 m_unPosition;
};

/**
 * list/vector of items in a trade
 */
typedef CUtlVector< itemid_t > tTradeItemsVector;

/**
 * A trading session between two Steam users.
 */
#ifdef CLIENT_DLL
class CTradingSession : public IInventoryUpdateListener
#else
class CTradingSession
#endif
{
public:
	CTradingSession();
	CTradingSession( const CSteamID &steamIDPartyA, const CSteamID &steamIDPartyB );
	virtual ~CTradingSession();

	void StartSession();
	bool GetHasStarted() const;

	/**
	 * If true, items cannot be added or removed from this trade session anymore
	 * @param bCanModify
	 */
	void SetCanModify( bool bCanModify );
	
	/**
	 * @return true if this trade session can be modified, false otherwise
	 */
	bool GetCanModify() const;

	/**
	 * Adds an item to the trading session or changes its position
	 * @param steamID
	 * @param iItemIdx
	 * @param unPosition
	 * @param bShowcase
	 * @return true if the item was added or moved successfully, false otherwise
	 */
	bool SetItem( const CSteamID &steamID, itemid_t iItemIdx, uint8 unPosition, bool bShowcase );

	/**
	 * @param steamID
	 * @param iItemIdx
	 * @param unPosition
	 * @param bShowcase
	 * @param true if the item was removed, false otherwise
	 */
	bool RemoveItem( const CSteamID &steamID, itemid_t iItemIdx );

	/**
	 * Sets the player as ready to trade or not
	 * @param steamID
	 * @param bReady
	 * @param unVersion
	 * @return true if the change went through, false otherwise
	 */
	bool SetIsReadyToTrade( const CSteamID &steamID, bool bReady, uint32 unVersion );

	/**
	 * Sets the trade as confirmed or not for the indicated steam user
	 * @param steamID
	 * @param bConfirmed
	 * @param unConfirmedVersion
	 * @return true if the change went through, false otherwise
	 */
	bool SetTradeConfirmed( const CSteamID &steamID, bool bConfirmed, uint32 unConfirmedVersion );

	/**
	 * @param steamID
	 * @return true if the user is ready to trade, false otherwise
	 */
	bool IsReadyToTrade( const CSteamID &steamID ) const;

	/**
	 * @param steamID
	 * @return true if the trade was confirmed by the indicated steam user, false otherwise
	 */
	bool GetTradeConfirmation( const CSteamID &steamID ) const;

	/** 
	 * Cannot accept if a change has happened within a set interval (currently 3 seconds) to avoid exploits
	 * @return bool
	 */
	bool AllowTradeAccepts() const;

	/**
	 * @return true if both parties are ready and confirmed, false otherwise
	 */
	bool AllowTrade() const;

	/**
	 * Indicates that the trade session was interacted with.
	 * Used to keep a trading session alive and not have it expire due to inactivity.
	 */
	void Touch();

	const CSteamID &GetSteamIDPartyA() const;
	const CSteamID &GetSteamIDPartyB() const;

	const char *GetNamePartyA() const;
	const char *GetNamePartyB() const;
	void SetNamePartyA( const char *pName );
	void SetNamePartyB( const char *pName );

	const tTradeItemsVector &GetItemsPartyA() const;
	const tTradeItemsVector &GetItemsPartyB() const;

	const tTradeItemsVector &GetShowcaseItemsPartyA() const;
	const tTradeItemsVector &GetShowcaseItemsPartyB() const;

	uint32 GetVersion() const;

	RTime32 GetLastModifiedTime() const;
	RTime32 GetLastTouchedTime() const;
	void	RequestInventoryForPartner( void );
				
#ifndef GC_DLL
	void SetSteamIDPartyA( const CSteamID &steamID );
	void SetSteamIDPartyB( const CSteamID &steamID );
	void SetVersion( uint32 version );

	/**
	 * Clears out the trade session (used in client code)
	 */
	void Reset();
#endif

	/**
	* Removes all items from the trade session
	*/
	void RemoveAllItems();

	/**
	 * An item was added or removed.
	 */
	void OnItemContentsChanged();

	struct party_data_t
	{
		bool			bReady;
		bool			bConfirmed;
		CSteamID		steamID;
		CUtlString		strName;
		tTradeItemsVector 	giaItems;
		tTradeItemsVector	giaShowcaseItems;
	};
	const party_data_t *GetParty( int iIdx ) { return &m_Parties[iIdx]; }

protected:
	bool RemoveItemFromList( tTradeItemsVector &giaList, itemid_t iItemIdx );

	// data
	uint32 m_unVersion;
	RTime32 m_rtItemsChangedTimestamp;
	RTime32 m_rtTouchedTimestamp;
	bool m_bCanModify;
	bool m_bStarted;
	party_data_t	m_Parties[2];


	// On the client, the trading session needs to get the inventory of the person we're trading with.
#ifdef CLIENT_DLL
public:
	// IInventoryUpdateListener
	virtual void InventoryUpdated( CPlayerInventory *pInventory ) { return; }
	void		 UpdateInventory( bool bInit );
	bool		 HasPartnerInventory( void ) { return m_bPartnersInventoryReceived; }
	CPlayerInventory	*GetPartnerInventory( void ) { return m_pPartnersInventory; }

private:
	CPlayerInventory	*m_pPartnersInventory;
	bool				 m_bPartnersInventoryReceived;
#endif
};

#endif TRADING_SESSION_H
