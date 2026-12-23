//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "c_func_portal_bumper.h"

IMPLEMENT_CLIENTCLASS_DT( C_FuncPortalBumper, DT_FuncPortalBumper, CFuncPortalBumper )
RecvPropBool( RECVINFO(m_bActive) ),
END_RECV_TABLE()

