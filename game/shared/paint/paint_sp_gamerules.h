//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: Game rules for Paint.
//
//=============================================================================//
#ifndef PAINT_SP_GAMERULES_H
#define PAINT_SP_GAMERULES_H


#ifdef _WIN32
#pragma once
#endif


#include "gamerules.h"
//#include "hl2_gamerules.h"
#include "portal_gamerules.h"


#ifdef CLIENT_DLL
#define CPaintSPGameRules C_PaintSPGameRules
#define CPaintSPGameRulesProxy C_PaintSPGameRulesProxy
#endif


class CPaintSPGameRulesProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CPaintSPGameRulesProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();
};


class CPaintSPGameRules : public CPortalGameRules
{
public:
	DECLARE_CLASS( CPaintSPGameRules, CPortalGameRules );

	CPaintSPGameRules();
	virtual ~CPaintSPGameRules() {}

	virtual const char *GetGameDescription();
	virtual const CViewVectors* GetViewVectors() const;

private:

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE(); // This makes datatables able to access our private vars.
#else
	DECLARE_SERVERCLASS_NOBASE(); // This makes datatables able to access our private vars.

public:
	virtual float			FlPlayerFallDamage( CBasePlayer *pPlayer ) { return 0.0f; } //no fall damage in Paint
#endif
};


//-----------------------------------------------------------------------------
// Gets us at the Paint game rules
//-----------------------------------------------------------------------------
inline CPaintSPGameRules* PaintSPGameRules()
{
	return static_cast<CPaintSPGameRules*>(g_pGameRules);
}


#endif // PAINT_SP_GAMERULES_H
