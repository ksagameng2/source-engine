//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "c_indicator_panel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_LabIndicatorPanel, DT_LabIndicatorPanel, CLabIndicatorPanel )

	RecvPropBool( RECVINFO(m_bEnabled) ),
	RecvPropBool( RECVINFO( m_bStopped ) ),
	RecvPropBool( RECVINFO( m_bCountingDown ) ),
	RecvPropBool( RECVINFO( m_bIsCountdownTimer ) ),
	RecvPropBool( RECVINFO( m_bIsChecked ) ),
	RecvPropInt( RECVINFO( m_iPlayerPinged ) ),
	RecvPropFloat( RECVINFO( m_flTimerDuration ) ),
	RecvPropFloat( RECVINFO( m_flTimerStart ) ),

END_RECV_TABLE()

float C_LabIndicatorPanel::GetCountdownPercentage( void )
{
	if ( m_bCountingDown )
		return RemapValClamped( gpGlobals->curtime, m_flTimerStart, (m_flTimerStart+m_flTimerDuration), 1.0f, 0.0f );

	return 1.0f;
}
