//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef ASW_ITEM_STORE_SHARED_H
#define ASW_ITEM_STORE_SHARED_H

#ifdef _WIN32
#pragma once
#endif

#if defined( CLIENT_DLL )
	#define CASW_Item_Store C_ASW_Item_Store
#endif

#define ASW_FIXED_ITEM_STORE_ARRAY
#define ASW_ITEM_STORE_USE_ENTITIES

#define ASW_MAX_STORE_ITEMS 30

#endif // ASW_ITEM_STORE_SHARED_H
