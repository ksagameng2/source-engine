//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#ifndef C_MP_LOBBYSCREEN_H
#define C_MP_LOBBYSCREEN_H

#include "cbase.h"

class C_MP_LobbyScreen : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_MP_LobbyScreen, CBaseEntity );
	DECLARE_CLIENTCLASS();

	C_MP_LobbyScreen();
	virtual ~C_MP_LobbyScreen();

	bool IsEnabled( void ) { return m_bEnabled; }

private:

	bool	m_bEnabled;
};


#endif //C_MP_LOBBYSCREEN_H