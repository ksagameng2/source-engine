//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"
#include "cs_item_base.h"
#include "cs_player.h"

class CItemAssaultSuit : public CCSItemBase
{
	virtual void	Spawn( void );
	void			Precache( void );
	
	virtual void	Touch( CBaseEntity *pOther ); 
};

LINK_ENTITY_TO_CLASS( item_assaultsuit, CItemAssaultSuit );


void CItemAssaultSuit::Spawn( void )
{ 
	Precache();
	//InitializeAttributes();
	BaseClass::Spawn();
}

void CItemAssaultSuit::Precache( void )
{
	PrecacheScriptSound( "BaseCombatCharacter.ItemPickup2" );
}

void CItemAssaultSuit::Touch( CBaseEntity *pOther )
{
	CCSPlayer *pPlayer = dynamic_cast< CCSPlayer* >( pOther );
	if ( !pPlayer )
	{
		//Assert( false );
		return;
	}

	pPlayer->m_bHasHelmet = true;
	pPlayer->SetArmorValue( 100 );

	if ( pPlayer->IsDead() == false )
	{
		CPASAttenuationFilter filter( pOther );
		EmitSound( filter, entindex(), "BaseCombatCharacter.ItemPickup2" );
	}
}
