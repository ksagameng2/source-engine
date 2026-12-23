//========= Copyright © 1996-2008, Valve Corporation, All rights reserved. ====
//
// Purpose:
//
//=============================================================================

#ifndef LOGIC_TIMESCALE_H
#define LOGIC_TIMESCALE_H
#pragma once

//-----------------------------------------------------------------------------
// Purpose: Used to relay outputs/inputs from the player to the world and vice versa
//-----------------------------------------------------------------------------
class CLogicTimeScale : public CLogicalEntity
{
	DECLARE_CLASS( CLogicTimeScale, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CLogicTimeScale();
	~CLogicTimeScale();

	void InputSetDesiredTimescale( inputdata_t &inputdata );
	void InputSetTimescaleBlendTime( inputdata_t &inputdata );

private:
	float m_flBlendTime;
	float m_flTimeScale;
};


#endif	// LOGIC_TIMESCALE_H