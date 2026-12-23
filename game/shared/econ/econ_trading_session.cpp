//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: Holds the CTradingSession object
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"

#include "econ_trading_session.h"

#include "rtime.h"

#ifdef TF_CLIENT_DLL
#include "trading_panel.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
CTradingSession::CTradingSession()
: m_unVersion( 1 )
, m_rtItemsChangedTimestamp( 0 )
, m_rtTouchedTimestamp( 0 )
, m_bCanModify( false )
, m_bStarted( false )
#ifdef CLIENT_DLL
, m_pPartnersInventory( new CPlayerInventory() )
, m_bPartnersInventoryReceived( false )
#endif
{
	for ( int i = 0; i < 2; i++ )
	{
		m_Parties[i].bReady = false;
		m_Parties[i].bConfirmed = false;
	}
	RemoveAllItems();
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
CTradingSession::CTradingSession( const CSteamID &steamIDPartyA, const CSteamID &steamIDPartyB )
: m_unVersion( 1 )
, m_rtItemsChangedTimestamp( 0 )
, m_rtTouchedTimestamp( 0 )
, m_bCanModify( false )
, m_bStarted( false )
#ifdef CLIENT_DLL
, m_pPartnersInventory( new CPlayerInventory() )
, m_bPartnersInventoryReceived( false )
#endif
{
	for ( int i = 0; i < 2; i++ )
	{
		m_Parties[i].bReady = false;
		m_Parties[i].bConfirmed = false;
	}
	RemoveAllItems();

	m_Parties[0].steamID = steamIDPartyA;
	m_Parties[1].steamID = steamIDPartyB;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
CTradingSession::~CTradingSession()
{
#ifdef CLIENT_DLL
	delete m_pPartnersInventory;
#endif
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::StartSession()
{
	m_bStarted = true;
	m_bCanModify = true;
	m_rtItemsChangedTimestamp = CRTime::RTime32DateAdd( CRTime::RTime32TimeCur(), -MODIFICATION_CONFIRM_TIMEOUT, k_ETimeUnitSecond );
	m_rtTouchedTimestamp = CRTime::RTime32TimeCur();
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::GetHasStarted() const
{
	return m_bStarted;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetCanModify( bool bCanModify )
{
	m_bCanModify = bCanModify;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::GetCanModify() const
{
	return m_bCanModify;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::RemoveItemFromList( tTradeItemsVector &giaList, itemid_t iItemIdx )
{
	bool bFound = false;
	for ( int i = 0; i < giaList.Count(); i++ )
	{
		if ( giaList[i] == iItemIdx )
		{
			giaList[i] = 0;
			bFound = true;
		}
	}
	return bFound;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::SetItem( const CSteamID &steamID, itemid_t iItemIdx, uint8 unPosition, bool bShowcase )
{
	if ( m_bCanModify == false )
		return false;

	for ( int i = 0; i < 2; i++ )
	{
		if ( m_Parties[i].steamID != steamID )
			continue;

		// First, see if it's already in the desired position
		tTradeItemsVector *pItems = bShowcase ? &m_Parties[i].giaShowcaseItems : &m_Parties[i].giaItems;
		if ( unPosition < pItems->Count() )
		{
			if ( pItems->Element(unPosition) == iItemIdx )
				return false;
		}

		// See if it's in either of our lists, and remove it.
		RemoveItemFromList( m_Parties[i].giaItems, iItemIdx );
		RemoveItemFromList( m_Parties[i].giaShowcaseItems, iItemIdx );

		// Now, add the item
		if ( unPosition < pItems->Count() )
		{
			pItems->Element(unPosition) = iItemIdx;
			OnItemContentsChanged();
		}
		return true;
	}

	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::RemoveItem( const CSteamID &steamID, itemid_t iItemIdx )
{
	if ( m_bCanModify == false )
		return false;

	for ( int i = 0; i < 2; i++ )
	{
		if ( m_Parties[i].steamID != steamID )
			continue;

		// See if it's in either of our lists, and remove it.
		bool bModified = RemoveItemFromList( m_Parties[i].giaItems, iItemIdx );
		bModified |= RemoveItemFromList( m_Parties[i].giaShowcaseItems, iItemIdx );

		if ( bModified )
		{
			OnItemContentsChanged();
		}
		return true;
	}

	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::SetIsReadyToTrade( const CSteamID &steamID, bool bReady, uint32 unVersion )
{
	if ( m_bCanModify == false )
		return false;

	Touch();

	if ( bReady )
	{
		// cannot set ready if the version has changed
		if ( m_unVersion != unVersion )
			return false;
	}

	for ( int i = 0; i < 2; i++ )
	{
		if ( steamID == m_Parties[i].steamID )
		{
			m_Parties[i].bReady = bReady;
			if ( bReady == false )
			{
				m_Parties[0].bConfirmed = false;
				m_Parties[1].bConfirmed = false;
			}
			return true;
		}
	}

	// @note something bad happened
	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::SetTradeConfirmed( const CSteamID &steamID, bool bConfirmed, uint32 unConfirmedVersion )
{
	if ( m_bCanModify == false )
		return false;

#ifdef GC_DLL
	if ( AllowTradeAccepts() == false )
		return false;
#endif

	Touch();

	if ( bConfirmed )
	{
		// cannot confirm if the version has changed
		if ( m_unVersion != unConfirmedVersion )
			return false;
	}

	for ( int i = 0; i < 2; i++ )
	{
		if ( steamID == m_Parties[i].steamID )
		{
			m_Parties[i].bConfirmed = m_Parties[i].bReady && bConfirmed;
			return true;
		}
	}

	// @note something bad happened
	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::IsReadyToTrade( const CSteamID &steamID ) const
{
	for ( int i = 0; i < 2; i++ )
	{
		if ( steamID == m_Parties[i].steamID )
			return m_Parties[i].bReady;
	}

	// @note something bad happened...
	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::GetTradeConfirmation( const CSteamID &steamID ) const
{
	for ( int i = 0; i < 2; i++ )
	{
		if ( steamID == m_Parties[i].steamID )
			return m_Parties[i].bConfirmed;
	}

	// @note something bad happened...
	return false;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const CSteamID &CTradingSession::GetSteamIDPartyA() const
{
	return m_Parties[0].steamID;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const CSteamID &CTradingSession::GetSteamIDPartyB() const
{
	return m_Parties[1].steamID;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const char *CTradingSession::GetNamePartyA() const
{
	return m_Parties[0].strName.Get();
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const char *CTradingSession::GetNamePartyB() const
{
	return m_Parties[1].strName.Get();
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetNamePartyA( const char* pName )
{
	m_Parties[0].strName = pName;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetNamePartyB( const char* pName )
{
	m_Parties[1].strName = pName;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const tTradeItemsVector &CTradingSession::GetItemsPartyA() const
{
	return m_Parties[0].giaItems;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const tTradeItemsVector &CTradingSession::GetItemsPartyB() const
{
	return m_Parties[1].giaItems;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const tTradeItemsVector &CTradingSession::GetShowcaseItemsPartyA() const
{
	return m_Parties[0].giaShowcaseItems;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
const tTradeItemsVector &CTradingSession::GetShowcaseItemsPartyB() const
{
	return m_Parties[1].giaShowcaseItems;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
uint32 CTradingSession::GetVersion() const
{
	return m_unVersion;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
RTime32 CTradingSession::GetLastModifiedTime() const
{
	return m_rtItemsChangedTimestamp;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
RTime32 CTradingSession::GetLastTouchedTime() const
{
	return m_rtTouchedTimestamp;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::AllowTradeAccepts() const
{
	// cannot accept if a change has happened within a second (to avoid exploits)
	RTime32 rtCurrentTime = CRTime::RTime32TimeCur();
	if ( CRTime::RTime32DateAdd( m_rtItemsChangedTimestamp, MODIFICATION_CONFIRM_TIMEOUT, k_ETimeUnitSecond ) > rtCurrentTime )
		return false;

	return true;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
bool CTradingSession::AllowTrade() const
{
	for ( int i = 0; i < 2; i++ )
	{
		if ( m_Parties[i].bReady == false || m_Parties[i].bConfirmed == false )
			return false;
	}
	return true;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::Touch()
{
	m_rtTouchedTimestamp = CRTime::RTime32TimeCur();
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::OnItemContentsChanged()
{
#ifdef GC_DLL
	// only increment the version on the GC
	++m_unVersion;
#endif
	m_rtItemsChangedTimestamp = CRTime::RTime32TimeCur();

	for ( int i = 0; i < 2; i++ )
	{
		m_Parties[i].bReady = false;
		m_Parties[i].bConfirmed = false;
	}

	Touch();
}

// only defined for clients
#ifndef GC_DLL

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetSteamIDPartyA( const CSteamID &steamID )
{
	m_Parties[0].steamID = steamID;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetSteamIDPartyB( const CSteamID &steamID )
{
	m_Parties[1].steamID = steamID;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::RequestInventoryForPartner( void )
{
#ifdef CLIENT_DLL
#if !defined(NO_STEAM)
	if ( !steamapicontext || !steamapicontext->SteamUser() )
		return;

	delete m_pPartnersInventory;
	m_pPartnersInventory = InventoryManager()->GeneratePlayerInventoryObject();

	CSteamID steamIDPartner = ( GetSteamIDPartyA() == steamapicontext->SteamUser()->GetSteamID() ) ? GetSteamIDPartyB() : GetSteamIDPartyA();
	InventoryManager()->SteamRequestInventory( m_pPartnersInventory, steamIDPartner, this );

	// If we have an SOCache, we've got a connection to the GC
	m_bPartnersInventoryReceived = m_pPartnersInventory->GetSOC()
								&& m_pPartnersInventory->GetSOC()->BIsInitialized();

#endif
#endif
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::SetVersion( uint32 version )
{
	m_unVersion = version;
}

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::Reset()
{
	m_unVersion = 1;
	m_rtItemsChangedTimestamp = 0;
	m_rtTouchedTimestamp = 0;
	m_bCanModify = false;
	m_bStarted = false;
	for ( int i = 0; i < 2; i++ )
	{
		m_Parties[i].bReady = false;
		m_Parties[i].bConfirmed = false;
		m_Parties[i].steamID = CSteamID();
	}

	RemoveAllItems();
}

#endif // GC_DLL

//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::RemoveAllItems()
{
	for ( int i = 0; i < 2; i++ )
	{
		// Remove all existing items, add zeros
		m_Parties[i].giaItems.RemoveAll();
		for ( int item = 0; item < MAX_ITEMS_PER_TRADE; item++ )
		{
			m_Parties[i].giaItems.AddToTail(0);
		}

		m_Parties[i].giaShowcaseItems.RemoveAll();
		for ( int item = 0; item < MAX_SHOWCASE_ITEMS_PER_TRADE; item++ )
		{
			m_Parties[i].giaShowcaseItems.AddToTail(0);
		}
	}
}

#ifdef CLIENT_DLL
//---------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------
void CTradingSession::UpdateInventory( bool bInit )
{
#ifdef TF_CLIENT_DLL
	GetTradingPanel()->UpdateTradeInfo();
#endif
}
#endif
