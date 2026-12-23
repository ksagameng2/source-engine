//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef ASW_GAME_RESOURCE_SHARED_H
#define ASW_GAME_RESOURCE_SHARED_H

#ifdef _WIN32
#pragma once
#endif

// Shared header file for players
#if defined( CLIENT_DLL )
	#define CASW_Game_Resource C_ASW_Game_Resource
#endif

#endif // ASW_GAME_RESOURCE_SHARED_H
