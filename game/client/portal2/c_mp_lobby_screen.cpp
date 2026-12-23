//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "c_mp_lobby_screen.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


IMPLEMENT_CLIENTCLASS_DT( C_MP_LobbyScreen, DT_MP_LobbyScreen, CMP_LobbyScreen)

	RecvPropBool( RECVINFO(m_bEnabled) ),

END_RECV_TABLE()


C_MP_LobbyScreen::C_MP_LobbyScreen( void )
{
}

C_MP_LobbyScreen::~C_MP_LobbyScreen( void )
{
}
