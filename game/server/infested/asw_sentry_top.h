#ifndef _DEFINED_ASW_SENTRY_TOP_H
#define _DEFINED_ASW_SENTRY_TOP_H
#pragma once

class CASW_Player;
class CASW_Marine;
class CASW_Sentry_Base;
class ITraceFilter;

class CASW_Sentry_Top : public CBaseAnimating
{
public:
	DECLARE_CLASS( CASW_Sentry_Top, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache();

	CASW_Sentry_Top();
	virtual ~CASW_Sentry_Top();
	void	Spawn( void );
	void	AnimThink( void );
	virtual int				ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int UpdateTransmitState();
	void SetSentryBase(CASW_Sentry_Base* pSentryBase);
	void SetDeployYaw(float yaw) { m_fDeployYaw = anglemod(yaw); }
	void SetCurrentYaw(float yaw) { m_fCurrentYaw = anglemod(yaw); }
	virtual float GetSentryDamage();

	void PlayTurnSound();
	void StopTurnSound();
	bool m_bPlayingTurnSound;

	void UpdateGoal();
	void TurnToGoal(float deltatime);
	void FindEnemy();
	virtual bool IsValidEnemy( CAI_BaseNPC *pNPC ) { return true; }
	virtual void CheckFiring();
	virtual void Fire() { AssertMsg( false, "Abstract baseclass CASW_Sentry_Top was instanced\n" ); }
	virtual void MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );
	bool CanSee(CBaseEntity* pEnt);
	virtual ITraceFilter *GetVisibilityTraceFilter(); // new's up and returns a pointer to a trace filter. you must delete this trace filter after use.
	float GetYawTo(CBaseEntity* pEnt);
	float GetPitchTo(CBaseEntity* pEnt);
	Vector GetFiringPosition();
	
	float m_fLastThinkTime;
	float m_fNextFireTime;
	float m_fGoalYaw, m_fDeployYaw, m_fCurrentYaw;	

	int m_iEnemySkip;	
	EHANDLE m_hEnemy;	
	int m_iCanSeeError;
	int m_iAmmoType;
	int m_iBaseTurnRate;	// angles per second
	CNetworkVar(int, m_iSentryAngle);
	//float m_flTimeNextScanPing;
	float m_fTurnRate;		// actual turn rate	
	float m_flShootRange;

	// sound stuff
	float m_fLastTurnSoundTime;
	bool m_bPlayedEndFireSound;

	virtual const Vector& GetBulletSpread( void )
	{
		static Vector cone;
		
		cone = VECTOR_CONE_5DEGREES;

		return cone;
	}

	CASW_Sentry_Base* GetSentryBase();
	bool HasAmmo();
	int GetAmmo();
	const float GetRange() const { return m_flShootRange; } 
	//EHANDLE m_hSentryBase;
	CNetworkHandle(CBaseEntity, m_hSentryBase);
};



#endif /* _DEFINED_ASW_SENTRY_TOP_H */
