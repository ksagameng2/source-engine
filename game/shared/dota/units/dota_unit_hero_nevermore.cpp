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
#define CDOTA_Unit_Hero_Nevermore C_DOTA_Unit_Hero_Nevermore
#else
#include "dota_base_ability.h"
#endif

#include "dota\dota_particle_manager.h"

class CDOTA_Unit_Hero_Nevermore : public CDOTA_BaseNPC_Hero
{
public:
	DECLARE_CLASS( CDOTA_Unit_Hero_Nevermore, CDOTA_BaseNPC_Hero );
	DECLARE_NETWORKCLASS();
	void Spawn( void );
	void Event_Killed( const CTakeDamageInfo &info );

private:
	int m_iParticleTrailIndex;
};

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Unit_Hero_Nevermore, DT_DOTA_Unit_Hero_Nevermore )

BEGIN_NETWORK_TABLE( CDOTA_Unit_Hero_Nevermore, DT_DOTA_Unit_Hero_Nevermore )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( npc_dota_hero_nevermore, CDOTA_Unit_Hero_Nevermore );

//************************************
// Method:    Spawn
// FullName:  CDOTA_Unit_Hero_Nevermore::Spawn
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: void
//************************************
void CDOTA_Unit_Hero_Nevermore::Spawn( void )
{
	BaseClass::Spawn();

#ifdef GAME_DLL
	m_iParticleTrailIndex = GetParticleManager()->CreateParticle( "nevermore_trail", PATTACH_ABSORIGIN_FOLLOW, this );
#endif
}

//************************************
// Method:    Event_Killed
// FullName:  CDOTA_Unit_Hero_Nevermore::Event_Killed
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: const CTakeDamageInfo & info
//************************************
void CDOTA_Unit_Hero_Nevermore::Event_Killed( const CTakeDamageInfo &info )
{
#ifdef GAME_DLL
	BaseClass::Event_Killed( info );

	GetParticleManager()->DestroyParticleEffect( m_iParticleTrailIndex, false );
#endif
}



//-----------------------------------------------------------------------------
// Purpose: Nevermore's Shadowraze
//-----------------------------------------------------------------------------
class CDOTA_Ability_Nevermore_Shadowraze : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Nevermore_Shadowraze, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( nevermore_shadowraze, CDOTA_Ability_Nevermore_Shadowraze );

//-----------------------------------------------------------------------------
// Purpose: Nevermore's Necromastery
//-----------------------------------------------------------------------------
class CDOTA_Ability_Nevermore_Necromastery : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Nevermore_Necromastery, CDOTABaseAbility );

};

LINK_ENTITY_TO_CLASS( nevermore_necromastery, CDOTA_Ability_Nevermore_Necromastery );


//-----------------------------------------------------------------------------
// Purpose: Nevermore's Presence of the Dark Lord
//-----------------------------------------------------------------------------
class CDOTA_Ability_Nevermore_Presence : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Nevermore_Presence, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( nevermore_dark_lord, CDOTA_Ability_Nevermore_Presence );


//-----------------------------------------------------------------------------
// Purpose: Nevermore's Requiem of Souls
//-----------------------------------------------------------------------------
class CDOTA_Ability_Nevermore_Requiem : public CDOTABaseAbility
{
public:
	DECLARE_CLASS( CDOTA_Ability_Nevermore_Requiem, CDOTABaseAbility );
};

LINK_ENTITY_TO_CLASS( nevermore_requiem, CDOTA_Ability_Nevermore_Requiem );