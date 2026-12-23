//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
#include "dota\c_dota_item.h"
#define CDOTA_Item C_DOTA_Item
#define CDOTABaseAbility C_DOTABaseAbility
#define CDOTA_BaseNPC C_DOTA_BaseNPC
#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
#include "dota_item.h"
#endif

#include "dota\dota_particle_manager.h"


//-----------------------------------------------------------------------------
// Purpose: Gem of True Sight
//-----------------------------------------------------------------------------
class CDOTA_Item_GemOfTrueSight : public CDOTA_Item
{
public:
	DECLARE_CLASS( CDOTA_Item_GemOfTrueSight, CDOTA_Item );
	virtual const char *GetIntrinsicModifierName( void ){ return "modifier_item_gem_of_true_sight"; }
};

LINK_ENTITY_TO_CLASS( item_gem, CDOTA_Item_GemOfTrueSight );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Item_GemOfTrueSight : public CDOTA_Buff_Item
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Item_GemOfTrueSight, CDOTA_Buff_Item );
	
	void OnCreated( KeyValues *pKV );

	virtual bool IsAura( void ){ return true; }
	virtual const char *GetModifierAura( void ) { return "modifier_truesight"; }

	virtual int GetAuraSearchPattern( void ) { return FIND_GET_ALL_ENEMIES; }
	virtual int GetAuraRadius( void ) { return radius; }

private:

	int radius;
};

LINK_MODIFIER_TO_CLASS( modifier_item_gem_of_true_sight, CDOTA_Modifier_Item_GemOfTrueSight );


void CDOTA_Modifier_Item_GemOfTrueSight::OnCreated( KeyValues *pKV )
{
	BaseClass::OnCreated( pKV );

	DOTA_RETRIEVE_VALUE( radius );
}