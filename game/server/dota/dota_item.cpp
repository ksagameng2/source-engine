//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_base_ability.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "dota_player.h"
#include "dota_utils.h"
#include "dota_modifier_manager.h"
#include "dota_item.h"
#include "particle_parse.h"

void ScriptInstallPreSpawnHook( void );
 
#define ITEM_STRING_FORMAT "items/%s"

CDOTA_Item *DOTA_CreateItem( const char *pScriptName, CBaseEntity *pOwner )
{
	CDOTA_Item *pItem = static_cast< CDOTA_Item * >( CreateEntityByName( pScriptName ) );

	if ( pItem )
	{
		pItem->SetParent( pOwner );
		pItem->SetLocalOrigin( vec3_origin );
		pItem->SetLocalAngles( vec3_angle );
		pItem->SetOwnerEntity( pOwner );
		pItem->ChangeTeam( pOwner->GetTeamNumber() );
		pItem->SetName( AllocPooledString( pScriptName ) );

		DispatchSpawn( pItem );

		return pItem;
	}

	return NULL;
}

CDOTA_Item *AddItemToUnit( CDOTA_BaseNPC *pUnit, const char *pszItemName )
{
	CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( pUnit );

	CDOTA_Item *pItem = DOTA_CreateItem( pszItemName, pHero );
	if ( pItem )
	{
		pHero->GetInventory()->AddItem( pItem, DOTA_SHOP_GROUND );
	}
	return pItem;
}

CON_COMMAND_F( dota_create_item, "Creates an item for the selected NPC from a vscript file", FCVAR_GAMEDLL )
{
	CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );

	if ( !pPlayer )
	{
		return;
	}

	if ( pPlayer->GetAssignedHero() )
	{
		CDOTA_BaseNPC *pUnit = ToDOTABaseNPC( pPlayer->GetAssignedHero() );

		if ( pUnit == NULL )
			return;

		AddItemToUnit( pUnit, args[1] );
	}
}

CON_COMMAND_F( dota_request_item_purchase, "Attempts to purchase the specified item", FCVAR_GAMEDLL )
{
	CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_GetCommandClient() );
	if ( pPlayer && pPlayer->GetAssignedHero() )
	{
		pPlayer->GetAssignedHero()->GetInventory()->AttemptToPurchaseItem( args[1], atoi( args[2] ) );
	}
}

CON_COMMAND_F( dota_inventory_sell, "Sells an item", FCVAR_GAMEDLL )
{
	if ( !*args[1] )
	{
		Msg( "No script specified\n");
		return;
	}

	if ( !g_pScriptVM )
	{
		Msg( "Scripting disabled or no server running\n" );
		return;
	}

	CDOTAPlayer *player = ToDOTAPlayer( UTIL_GetCommandClient() );

	if ( !player )
	{
		return;
	}

	if ( player->GetAssignedHero() )
	{
		CDOTA_BaseNPC *pUnit = ToDOTABaseNPC( player->GetAssignedHero() );

		if ( pUnit == NULL )
			return;

		CDOTA_Item *pItem = pUnit->GetInventory()->GetItemInSlot( atoi( args[1] ) );

		if ( pItem == NULL )
			return;
		
		player->ModifyGoldInPurse( pItem->GetSellPrice() );

		pItem->RemoveItem();
	}
}


////////////////////////
//ITEMS
///////////////////////

LINK_ENTITY_TO_CLASS( dota_item, CDOTA_Item );

BEGIN_NETWORK_TABLE( CDOTA_Item, DT_DOTA_Item )
	SendPropInt( SENDINFO( m_iCurrentCharges ), 5, SPROP_UNSIGNED ),
END_SEND_TABLE()

/*BEGIN_ENT_SCRIPTDESC( CDOTA_Item, CDOTABaseAbility, "dota_item" )
	DEFINE_SCRIPTFUNC( RemoveItem, "" )
	DEFINE_SCRIPTFUNC_NAMED( SetCurrentCharges, "UpdateCurrentCharges", "" )
	//DEFINE_SCRIPTFUNC( CreateModifier, "" )
	DEFINE_SCRIPTFUNC( GetCurrentCharges, "" )
	DEFINE_SCRIPTFUNC( SetCurrentCharges, "" )
	DEFINE_SCRIPTFUNC( GetInitialCharges, "" )
	DEFINE_SCRIPTFUNC( AddCharges, "" )
	DEFINE_SCRIPTFUNC( SpendCharge, "" )
	DEFINE_SCRIPTFUNC( IsPermanent, "" )
	DEFINE_SCRIPTFUNC( IsStackable, "" )
	DEFINE_SCRIPTFUNC( IsRecipe, "" )
END_SCRIPTDESC()*/

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Item, DT_DOTA_Item )

BEGIN_DATADESC( CDOTA_Item )
	DEFINE_KEYFIELD( m_iCost,			FIELD_INTEGER,  "ItemCost" ),	
END_DATADESC()

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_Item::CDOTA_Item()
{
	m_pIntrinsicBuff = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	m_iState = DOTA_ITEM_NEEDS_EQUIPPED;

	// Initialize mana costs for items here
	InitBaseValues();

	SetLevel( 0 );

	SetCurrentCharges( GetInitialCharges() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Item::GetInitialCharges()
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return 0;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return 0;

	return pKVItem->GetInt( "ItemInitialCharges", 0 );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::AddCharges( int iCharges )
{
	m_iCurrentCharges += iCharges;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item::SetCurrentCharges( int iCharges )
{
	m_iCurrentCharges = iCharges;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::SpendCharge( void )
{
	Assert( GetCurrentCharges() > 0 );

	m_iCurrentCharges--;

	if ( !IsPermanent() && m_iCurrentCharges == 0 )
	{
		RemoveItem();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::RemoveItem( void )
{
	OnUnequip();
	UTIL_RemoveImmediate( this );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::OnEquip( void )
{
	if ( m_pIntrinsicBuff == NULL )
		 m_pIntrinsicBuff = dynamic_cast<CDOTA_Buff_Item *>( RefreshIntrinsicModifier() );

	m_iState = DOTA_ITEM_READY;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::OnUnequip( void )
{
	if ( m_pIntrinsicBuff )
		 m_pIntrinsicBuff->Destroy();

	m_pIntrinsicBuff = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_Item::OnPurchase( void )
{
	ScriptVariant_t varThinkRetVal;
	CallScriptFunction( "OnPurchase", &varThinkRetVal );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Item::GetSellPrice( void )
{
	return IsRecipe() ? ( m_iCost * 0.8f ) : ( m_iCost * 0.5f );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CDOTA_Item::IncomingCombineFrom( CBaseEntity *pItem )
{
	
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CDOTA_Item::IsCombinable( void )
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CDOTA_Item::IsRecipe( void )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return false;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return false;

	return pKVItem->GetInt( "ItemRecipe", 0 ) == 1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CDOTA_Item::IsStackable( void )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return false;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return false;

	return pKVItem->GetInt( "ItemStackable", 0 ) == 1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CDOTA_Item::IsPermanent( void )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return true;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return true;

	return pKVItem->GetInt( "ItemPermanent", 0 ) == 1;
}


int CDOTA_Item::GetNumberOfComponentLists( void )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return 0;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return 0;

	KeyValues *pKVComponents = pKVItem->FindKey( "ItemRequirements" );
	if ( !pKVComponents )
		return 0;

	int iComponentLists = 0;
	for ( KeyValues *pComponentList = pKVComponents->GetFirstSubKey(); pComponentList; pComponentList = pComponentList->GetNextKey() )
	{
		iComponentLists++;
	}

	return iComponentLists;
}

const char *CDOTA_Item::GetComponentList( int iList )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return NULL;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return NULL;

	KeyValues *pKVComponents = pKVItem->FindKey( "ItemRequirements" );
	if ( !pKVComponents )
		return NULL;

	int iComponentLists = 0;
	for ( KeyValues *pComponentList = pKVComponents->GetFirstSubKey(); pComponentList; pComponentList = pComponentList->GetNextKey() )
	{
		if ( iComponentLists == iList )
		{
			return pComponentList->GetString();
		}

		iComponentLists++;
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CDOTA_Item::GetResult( void )
{
	KeyValues *pKV = DOTAGameRules()->GetAbilitiesKeyValues();
	if ( !pKV )
		return NULL;

	KeyValues *pKVItem = pKV->FindKey( GetAbilityName() );
	if ( !pKVItem )
		return NULL;

	return pKVItem->GetString( "ItemResult" );
}

CDOTA_Buff_Item *CDOTA_Item::CreateModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pModifier, KeyValues *pKV )
{
	return dynamic_cast <CDOTA_Buff_Item *>( GetCaster()->GetModifierManager()->AddNewModifier( pCaster, pAbility, pModifier, pKV ) );
}

CDOTA_Buff * CDOTA_Item::RefreshIntrinsicModifier( void )
{
	if ( m_pIntrinsicBuff )
		return m_pIntrinsicBuff;

	return BaseClass::RefreshIntrinsicModifier();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( dota_item_drop, CDOTA_Item_Physical );

BEGIN_NETWORK_TABLE( CDOTA_Item_Physical, DT_DOTA_Item_Physical )
END_SEND_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_Item_Physical, DT_DOTA_Item_Physical )


void CDOTA_Item_Physical::Precache( void )
{
	bool allowPrecache = CBaseEntity::IsPrecacheAllowed();
	CBaseEntity::SetAllowPrecache( true );

	PrecacheModel( "models/props_farm/anvil.mdl" );
	PrecacheParticleSystem( "dropped_item");

	CBaseEntity::SetAllowPrecache( allowPrecache );
}

void CDOTA_Item_Physical::Spawn( void )
{
	Precache();
	BaseClass::Spawn();

	UTIL_SetModel( this, "models/props_farm/anvil.mdl"  );

	RemoveEffects( EF_NODRAW );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );

	DispatchParticleEffect( "dropped_item", PATTACH_ABSORIGIN_FOLLOW, this );
}

CDOTA_Item_Physical *CreateItemOnPosition( Vector vPosition )
{
	CDOTA_Item_Physical *pItem = static_cast< CDOTA_Item_Physical * >( CreateEntityByName( "dota_item_drop" ) );

	if ( pItem )
	{
		DispatchSpawn( pItem );

		Vector vReturn;
		FindClearSpaceForUnit( pItem, vPosition + Vector ( 0, 0, 64 ), vReturn );
		pItem->SetAbsOrigin( vPosition );
	
		return pItem;
	}

	return NULL;
}