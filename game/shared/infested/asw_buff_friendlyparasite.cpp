#include "cbase.h"
#include "asw_buff_friendlyparasite.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_friendly_parasite.h"
#include "asw_marine.h"
#include "asw_alien.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_friendlyparasite, CASW_Buff_Friendly_Parasite );


CASW_Buff_Friendly_Parasite::CASW_Buff_Friendly_Parasite()
{
}

CASW_Buff_Friendly_Parasite::~CASW_Buff_Friendly_Parasite()
{
}

#ifdef GAME_DLL
void CASW_Buff_Friendly_Parasite::Update( float flFrameTime )
{
	BaseClass::Update( flFrameTime );
	// attrib system takes care of applying damage
}

void CASW_Buff_Friendly_Parasite::OnOuterEvent_Killed( const CTakeDamageInfo& info )
{
	BaseClass::OnOuterEvent_Killed(info);
	// make a parasite at this location
	CASW_Friendly_Parasite::CreateLovableParasite( GetOuter()->GetAbsOrigin() );
}

#endif
