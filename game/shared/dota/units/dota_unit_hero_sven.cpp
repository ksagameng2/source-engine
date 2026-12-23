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
#define CDOTA_Unit_Hero_Sven C_DOTA_Unit_Hero_Sven
#else
#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"

class CDOTA_Unit_Hero_Sven : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Sven, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Sven, DT_DOTA_Unit_Hero_Sven )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Sven, DT_DOTA_Unit_Hero_Sven )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_sven, CDOTA_Unit_Hero_Sven );

//-----------------------------------------------------------------------------
// Purpose: Sven's Storm Bolt
//-----------------------------------------------------------------------------
class CDOTA_Ability_Sven_StormBolt : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Sven_StormBolt, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( sven_storm_bolt, CDOTA_Ability_Sven_StormBolt );

//-----------------------------------------------------------------------------
// Purpose: Sven's Great Cleave
//-----------------------------------------------------------------------------
class CDOTA_Ability_Sven_GreatCleave : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Sven_GreatCleave, CDOTABaseAbility );

};

LINK_ENTITY_TO_CLASS( sven_great_cleave, CDOTA_Ability_Sven_GreatCleave );

//-----------------------------------------------------------------------------
// Purpose: Sven's Warcry
//-----------------------------------------------------------------------------
class CDOTA_Ability_Sven_Warcry : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Sven_Warcry, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( sven_warcry, CDOTA_Ability_Sven_Warcry );

//-----------------------------------------------------------------------------
// Purpose: Sven's God's Strength
//-----------------------------------------------------------------------------
class CDOTA_Ability_Sven_GodsStrength : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Sven_GodsStrength, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( sven_gods_strength, CDOTA_Ability_Sven_GodsStrength );