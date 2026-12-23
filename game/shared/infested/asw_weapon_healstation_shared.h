#ifndef _ASW_WEAPON_HEALSTATION_H
#define _ASW_WEAPON_HEALSTATION_H
#pragma once

#include "asw_weapon_ability_shared.h"

#ifdef CLIENT_DLL
class C_ASW_HealStation_Object : public CBaseCombatCharacter, public IASW_Client_Usable_Entity
{
public:
	DECLARE_CLASS( C_ASW_HealStation_Object, CBaseCombatCharacter );
	DECLARE_CLIENTCLASS();

	C_ASW_HealStation_Object();

	bool IsAssembled() { return m_bAssembled; }

	/*
	virtual const char* GetLoopSoundName( void ) { return "ASW_MedGrenade.BuffLoop"; }
	virtual const char* GetStartSoundName( void ) { return "ASW_MedGrenade.StartBuff"; }
	virtual const char* GetActivateSoundName( void ) { return "ASW_MedGrenade.GrenadeActivate"; }
	virtual const char* GetPingEffectName( void ) { return "medgrenade_pulse"; }
	virtual const char* GetArcEffectName( void ) { return "medgrenade_attach_arc"; }
	virtual const char* GetArcAttachmentName( void ) { return "zipline"; }
	*/

	int GetHealthStationIconTextureID();	
	static bool s_bLoadedHealthStationIcons;
	static int s_nHealthStationIconTextureID;

	virtual C_BaseEntity* GetEntity() { return this ; }
	virtual bool IsUsable(C_BaseEntity *pUser);
	virtual bool GetUseAction(ASWUseAction &action, C_ASW_Marine *pUser);
	virtual void CustomPaint(int ix, int iy, int alpha) {}
	virtual bool ShouldPaintBoxAround() { return true; }
	virtual bool NeedsLOSCheck() { return false; }

	CNetworkVar(bool, m_bAssembled);
	CNetworkVar(float, m_fAssembleProgress);
};

#else

class CASW_HealStation_Object : public CBaseCombatCharacter, public IASW_Server_Usable_Entity
{
	DECLARE_CLASS( CASW_HealStation_Object, CBaseCombatCharacter );

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:

	CASW_HealStation_Object();

	virtual void	Spawn( void );
	virtual void	Precache( void );

	void	AnimThink( void );
	virtual int				ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int UpdateTransmitState();	

	virtual float GetObjectGravity( void );

	//virtual bool ShouldTouchEntity( CBaseEntity *pEntity );

	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool RequirementsMet(CBaseEntity *pUser) { return true; }
	virtual void ActivateUseIcon(CASW_Player* pPlayer);
	virtual void MarineUsing(CASW_Marine* pMarine, float deltatime);
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
	virtual bool NeedsLOSCheck() { return false; }
	virtual bool IsActive( void ) { return true; }

	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void Suicide();

	CNetworkVar(bool, m_bAssembled);
	CNetworkVar(float, m_fAssembleProgress);

	CSoundPatch *m_pHealingInUseSound;
	float m_flHealPerSecond;
};
#endif


#ifdef CLIENT_DLL
#define CASW_Weapon_HealStation C_ASW_Weapon_HealStation
#endif

class CASW_Weapon_HealStation : public CASW_Weapon_Ability
{
public:
	DECLARE_CLASS( CASW_Weapon_HealStation, CASW_Weapon_Ability );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	virtual void Precache();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();

		virtual void PrimaryAttack( void );
		virtual void DropStation( void );

		virtual CASW_HealStation_Object* CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
							const AngularImpulse &rotSpeed, CBaseEntity *pOwner );

		virtual float GetThrowSpeed( void );
	#else
	
	#endif

	EHANDLE m_hCurrentActiveHealStation;
};



#endif /* _ASW_WEAPON_HEALSTATION_H */
