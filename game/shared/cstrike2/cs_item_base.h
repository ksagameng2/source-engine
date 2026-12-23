//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#ifndef CS_ITEMBASE_H
#define CS_ITEMBASE_H
#ifdef _WIN32
#pragma once
#endif

#include "item_base.h"

class CCSItemBase : public CBaseAttributableItem
{
public:

	DECLARE_CLASS( CCSItemBase, CBaseAttributableItem );

	virtual void Spawn( void );

	virtual void UpdateOnRemove( void );
	virtual void Touch( CBaseEntity *pOther );
	//virtual void Drop( const Vector &vecVelocity );
};

#endif // CS_ITEMBASE_H