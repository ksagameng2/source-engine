//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#ifndef ITEM_CREATION_H
#define ITEM_CREATION_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "persistent_item_system.h"
#include "item_base.h"
#if defined( CSTRIKE2_DLL )
	#include "cs_shareddefs.h"
#elif defined( INFESTED_DLL )
	#include "asw_shareddefs.h"
#elif  TF_DLL || TF_CLIENT_DLL
	#include "tf_shareddefs.h"
#endif

//-----------------------------------------------------------------------------
// Purpose: Game system that handles initializing the item system, and generating items as full game entities
//-----------------------------------------------------------------------------
class CItemGeneration : public CAutoGameSystem
{
public:
	CItemGeneration( void );

	// Generate a random item matching the specified criteria
	CBaseEntity *GenerateRandomItem( randomitemcriteria_t *pCriteria, const char *pszModelName = NULL );

	// Generate an item from the specified item data
	CBaseEntity *GenerateItemFromScriptData( CScriptCreatedItem *pData, const Vector &vecOrigin, const QAngle &vecAngles );

	// Generate the base item for a class's loadout slot 
	CBaseEntity *GenerateBaseItem( baseitemcriteria_t *pCriteria );

private:
	// Create a new instance of the chosen item
	CBaseEntity *SpawnItem( int iChosenItem, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles, int iItemLevel, entityquality_t entityQuality, const char *pszModelName = NULL );
	CBaseEntity *SpawnItem( CScriptCreatedItem *pData, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles );
	CBaseEntity *PostSpawnItem( CBaseEntity *pItem, IHasAttributes *pItemInterface, const Vector &vecAbsOrigin, const QAngle &vecAbsAngles, const char *pszModelName = NULL );
};

extern CItemGeneration *ItemGeneration( void );

#endif // ITEM_CREATION_H