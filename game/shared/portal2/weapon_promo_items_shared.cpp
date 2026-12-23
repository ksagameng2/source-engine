//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "weapon_promo_items_shared.h"


// HELMET BALL

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPromoHelmetBall, DT_WeaponPromoHelmetBall )

#ifndef CLIENT_DLL
	BEGIN_NETWORK_TABLE( CWeaponPromoHelmetBall, DT_WeaponPromoHelmetBall )
	END_NETWORK_TABLE()

	BEGIN_DATADESC( CWeaponPromoHelmetBall )
	END_DATADESC()
#else
	BEGIN_NETWORK_TABLE( C_WeaponPromoHelmetBall, DT_WeaponPromoHelmetBall )
	END_NETWORK_TABLE()

	BEGIN_PREDICTION_DATA( C_WeaponPromoHelmetBall )
	END_PREDICTION_DATA()
#endif

#ifndef CLIENT_DLL
	LINK_ENTITY_TO_CLASS( weapon_promo_helmet_ball, CWeaponPromoHelmetBall );
#else
	LINK_ENTITY_TO_CLASS( weapon_promo_helmet_ball, C_WeaponPromoHelmetBall );
#endif
PRECACHE_WEAPON_REGISTER( weapon_promo_helmet_ball );


CWeaponPromoHelmetBall::CWeaponPromoHelmetBall( void )
{
	AddEffects( EF_NOSHADOW );
}

// HELMET EGG

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPromoHelmetEgg, DT_WeaponPromoHelmetEgg )

#ifndef CLIENT_DLL
	BEGIN_NETWORK_TABLE( CWeaponPromoHelmetEgg, DT_WeaponPromoHelmetEgg )
	END_NETWORK_TABLE()

	BEGIN_DATADESC( CWeaponPromoHelmetEgg )
	END_DATADESC()
#else
	BEGIN_NETWORK_TABLE( C_WeaponPromoHelmetEgg, DT_WeaponPromoHelmetEgg )
	END_NETWORK_TABLE()

	BEGIN_PREDICTION_DATA( C_WeaponPromoHelmetEgg )
	END_PREDICTION_DATA()
#endif

#ifndef CLIENT_DLL
	LINK_ENTITY_TO_CLASS( weapon_promo_helmet_egg, CWeaponPromoHelmetEgg );
#else
	LINK_ENTITY_TO_CLASS( weapon_promo_helmet_egg, C_WeaponPromoHelmetEgg );
#endif
PRECACHE_WEAPON_REGISTER( weapon_promo_helmet_egg );


CWeaponPromoHelmetEgg::CWeaponPromoHelmetEgg( void )
{
	AddEffects( EF_NOSHADOW );
}


// ANTENNA BALL

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPromoAntennaBall, DT_WeaponPromoAntennaBall )

#ifndef CLIENT_DLL
	BEGIN_NETWORK_TABLE( CWeaponPromoAntennaBall, DT_WeaponPromoAntennaBall )
	END_NETWORK_TABLE()

	BEGIN_DATADESC( CWeaponPromoAntennaBall )
	END_DATADESC()
#else
	BEGIN_NETWORK_TABLE( C_WeaponPromoAntennaBall, DT_WeaponPromoAntennaBall )
	END_NETWORK_TABLE()

	BEGIN_PREDICTION_DATA( C_WeaponPromoAntennaBall )
	END_PREDICTION_DATA()
#endif

#ifndef CLIENT_DLL
	LINK_ENTITY_TO_CLASS( weapon_promo_antenna_ball, CWeaponPromoAntennaBall );
#else
	LINK_ENTITY_TO_CLASS( weapon_promo_antenna_ball, C_WeaponPromoAntennaBall );
#endif
PRECACHE_WEAPON_REGISTER( weapon_promo_antenna_ball );


CWeaponPromoAntennaBall::CWeaponPromoAntennaBall( void )
{
}


// ANTENNA EGG

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPromoAntennaEgg, DT_WeaponPromoAntennaEgg )

#ifndef CLIENT_DLL
	BEGIN_NETWORK_TABLE( CWeaponPromoAntennaEgg, DT_WeaponPromoAntennaEgg )
	END_NETWORK_TABLE()

	BEGIN_DATADESC( CWeaponPromoAntennaEgg )
	END_DATADESC()
#else
	BEGIN_NETWORK_TABLE( C_WeaponPromoAntennaEgg, DT_WeaponPromoAntennaEgg )
	END_NETWORK_TABLE()

	BEGIN_PREDICTION_DATA( C_WeaponPromoAntennaEgg )
	END_PREDICTION_DATA()
#endif

#ifndef CLIENT_DLL
	LINK_ENTITY_TO_CLASS( weapon_promo_antenna_egg, CWeaponPromoAntennaEgg );
#else
	LINK_ENTITY_TO_CLASS( weapon_promo_antenna_egg, C_WeaponPromoAntennaEgg );
#endif
PRECACHE_WEAPON_REGISTER( weapon_promo_antenna_egg );


CWeaponPromoAntennaEgg::CWeaponPromoAntennaEgg( void )
{
}
