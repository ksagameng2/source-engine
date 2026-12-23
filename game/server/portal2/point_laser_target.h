//===== Copyright (c) Valve Corporation, All rights reserved. =====//
//
//  Purpose: a target that reacts to being touched by an env_portal_laser
//
//==========================================================================//

#ifndef POINT_LASERTARGET_H
#define POINT_LASERTARGET_H
#ifdef _WIN32
#pragma once
#endif


enum TargetPowerState_e	
{
	UNPOWERED,
	POWERING_DOWN,
	POWERING_UP,
	POWERED,
};

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class ICatcher
{
public:
	virtual void OnPowered( void ) = 0;
	virtual void OnUnPowered( void ) = 0;
};

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CCatcher	: public ICatcher
{
public:
	virtual void OnPowered( void ) { }
	virtual void OnUnPowered( void ){ }
};

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CPortalLaserTarget : public CBaseEntity
{
public:
	DECLARE_CLASS( CPortalLaserTarget, CBaseEntity );

	virtual void Spawn( void );

	virtual int OnTakeDamage( const CTakeDamageInfo &info );

	bool IsTerminalPoint( void ) const { return m_bTerminalPoint; }
	
	void SetCatcher( CCatcher *pParent ) { m_pCatcher = pParent; }

	bool IsPowered( void );
	

protected:

	void DisableThink( void );

	COutputEvent		m_OnPowered;
	COutputEvent		m_OnUnpowered;
	bool				m_bPowered;
	bool				m_bTerminalPoint;
	CCatcher			*m_pCatcher;
	string_t			m_ModelName;



	DECLARE_DATADESC();
};



//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CLaserCatcher	: public CBaseAnimating, public CCatcher
{
public:
	DECLARE_CLASS( CLaserCatcher, CBaseAnimating );
	DECLARE_DATADESC();

	CLaserCatcher( void );
	
	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual bool	CreateVPhysics( void );
	virtual void	Activate( void );
	virtual void	AnimateThink( void );
	virtual void	UpdateOnRemove( void );

	virtual void	OnPowered( void );
	virtual void	OnUnPowered( void );
	
	virtual bool	PoweringDown( void );
	virtual bool 	PoweringUp( void );

	virtual void	CreateHelperEntities( void );
	virtual const char	*GetCatcherModelName();
	virtual bool	IsTerminalPoint();

	virtual float	SpinUp( float flSpinRate );
	virtual float	SpinDown( float flSpinRate );
	virtual void	OnRestore( void );
	


protected:
	CPortalLaserTarget	*m_pCatcherLaserTarget;
	COutputEvent	m_OnPowered;
	COutputEvent	m_OnUnpowered;

	int				m_iPowerState;

private:
	// animation sequences
	int				m_IdleSequence;
	int				m_PowerOnSequence;

	int				m_iTargetAttachment;

	int				m_iOffSkin;
	int				m_iOnSkin;
	bool			m_bRusted;
};


//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CLaserRelay	: public CLaserCatcher
{
	DECLARE_CLASS( CLaserRelay, CLaserCatcher );
	DECLARE_DATADESC();

	virtual const char	*GetCatcherModelName();
	virtual bool	IsTerminalPoint();
};

#endif	// POINT_LASERTARGET_H