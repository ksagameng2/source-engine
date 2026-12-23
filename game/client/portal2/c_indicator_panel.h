//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#ifndef C_LAB_INDICATOR_H
#define C_LAB_INDICATOR_H

#include "cbase.h"

class C_LabIndicatorPanel : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_LabIndicatorPanel, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	bool	IsEnabled( void ) { return m_bEnabled; }
	float	GetCountdownPercentage( void );
	bool	IsCountingDown( void ) { return m_bCountingDown; }
	bool	IsCountdownTimer( void ) { return m_bIsCountdownTimer; }
	bool	IsPaused( void ) { return m_bStopped; }
	bool	IsChecked( void ) { return m_bIsChecked; }
	int		GetPlayerPinged( void ) { return m_iPlayerPinged; }

private:
	bool	m_bEnabled;
	bool	m_bStopped;
	bool	m_bCountingDown;
	bool	m_bIsCountdownTimer;
	bool	m_bIsChecked;
	int		m_iPlayerPinged;
	float	m_flTimerDuration;
	float	m_flTimerStart;
};

#endif //C_LAB_INDICATOR_H