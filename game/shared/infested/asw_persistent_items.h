//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef ASW_PERSISTENT_ITEMS_H
#define ASW_PERSISTENT_ITEMS_H
#ifdef _WIN32
#pragma once
#endif

#if defined(CLIENT_DLL) || defined(GAME_DLL)
#include "persistent_items.h"
#endif

#ifdef CLIENT_DLL
#define CASW_Marine C_ASW_Marine
#define CASW_Marine_Resource C_ASW_Marine_Resource
#endif
class CASW_Marine;
class CASW_Marine_Resource;
class CASW_Marine_Profile;

#define HIDDEN_BODYGROUPS_PER_ITEM 2

//-----------------------------------------------------------------------------
// Purpose: This is the static data contained inside the item definition file.
//			Each item has an index telling it which definition it's based off.
//
//			All the char * variables in this are just fast lookups, pointing
//			to entries within the pKVItem keyvalues block.
//-----------------------------------------------------------------------------
struct asw_item_scriptfile_data : public item_scriptfile_data
{
	// ---------------------------------------------
	// Weapon data (damage, rate of fire, etc)
	// ---------------------------------------------
	// this is the unmodified base damage of the weapon per shot
	float			m_flDamage;

	// the base rate of fire for this weapon
	float			m_flFireRate;

	// if the weapon fires multiple shots per fire (e.g. shotgun), this is where that number is defined
	int				m_iNumPellets;

	// the base maximum number of bulets that are contained in this weapon's clip (also defined the default clip size) 
	int				m_iMaxClip1;

	// the base time it takes to reload this weapon
	float			m_flReloadTime;

	// the base burn damage for weapons (flamethrower)
	float m_flBurnDamage;

	// the base duration that this weapon makes its enemy burn for
	float m_flBurnDuration;

	// the base arc damage this does if it has electrical arc built in
	float m_flElectricDamage;

	// whether this weapon freezes by default
	int m_iBaseFreezing;

	// whether this weapon pierces by default
	int m_iBasePiercing;

	// whether this weapon explodes by default
	int m_iBaseExploding;

	// the armor value (for armor)
	int m_iBaseArmorValue;

	// This melee attack is triggered when this weapon is used (suit abilities only)
	const char		*m_pszTriggeredMeleeAttack;

	// marine level required to use this weapon
	int				m_iRequiredLevel;

	// ---------------------------------------------
	// Display related data
	// ---------------------------------------------
	// the skin that should be used to the inventory or "world" model, not the player model
	int				m_iInventoryModelSkin;
	// the skin that should be used on the item when the player is weilding it
	int				m_iPlayerModelSkin;
	// The particle system name that should be used for muzzle flashes
	const char	*m_pszMuzzleEffectName;
	// The particle system name that should be used for tracers
	const char	*m_pszTracerEffectName;
	// body group hiding
	const char	*m_pszHideBodygroup[ HIDDEN_BODYGROUPS_PER_ITEM ];

	// ---------------------------------------------
	// Item classification
	// ---------------------------------------------
	bool			m_bIsAmmo;
	bool			m_bIsWeapon;
	bool			m_bIsSuitAbility;
	bool			m_bIsSuitUpgrade;	
	bool			m_bIsQuestItem;
	bool			m_bIsMeleeWeapon;
	bool			m_bUsableByClass[ NUM_MARINE_CLASSES ];
};

//-----------------------------------------------------------------------------
// Purpose: An item that knows how to read itself from a datafile, describe itself to the user,
//			and serialize itself between Servers, Clients, and Steam.
//-----------------------------------------------------------------------------
class CASWScriptCreatedItem : public CScriptCreatedItem
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	DECLARE_CLASS( CASWScriptCreatedItem, CScriptCreatedItem );
#endif

public:
	// Get the static data contained in this attribute's definition
	asw_item_scriptfile_data	*GetASWStaticData( void );

	float		GetBaseDamage( void );
	// Return the unmodified rate of fire for the weapon
	float		GetBaseFireRate( void );
	// Return the number of pellets this weapon fires per shots (e.g. shotguns)
	int			GetBaseNumPellets( void );
	// Return the base max clip 1 for this weapon
	int			GetBaseMaxClip1( void );
	// Return the time it takes for this weapon to reload
	float		GetBaseReloadTime( void );
	// Return the base burn damage for weapons (flamethrower)
	float		GetBaseBurnDamage( void );
	// Return the base duration that this weapon makes its enemy burn for
	float		GetBaseBurnDuration( void );
	// Return the base arc damage this does if it has electrical arc built in
	float		GetBaseElectricDamage( void );
	// Return whether this weapon freezes by default
	int			GetBaseFreezing( void );
	// Return whether this weapon pierces by default
	int			GetBasePiercing( void );
	// whether this weapon explodes by default
	int			GetBaseExploding( void );

	// gets the base armor value
	int			GetBaseArmorValue( void );

	// Return the skin that the inventory model should use
	int			GetInventoryModelSkin( void );
	// Return the skin that the item model should use when weilded by the player
	int			GetPlayerModelSkin( void );
	// Return the particle effect name used for muzzle flashes
	const char *GetMuzzleEffectName( void );
	// Return the particle effect name used for tracers
	const char *GetTracerEffectName( void );
	// Return the bodygroup to hide when this item is equipped
	const char *GetHiddenBodyGroup( int i );

	// Return the min marine level to use this item
	int			GetRequiredLevel( void );

	// Get the cost of the item
	int			GetItemCost( bool bIsInStore );

	// helpers for determining if marine can use this item
	bool		IsUsableByMarineClass( ASW_Marine_Class marineClass );
	bool		IsUsableByMarineClass( CASW_Marine *pMarine );
	bool		IsUsableByMarineClass( CASW_Marine_Resource *pMarine );
	bool		IsUsableByMarineClass( CASW_Marine_Profile *pMarine );

	// CLASSIFICATION
	// Is this item ammo?
	bool	IsAmmo( void );
	// Is this item a weapon?
	bool	IsWeapon( void );
	// Is this item a suit ability?
	bool	IsSuitAbility( void );
	// Is this item a suit upgrade (armor)?
	bool	IsSuitUpgrade( void );
	// Is this item a quest itme?
	bool	IsQuestItem( void );
	// Is this item a melee weapon?
	bool	IsMeleeWeapon( void );
};

#endif // ASW_PERSISTENT_ITEMS_H
