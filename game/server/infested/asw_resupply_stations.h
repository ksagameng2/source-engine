#ifndef _INCLUDED_ASW_RESUPPLY_STATIONS_H
#define _INCLUDED_ASW_RESUPPLY_STATIONS_H

#include "triggers.h"
#include "asw_prop_dynamic.h"
#include "iasw_server_usable_entity.h"

class CASW_Marine;
class CASW_Weapon;

// a volume that heals, or reammos, the marines standing within.
class CASW_Marine_Resupply_Volume : public CBaseTrigger
{
public:
	DECLARE_CLASS( CASW_Marine_Resupply_Volume, CBaseTrigger );
	DECLARE_DATADESC();

	CASW_Marine_Resupply_Volume();

	virtual void StartTouch( CBaseEntity *pOther );
	virtual void EndTouch( CBaseEntity *pOther );
	virtual bool PassesTriggerFilters(CBaseEntity *pOther);

	virtual void Spawn();

	enum ResupplyType
	{
		kHEALTH = 0, // heals the marines to 100% health over a period of time
		kAMMO   = 1, // resupplies the marines to 100% ammo over a period of time
		kRESUPPLYTYPE_MAX,
	};


protected:
	typedef void (CASW_Marine_Resupply_Volume::*ThinkFuncPtr_t)(void) ;

	void AddMarine(CASW_Marine *pMarine);
	void RemoveMarine(CASW_Marine *pMarine);

		// think functions -- called each tickrate while at least one player stands on the pad
	void HealThink();
	void AmmoThink();
	// gets the appropriate think function for this class (depending on the resupply type)
	ThinkFuncPtr_t GetThinkFunction();


	int m_nResupplyType;

	// // particle effect
	CUtlVector<CHandle<CASW_Marine>> m_Marines; // those being healed herein
	// TODO: collapse above redundant vector with 
	// CBaseTrigger::m_hTouchingEntities
};




// a box that dispenses ammunition (or theoretically health, but that is unimplemented at this time)
class CASW_Marine_Resupply_Object : public CASW_Prop_Dynamic, public IASW_Server_Usable_Entity
{
public:
	DECLARE_CLASS( CASW_Marine_Resupply_Object, CASW_Prop_Dynamic );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Marine_Resupply_Object();
	virtual void Spawn();

	enum ResupplyType
	{
		kHEALTH = 0, // heals the marines to 100% health over a period of time
		kAMMO   = 1, // resupplies the marines to 100% ammo over a period of time
		kRESUPPLYTYPE_MAX,
	};

#pragma region IASW_Server_Usable_Entity
	virtual CBaseEntity* GetEntity()  { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool RequirementsMet(CBaseEntity *pUser);
	virtual void ActivateUseIcon(CASW_Player* pPlayer);
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime);
	virtual bool NeedsLOSCheck();
#pragma endregion // IASW_Server_Usable_Entity

protected:
	// perform the appropriate resupply action upon the given marine
	void Resupply( CASW_Marine *pMarine );

	ResupplyType m_nResupplyType : 8;

private:
	static bool IsFullOfAmmo( const CASW_Marine *pMarine );
};




#endif // _INCLUDED_ASW_RESUPPLY_STATIONS_H