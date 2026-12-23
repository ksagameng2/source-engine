#include "cbase.h"
#include "asw_suit_tech_back.h"
#include "asw_weapon_parse.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_pet.h"
#include "asw_persistent_items.h"
#endif
#include "asw_marine_profile.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( suit_tech_back, CASW_Suit_Tech_Back );
PRECACHE_WEAPON_REGISTER( suit_tech_back );

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Suit_Tech_Back, DT_ASW_Suit_Tech_Back )

BEGIN_NETWORK_TABLE( CASW_Suit_Tech_Back, DT_ASW_Suit_Tech_Back )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Suit_Tech_Back )
END_PREDICTION_DATA()

#define ASW_PET_CLASS "asw_pet"

CASW_Suit_Tech_Back::CASW_Suit_Tech_Back()
{
	
}


CASW_Suit_Tech_Back::~CASW_Suit_Tech_Back()
{

}

#ifdef GAME_DLL
void CASW_Suit_Tech_Back::Equip( CBaseCombatCharacter *pOwner )
{
	CASW_Marine *pMarine = static_cast<CASW_Marine*>( pOwner );
	if ( !pMarine )
		return;
	
	// don't summon a pet if this backpack isn't in the worn slots
	int iInventoryPosition = pMarine->GetWeaponIndex( this );
	if ( iInventoryPosition < GetStartInventorySuitUpgradeSlot() || iInventoryPosition > GetEndInventorySuitUpgradeSlot() )
		return;

	DestroyPet();

	CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
	if ( !pProfile )
		return;
	CASW_Pet *pPet = dynamic_cast< CASW_Pet* >( CreateEntityByName( ASW_PET_CLASS ) );
	if ( !pPet )
	{
		Warning( "Bad pet class: %s\n", ASW_PET_CLASS );
		return;
	}	

	// set pet attributes
	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem && pItem->IsValid() )
	{	
		// TODO: apply these attrib hooks when the pet actually fires, so temporary buffs can affect them
		float flDamage = pItem->GetBaseDamage();
		CALL_ATTRIB_HOOK_FLOAT( flDamage, mod_pet_damage );
		pPet->SetFireDamage( flDamage );

		float flInterval = pItem->GetBaseFireRate();
		CALL_ATTRIB_HOOK_FLOAT( flInterval, mod_pet_fire_rate );
		pPet->SetFireInterval( flInterval );

		pPet->SetLevel( pItem->GetItemLevel() );
	}
	pPet->SetAbsOrigin( pMarine->GetAbsOrigin() + Vector( 0, 0, 200 ) );
	//DispatchParticleEffect( "res_circ_converge", PATTACH_ABSORIGIN_FOLLOW, pPet );
	pPet->Spawn();
	pPet->Activate();
	pPet->SetOwnerEntity( pMarine );
	pMarine->SetPet( pPet );
	pPet->EmitSound( "ASW_Sentry.Deploy" );
}

void CASW_Suit_Tech_Back::DestroyPet()
{
	CASW_Marine *pMarine = GetMarine();
	if ( pMarine && pMarine->GetPet() )
	{
		CBaseEntity *pHelpHelpImBeingSupressed = (CBaseEntity*) te->GetSuppressHost();
		te->SetSuppressHost( NULL );

		// destroy current pet
		CTakeDamageInfo dummyInfo( pMarine, pMarine, Vector( 0, 0, 0 ), pMarine->GetAbsOrigin(), 1, DMG_BULLET );
		pMarine->GetPet()->DeathSound( dummyInfo );
		pMarine->GetPet()->Gib();

		te->SetSuppressHost( pHelpHelpImBeingSupressed );
	}
}
#endif