//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_ITEM_H
#define DOTA_ITEM_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "dota_base_ability.h"

class CDOTA_Item : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Item, CDOTABaseAbility );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CDOTA_Item();

	void Spawn( void );

	virtual void OnEquip( void );
	virtual void OnUnequip( void );
	virtual void OnPurchase( void );
	virtual void OnCombine( int i ) {}

	int GetInitialCharges( void );
	int GetCurrentCharges( void ) { return m_iCurrentCharges; }

	void AddCharges( int iCharges );
	void SetCurrentCharges( int iCharges );
	void SpendCharge( void );

	void RemoveItem( void );

	virtual bool IsCombinable( void );
	virtual bool IsPermanent( void );
	virtual bool IsStackable( void );
	virtual bool IsRecipe( void );

	int GetCost( void )  { return m_iCost; } 
	int GetSellPrice( void );

	virtual int GetNumberOfComponentLists( void );
	virtual const char *GetComponentList( int iList );

	virtual void IncomingCombineFrom( CBaseEntity *pItem );

	const char *GetResult( void );

	virtual bool IsItem() const { return true; }

	int GetItemState( void ) { return m_iState; }
	void SetItemState( int iState ) { m_iState = iState; }

	CDOTA_Buff_Item *CreateModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pModifier, KeyValues *pKV );

	virtual CDOTA_Buff *RefreshIntrinsicModifier( void );

	CDOTA_Buff_Item *GetIntrinsicBuff( void ) { return m_pIntrinsicBuff; }

private:

	int m_iCost; // cached cost value

	int m_iState;

	CNetworkVar( int, m_iCurrentCharges );

	CDOTA_Buff_Item *m_pIntrinsicBuff;
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
class CDOTA_Item_Physical : public CBaseAnimating
{
public:
	DECLARE_CLASS( CDOTA_Item_Physical, CBaseAnimating );
	DECLARE_NETWORKCLASS();

	void Spawn( void );
	void Precache( void );

	void SetContainedItem( CBaseEntity *pItem ) { m_hItem = pItem; }
	CBaseEntity *GetContainedItem( void ) { return m_hItem.Get(); }

private:

	EHANDLE m_hItem;
};

CDOTA_Item_Physical *CreateItemOnPosition( Vector vPosition );

CDOTA_Item *DOTA_CreateItem( const char *pScriptName, CBaseEntity *pOwner );

#endif //DOTA_ITEM_H