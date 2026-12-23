#ifndef _INCLUDED_ASW_FLOCK_H
#define _INCLUDED_ASW_FLOCK_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"
#include "asw_flock_shared.h"
#include "asw_flock_leader.h"

class CASW_Flock : public CASW_BlendedAlien
{
public:

	DECLARE_CLASS( CASW_Flock, CASW_BlendedAlien  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void		Spawn();
	virtual void		Precache();

	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_RUNNER; }

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();

	virtual bool		FCanCheckAttacks();
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual bool		CanStartBurrowed() { return true; }

	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();

	virtual void NPCThink();
	virtual void InitFlock();

	void SimulateFlock();
	void SimulateMember( int iMember, float flDeltaTime );
	void UpdateOffsets();
	void HurtMarines();

	virtual bool TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr );
	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );

	Vector GetPosition( int iMember );
	const Vector& GetVelocity( int iMember ) { return m_vecVelocity[ iMember ]; }

	inline void SetPosition( int iMember, const Vector &vecPosition );
	inline void SetVelocity( int iMember, const Vector &vecVelocity );

	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int UpdateTransmitState();

	CASW_Flock_Leader* GetFlockLeader() { return m_hFlockLeader.Get(); }
	void SetFlockLeader( CASW_Flock_Leader *pLeader ) { m_hFlockLeader = pLeader; }
	const Vector& GetFlockLeaderPosition();
	void UpdateFlockLeaderState();
	CNetworkVar( int, m_iFlockLeaderState );

	CNetworkArray( int, m_iOffsetX, MAX_FLOCK_MEMBERS );
	CNetworkArray( int, m_iOffsetY, MAX_FLOCK_MEMBERS );
	CNetworkArray( int, m_iOffsetZ, MAX_FLOCK_MEMBERS );
	CNetworkArray( int, m_iYaw, MAX_FLOCK_MEMBERS );
	CNetworkArray( int, m_iMemberHealth, MAX_FLOCK_MEMBERS );
	CNetworkVar( Vector, m_vecFlockCenter );

	Vector m_vecPosition[ MAX_FLOCK_MEMBERS ];
	Vector m_vecVelocity[ MAX_FLOCK_MEMBERS ];
	Vector m_vecWallAvoidance[ MAX_FLOCK_MEMBERS ];
	Vector m_vecSeekSpot;
	float m_flLastMeleeTime[ MAX_FLOCK_MEMBERS ];

	CNetworkVar( int, m_iPositionParity );
	float m_flNextNetworkOffsetsTime;
	CHandle<CASW_Flock_Leader> m_hFlockLeader;
	//CNetworkVar( float, m_flFlockSimulationTime );

	void InitFlockParams();
	CASW_Flock_Params m_FlockParams[ NUM_FLOCK_LEADER_STATES ];
	float m_flCurrentFlockLeaderCohesion;
	float m_flTouchDamage;

private:

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_FLOCK_H
