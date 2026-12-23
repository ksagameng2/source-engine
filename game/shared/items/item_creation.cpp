//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "item_creation.h"
#include "utldict.h"
#include "filesystem.h"
#include "gamestringpool.h"
#include "KeyValues.h"
#include "attribute_manager.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#include "util_shared.h"
#if defined( INFESTED_DLL ) && defined( GAME_DLL )
#include "asw_player.h"
#endif

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


//==================================================================================
// GENERATION SYSTEM
//==================================================================================
CItemGeneration g_ItemGenerationSystem;
CItemGeneration *ItemGeneration( void )
{
	return &g_ItemGenerationSystem;
}

//-----------------------------------------------------------------------------
// Constructor, destructor
//-----------------------------------------------------------------------------
CItemGeneration::CItemGeneration( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Generate a random item matching the specified criteria
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::GenerateRandomItem( randomitemcriteria_t *pCriteria, const char *pszModelName )
{
	entityquality_t iQuality;
	int iChosenItem = ItemSystem()->GenerateRandomItem( pCriteria, &iQuality );
	if ( iChosenItem == INVALID_ITEM_INDEX )
		return NULL;

	return SpawnItem( iChosenItem, pCriteria->vecAbsOrigin, pCriteria->vecAbsAngles, pCriteria->iItemLevel, iQuality, pszModelName );
}

//-----------------------------------------------------------------------------
// Purpose: Generate an item from the specified item data
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::GenerateItemFromScriptData( CScriptCreatedItem *pData, const Vector &vecOrigin, const QAngle &vecAngles )
{
	return SpawnItem( pData, vecOrigin, vecAngles );
}

//-----------------------------------------------------------------------------
// Purpose: Generate the base item for a class's loadout slot 
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::GenerateBaseItem( baseitemcriteria_t *pCriteria )
{
	int iChosenItem = ItemSystem()->GenerateBaseItem( pCriteria );
	if ( iChosenItem == INVALID_ITEM_INDEX )
		return NULL;

	return SpawnItem( iChosenItem, pCriteria->vecAbsOrigin, pCriteria->vecAbsAngles, 1, AE_NORMAL );
}

//-----------------------------------------------------------------------------
// Purpose: Create a new instance of the chosen item
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::SpawnItem( int iChosenItem, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles, int iItemLevel, entityquality_t entityQuality, const char *pszModelName )
{
	item_scriptfile_data *pData = ItemSystem()->GetStaticDataForItem( iChosenItem );
	if ( !pData )
		return NULL;

	const char *pszClassname = pData->m_pszItemClassname;
	CBaseEntity *pItem = CreateEntityByName( pszClassname );
	if ( !pItem )
		return NULL;

	// Set the item level & quality
	IHasAttributes *pItemInterface = dynamic_cast<IHasAttributes *>(pItem);
	Assert( pItemInterface );
	if ( pItemInterface )
	{
		// Setup the script item. Don't generate attributes here, because it'll be done during entity spawn.
		CScriptCreatedItem *pScriptItem = pItemInterface->GetAttributeContainer()->GetItem();
		pScriptItem->Init( iChosenItem, entityQuality, iItemLevel, false );
	}

	return PostSpawnItem( pItem, pItemInterface, vecAbsOrigin, vecAbsAngles, pszModelName );
}

//-----------------------------------------------------------------------------
// Purpose: Create a base entity for the specified item data
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::SpawnItem( CScriptCreatedItem *pData, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles )
{
	Assert( pData->GetStaticData() );

	const char *pszClassname = pData->GetStaticData()->m_pszItemClassname;
	CBaseEntity *pItem = CreateEntityByName( pszClassname );
	if ( !pItem )
		return NULL;

	// Set the item level & quality
	IHasAttributes *pItemInterface = dynamic_cast<IHasAttributes *>(pItem);
	Assert( pItemInterface );
	if ( pItemInterface )
	{
		pItemInterface->GetAttributeContainer()->SetItem( pData );
	}

	return PostSpawnItem( pItem, pItemInterface, vecAbsOrigin, vecAbsAngles );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseEntity *CItemGeneration::PostSpawnItem( CBaseEntity *pItem, IHasAttributes *pItemInterface, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles, const char *pszModelName )
{
#ifdef CLIENT_DLL
	const char *pszPlayerModel = NULL;
	if ( pItemInterface )
	{
		CScriptCreatedItem *pScriptItem = pItemInterface->GetAttributeContainer()->GetItem();
		pszPlayerModel = pScriptItem->GetPlayerDisplayModel();
	}

	// If we create a clientside item, we need to force it to initialize attributes
	if ( pItem->InitializeAsClientEntity( pszPlayerModel, false ) == false )
		return NULL;
#endif

	pItem->SetAbsOrigin( vecAbsOrigin );
	pItem->SetAbsAngles( vecAbsAngles );
	
	if ( pszModelName && *pszModelName )
	{
		pItem->SetModelName( MAKE_STRING( pszModelName ) );
	}

	pItem->Spawn();
	pItem->Activate();
	return pItem;
}

#ifndef CLIENT_DLL
//=======================================================================================================================
//=======================================================================================================================

ConVar ch_item_name( "ch_item_name", "", FCVAR_DEVELOPMENTONLY, "The name of the item to generate with the ch_item command." );

void cc_ch_item( const CCommand &args )
{
	randomitemcriteria_t pCriteria;
	if ( args.ArgC() > 1 )
	{
		pCriteria.iItemLevel = atoi( args[1] );
	}
	else
	{
		pCriteria.iItemLevel = RandomInt( 1, 45 );
	}

	pCriteria.pszItemName = ch_item_name.GetString();

#ifdef INFESTED_DLL
	CASW_Player *pPlayer = ToASW_Player( UTIL_GetCommandClient() );
	if ( !pPlayer )
		return;

	trace_t tr;
	UTIL_TraceLine( pPlayer->GetCrosshairTracePos() + Vector( 0, 0, 30 ),
		pPlayer->GetCrosshairTracePos(), MASK_SOLID, 
		pPlayer, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction == 0.0 )
	{
		Msg( "Bad crosshair position\n" );
		return;
	}

	pCriteria.vecAbsOrigin = tr.endpos;
	pCriteria.vecAbsAngles = vec3_angle;

#else
	CBasePlayer *pPlayer = UTIL_GetCommandClient();
	if ( !pPlayer )
		return;
	Vector vecForward;
	QAngle angForward = QAngle( 0, pPlayer->EyeAngles().y, 0 );
	AngleVectors( angForward, &vecForward );

	pCriteria.vecAbsOrigin = pPlayer->GetAbsOrigin() + vecForward * 256 + Vector(0,0,64);
	pCriteria.vecAbsAngles = QAngle( 0 , pPlayer->GetAbsAngles().y - 90, 0 );
#endif

	// If they've specified an item, we always want to generate it
	if ( pCriteria.pszItemName && pCriteria.pszItemName[0] )
	{
		pCriteria.iItemQuality = AE_UNDEFINED;
		pCriteria.iItemLevel = -1;
	}

	CBaseEntity *pItem = ItemGeneration()->GenerateRandomItem( &pCriteria );
	if ( pItem )
	{
		// Now describe on the item
		IHasAttributes *pItemInterface = dynamic_cast<IHasAttributes *>(pItem);
		if ( pItemInterface )
		{
			CScriptCreatedItem *pScriptItem = pItemInterface->GetAttributeContainer()->GetItem();

			Msg("============================================\n");
			Msg("Server: Generating level %d item...\n", pCriteria.iItemLevel );
			char tempstr[1024];
			g_pVGuiLocalize->ConvertUnicodeToANSI( pScriptItem->GetItemName(), tempstr, sizeof(tempstr) );
			Msg("Generated: %s \"%s\"\n", g_szQualityStrings[pScriptItem->GetItemQuality()], tempstr );
			g_pVGuiLocalize->ConvertUnicodeToANSI( pScriptItem->GetAttributeDescription(), tempstr, sizeof(tempstr) );
			Msg("%s", tempstr );
			Msg("\n============================================\n");
		}
		else
		{
			Msg("Generated: \"%s\"\n", pItem->GetClassname() );
		}
#ifndef INFESTED_DLL
		// If it's a weapon, remove the current one, and give us this one.
		CBaseEntity	*pExisting = pPlayer->Weapon_OwnsThisType(pItem->GetClassname());
		if ( pExisting )
		{
			CBaseCombatWeapon *pWpn = dynamic_cast<CBaseCombatWeapon *>(pExisting);
			pPlayer->Weapon_Detach( pWpn );
			UTIL_Remove( pExisting );
		}

		static_cast<CBaseCombatWeapon*>(pItem)->DefaultTouch( pPlayer );
#endif
	}
}

static ConCommand ch_item("ch_item", cc_ch_item, "Generate a random item. With no parameter, will generate an item of random item level, between 1-100. Specify the item level as the first parameter if desired. If the ch_item_name convar is set to an item name, ch_item will only generate items with that name.", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
#endif
