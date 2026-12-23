//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "cbase.h"
#include "player_command.h"
#include "igamemovement.h"
#include "gamemovement.h"
#include "in_buttons.h"
#include "ipredictionsystem.h"
#include "player.h"
#include "dota_gamemovement.h"
#include "dota_npc_base.h"
#include "dota_player.h"
#include "dota_gamerules.h"


extern IGameMovement *g_pGameMovement;
extern ConVar sv_noclipduringpause;

static CMoveData g_MoveData;
CMoveData *g_pMoveData = &g_MoveData;

IPredictionSystem *IPredictionSystem::g_pPredictionSystems = NULL;


//-----------------------------------------------------------------------------
// Sets up the move data for TF2
//-----------------------------------------------------------------------------
class CDOTAPlayerMove : public CPlayerMove
{
	DECLARE_CLASS( CDOTAPlayerMove, CPlayerMove );

public:
	virtual void	StartCommand( CBasePlayer *player, CUserCmd *cmd );
	virtual void	SetupMove( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move );
	virtual void	FinishMove( CBasePlayer *player, CUserCmd *ucmd, CMoveData *move );
	virtual void	RunCommand ( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *moveHelper );
};

// PlayerMove Interface
static CDOTAPlayerMove g_PlayerMove;

//-----------------------------------------------------------------------------
// Singleton accessor
//-----------------------------------------------------------------------------
CPlayerMove *PlayerMove()
{
	return &g_PlayerMove;
}

//-----------------------------------------------------------------------------
// Main setup, finish
//-----------------------------------------------------------------------------

void CDOTAPlayerMove::StartCommand( CBasePlayer *player, CUserCmd *cmd )
{
	BaseClass::StartCommand( player, cmd );
}

//-----------------------------------------------------------------------------
// Purpose: This is called pre player movement and copies all the data necessary
//          from the player for movement. (Server-side, the client-side version
//          of this code can be found in prediction.cpp.)
//-----------------------------------------------------------------------------
void CDOTAPlayerMove::SetupMove( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move )
{
	BaseClass::SetupMove( player, ucmd, pHelper, move );
}


//-----------------------------------------------------------------------------
// Purpose: This is called post player movement to copy back all data that
//          movement could have modified and that is necessary for future
//          movement. (Server-side, the client-side version of this code can 
//          be found in prediction.cpp.)
//-----------------------------------------------------------------------------
void CDOTAPlayerMove::FinishMove( CBasePlayer *player, CUserCmd *ucmd, CMoveData *move )
{
	// Call the default FinishMove code.
	BaseClass::FinishMove( player, ucmd, move );
}

//-----------------------------------------------------------------------------
// Purpose: Runs movement commands for the player
// Input  : *player - 
//			*ucmd - 
//			*moveHelper - 
// Output : void CPlayerMove::RunCommand
//-----------------------------------------------------------------------------
void CDOTAPlayerMove::RunCommand ( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *moveHelper )
{
	CDOTAPlayer *pDOTAPlayer = static_cast<CDOTAPlayer*>( player );
	Assert( pDOTAPlayer );

	StartCommand( pDOTAPlayer, ucmd );

	// Set globals appropriately
	gpGlobals->curtime		=  pDOTAPlayer->m_nTickBase * TICK_INTERVAL;
	gpGlobals->frametime	=  pDOTAPlayer->m_bGamePaused ? 0 : TICK_INTERVAL;

	// Add and subtract buttons we're forcing on the player
	ucmd->buttons |= pDOTAPlayer->m_afButtonForced;
	ucmd->buttons &= ~pDOTAPlayer->m_afButtonDisabled;

	g_pGameMovement->StartTrackPredictionErrors( pDOTAPlayer );
	// Latch in impulse.
	if ( ucmd->impulse )
	{
		pDOTAPlayer->m_nImpulse = ucmd->impulse;
	}

	// Update player input button states
	VPROF_SCOPE_BEGIN( "player->UpdateButtonState" );
	player->UpdateButtonState( ucmd->buttons );
	VPROF_SCOPE_END();

	CheckMovingGround( pDOTAPlayer, TICK_INTERVAL );

	// Copy from command to player unless game .dll has set angle using fixangle
	if ( pDOTAPlayer->pl.fixangle == FIXANGLE_NONE )
	{
		pDOTAPlayer->pl.v_angle = ucmd->viewangles;
	}
	else if( pDOTAPlayer->pl.fixangle == FIXANGLE_RELATIVE )   
	{
		pDOTAPlayer->pl.v_angle = ucmd->viewangles + pDOTAPlayer->pl.anglechange;
	}

	g_pMoveData->m_vecAngles = pDOTAPlayer->pl.v_angle;

	pDOTAPlayer->ExecuteOrder( ucmd->dota_unitorders );

	// TrackIR
	pDOTAPlayer->SetEyeAngleOffset(ucmd->headangles);
	pDOTAPlayer->SetEyeOffset(ucmd->headoffset);
	// TrackIR

	// Call standard client pre-think
	RunPreThink( pDOTAPlayer );

	// Call Think if one is set
	RunThink( pDOTAPlayer, TICK_INTERVAL );

	// Setup input.
	SetupMove( pDOTAPlayer, ucmd, moveHelper, g_pMoveData );

	pDOTAPlayer->SetCrosshairTracePos( ucmd->crosshairtrace );
	pDOTAPlayer->SetCrosshairEntity( ucmd->weaponselect );

	if ( pDOTAPlayer->GetMoveType() == MOVETYPE_NOCLIP )
	{
		g_pGameMovement->ProcessMovement( player, g_pMoveData );
	}
	
	// Copy output
	FinishMove( pDOTAPlayer, ucmd, g_pMoveData );

	// Let server invoke any needed impact functions
	VPROF_SCOPE_BEGIN( "moveHelper->ProcessImpacts" );
	moveHelper->ProcessImpacts();
	VPROF_SCOPE_END();

	RunPostThink( pDOTAPlayer );
	
	g_pGameMovement->FinishTrackPredictionErrors( pDOTAPlayer );
	g_pGameMovement->Reset();

	FinishCommand( pDOTAPlayer );

	// Let time pass
	pDOTAPlayer->m_nTickBase++;
}