//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"
#include "cs_item_base.h"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSItemBase::Spawn( void )
{ 
	InitializeAttributes();
	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSItemBase::UpdateOnRemove( void )
{
	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
	}

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSItemBase::Touch( CBaseEntity *pOther )
{
	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( pOther );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->AddProvider( this );
	}

	BaseClass::Touch( pOther );
}
/*
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSItemBase::Drop( const Vector &vecVelocity )
{
	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
	}

	BaseClass::Drop( vecVelocity );
}
*/