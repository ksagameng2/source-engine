//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_LevelPlacardDisplay : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_LevelPlacardDisplay, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_LevelPlacardDisplay();
	~C_LevelPlacardDisplay();

	bool IsEnabled( void ) const { return m_bEnabled; }

private:
	bool	m_bEnabled;
};

IMPLEMENT_CLIENTCLASS_DT( C_LevelPlacardDisplay, DT_LevelPlacardDisplay, CLevelPlacardDisplay )
	RecvPropBool( RECVINFO( m_bEnabled ) ),
END_RECV_TABLE()

C_LevelPlacardDisplay::C_LevelPlacardDisplay()
{
}

C_LevelPlacardDisplay::~C_LevelPlacardDisplay()
{
}
