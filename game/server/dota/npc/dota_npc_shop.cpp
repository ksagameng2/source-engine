#include "cbase.h"
#include "dota_npc_shop.h"
#include "dota_player.h"
#include "dota_gamerules.h"
#include "dota_fog_of_war.h"

BEGIN_DATADESC( CDOTA_BaseNPC_Shop )
DEFINE_KEYFIELD( m_ShopType, FIELD_INTEGER, "shoptype"),
END_DATADESC()

LINK_ENTITY_TO_CLASS( ent_dota_shop, CDOTA_BaseNPC_Shop );

BEGIN_ENT_SCRIPTDESC( CDOTA_BaseNPC_Shop, CDOTA_BaseNPC_Building, "npc_dota_building" )
END_SCRIPTDESC()

void CDOTA_BaseNPC_Shop::Spawn( void )
{
	BaseClass::Spawn();

	//SetPhantomState( true );

	DOTAGameRules()->AddEntityRedirect( this, NULL, NULL );
	m_FoWViewID = FOW_ID_REMOVE_VIEWER;
	m_lifeState = LIFE_DEAD;
	ChangeTeam( DOTA_TEAM_NOTEAM );
}
