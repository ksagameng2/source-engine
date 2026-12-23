#ifndef _INCLUDED_ASW_EGG_H
#define _INCLUDED_ASW_EGG_H
#pragma once

#include "asw_shareddefs.h"

class CASW_Parasite;
class CASW_Spawner;

class CASW_Egg : public CBaseAnimating
{
public:
	DECLARE_CLASS( CASW_Egg, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void	Precache();

					CASW_Egg();
	virtual			~CASW_Egg();
	void			Spawn( void );
	void			UpdateOnRemove( void );
	Class_T			Classify( void ) { return (Class_T) CLASS_ASW_EGG; }
	void			AnimThink( void );
	void			SetupParasiteThink();
	virtual int		ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int				UpdateTransmitState();
	virtual bool	CreateVPhysics();
	virtual void	OnDifficultyChanged( int iDifficulty );
	virtual void	InitHealth();

	// damage related
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker );
	virtual void	Ignite( float flFlameLifetime, bool bNPCOnly = true, float flSize = 0.0f, bool bCalledByLevelDesigner = false );

	void			ParasiteDied(CASW_Parasite* pParasite);

	void			OnAlienSpawn( void );

	static float	s_fNextSpottedChatterTime;

private:
	CASW_Parasite	*GetParasite();

	void			Open(CBaseEntity* pOther);
	void			Hatch(CBaseEntity* pOther);
	void			EggTouch(CBaseEntity* pOther);
	void			CheckEggSize();
	void			SpawnFragments(int flags);
	void			SpawnCreature( bool bDoParasites, bool bDoNonParasites );
	void			ResetEgg();

	bool		m_bOpen, m_bHatched;
	float		m_fHatchTime, m_fEggResetTime, m_fEggCloseTime;
	bool		m_bStoredEggSize;
	Vector		m_vecStartSurroundMins, m_vecStartSurroundMaxs;
	bool		m_bMadeParasiteVisible;
	bool		m_bFixedJumpDirection;
	float		m_fNextMarineCheckTime;

	float		m_fNextRegenerationTime;

	CHandle<CASW_Spawner> m_hSpawner;
	EHANDLE		m_hHatchedCreature;
	EHANDLE		m_hBurner;
	bool		m_bSkipEggChatter;
	bool		m_bEmptyEgg;
	bool		m_bRequiresLosToOpen;

	float		m_flEggChatterRadius;
	bool		m_bDoneEggChatter;

	CNetworkVar( float, m_fEggAwake );	// controls green lines on the outside
	CNetworkVar( bool, m_bOnFire );
	CNetworkVar( bool, m_bDisabled );

	SpawnerParams_t m_SpawnerParams;
	string_t m_iszAlienClassName; // classname of the NPC(s) that will be created.

	// i/o
	COutputEvent m_OnOpened;
	COutputEvent m_OnHatched;
	COutputEvent m_OnDestroyed;
	COutputEvent m_OnEggReset;
	void InputOpen( inputdata_t &inputdata );
	void InputHatch( inputdata_t &inputdata );
	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );
};


#endif /* _INCLUDED_ASW_EGG_H */