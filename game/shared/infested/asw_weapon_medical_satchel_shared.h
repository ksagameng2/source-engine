#ifndef _INCLUDED_ASW_WEAPON_MEDICAL_SATCHEL_H
#define _INCLUDED_ASW_WEAPON_MEDICAL_SATCHEL_H
#pragma once

#include "asw_weapon_ability_shared.h"
#ifdef CLIENT_DLL
	#define CASW_Weapon_Medical_Satchel C_ASW_Weapon_Medical_Satchel
#endif

#include "basegrenade_shared.h"

class CASW_Weapon_Medical_Satchel : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_Medical_Satchel, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Weapon_Medical_Satchel();
	virtual ~CASW_Weapon_Medical_Satchel();

	virtual void	PrimaryAttack();
	virtual int		GetHealAmount();
	void			GiveHealthTo( CASW_Marine *pTarget );

	virtual AbilityDeny_t CanCastAbility();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();
		
		int		GetTotalMeds();	// returns total med charges for carrying marine (checks for carrying 2 med satchels)
		bool	MedSatchelEmpty();	// returns true if there are no primary and no secondary charges in the medsatchel
		virtual float GetInfestationCureAmount();	

		virtual void HaltPersistentActivity() {};
	#else
		virtual void MouseOverEntity(C_BaseEntity *pEnt, Vector vecCrosshairAimingPos);
	#endif
};


#endif /* _INCLUDED_ASW_WEAPON_MEDICAL_SATCHEL_H */
