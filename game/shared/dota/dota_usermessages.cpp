//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "usermessages.h"
#include "shake.h"
#include "voice_gamemgr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void RegisterUserMessages( void )
{
	usermessages->Register( "HudText", -1 );
	usermessages->Register( "SayText", -1 );
	usermessages->Register( "SayText2", -1 );
	usermessages->Register( "TextMsg", -1 );
	usermessages->Register( "HudMsg", -1 );
	usermessages->Register( "GameTitle", 13 );
	usermessages->Register( "ResetHUD", 1);		// called every respawn
	usermessages->Register( "ShowMenu", 1);		// called every respawn
	usermessages->Register( "VGUIMenu", 1);
	usermessages->Register( "Shake", 13 );
	usermessages->Register( "Tilt", 22 );
	usermessages->Register( "Fade", 10 );
	usermessages->Register( "Rumble", 3 );	// Send a rumble to a controller
	usermessages->Register( "Damage", 18 );		// BUG: floats are sent for coords, no variable bitfields in hud & fixed size Msg
	usermessages->Register( "VoiceMask", VOICE_MAX_PLAYERS_DW*4 * 2 + 1 );
	usermessages->Register( "RequestState", 0 );
	usermessages->Register( "CloseCaption", -1 ); // Show a caption (by string id number)(duration in 10th of a second)
	usermessages->Register( "CloseCaptionDirect", -1 ); // Show a forced caption (by string id number)(duration in 10th of a second)
	usermessages->Register( "HintText", -1 );	// Displays hint text display
	usermessages->Register( "KeyHintText", -1 );	// Displays hint text display
	usermessages->Register( "CreditsMsg", 1 );
	usermessages->Register( "LogoTimeMsg", 4 );
	usermessages->Register( "AchievementEvent", -1 );
	usermessages->Register( "CurrentTimescale", 4 );	// Send one float for the new timescale
	usermessages->Register( "DesiredTimescale", 16 );	// Send timescale and some blending vars

	usermessages->Register( "ItemPickup", 0);	// Send one float for the new timescale
	usermessages->Register( "AmmoDenied", 0 );	// Send timescale and some blending vars

	usermessages->Register( "SharedCooldown", -1 );

	usermessages->Register( "OverheadEvent", -1 );
	usermessages->Register( "SendAudio", -1 );
	usermessages->Register( "LocationPing", -1 );
	usermessages->Register( "AddUnitToSelection", -1 );
	usermessages->Register( "UpdateHealth", -1 );


	usermessages->Register( "MapLine", -1 );

	usermessages->Register( "BOS_InitalUpdate", -1 );
	usermessages->Register( "BOS_InitalEntUpdate", -1 );
	usermessages->Register( "BOS_DirtyUpdate", -1 );
	usermessages->Register( "FOW_ViewArea", -1 );

	//Projectiles
	usermessages->Register( "ProjectileCreation", -1 );
	usermessages->Register( "ProjectileDestroy", -1 );

	//particleManager
	usermessages->Register( "CreateParticle", -1 );
	usermessages->Register( "UpdateParticle", -1 );
	usermessages->Register( "UpdateParticleEnt", -1 );
	usermessages->Register( "DestroyParticle", -1 );
	usermessages->Register( "ReleaseParticleIndex", -1 );
}
