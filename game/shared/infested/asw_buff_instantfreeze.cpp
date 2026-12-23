#include "cbase.h"
#include "asw_buff_instantfreeze.h"
/*
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
*/
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_gamerules.h"
#include "particle_parse.h"
#include "asw_util_shared.h"
#include "asw_marine.h"
#include "asw_alien.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_instantfreeze, CASW_Buff_InstantFreeze );

#define DISEASE_SPREAD_INTERVAL 1.0f
#define DISEASE_SPREAD_RADIUS 200.0f

CASW_Buff_InstantFreeze::CASW_Buff_InstantFreeze()
{
#ifdef GAME_DLL
	// SetEndTime( gpGlobals->curtime );
#endif
}

CASW_Buff_InstantFreeze::~CASW_Buff_InstantFreeze()
{

}

#ifdef GAME_DLL
ConVar asw_skill_freezedart_radius( "asw_skill_freezedart_radius", "60", FCVAR_CHEAT, "Temporary hack -- specify radius for freeze dart effect" );
void CASW_Buff_InstantFreeze::Update( float flFrameTime )
{
	BaseClass::Update( flFrameTime );
#pragma message("TODO: make this actually scale with script attribs.")
	if ( GetEndTime() < gpGlobals->curtime )
	{
		CBaseEntity* pouter = GetOuter();
		if (!pouter)
		{
			Assert(pouter);
			SetEndTime( gpGlobals->curtime );
			return;
		}

		float fradius = asw_skill_freezedart_radius.GetFloat();

		// Spawn a freeze explosion effect
		DispatchParticleEffect( "freeze_grenade_explosion", pouter->GetAbsOrigin(), Vector( fradius, 0, 0 ), QAngle( 0, 0, 0 ) );
		pouter->EmitSound( "ASW_Freeze_Grenade.Explode" );

		// Add freeze to all creatures in the radius
		ASWGameRules()->FreezeAliensInRadius( NULL, 2.0f, pouter->GetAbsOrigin(), fradius );
	}

	// does only one thing: freezes those in radius, and then goes away.
	SetEndTime( gpGlobals->curtime );
}
#endif
