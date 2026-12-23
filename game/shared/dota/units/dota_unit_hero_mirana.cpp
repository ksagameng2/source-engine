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
#define CDOTA_Unit_Hero_Mirana C_DOTA_Unit_Hero_Mirana
#else
#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"

class CDOTA_Unit_Hero_Mirana : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Mirana, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Mirana, DT_DOTA_Unit_Hero_Mirana )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Mirana, DT_DOTA_Unit_Hero_Mirana )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_mirana, CDOTA_Unit_Hero_Mirana );

//-----------------------------------------------------------------------------
// Purpose: Mirana's Starfall
//-----------------------------------------------------------------------------
class CDOTA_Ability_Mirana_Starfall : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Mirana_Starfall, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( mirana_starfall, CDOTA_Ability_Mirana_Starfall );

//-----------------------------------------------------------------------------
// Purpose: Mirana's Arrow
//-----------------------------------------------------------------------------
class CDOTA_Ability_Mirana_Arrow : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Mirana_Arrow, CDOTABaseAbility );

};

LINK_ENTITY_TO_CLASS( mirana_arrow, CDOTA_Ability_Mirana_Arrow );

//-----------------------------------------------------------------------------
// Purpose: Mirana's Leap
//-----------------------------------------------------------------------------
class CDOTA_Ability_Mirana_Leap : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Mirana_Leap, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( mirana_leap, CDOTA_Ability_Mirana_Leap );

//-----------------------------------------------------------------------------
// Purpose: Mirana's Moonlight Shadow (invisibility)
//-----------------------------------------------------------------------------
class CDOTA_Ability_Mirana_MoonlightShadow : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Mirana_MoonlightShadow, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( mirana_invis, CDOTA_Ability_Mirana_MoonlightShadow );