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


class CItemKevlar : public CCSItemBase
{
public:

	DECLARE_CLASS( CItemKevlar, CCSItemBase );

	void Spawn( void )
	{ 
		Precache( );
		BaseClass::Spawn( );
	}
	
	void Precache( void )
	{
		PrecacheScriptSound( "BaseCombatCharacter.ItemPickup2" );
	}
	
	virtual void	Touch( CBaseEntity *pOther ); 
};

LINK_ENTITY_TO_CLASS( item_kevlar, CItemKevlar );


void CItemKevlar::Touch( CBaseEntity *pOther )
{
	CCSPlayer *pPlayer = dynamic_cast< CCSPlayer* >( pOther );
	if ( !pPlayer )
	{
		//Assert( false );
		return;
	}

	pPlayer->SetArmorValue( 100 );

	if ( pPlayer->IsDead() == false )
	{
		CPASAttenuationFilter filter( pOther );
		EmitSound( filter, entindex(), "BaseCombatCharacter.ItemPickup2" );
	}
}