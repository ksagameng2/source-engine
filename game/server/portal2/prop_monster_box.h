//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Core of the GlaDOS computer.
//
//=====================================================================================//

#include "cbase.h"
#include "baseentity.h"
#include "props.h"				// CPhysicsProp base class

enum
{
	DEFERRED_TRANSFORM_NONE,
	DEFERRED_TRANSFORM_BOX,
	DEFERRED_TRANSFORM_MONSTER
};

class CPropMonsterBox : public CPhysicsProp
{
public:
	DECLARE_CLASS( CPropMonsterBox, CPhysicsProp );
	DECLARE_DATADESC();

	CPropMonsterBox();
	~CPropMonsterBox();

	virtual void Spawn( void );
	virtual void Precache( void );

	virtual QAngle	PreferredCarryAngles( void ) { return QAngle( 180, 0, 180 ); }
	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }

	virtual void	OnFizzled( void );
	void			InputSilentDissolve( inputdata_t &in );

	void	BecomeBox( bool bForce );
	void	BecomeMonster( bool bForce );
	void	BecomeShortcircuit( void );
	void	InputBecomeBox( inputdata_t &inputdata );
	void	InputBecomeMonster( inputdata_t &inputdata );
	void	InputDissolve( inputdata_t &inputdata );
	void	InputBecomeShortcircuit( inputdata_t &inputdata );
	void	AnimateThink ( void );

	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	
	virtual void	OnPhysGunPickup( CBasePlayer* pPhysGunUser, PhysGunPickup_t reason );
	virtual void	OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t reason );

	virtual int		ObjectCaps( void ) { return (BaseClass::ObjectCaps() | (FCAP_IMPULSE_USE|FCAP_USE_IN_RADIUS)); }


private:
	bool	m_bIsShortcircuit;
	bool	m_bHeld;
	bool	m_bIsABox;
	bool	m_bForcedAsBox;
	bool	m_bIsFlying;
	float	m_flPushStrength;
	int		m_nBodyGroups;
	float	m_flBoxSwitchSpeed;
	int		m_nDeferredTransform;	// We'd like to change states but must wait until we're dropped
	bool	m_bAllowSilentDissolve;	// Added in DLC2.  Should we allow SilentDissolve intput to fire

	COutputEvent m_OnFizzled;
};
