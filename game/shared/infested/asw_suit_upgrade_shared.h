#ifndef _INCLUDED_ASW_SUIT_UPGRADE_H
#define _INCLUDED_ASW_SUIT_UPGRADE_H
#pragma once

#ifdef CLIENT_DLL
	#include "c_asw_weapon.h"
	#define CASW_Suit_Upgrade C_ASW_Suit_Upgrade
#else
	#include "asw_weapon.h"
#endif

#include "basegrenade_shared.h"

// Suit upgrades are passive items that get plugged into one of your X suit slots.

class CASW_Suit_Upgrade : public CASW_Weapon
{
public:
	DECLARE_CLASS( CASW_Suit_Upgrade, CASW_Weapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Suit_Upgrade();
	virtual ~CASW_Suit_Upgrade();

	virtual int ASW_SelectWeaponActivity(int idealActivity);
	virtual bool WeaponShouldProvideAttributes();
	virtual void Spawn();

	#ifndef CLIENT_DLL
		virtual void InitWeaponVisibility();
	#else
		virtual void OnDataChanged( DataUpdateType_t updateType );
		virtual bool ShouldDraw();

		// suit pieces don't want to change skin from quality
		virtual void QualityVisualization() { }
	#endif

	virtual bool IsOffensiveWeapon() { return false; }
	virtual bool ASWCanBeSelected() { return false; }

	int m_iOnlyDrawWhenSlotIsEmpty;
};


#endif /* _INCLUDED_ASW_SUIT_UPGRADE_H */
