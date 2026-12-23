#include "cbase.h"
#include "asw_buff_ghost_trail.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#include "c_asw_ghost.h"
#else
#include "asw_marine.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_ghost_trail, CASW_Buff_Ghost_Trail );

#ifdef CLIENT_DLL
ConVar asw_ghost_trail( "asw_ghost_trail", "0.01", FCVAR_NONE, "Leave a ghostly trail behind" );
ConVar asw_ghost_trail_duration( "asw_ghost_trail_duration", "0.4", FCVAR_NONE, "Duration of ghost trail pieces" );
#endif

CASW_Buff_Ghost_Trail::CASW_Buff_Ghost_Trail()
{
#ifdef CLIENT_DLL
	m_flNextGhostTrailTime = 0;
#endif
}

CASW_Buff_Ghost_Trail::~CASW_Buff_Ghost_Trail()
{

}

void CASW_Buff_Ghost_Trail::Update( float flFrameTime )
{
#ifdef CLIENT_DLL
	if ( asw_ghost_trail.GetFloat() > 0 && m_flNextGhostTrailTime <= gpGlobals->curtime )
	{
		m_flNextGhostTrailTime = gpGlobals->curtime + asw_ghost_trail.GetFloat();
		C_ASW_Ghost::CreateGhostEntity( static_cast<C_BaseAnimatingOverlay*>( GetOuter() ), gpGlobals->curtime + asw_ghost_trail_duration.GetFloat() );
	}
#endif
	BaseClass::Update( flFrameTime );
}