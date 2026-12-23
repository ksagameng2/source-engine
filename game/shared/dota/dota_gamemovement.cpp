//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dota_gamemovement.h"
#include "dota_gamerules.h"
#include "dota_shareddefs.h"
#include "in_buttons.h"
#include "movevars_shared.h"
#include "debugoverlay_shared.h"

#ifdef CLIENT_DLL
	#include "c_baseplayer.h"
	#include "dota_camera.h"
#else
	#include "player.h"
#endif



// Expose our interface.
static CDOTAGameMovement g_GameMovement;
IGameMovement *g_pGameMovement = ( IGameMovement * )&g_GameMovement;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CGameMovement, IGameMovement,INTERFACENAME_GAMEMOVEMENT, g_GameMovement );


// ---------------------------------------------------------------------------------------- //
// CDOTAGameMovement.
// ---------------------------------------------------------------------------------------- //

CDOTAGameMovement::CDOTAGameMovement()
{
	//m_vecViewOffsetNormal = SDK_PLAYER_VIEW_OFFSET;
}


void CDOTAGameMovement::PerformCameraMovement( float flForwardMove, float flSideMove, CMoveData *pMoveData )
{
	
}
