#ifndef _INCLUDED_ASW_SUIT_TECH_BACK_H
#define _INCLUDED_ASW_SUIT_TECH_BACK_H
#pragma once

#include "asw_suit_upgrade_shared.h"
#ifdef CLIENT_DLL
	#define CASW_Suit_Tech_Back C_ASW_Suit_Tech_Back
#endif

// Tech's back unit also contains his drone pet

class CASW_Suit_Tech_Back : public CASW_Suit_Upgrade
{
public:
	DECLARE_CLASS( CASW_Suit_Tech_Back, CASW_Suit_Upgrade );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CASW_Suit_Tech_Back();
	virtual ~CASW_Suit_Tech_Back();

#ifdef GAME_DLL
	virtual void Equip( CBaseCombatCharacter *pOwner );
	virtual void DestroyPet();
#endif
};


#endif /* _INCLUDED_ASW_SUIT_TECH_BACK_H */
