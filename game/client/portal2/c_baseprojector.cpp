//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Handles common functionality on portal objects that want to 'project'
//			themselves through a portal recursively and upates this chain of entity's
//			state when portals are {re}moved
//
//=====================================================================================//

#include "cbase.h"
#include "c_baseprojector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_BaseProjector, DT_BaseProjector, CBaseProjector )

	RecvPropEHandle( RECVINFO( m_hFirstChild ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) )

END_RECV_TABLE()

C_BaseProjectedEntity const* C_BaseProjector::GetFirstProjectedEntity() const
{
	return m_hFirstChild;
}
