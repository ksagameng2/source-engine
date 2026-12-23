//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
// asw_weapon_effectvolume_shared.h
//
// Purpose: This entity is spawned by code to leave behind some sort of weapon
//          effect (electricity, radiation, etc)
//
// TODO: This sort of functionality is ripe for Lua implementation once that feature
// TODO: is in
//
//===============================================================================

#ifndef ASW_WEAPON_EFFECTVOLUME_H
#define ASW_WEAPON_EFFECTVOLUME_H

#ifdef CLIENT_DLL
#define CASW_Weapon_EffectVolume C_ASW_Weapon_EffectVolume
#endif

class CASW_Weapon;

// Effect volume types
enum ASW_Weapon_EffectVolume_t
{
	ASW_WEV_RADIATION		= 0x00000001,
	ASW_WEV_ELECTRIC_BIG	= 0x00000002,
	ASW_WEV_STUMBLE			= 0x00000004,
	ASW_WEV_FF				= 0x00000008,
	ASW_WEV_BARREL			= 0x00000010,	// produced by a barrel
	ASW_WEV_SCORCH			= 0x00000020,	// from hover
};

class CASW_Weapon_EffectVolume : public CBaseEntity
{
	DECLARE_CLASS( CASW_Weapon_EffectVolume, CBaseEntity );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

public:
	CASW_Weapon_EffectVolume();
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

	void SetEffectFlag( ASW_Weapon_EffectVolume_t flag ) { m_nEffectType.Set( m_nEffectType.Get() | flag ); };
	void RemoveEffectFlag( ASW_Weapon_EffectVolume_t flag ) { m_nEffectType.Set( m_nEffectType.Get() & ~flag ); };
	bool HasEffectFlag( ASW_Weapon_EffectVolume_t flag ) { return !!(m_nEffectType.Get() & flag); };
	void SetOwnerWeapon( const CASW_Weapon* pWeapon ) { m_hWeapon = pWeapon; };

#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif
private:
	// m_hEffectTouching - list of entities currently in the volume
	CUtlVector<EHANDLE> m_hEffectTouching;	
	
	// m_hEffectTouchingTimes - time that an entity entered the volume
	CUtlVector<float> m_hEffectTouchingTimes;	

	float m_flDieTime;

	// m_nEffectType - bit vector of ASW_Weapon_EffectVolume_t
	CNetworkVar( int, m_nEffectType );

	// m_hWeapon - weapon that created us, used if the effect volume is doing attribute-based damage
	CHandle<CASW_Weapon> m_hWeapon;

#ifdef CLIENT_DLL
	CUtlReference<CNewParticleEffect> m_pEffect;
	float m_flNextBurnEffectTime;
	float m_flHoverBurnZPos;
#endif
};

#endif /* ASW_WEAPON_EFFECTVOLUME_H */