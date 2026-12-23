//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//


#ifndef PORTAL2_ITEM_SCHEMA_H
#define PORTAL2_ITEM_SCHEMA_H
#ifdef _WIN32
#pragma once
#endif

#include "econ/econ_item_schema.h"
#include "portal2_item_constants.h"

class CPortal2ItemDefinition : public CEconItemDefinition
{
public:
	// CEconItemDefinition interface.
	virtual bool	BInitFromKV( KeyValues *pKVItem, CEconItemSchema &schemaa, CUtlVector<CUtlString> *pVecErrors = NULL );
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	virtual bool	BInitFromTestItemKVs( int iNewDefIndex, KeyValues *pKVItem, CEconItemSchema &schemaa );
#endif
	
	virtual void	CopyPolymorphic( const CEconItemDefinition *pSourceDef );
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	virtual void	GeneratePrecacheModelStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecModelStrings );
#endif

	int			GetAnimSlot( void ) const			{ return m_iAnimationSlot; }

	// Class & Slot handling
	int			GetDefaultLoadoutSlot( void ) const { return m_iDefaultLoadoutSlot; }
	const CBitVec<LOADOUT_COUNT> *GetClassUsability( void ) const { return &m_vbClassUsability; }
	void		FilloutSlotUsage( CBitVec<LOADOUT_COUNT> *pBV ) const;
	bool		CanBeUsedByClass( int iClass ) const { return m_vbClassUsability.IsBitSet( iClass ); }
	bool		CanBeUsedByAllClasses( void ) const;
	bool		CanBePlacedInSlot( int nSlot ) const;
	const char	*GetPlayerDisplayModel( int iClass ) const	{ Assert( iClass >= 0 && iClass < LOADOUT_COUNT ); return m_pszPlayerDisplayModel[iClass]; }

	int			GetLoadoutSlot( int iLoadoutClass ) const;
#ifndef GC_DLL
	bool		IsAWearable() const;
	bool		IsContentStreamable() const;
#endif // !GC_DLL

private:
	// The load-out slot that this item can be placed into.
	int				m_iDefaultLoadoutSlot;
	int				m_iAnimationSlot;

	// The .mdl file used for this item when it's being carried by a player.
	const char		*m_pszPlayerDisplayModel[LOADOUT_COUNT];

	// Specifies which class can use this item.
	CBitVec<LOADOUT_COUNT> m_vbClassUsability;
	int				m_iLoadoutSlots[LOADOUT_COUNT];		// Slot that each class places the item into.
};


class CPortal2ItemSchema : public CEconItemSchema
{
public:
	CPortal2ItemSchema();

	CPortal2ItemDefinition *GetPortal2ItemDefinition( int iItemIndex )
	{
		return (CPortal2ItemDefinition *)GetItemDefinition( iItemIndex );
	}

	const CUtlVector<const char *>& GetClassUsabilityStrings() const { return m_vecClassUsabilityStrings; }
	const CUtlVector<const char *>& GetLoadoutStrings() const { return m_vecLoadoutStrings; }
	const CUtlVector<const char *>& GetLoadoutStringsForDisplay() const { return m_vecLoadoutStringsForDisplay; }
	const CUtlVector<const char *>& GetWeaponTypeSubstrings() const { return m_vecWeaponTypeSubstrings; }

public:
	// CEconItemSchema interface.
	virtual CEconItemDefinition 			*CreateEconItemDefinition() { return new CPortal2ItemDefinition; }

	virtual bool BInitSchema( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors = NULL );

private:
	void InitializeStringTable( const char **ppStringTable, unsigned int unStringCount, CUtlVector<const char *> *out_pvecStringTable );

	bool BInitItemLevels( KeyValues *pKVItemLevels, CUtlVector<CUtlString> *pVecErrors );

	CUtlVector<const char *> m_vecClassUsabilityStrings;
	CUtlVector<const char *> m_vecLoadoutStrings;
	CUtlVector<const char *> m_vecLoadoutStringsForDisplay;
	CUtlVector<const char *> m_vecWeaponTypeSubstrings;
};

#endif // PORTAL2_ITEM_SCHEMA_H
