//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef WEAPON_PROMO_ITEMS_SHARED_H
#define WEAPON_PROMO_ITEMS_SHARED_H

#ifdef _WIN32
#pragma once
#endif


#include "weapon_item_base_shared.h"


// HELMET BALL

#ifdef CLIENT_DLL
	#define CWeaponPromoHelmetBall C_WeaponPromoHelmetBall
#endif // CLIENT_DLL


class CWeaponPromoHelmetBall : public CWeaponItemBase
{
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

public:
	DECLARE_CLASS( CWeaponPromoHelmetBall, CWeaponItemBase );

	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:

	CWeaponPromoHelmetBall( void );

private:
	CWeaponPromoHelmetBall( const CWeaponPromoHelmetBall & );

};


// HELMET EGG

#ifdef CLIENT_DLL
	#define CWeaponPromoHelmetEgg C_WeaponPromoHelmetEgg
#endif // CLIENT_DLL


class CWeaponPromoHelmetEgg : public CWeaponItemBase
{
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

public:
	DECLARE_CLASS( CWeaponPromoHelmetEgg, CWeaponItemBase );

	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:

	CWeaponPromoHelmetEgg( void );

private:
	CWeaponPromoHelmetEgg( const CWeaponPromoHelmetEgg & );

};


// ANTENNA BALL

#ifdef CLIENT_DLL
#define CWeaponPromoAntennaBall C_WeaponPromoAntennaBall
#endif // CLIENT_DLL


class CWeaponPromoAntennaBall : public CWeaponItemBase
{
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

public:
	DECLARE_CLASS( CWeaponPromoAntennaBall, CWeaponItemBase );

	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:

	CWeaponPromoAntennaBall( void );

private:
	CWeaponPromoAntennaBall( const CWeaponPromoAntennaBall & );

};


// ANTENNA EGG

#ifdef CLIENT_DLL
#define CWeaponPromoAntennaEgg C_WeaponPromoAntennaEgg
#endif // CLIENT_DLL


class CWeaponPromoAntennaEgg : public CWeaponItemBase
{
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

public:
	DECLARE_CLASS( CWeaponPromoAntennaEgg, CWeaponItemBase );

	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:

	CWeaponPromoAntennaEgg( void );

private:
	CWeaponPromoAntennaEgg( const CWeaponPromoAntennaEgg & );

};


#endif // WEAPON_PROMO_ITEMS_SHARED_H
