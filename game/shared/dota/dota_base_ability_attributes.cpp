//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
	#include "dota\c_dota_base_ability.h"
	#define CDOTABaseAbility C_DOTABaseAbility
	#define CDOTA_BaseNPC C_DOTA_BaseNPC
	#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
	#include "dota_base_ability.h"
#endif

//-----------------------------------------------------------------------------
// Purpose: Attribute Bonus
//-----------------------------------------------------------------------------
class CDOTA_Ability_AttributeBonus : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_AttributeBonus, CDOTABaseAbility );
	virtual void OnUpgrade( void );
};

LINK_ENTITY_TO_CLASS( attribute_bonus, CDOTA_Ability_AttributeBonus );

//-----------------------------------------------------------------------------
// Purpose: CDOTA_Ability_AttributeBonus::OnUpgrade
//-----------------------------------------------------------------------------
void CDOTA_Ability_AttributeBonus::OnUpgrade( void )
{
	BaseClass::OnUpgrade();

#ifdef GAME_DLL
	if ( GetCaster()->IsHero() )
	{
		float flBonus = GetSpecialValueFor( "attribute_bonus_per_level" );

		((CDOTA_BaseNPC_Hero*)GetCaster())->ModifyStrength( flBonus );
		((CDOTA_BaseNPC_Hero*)GetCaster())->ModifyAgility( flBonus );
		((CDOTA_BaseNPC_Hero*)GetCaster())->ModifyIntellect( flBonus );
	}
#endif
}

