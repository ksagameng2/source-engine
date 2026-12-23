//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_GAMEMOVEMENT_H
#define DOTA_GAMEMOVEMENT_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "gamemovement.h"


class CDOTAGameMovement : public CGameMovement
{
public:
	DECLARE_CLASS( CDOTAGameMovement, CGameMovement );

	CDOTAGameMovement();

	void PerformCameraMovement( float flForwardMove, float flSideMove, CMoveData *pMoveData );
};

#endif