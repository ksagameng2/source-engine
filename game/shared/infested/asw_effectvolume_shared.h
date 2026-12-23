//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
// asw_effectvolume_shared.h
//
// Purpose: This entity is spawned by code to leave behind some sort of weapon
//          effect (electricity, radiation, etc). It's derived from the 
//			weapon_effectvolume, but does not retain a pointer to the marine or 
//			weapon; instead, all of its attributes are set at creation time.
//
//
//===============================================================================

#ifndef ASW_EFFECTVOLUME_H
#define ASW_EFFECTVOLUME_H

#ifdef CLIENT_DLL
#define CASW_EffectVolume C_ASW_EffectVolume
#endif

class CASW_Weapon;

struct placeholder_t 
{
	placeholder_t() { AssertMsg( false, "Instanced a placeholder_t" ); }
	operator char() const { return 0; }
};

// Effect volume types
enum ASW_EffectVolume_t
{
	ASW_WEV_RADIATION		= 0x00000001,
	ASW_WEV_ELECTRIC_BIG	= 0x00000002,
	ASW_WEV_STUMBLE			= 0x00000004,
	ASW_WEV_FF				= 0x00000008,
	ASW_WEV_BARREL			= 0x00000010,	// produced by a barrel
	ASW_WEV_SCORCH			= 0x00000020,	// from hover
};

class CParticleSystemDefinition;
class CASW_EffectVolume : public CBaseEntity
{
	DECLARE_CLASS( CASW_EffectVolume, CBaseEntity );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:
	CASW_EffectVolume();
	void Spawn( void );
#ifndef CLIENT_DLL
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_PVSCHECK ); };
	void EffectTouch( CBaseEntity *pOther );
	void EffectThink();
	void EffectHurt( CBaseEntity *pEnt );
	bool EffectTouching( CBaseEntity *pEnt );
	bool IsValidEffectTarget( CBaseEntity *pOther );
	void SetDuration( float flDuration );
#else
	virtual void ClientThink( void );
#endif

	void SetEffectFlag( ASW_EffectVolume_t flag ) { m_nEffectType.Set( m_nEffectType.Get() | flag ); };
	void RemoveEffectFlag( ASW_EffectVolume_t flag ) { m_nEffectType.Set( m_nEffectType.Get() & ~flag ); };
	bool HasEffectFlag( ASW_EffectVolume_t flag ) { return !!(m_nEffectType.Get() & flag); };

	CParticleSystemDefinition *GetParticleDef() const;

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif
protected:
	// m_hEffectTouching - list of entities currently in the volume
	CUtlVector<EHANDLE> m_hEffectTouching;	
	
	// m_hEffectTouchingTimes - time that an entity entered the volume
	CUtlVector<float> m_hEffectTouchingTimes;	

	// start time for the effect. the volume will remain invisible
	// and intangible until this time.
	float m_flStartTime;

	// end time for the effect.
	float m_flDieTime;

	/// Which particle effect this effect volume should spawn.
	placeholder_t m_szParticlePropName;

	// m_nEffectType - bit vector of ASW_EffectVolume_t
	CNetworkVar( int, m_nEffectType );

#ifdef CLIENT_DLL
	CUtlReference<CNewParticleEffect> m_pEffect;
	float m_flNextBurnEffectTime;
	float m_flHoverBurnZPos;
#endif
};

#endif /* ASW_EFFECTVOLUME_H */