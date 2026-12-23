//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//
//=============================================================================//

#if !defined ( ENV_PORTAL_LASER_H )
#define ENV_PORTAL_LASER_H 
#ifdef _WIN32
#pragma once
#endif

#include "envlaser.h"
#include "sprite.h"

#define LASER_DAMAGE_AMOUNT 150.0f

DECLARE_AUTO_LIST( IPortalLaserAutoList );

class CPortalLaser : public CBaseAnimating, public IPortalLaserAutoList
{
	DECLARE_CLASS( CPortalLaser, CBaseAnimating );
	DECLARE_SERVERCLASS();

public:
	// IPortalLaserAutoList
	IMPLEMENT_AUTO_LIST_GET();

	CPortalLaser();
	~CPortalLaser();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Activate( void );
	virtual void	UpdateOnRemove( void );
	virtual bool	CreateVPhysics( void );
	virtual int		UpdateTransmitState();

	Vector ClosestPointOnLineSegment( const Vector &vPos );

	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );

	CPortalLaser *m_pParentLaser;
	CPortalLaser *m_pChildLaser;			// Needed for the template list

	DECLARE_DATADESC();

private:
	void	RemoveChildLaser();
	void	UpdateNextLaser( const Vector& vecStart, const Vector& vecDirection, CBaseEntity *pReflector = NULL );
	void	FireLaser( const Vector &vecStart, const Vector &vecDirection, CBaseEntity *pReflector = NULL );
	bool	ReflectLaserFromEntity( CBaseEntity *pReflector );

	bool	InPVS( void );
	void	CreateHelperEntities( void );
	void	CreateSoundProxies( void );
	void	DamageEntity( CBaseEntity *pVictim, float flAmount );
	void	TurnOn( void );
	void	TurnOff( void );
	bool	IsOn( void );

	void	TurnOnGlow( void );
	void	TurnOffGlow( void );

	void	TurnOffLaserSound( void );

	void	StrikeThink( void );
	void	BeamDamage( trace_t *ptr );

	void	UpdateSoundPosition( const Vector &vecStart, const Vector &vecEnd );
	bool	StrikeEntitiesAlongLaser( const Vector &vecStart, const Vector &vecEnd, Vector *pVecOut );

	bool	ShouldAutoAim( CBaseEntity* pEntity );

	void	SetFromReflectedCube( bool bFromReflectedCube ) { m_bFromReflectedCube = bFromReflectedCube; }
	
	struct PortalLaserInfo_t
	{
		Vector vecStart;
		Vector vecEnd;
		CUtlVector< CBaseEntity* > sortedEntList;
	};
	typedef CUtlVector< PortalLaserInfo_t > PortalLaserInfoList_t;

	CBaseEntity* TraceLaser( bool bIsFirstTrace, const Vector& vecStart, const Vector& vecDirection, float& flTotalBeamLength, trace_t& tr, PortalLaserInfoList_t& infoList, Vector* pVecAutoAimOffset = NULL );
	CBaseEntity* GetEntitiesAlongLaser( const Vector &vecStart, const Vector &vecEnd, Vector *pVecOut, PortalLaserInfoList_t& infoList, bool bIsFirstTrace );
	void	DamageEntitiesAlongLaser( const PortalLaserInfoList_t& infoList, bool bAutoAim = false );

	Vector					m_vecNearestSoundSource[ MAX_PLAYERS ];
	CBaseEntity				*m_pSoundProxy[ MAX_PLAYERS ];
	CSoundPatch				*m_pAmbientSound[ MAX_PLAYERS ];
	CInfoPlacementHelper	*m_pPlacementHelper;
	int						m_iLaserAttachment;
	string_t				m_ModelName;
	bool					m_bStartOff;
	bool					m_bFromReflectedCube;
	bool					m_bGlowInitialized;
	bool					m_bAutoAimEnabled;
	bool					m_bNoPlacementHelper;

	CNetworkVar( EHANDLE, m_hReflector );
	CNetworkVector( m_vStartPoint );
	CNetworkVector( m_vEndPoint );
	CNetworkVar( bool, m_bLaserOn );
	CNetworkVar( bool, m_bIsLethal );
	CNetworkVar( bool, m_bIsAutoAiming );
	CNetworkVar( bool, m_bShouldSpark );
	CNetworkVar( bool, m_bUseParentDir );
	CNetworkQAngle( m_angParentAngles );
	QAngle m_angPortalExitAngles;
};

#endif