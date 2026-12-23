//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef CS_PLAYER_SHARED_H
#define CS_PLAYER_SHARED_H
#ifdef _WIN32
#pragma once
#endif


#include "networkvar.h"
#include "cs_weaponbase.h"


#ifdef CLIENT_DLL
	class C_CSPlayer;
#else
	class CCSPlayer;
#endif



// Data in the CS player that is accessed by shared code.
// This data isn't necessarily transmitted between client and server.
class CCSPlayerShared
{
public:

#ifdef CLIENT_DLL
	friend class C_CSPlayer;
	typedef C_CSPlayer OuterClass;
	DECLARE_PREDICTABLE();
#else
	friend class CCSPlayer;
	typedef CCSPlayer OuterClass;
#endif
	
	DECLARE_EMBEDDED_NETWORKVAR()
	DECLARE_CLASS_NOBASE( CCSPlayerShared );


	CCSPlayerShared();

	void	SetStamina( float stamina );
	float	GetStamina( void ) { return m_flStamina; }
	
	void	Init( OuterClass *pOuter );


	// TO DO: REPLACE CS METHODS WITH THESE.  THESE ARE YET UNUSED.
	bool	IsDucking( void ) const; 
	
	CCSWeaponBase* GetActiveCSWeapon() const;

	// TO DO: REPLACE CS METHODS WITH THESE.  THESE ARE YET UNUSED.
	void	SetSlowedTime( float t );
	float	GetSlowedTime( void ) const;
	bool	IsJumping( void ) { return m_bJumping; }
	void	SetJumping( bool bJumping );

	void	SetLastJumpTime( void );
	float	GetLastJumpTime( void ) const;

	bool	IsSprinting( void ) { return m_bIsSprinting; }

	// TO DO: REPLACE CS METHODS WITH THESE.  THESE ARE YET UNUSED.
	void	ForceUnzoom( void );

	void	SetSprinting( bool bSprinting );
	void	StartSprinting( void );
	void	StopSprinting( void );

	void ResetSprintPenalty( void );

	// TO DO: REPLACE CS METHODS WITH THESE.  THESE ARE YET UNUSED.
	void SetPlanting( bool bPlanting )
	{
		m_bPlanting = bPlanting;
	}
	bool IsPlanting( void ) { return m_bPlanting; } 
	void SetDefusing( bool bDefusing )
	{
		m_bDefusing = bDefusing;
	}
	bool IsDefusing( void ) { return m_bDefusing; }

	void ComputeWorldSpaceSurroundingBox( Vector *pVecWorldMins, Vector *pVecWorldMaxs );

private:


	CNetworkVar( float, m_flStamina );

	CNetworkVar( float, m_flSlowedUntilTime );
	CNetworkVar( float, m_flLastJumpTime );

	CNetworkVar( bool, m_bIsSprinting );

	CNetworkVar( bool, m_bPlanting );
	CNetworkVar( bool, m_bDefusing );

	bool m_bGaveSprintPenalty;

public:

	bool m_bJumping;

private:
	
	OuterClass *m_pOuter;
};			   



#endif // CS_PLAYER_SHARED_H
