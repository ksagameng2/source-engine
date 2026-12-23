#include "cbase.h"
#include "asw_ammo_drop_shared.h"
#include "ammodef.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool CASW_Ammo_Drop_Shared::ms_bAmmoCostInitiated = false;
int CASW_Ammo_Drop_Shared::ms_iAmmoType[ASW_AMMO_DROP_TYPE_COUNT];
int CASW_Ammo_Drop_Shared::ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_COUNT];

#define AMMO_COST_INVALID 9999

int CASW_Ammo_Drop_Shared::GetAmmoUnitCost( int iAmmoType )
{
	if ( !ms_bAmmoCostInitiated )
	{
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_RIFLE] = GetAmmoDef()->Index("ASW_R");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_AUTOGUN] = GetAmmoDef()->Index("ASW_AG");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_SHOTGUN] = GetAmmoDef()->Index("ASW_SG");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_ASSAULT_SHOTGUN] = GetAmmoDef()->Index("ASW_ASG");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_FLAMER] = GetAmmoDef()->Index("ASW_F");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_RAILGUN] = GetAmmoDef()->Index("ASW_RG");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_PDW] = GetAmmoDef()->Index("ASW_PDW");
		ms_iAmmoType[ASW_AMMO_DROP_TYPE_PISTOL] = GetAmmoDef()->Index("ASW_P");

		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_RIFLE] = 20;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_AUTOGUN] = 100;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_SHOTGUN] = 10;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_ASSAULT_SHOTGUN] = 20;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_FLAMER] = 20;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_RAILGUN] = 20;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_PDW] = 20;
		ms_iAmmoUnitCost[ASW_AMMO_DROP_TYPE_PISTOL] = 20;

		ms_bAmmoCostInitiated = true;
	}

	for ( int i = 0; i < ASW_AMMO_DROP_TYPE_COUNT; i++ )
	{
		if ( iAmmoType == ms_iAmmoType[i] )
		{
			return ms_iAmmoUnitCost[i];
		}
	}

	Assert(false);
	return AMMO_COST_INVALID;
}
