#include "cbase.h"
#include "asw_item_crate.h"
#include "asw_generic_emitter_entity.h"
#include "asw_marine.h"
#include "soundenvelope.h"
#include "item_creation.h"
#include "asw_weapon.h"
#include "asw_ammo.h"
#include "ammodef.h"
#include "asw_steam_items.h"
#include "item_inventory.h"
#include "asw_player.h"
#include "cvisibilitymonitor.h"
#include "asw_loot_manager.h"
#include "asw_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define CRATE_VISIBILITY_RANGE 500.0f

extern ConVar asw_random_weapons;
extern ConVar asw_persistent_marines;
extern ConVar asw_crate_health_base;
extern ConVar asw_crate_health_growth;

#define ASW_ITEM_CRATE_MODEL "models/props/crates/SupplyCrate.mdl"
//#define ASW_ITEM_CRATE_MODEL "models/swarm/crates/asw_wood_crate_big.mdl"

LINK_ENTITY_TO_CLASS( asw_item_crate, CASW_Item_Crate );
PRECACHE_REGISTER( asw_item_crate );

BEGIN_DATADESC( CASW_Item_Crate )	

END_DATADESC()

CASW_Item_Crate::CASW_Item_Crate()
{
	m_bAmmoCrate = false;
}

/*
CASW_Item_Crate::~CASW_Item_Crate()
{
}
*/

void CASW_Item_Crate::Spawn()
{
	DisableAutoFade();
	SetModelName( AllocPooledString( ASW_ITEM_CRATE_MODEL ) );
	Precache();
	SetModel( ASW_ITEM_CRATE_MODEL );
	AddSpawnFlags(SF_PHYSPROP_AIMTARGET);
	BaseClass::Spawn();
	m_nSkin = 2;

	InitHealth();
	m_takedamage = DAMAGE_YES;

	VisibilityMonitor_AddEntity( this, CRATE_VISIBILITY_RANGE, NULL, NULL );
}

void CASW_Item_Crate::OnDifficultyChanged( int iDifficulty )
{
	InitHealth();
}

void CASW_Item_Crate::InitHealth()
{
	m_iHealth = asw_crate_health_base.GetInt();
	const float flHealthGrowth = asw_crate_health_growth.GetFloat();
	m_iHealth = m_iHealth + m_iHealth * flHealthGrowth * ( ASWGameRules()->GetMissionDifficulty() - 1 );
	SetMaxHealth( m_iHealth );
}

void CASW_Item_Crate::Precache()
{
	PrecacheModel( ASW_ITEM_CRATE_MODEL );
	SetModel( ASW_ITEM_CRATE_MODEL );

	BaseClass::Precache();
}

int CASW_Item_Crate::OnTakeDamage( const CTakeDamageInfo &info )
{
	if (info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE)
	{
		CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
		if (pMarine)
			pMarine->HurtJunkItem(this, info);
	}
		
	int iResult = BaseClass::OnTakeDamage(info);

	return iResult;
}

static char const *s_AmmoPickups[]={
	"asw_ammo_rifle",
	"asw_ammo_autogun",
	"asw_ammo_shotgun",
	"asw_ammo_fuel",
	"asw_ammo_railgun",
	"asw_ammo_pistol",
	"asw_ammo_pdw",
	"asw_ammo_explosive",
};

void CASW_Item_Crate::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	// Fire event
	IGameEvent * event = gameeventmanager->CreateEvent( "crate_broken" );
	if ( event )
	{
		CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>( info.GetAttacker() );
		CASW_Player *pPlayer = NULL;

		if ( pMarine )
		{
			pPlayer = pMarine->GetCommander();
		}

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );

		gameeventmanager->FireEvent( event );
	}

	ASWLootManager()->SpawnLoot( this, info );
}
