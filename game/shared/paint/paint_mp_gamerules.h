//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: Game rules for Paint.
//
//=============================================================================//
#ifndef PAINT_MP_GAMERULES_H
#define PAINT_MP_GAMERULES_H


#ifdef _WIN32
#pragma once
#endif


#include "gamerules.h"
//#include "hl2_gamerules.h"
#include "portal_mp_gamerules.h"


#ifdef CLIENT_DLL
#define CPaintMPGameRules C_PaintMPGameRules
#define CPaintMPGameRulesProxy C_PaintMPGameRulesProxy
#endif


class PaintViewVectors : public PortalMPViewVectors
{
public:
	PaintViewVectors( 
		Vector vView,
		Vector vHullMin,
		Vector vHullMax,
		Vector vDuckHullMin,
		Vector vDuckHullMax,
		Vector vDuckView,
		Vector vObsHullMin,
		Vector vObsHullMax,
		Vector vDeadViewHeight,
		Vector vCrouchTraceMin,
		Vector vCrouchTraceMax ) :
	PortalMPViewVectors( 
		vView,
		vHullMin,
		vHullMax,
		vDuckHullMin,
		vDuckHullMax,
		vDuckView,
		vObsHullMin,
		vObsHullMax,
		vDeadViewHeight,
		vCrouchTraceMin,
		vCrouchTraceMax )
	{
	}	
};


class CPaintMPGameRulesProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CPaintMPGameRulesProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();
};


class CPaintMPGameRules : public CPortalMPGameRules
{
public:
	DECLARE_CLASS( CPaintMPGameRules, CPortalMPGameRules );

	CPaintMPGameRules();
	virtual ~CPaintMPGameRules() {}

	virtual const char *GetGameDescription();
	virtual const CViewVectors* GetViewVectors() const;
	virtual int WeaponShouldRespawn( CBaseCombatWeapon *pWeapon );

private:

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE(); // This makes datatables able to access our private vars.
#else
	DECLARE_SERVERCLASS_NOBASE(); // This makes datatables able to access our private vars.

public:

	virtual float			FlPlayerFallDamage( CBasePlayer *pPlayer ) { return 0.0f; } //no fall damage in Paint
	virtual bool			CanHavePlayerItem( CBasePlayer *pPlayer, CBaseCombatWeapon *pItem );

#endif
};


//-----------------------------------------------------------------------------
// Gets us at the Paint game rules
//-----------------------------------------------------------------------------
inline CPaintMPGameRules* PaintMPGameRules()
{
	return static_cast<CPaintMPGameRules*>(g_pGameRules);
}


#endif // PAINT_MP_GAMERULES_H
