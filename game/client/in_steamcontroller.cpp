//===== Copyright 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Mouse input routines
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//===========================================================================//

#if defined( WIN32 ) && !defined( _GAMECONSOLE )
#define _WIN32_WINNT 0x0502
#include <windows.h>
#endif
#ifdef OSX
#include <Carbon/Carbon.h>
#endif
#include "hud.h"
#include "cdll_int.h"
#include "kbutton.h"
#include "basehandle.h"
#include "usercmd.h"
#include "input.h"
#include "iviewrender.h"
#include "iclientmode.h"
#include "tier0/icommandline.h"
#include "cdll_client_int.h"
#include "cdll_util.h"
#include "tier1/convar_serverbounded.h"
#include "inputsystem/iinputsystem.h"
#if !defined( NO_STEAM )
#include "inputsystem/iinputstacksystem.h"
#endif
#include "ienginevgui.h"

#if defined( PORTAL2_PUZZLEMAKER )
#include "puzzlemaker/puzzlemaker.h"
#endif

#if defined( _X360 )
#include "xbox/xbox_win32stubs.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if !defined( NO_STEAM )

// up / down
#define	PITCH	0
// left / right
#define	YAW		1

extern const ConVar *sv_cheats;

#if defined PORTAL
ConVar cl_steamcontroller_roll_compensation( "cl_mouselook_roll_compensation", "1", 0, "In Portal, if your view is being rolled, compensate for that. So mouse movements are always relative to the screen." );
#endif

extern ConVar cam_idealyaw;
extern ConVar cam_idealpitch;
extern ConVar thirdperson_platformer;

extern ConVar cl_forwardspeed;
extern ConVar cl_backspeed;
extern ConVar cl_sidespeed;

static ConVar sc_enable( "sc_enable","1.0", FCVAR_ARCHIVE | FCVAR_SS , "Enable SteamController" );

static ConVar sc_yaw_sensitivity( "sc_yaw_sensitivity","1.0", FCVAR_ARCHIVE | FCVAR_SS , "SteamController yaw factor." );
static ConVar sc_yaw_sensitivity_default( "sc_yaw_sensitivity_default","1.0", FCVAR_NONE );

static ConVar sc_pitch_sensitivity( "sc_pitch_sensitivity","0.9", FCVAR_ARCHIVE | FCVAR_SS , "SteamController pitch factor." );
static ConVar sc_pitch_sensitivity_default( "sc_pitch_sensitivity_default","0.9", FCVAR_NONE );

extern ConVar in_forceuser;

void CInput::ApplySteamControllerCameraMove( int nSlot, QAngle& viewangles, CUserCmd *cmd, Vector2D vecPosition )
{
	PerUserInput_t &user = GetPerUser( nSlot );

	//roll the view angles so roll is 0 (the HL2 assumed state) and mouse adjustments are relative to the screen.
	//Assuming roll is unchanging, we want mouse left to translate to screen left at all times (same for right, up, and down)
	
#if defined PORTAL //Portal sometimes rolls the player and we want a understandable way of aiming. 
	//we want mouse left to translate to screen left at all times (same for right, up, and down)
	//So we'll be transforming mouse inputs by the roll value
	Quaternion quatRoll;
	Quaternion quatInverseRoll;
	QAngle roll( 0.0f, 0.0f, viewangles[ ROLL ] );
	QAngle invroll( 0.0f, 0.0f, -viewangles[ ROLL ] );
	AngleQuaternion( roll, quatRoll );
	AngleQuaternion( invroll, quatInverseRoll );
#endif	

	ConVarRef cl_pitchdown ( "cl_pitchdown" );
	ConVarRef cl_pitchup ( "cl_pitchup" );
	ConVarRef cl_mouselook_roll_compensation ( "cl_mouselook_roll_compensation" );


	if ( CAM_IsThirdPerson() /*&& thirdperson_platformer.GetInt()*/ )
	{
		if ( vecPosition.x )
		{
			// use the mouse to orbit the camera around the player, and update the idealAngle
			user.m_vecCameraOffset[ YAW ] -= vecPosition.x;
			cam_idealyaw.SetValue( user.m_vecCameraOffset[ YAW ] - viewangles[ YAW ] );
		}
	}
	else
	{
		// Otherwize, use mouse to spin around vertical axis

#if defined PORTAL
		if( cl_mouselook_roll_compensation.GetBool() ) //for portal, remap yaw/pitch adjustments to be relative to your current view roll so left/right on the mouse is left/right on the screen
		{
			QAngle qAngleTemp( 0.0f, -(vecPosition.x), 0.0f );			

			Quaternion quatTemp;
			AngleQuaternion( qAngleTemp, quatTemp );

			Quaternion qRollUndone[2];
			QuaternionMult( quatTemp, quatInverseRoll, qRollUndone[0] );
			QuaternionMult( quatRoll, qRollUndone[0], qRollUndone[1] );
			QuaternionAngles( qRollUndone[1], qAngleTemp );

			viewangles[0] -= qAngleTemp[0];
			viewangles[1] += qAngleTemp[1];
			viewangles[2] += qAngleTemp[2];
		}
		else
#endif
		{
			viewangles[YAW] -= sc_yaw_sensitivity.GetFloat() * vecPosition.x;
		}
	}

	if ( CAM_IsThirdPerson() && thirdperson_platformer.GetInt() )
	{
		if ( vecPosition.y )
		{
			// use the mouse to orbit the camera around the player, and update the idealAngle
			user.m_vecCameraOffset[ PITCH ] += vecPosition.y;
			cam_idealpitch.SetValue( user.m_vecCameraOffset[ PITCH ] - viewangles[ PITCH ] );

			// why doesn't this work??? CInput::AdjustYaw is why
			//cam_idealpitch.SetValue( cam_idealpitch.GetFloat() + m_pitch->GetFloat() * mouse_y );
		}
	}
	else
	{
#if defined PORTAL
		if( cl_mouselook_roll_compensation.GetBool() ) //for portal, remap yaw/pitch adjustments to be relative to your current view roll so left/right on the mouse is left/right on the screen
		{
			QAngle qAngleTemp( vecPosition.y, 0.0f, 0.0f );

			Quaternion quatTemp;
			AngleQuaternion( qAngleTemp, quatTemp );

			Quaternion qRollUndone[2];
			QuaternionMult( quatTemp, quatInverseRoll, qRollUndone[0] );
			QuaternionMult( quatRoll, qRollUndone[0], qRollUndone[1] );
			QuaternionAngles( qRollUndone[1], qAngleTemp );

			viewangles[0] -= qAngleTemp[0];
			viewangles[1] += qAngleTemp[1];
			viewangles[2] += qAngleTemp[2];
		}
		else
#endif
		{
			viewangles[PITCH] -= vecPosition.y;
		}

		// Check pitch bounds

		viewangles[PITCH] = clamp ( viewangles[PITCH], -cl_pitchdown.GetFloat(), cl_pitchup.GetFloat() );
	}		

	// Finally, add mouse state to usercmd.
	// NOTE:  Does rounding to int cause any issues?  ywb 1/17/04
	cmd->mousedx = (int)vecPosition.x;
	cmd->mousedy = (int)vecPosition.y;
}

static const char *g_ControllerDigitalGameActions[] = {
	"+attack", "+attack2", "+quick_ping", "+zoom", "+remote_view", "+duck", "+jump", "+use", "+mouse_menu_taunt", "+mouse_menu", 
};

struct ControllerDigitalActionState {
	const char* cmd;
	ControllerDigitalActionHandle_t handle;
	bool bState;
};

static ControllerDigitalActionState g_ControllerDigitalActionState[STEAM_CONTROLLER_MAX_COUNT][ARRAYSIZE(g_ControllerDigitalGameActions)];

static ControllerAnalogActionHandle_t g_ControllerMoveHandle;
static ControllerAnalogActionHandle_t g_ControllerCameraHandle;

static bool InitControllerTables()
{
	for ( int i = 0; i < ARRAYSIZE( g_ControllerDigitalGameActions ); ++i )
	{
		const char *action = g_ControllerDigitalGameActions[ i ];

		if ( *action == '+' )
		{
			++action;
		}

		uint64 nControllerHandles[STEAM_CONTROLLER_MAX_COUNT];
		int nControllerCount = steamapicontext->SteamController()->GetConnectedControllers(nControllerHandles);

		for( int j=0; j<nControllerCount; j++ )
		{
			ControllerDigitalActionState& state = g_ControllerDigitalActionState[j][ i ];
			state.handle = steamapicontext->SteamController()->GetDigitalActionHandle( action );
			if ( i == 0 && state.handle == 0 )
				return false;

			state.cmd = g_ControllerDigitalGameActions[ i ];
			state.bState = false;
		}
	}

	g_ControllerMoveHandle = steamapicontext->SteamController()->GetAnalogActionHandle( "Move" );
	g_ControllerCameraHandle = steamapicontext->SteamController()->GetAnalogActionHandle( "Camera" );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: SteamControllerMove -- main entry point for applying Steam Controller Movements
// Input  : *cmd - 
//-----------------------------------------------------------------------------
void CInput::SteamControllerMove( int nSlot, float flFrametime, CUserCmd *cmd )
{
	static bool bWasUIVisible = true;

	if ( enginevgui->IsGameUIVisible() )
	{
		bWasUIVisible = true;
		return;
	}

	if ( !steamapicontext || !steamapicontext->SteamController() )
	{
		return;
	}

	if( bWasUIVisible )
	{
		bWasUIVisible = false;
		g_pInputSystem->ActivateSteamControllerActionSetForSlot( STEAM_CONTROLLER_HANDLE_ALL_CONTROLLERS,( g_pPuzzleMaker->GetActive() && g_pPuzzleMaker->IsVisible() )?GAME_ACTION_SET_PUZZLEMAKER:GAME_ACTION_SET_FPSCONTROLS );
	}

	uint64 nControllerHandles[STEAM_CONTROLLER_MAX_COUNT];
	int nControllerCount = steamapicontext->SteamController()->GetConnectedControllers(nControllerHandles);
	if ( nControllerCount <= 0 )
		return;

	static bool bControllerTablesInitialized = false;
	if ( !bControllerTablesInitialized )
	{
		bControllerTablesInitialized = InitControllerTables();
	}
	if ( !bControllerTablesInitialized )
		return;


	QAngle	viewangles;
	engine->GetViewAngles( viewangles );

	view->StopPitchDrift();

	for ( int nControllerNum = 0; nControllerNum < nControllerCount; ++nControllerNum )
	{
		if( nControllerNum != nSlot )
			continue;

		uint64 controller = nControllerHandles[ nControllerNum ];

		for ( int i = 0; i < ARRAYSIZE( g_ControllerDigitalActionState[nControllerNum] ); ++i )
		{
			ControllerDigitalActionState& state = g_ControllerDigitalActionState[nControllerNum][ i ];
			ControllerDigitalActionData_t data = steamapicontext->SteamController()->GetDigitalActionData( controller, state.handle );
			if ( data.bState != state.bState )
			{
				if ( data.bState || state.cmd[0] == '+' )
				{
					m_bControllerMode = true;

					char cmdbuf[128];
					Q_snprintf( cmdbuf, sizeof( cmdbuf ), "%s", state.cmd );
					if ( !data.bState )
					{
						cmdbuf[0] = '-';
					}

					in_forceuser.SetValue( nControllerNum );

					engine->ClientCmd_Unrestricted( cmdbuf );
				}

				state.bState = data.bState;
			}
		}

		ControllerAnalogActionData_t moveData = steamapicontext->SteamController()->GetAnalogActionData( controller, g_ControllerMoveHandle );

		if ( moveData.y > 0.0 )
		{
			cmd->forwardmove += cl_forwardspeed.GetFloat() * moveData.y;
		}
		else
		{
			cmd->forwardmove += cl_backspeed.GetFloat() * moveData.y;
		}

		cmd->sidemove += cl_sidespeed.GetFloat() * moveData.x;

		ControllerAnalogActionData_t action = steamapicontext->SteamController()->GetAnalogActionData( nControllerHandles[ nControllerNum ], g_ControllerCameraHandle );

		const float fSensitivityFactor = 0.25f;

		Vector2D vecMouseDelta = Vector2D( action.x, -action.y ) * fSensitivityFactor;

		//::input->SetLastUsedInput( LASTINPUT_STEAMCONTROLLER );
		if ( vecMouseDelta.Length() > 0 )
		{
			m_bControllerMode = true;
			if ( !GetPerUser().m_fCameraInterceptingMouse && g_pInputStackSystem->IsTopmostEnabledContext( m_hInputContext ) )
			{
				ApplySteamControllerCameraMove( nControllerNum, viewangles, cmd, vecMouseDelta );
			}
		} 
	}

	engine->SetViewAngles( viewangles );
}

#else
void CInput::ApplySteamControllerCameraMove( int nSlot, QAngle& viewangles, CUserCmd *cmd, Vector2D vecPosition ) {}
void CInput::SteamControllerMove( int nSlot, float flFrametime, CUserCmd *cmd ) {}
#endif
