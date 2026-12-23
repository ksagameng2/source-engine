//========= Copyright © 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "portal2_item_system.h"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CPortal2ItemSystem *Portal2ItemSystem( void )
{
	CEconItemSystem *pItemSystem = ItemSystem();
	Assert( dynamic_cast<CPortal2ItemSystem *>( pItemSystem ) != NULL );
	return (CPortal2ItemSystem *)pItemSystem;
}