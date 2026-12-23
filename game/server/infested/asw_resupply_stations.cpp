#include "cbase.h"
#include "asw_resupply_stations.h"
#include "asw_marine.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_marine_speech.h"
#include "asw_gamerules.h"
#include "asw_util_shared.h"
#include "asw_objective_escape.h"
#include "asw_mission_manager.h"

#include "asw_ammodef.h"
#include "asw_ammo.h"
#include "asw_weapon.h"
#include "cvisibilitymonitor.h"

#include "asw_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define USABLE_VISIBILITY_RANGE 500.0f


LINK_ENTITY_TO_CLASS( trigger_asw_resupply_volume, CASW_Marine_Resupply_Volume );

BEGIN_DATADESC( CASW_Marine_Resupply_Volume )	
	DEFINE_KEYFIELD( m_nResupplyType, FIELD_INTEGER, "ResupplyType" ),
	DEFINE_FUNCTION(HealThink),
	DEFINE_FUNCTION(AmmoThink)
END_DATADESC()


ConVar asw_trigger_resupply_heal_time("asw_trigger_resupply_max_time", "5.0f", FCVAR_CHEAT , "The length of time it takes a resupply trigger to fully resupply a marine.");

#define CASW_Marine_Resupply_Volume_THINK_INTERVAL 1.0f

CASW_Marine_Resupply_Volume::CASW_Marine_Resupply_Volume() : m_Marines(4,1) 
{}

void CASW_Marine_Resupply_Volume::AddMarine(CASW_Marine *pMarine)
{
	Assert(pMarine);
	if ( m_Marines.HasElement(pMarine) )
	{
		AssertMsg2(false, "Double-added %s to %s\n",
			pMarine->GetDebugName(), GetDebugName() );
		return;
	}

	m_Marines.AddToTail( pMarine );


	SetThink( GetThinkFunction() );
	SetNextThink( fpmax( gpGlobals->curtime, GetNextThink() + CASW_Marine_Resupply_Volume_THINK_INTERVAL ) );

}

void CASW_Marine_Resupply_Volume::RemoveMarine(CASW_Marine *pMarine)
{
	int idx = m_Marines.Find( pMarine );
	if ( idx < 0 )
	{
		AssertMsg2( false, "Tried to remove %s from %s but it wasn't there\n",
			pMarine->GetDebugName(), GetDebugName() );
		return;
	}

	m_Marines.FastRemove( idx );
	// Stop thinking if we've run out of marines
	if ( m_Marines.Count() == 0 )
	{
		SetThink( NULL );
	}
}

void CASW_Marine_Resupply_Volume::StartTouch( CBaseEntity *pOther )
{
	if (PassesTriggerFilters(pOther))
	{
		AddMarine( assert_cast<CASW_Marine *>(pOther) );
	}
}

void CASW_Marine_Resupply_Volume::EndTouch( CBaseEntity *pOther )
{
	if (PassesTriggerFilters(pOther))
	{
		RemoveMarine( assert_cast<CASW_Marine *>(pOther) );
	}
}

bool CASW_Marine_Resupply_Volume::PassesTriggerFilters(CBaseEntity *pOther)
{
	return CASW_Marine::IsMarine(pOther);
}


void CASW_Marine_Resupply_Volume::HealThink() RESTRICT
{
	for ( int i = 0 ; i < m_Marines.Count() ; ++i )
	{
		CASW_Marine *pMarine = m_Marines[i];
		if ( pMarine->GetHealth() < pMarine->GetMaxHealth() )
		{
			pMarine->AddSlowHeal( pMarine->GetMaxHealth() / asw_trigger_resupply_heal_time.GetFloat(), 1.f/CASW_Marine_Resupply_Volume_THINK_INTERVAL, NULL );
		}
	}

	SetNextThink( gpGlobals->curtime + CASW_Marine_Resupply_Volume_THINK_INTERVAL );
}

// drop ammo on the marine's head
static void ResupplyAmmoToMarine( CASW_Marine *pMarine, int nAmmoType )
{
	// how much ammo does this marine need?
	int nAmmoNeeded = GetAmmoDef()->MaxCarry( nAmmoType, pMarine ) - pMarine->GetAmmoCount( nAmmoType ) ;

	if ( nAmmoNeeded > 0 )
	{
		// figure out how much ammo to actually give based on the heal interval
		float flMaxClipsPerSecond = GetAmmoDef()->MaxCarry( nAmmoType, pMarine ) / asw_trigger_resupply_heal_time.GetFloat();
		float flMaxClipsPerInterval = flMaxClipsPerSecond * CASW_Marine_Resupply_Volume_THINK_INTERVAL;
		// to deal with fractional clips per interval, add an additional number that varies between 0 and 1 depending 
		// on where we are in the cycle; then truncated, it'll provide the appropriate "cents" to skip one interval
		// and hit the next
		flMaxClipsPerInterval += fmodf( gpGlobals->curtime, CASW_Marine_Resupply_Volume_THINK_INTERVAL ) / CASW_Marine_Resupply_Volume_THINK_INTERVAL;
		nAmmoNeeded = fpmin( nAmmoNeeded, flMaxClipsPerInterval );

		CASW_Ammo *pAmmo = CASW_Ammo::CreateAmmoFromAmmoType( nAmmoType );

		if ( pAmmo )
		{
			pAmmo->SetClips( nAmmoNeeded );
			pAmmo->SetAbsOrigin( pMarine->GetAbsOrigin() /*+ Vector( 0, 0, 12.f  )*/ );
			pAmmo->m_bSpawnDelayDenyPickup = false;
		}
		else
		{
			AssertMsg1( false, "Couldn't make a %s\n", GetASWAmmoDef()->GetAmmoClassname( nAmmoType ) );
		}
	}
}

void CASW_Marine_Resupply_Volume::AmmoThink() RESTRICT
{
	for ( int i = 0 ; i < m_Marines.Count() ; ++i )
	{
		CASW_Marine *pMarine = m_Marines[i];
		for (int k=0;k<CASW_Marine::MAX_MARINE_CARRIED_WEAPONS;k++)
		{
			CASW_Weapon *pWeapon = pMarine->GetASWWeapon(k);
			if (!pWeapon)
				continue;

			// refill bullets in the gun
			pWeapon->m_iClip1 = pWeapon->GetMaxClip1();
			pWeapon->m_iClip2 = pWeapon->GetMaxClip2();

			ResupplyAmmoToMarine( pMarine, pWeapon->GetPrimaryAmmoType() );
			// ResupplyAmmoToMarine( pMarine, pWeapon->GetSecondaryAmmoType() );

			/*
			// give the marine a load of ammo of that type
			pMarine->GiveAmmo(10000, pWeapon->GetPrimaryAmmoType());
			pMarine->GiveAmmo(10000, pWeapon->GetSecondaryAmmoType());
			*/
		}
	}

	// do not think again, is instant healing for now	
	SetNextThink( gpGlobals->curtime + CASW_Marine_Resupply_Volume_THINK_INTERVAL );
}

void CASW_Marine_Resupply_Volume::Spawn( void )
{
	BaseClass::Spawn();

	InitTrigger();

	if ( !IsCert() )
	{
		if ( m_nResupplyType < 0 || m_nResupplyType >= kRESUPPLYTYPE_MAX )
		{
			AssertMsg2( false, "Trigger %s has invalid resupply type %d!\n",
				GetDebugName(), m_nResupplyType );
			Warning( "Trigger %s has invalid resupply type %d!\n",	GetDebugName(), m_nResupplyType );
		}
	}
}

CASW_Marine_Resupply_Volume::ThinkFuncPtr_t CASW_Marine_Resupply_Volume::GetThinkFunction()
{
	switch ( m_nResupplyType )
	{
	case kHEALTH:
	{
		return &CASW_Marine_Resupply_Volume::HealThink;
	}
	case kAMMO:
	{
		return &CASW_Marine_Resupply_Volume::AmmoThink;
	}
	default:
	{
		Warning( "Trigger %s has invalid resupply type %d!\n",	GetDebugName(), m_nResupplyType );
		return NULL;
	}
	}
}




LINK_ENTITY_TO_CLASS( asw_resupply_object, CASW_Marine_Resupply_Object );

BEGIN_DATADESC( CASW_Marine_Resupply_Object )	
END_DATADESC()


IMPLEMENT_SERVERCLASS_ST(CASW_Marine_Resupply_Object, DT_ASW_Marine_Resupply_Object)
END_SEND_TABLE()


CASW_Marine_Resupply_Object::CASW_Marine_Resupply_Object() : m_nResupplyType(CASW_Marine_Resupply_Object::kAMMO)
{

}

bool CASW_Marine_Resupply_Object::IsUsable(CBaseEntity *pUser)
{
	const CASW_Marine *pMarine = assert_cast<CASW_Marine *>(pUser);
	return !IsFullOfAmmo( pMarine ) && pUser->GetAbsOrigin().DistToSqr(GetAbsOrigin()) < (ASW_MARINE_USE_RADIUS*ASW_MARINE_USE_RADIUS);
}

bool CASW_Marine_Resupply_Object::RequirementsMet(CBaseEntity *pUser)
{
	return true;
}

void CASW_Marine_Resupply_Object::ActivateUseIcon( CASW_Player* pPlayer )
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	Resupply( pMarine );

	// not a persistent use object for now
	// pMarine->StartUsing(this);
}

void CASW_Marine_Resupply_Object::MarineStartedUsing( CASW_Marine* pMarine )
{
	AssertMsg(false, "CASW_Marine_Resupply_Object::MarineStartedUsing() shouldn't be called." );
}

void CASW_Marine_Resupply_Object::MarineStoppedUsing( CASW_Marine* pMarine )
{
	AssertMsg(false, "CASW_Marine_Resupply_Object::MarineStoppedUsing() shouldn't be called." );
}

void CASW_Marine_Resupply_Object::MarineUsing( CASW_Marine* pMarine, float fDeltaTime )
{
	AssertMsg2(false, "CASW_Marine_Resupply_Object::MarineStoppedUsing(%s,%.2f) shouldn't be called.",
		pMarine->GetDebugName(), fDeltaTime );
}

bool CASW_Marine_Resupply_Object::NeedsLOSCheck()
{
	return false;
}

void CASW_Marine_Resupply_Object::Resupply( CASW_Marine *pMarine )
{
	AssertMsg( m_nResupplyType == kAMMO, "Resupply types other than ammo not currently supported by CASW_Marine_Resupply_Object" );

	for ( int k = 0; k < CASW_Marine::MAX_MARINE_CARRIED_WEAPONS; k++ )
	{
		CASW_Weapon * RESTRICT pWeapon = pMarine->GetASWWeapon( k );
		if ( !pWeapon )
			continue;

		// refill bullets in the gun
		pWeapon->m_iClip1 = pWeapon->GetMaxClip1();
		pWeapon->m_iClip2 = pWeapon->GetMaxClip2();

		const int nAmmoType = pWeapon->GetPrimaryAmmoType();
		// how much ammo does this marine need?
		int nAmmoNeeded = GetAmmoDef()->MaxCarry( nAmmoType, pMarine ) - pMarine->GetAmmoCount( nAmmoType ) ;

		if ( nAmmoNeeded > 0 )
		{
#if 0	// code to support forcing the player to hold down E over time (not presently done):
			// figure out how much ammo to actually give based on the heal interval
			float flMaxClipsPerSecond = GetAmmoDef()->MaxCarry( nAmmoType, pMarine ) / asw_trigger_resupply_heal_time.GetFloat();
			float flMaxClipsPerInterval = flMaxClipsPerSecond * CASW_Marine_Resupply_Volume_THINK_INTERVAL;
			// to deal with fractional clips per interval, add an additional number that varies between 0 and 1 depending 
			// on where we are in the cycle; then truncated, it'll provide the appropriate "cents" to skip one interval
			// and hit the next
			flMaxClipsPerInterval += fmodf( gpGlobals->curtime, CASW_Marine_Resupply_Volume_THINK_INTERVAL ) / CASW_Marine_Resupply_Volume_THINK_INTERVAL;
			nAmmoNeeded = fpmin( nAmmoNeeded, flMaxClipsPerInterval );
#endif

			CASW_Ammo *pAmmo = CASW_Ammo::CreateAmmoFromAmmoType( nAmmoType );

			if ( pAmmo )
			{
				pAmmo->SetClips( nAmmoNeeded );
				pAmmo->SetAbsOrigin( pMarine->GetAbsOrigin() /*+ Vector( 0, 0, 12.f  )*/ );
				pAmmo->m_bSpawnDelayDenyPickup = false;
			}
			else
			{
				AssertMsg1( false, "Couldn't make a %s\n", GetASWAmmoDef()->GetAmmoClassname( nAmmoType ) );
			}
		}
	}

	// Fire event
	IGameEvent * event = gameeventmanager->CreateEvent( "resupply_object_used" );
	if ( event )
	{
		CASW_Player *pPlayer = pMarine->GetCommander();

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", entindex() );

		gameeventmanager->FireEvent( event );
	}
}

bool CASW_Marine_Resupply_Object::IsFullOfAmmo( const CASW_Marine *pMarine )
{
	for (int k=0;k<CASW_Marine::MAX_MARINE_CARRIED_WEAPONS;k++)
	{
		CASW_Weapon * RESTRICT pWeapon = pMarine->GetASWWeapon(k);
		if (!pWeapon)
			continue;

		const int nAmmoType = pWeapon->GetPrimaryAmmoType();
		if ( pWeapon->m_iClip1					< pWeapon->GetMaxClip1() ||
			 pWeapon->m_iClip2					< pWeapon->GetMaxClip2() ||
			 pMarine->GetAmmoCount( nAmmoType ) < GetAmmoDef()->MaxCarry( nAmmoType, pMarine ) 	)
		{
			 return false;
		}
	}

	return true;
}

void CASW_Marine_Resupply_Object::Spawn()
{
	DisableAutoFade();
	Precache();
	BaseClass::Spawn();
	SetSolid( SOLID_VPHYSICS );

	VisibilityMonitor_AddEntity( this, USABLE_VISIBILITY_RANGE, NULL, NULL );
}