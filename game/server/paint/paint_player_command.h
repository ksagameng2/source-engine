//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PAINT_PLAYER_COMMAND_H
#define PAINT_PLAYER_COMMAND_H
#pragma once


#include "edict.h"
#include "usercmd.h"
#include "player_command.h"
#include "igamemovement.h"

class IMoveHelper;
class CMoveData;
class CBasePlayer;

//-----------------------------------------------------------------------------
// Purpose: Server side player movement
//-----------------------------------------------------------------------------
class CPaintPlayerMove  : public CPlayerMove
{
public:
	DECLARE_CLASS_NOBASE( CPaintPlayerMove );
	
	// Construction/destruction
					CPaintPlayerMove( void );
	virtual			~CPaintPlayerMove( void ) {}

protected:
	// Finish movement
	virtual void	FinishMove( CBasePlayer *player, CUserCmd *ucmd, CMoveData *move );
};

//-----------------------------------------------------------------------------
// Singleton accessor
//-----------------------------------------------------------------------------
static CPaintPlayerMove g_PlayerMove;





#endif // PAINT_PLAYER_COMMAND_H
