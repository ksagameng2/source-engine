//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_NPC_PORTAL_TURRET_FLOOR_H
#define C_NPC_PORTAL_TURRET_FLOOR_H

#include "c_ai_basenpc.h"
#include "c_portal_beam_helper.h"
#include "portal2/player_pickup.h"

#ifdef PORTAL2
#include "c_hitbox_damaged_entity.h"
#endif

#ifdef PORTAL2
class C_NPC_Portal_FloorTurret : public C_HitBoxDamagedEntity< C_AI_BaseNPC >, public CDefaultPlayerPickupVPhysics
#else
class C_NPC_Portal_FloorTurret : public C_AI_BaseNPC, public CDefaultPlayerPickupVPhysics
#endif
{
public:
	DECLARE_CLASS( C_NPC_Portal_FloorTurret, C_HitBoxDamagedEntity< C_AI_BaseNPC > );
	DECLARE_CLIENTCLASS();

	C_NPC_Portal_FloorTurret();
	virtual ~C_NPC_Portal_FloorTurret( void );

	virtual void	Spawn( void );
	virtual void	ClientThink( void );

	bool	IsLaserOn( void ) { return m_bLaserOn; }
	void	LaserOff( void );
	void	LaserOn( void );
	float	LaserEndPointSize( void );

	//IPlayerPickupVPhysics
	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }
	virtual QAngle	PreferredCarryAngles( void ) { return QAngle( -45, 0, 0 ); }

	virtual bool	ShouldPredict( void );
	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual bool PredictionErrorShouldResetLatchedForAllPredictables( void ) { return false; }
	virtual const Vector& GetRenderOrigin( void );

private:
	void UpdateBeam( const Vector &vecMuzzle, const Vector &vecMuzzleDir );

	C_PortalBeamHelper m_beamHelper;

	bool	m_bOutOfAmmo;
	bool	m_bLaserOn;
	bool	m_bIsFiring;
	EHANDLE m_hCurrentTarget;
	int		m_sLaserHaloSprite;
	float	m_fPulseOffset;

	float	m_bBeamFlickerOff;
	float	m_fBeamFlickerTime;

	Vector	m_vLastMuzzle;
	Vector	m_vLastMuzzleDir;
	float	m_flNextBeamUpdate;

};

#endif // ifndef C_NPC_PORTAL_TURRET_FLOOR_H
