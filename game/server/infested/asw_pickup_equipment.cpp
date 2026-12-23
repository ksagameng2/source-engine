#include "cbase.h"
#include "asw_pickup_equipment.h"
#include "gamerules.h"
#include "items.h"
#include "ammodef.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_weapon.h"
#include "asw_weapon_ammo_bag_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//---------------------
// Medkit
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Medkit, DT_ASW_Pickup_Weapon_Medkit)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Medkit )
END_DATADESC()

void CASW_Pickup_Weapon_Medkit::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Medkit/medkit.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Medkit::Precache( void )
{
	PrecacheModel ("models/swarm/Medkit/medkit.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_medkit, CASW_Pickup_Weapon_Medkit);
PRECACHE_REGISTER(asw_pickup_medkit);

//---------------------
// Sentry Gun Case
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Sentry, DT_ASW_Pickup_Weapon_Sentry)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Sentry )
END_DATADESC()

void CASW_Pickup_Weapon_Sentry::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/SentryGun/sentryguncase.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Sentry::Precache( void )
{
	PrecacheModel ("models/swarm/SentryGun/sentryguncase.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_sentry, CASW_Pickup_Weapon_Sentry);
PRECACHE_REGISTER(asw_pickup_sentry);

//---------------------
// Ammo Bag
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Ammo_Bag, DT_ASW_Pickup_Weapon_Ammo_Bag)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Ammo_Bag )
END_DATADESC()

CASW_Pickup_Weapon_Ammo_Bag::CASW_Pickup_Weapon_Ammo_Bag()
{
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_RIFLE]=5;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_AUTOGUN]=1;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_SHOTGUN]=10;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_ASSAULT_SHOTGUN]=5;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_FLAMER]=5;
	//m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_RAILGUN]=5;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_PDW]=5;
	m_iAmmoCount[CASW_Weapon_Ammo_Bag::ASW_BAG_SLOT_PISTOL]=5;
}

void CASW_Pickup_Weapon_Ammo_Bag::Spawn( void )
{ 	
	Precache( );
	SetModel( "models/swarm/Ammo/ammobag.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Ammo_Bag::Precache( void )
{
	PrecacheModel ("models/swarm/Ammo/ammobag.mdl");
}

void CASW_Pickup_Weapon_Ammo_Bag::InitFrom(CASW_Marine* pMarine, CASW_Weapon* pWeapon)
{
	CASW_Weapon_Ammo_Bag *pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pWeapon);
	if (!pBag)
		return;
	
	// fill in the properties of the pickup
	m_iBulletsInGun = 0;
	m_iClips = 0;
	m_iSecondary = 0;

	for (int i=0;i<ASW_AMMO_BAG_SLOTS;i++)
	{
		m_iAmmoCount[i] = pBag->m_AmmoCount[i];
		pBag->m_AmmoCount.Set(i, 0);
	}
}

void CASW_Pickup_Weapon_Ammo_Bag::InitWeapon(CASW_Marine* pMarine, CASW_Weapon* pWeapon)
{
	if (!pMarine || !pWeapon)
		return;
	CASW_Weapon_Ammo_Bag *pBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pWeapon);
	if (!pBag)
		return;

	// ammo bag doesn't have normal ammo
	pWeapon->SetClip1( 0 );
	pWeapon->SetClip2( 0 );

	// equip the weapon
	pMarine->Weapon_Equip_In_Index( pWeapon, pMarine->GetWeaponPositionForPickup(GetWeaponClass()) );
	
	for (int i=0;i<ASW_AMMO_BAG_SLOTS;i++)
	{
		pBag->m_AmmoCount.Set(i, m_iAmmoCount[i]);
		m_iAmmoCount[i] = 0;
	}
}

LINK_ENTITY_TO_CLASS(asw_pickup_ammo_bag, CASW_Pickup_Weapon_Ammo_Bag);
PRECACHE_REGISTER(asw_pickup_ammo_bag);

//---------------------
// Medical Satchel
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Medical_Satchel, DT_ASW_Pickup_Weapon_Medical_Satchel)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Medical_Satchel )
END_DATADESC()

void CASW_Pickup_Weapon_Medical_Satchel::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Medkit/medicalsatchel.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Medical_Satchel::Precache( void )
{
	PrecacheModel ("models/swarm/Medkit/medicalsatchel.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_medical_satchel, CASW_Pickup_Weapon_Medical_Satchel);
PRECACHE_REGISTER(asw_pickup_medical_satchel);

//---------------------
// Stim Pack
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Stim, DT_ASW_Pickup_Weapon_Stim)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Stim )
END_DATADESC()

void CASW_Pickup_Weapon_Stim::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Stim/stim.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Stim::Precache( void )
{
	PrecacheModel ("models/swarm/Stim/stim.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_stim, CASW_Pickup_Weapon_Stim);
PRECACHE_REGISTER(asw_pickup_stim);

//---------------------
// Flares
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Flares, DT_ASW_Pickup_Weapon_Flares)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Flares )
END_DATADESC()

void CASW_Pickup_Weapon_Flares::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Flare/flarebox.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Flares::Precache( void )
{
	PrecacheModel ("models/swarm/Flare/flarebox.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_flares, CASW_Pickup_Weapon_Flares);
PRECACHE_REGISTER(asw_pickup_flares);

//---------------------
// Mines
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Mines, DT_ASW_Pickup_Weapon_Mines)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Mines )
END_DATADESC()

void CASW_Pickup_Weapon_Mines::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Mine/mine.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Mines::Precache( void )
{
	PrecacheModel ("models/swarm/Mine/mine.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_mines, CASW_Pickup_Weapon_Mines);
PRECACHE_REGISTER(asw_pickup_mines);

//---------------------
// Flashlight
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Flashlight, DT_ASW_Pickup_Weapon_Flashlight)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Flashlight )
END_DATADESC()

void CASW_Pickup_Weapon_Flashlight::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/flashlight/flashlightpickup.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Flashlight::Precache( void )
{
	PrecacheModel ("models/swarm/flashlight/flashlightpickup.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_flashlight, CASW_Pickup_Weapon_Flashlight);
PRECACHE_REGISTER(asw_pickup_flashlight);

//---------------------
// Welder
//---------------------

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Weapon_Welder, DT_ASW_Pickup_Weapon_Welder)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Pickup_Weapon_Welder )
END_DATADESC()

void CASW_Pickup_Weapon_Welder::Spawn( void )
{ 
	Precache( );
	SetModel( "models/swarm/Welder/Welder.mdl");
	BaseClass::Spawn( );
}

void CASW_Pickup_Weapon_Welder::Precache( void )
{
	PrecacheModel ("models/swarm/Welder/Welder.mdl");
}

LINK_ENTITY_TO_CLASS(asw_pickup_welder, CASW_Pickup_Weapon_Welder);
PRECACHE_REGISTER(asw_pickup_welder);