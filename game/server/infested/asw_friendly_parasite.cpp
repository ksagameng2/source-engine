// Our Swarm Parasite - jumps and infests people

#include "cbase.h"
#include "asw_parasite.h"
#include "asw_marine.h"
#include "te_effect_dispatch.h"
#include "npc_bullseye.h"
#include "npcevent.h"
#include "asw_marine.h"
#include "asw_marine_speech.h"
#include "asw_util_shared.h"
#include "asw_spawner.h"
#include "asw_gamerules.h"
#include "asw_colonist.h"
#include "soundenvelope.h"
#include "asw_friendly_parasite.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


LINK_ENTITY_TO_CLASS( asw_friendly_parasite, CASW_Friendly_Parasite );

/*
IMPLEMENT_SERVERCLASS_ST( CASW_Friendly_Parasite, DT_ASW_Friendly_Parasite )
END_SEND_TABLE()
*/

BEGIN_DATADESC( CASW_Friendly_Parasite )
END_DATADESC()


// PRECACHE_REGISTER( asw_friendly_parasite );


void CASW_Friendly_Parasite::Spawn()
{
	BaseClass::Spawn();
	m_bDefanged = true;
	m_nSkin = 1;
}

CASW_Friendly_Parasite * CASW_Friendly_Parasite::CreateLovableParasite( const Vector &origin )
{
	CASW_Friendly_Parasite *pEnt = assert_cast<CASW_Friendly_Parasite *>(CreateEntityByName("asw_friendly_parasite"));
	UTIL_SetOrigin(pEnt, origin);
	DispatchSpawn(pEnt);
	return pEnt;
}