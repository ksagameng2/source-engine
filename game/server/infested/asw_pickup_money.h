#ifndef _INCLUDED_ASW_PICKUP_MONEY_H
#define _INCLUDED_ASW_PICKUP_MONEY_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_pickup.h"

class CSprite;
class CSpriteTrail;

class CASW_Pickup_Crystal : public CASW_Pickup
{
	DECLARE_CLASS( CASW_Pickup_Crystal, CASW_Pickup );
	DECLARE_SERVERCLASS();
public:
	CASW_Pickup_Crystal(void);
	virtual ~CASW_Pickup_Crystal(void);

	virtual void Spawn();
	virtual void Precache();
	virtual void ItemTouch( CBaseEntity *pOther );
	virtual void CreateEffects();

	// money isn't picked up using E
	virtual bool AllowedToPickup(CASW_Marine *pMarine) { return false; }
	virtual bool IsUsable(CBaseEntity *pUser) { return false; }
	virtual void SetIsSpawnFlipping( float flMaxPickupDelay );

	static int m_nTrailSprite;
	float m_flCanPickupMaxTime;

	bool m_bSpawnDelayDenyPickup : 1;
	enum 
	{
		kTYPE_MONEY,
		kTYPE_HEALTH,
		kTYPE_POWER
	} m_nCrystalType : 7; ///< blue, red, or yellow?

	CHandle<CSprite>		m_pMainGlow;
	CHandle<CSpriteTrail>	m_pGlowTrail;

	EHANDLE					m_hAttacker;
};

#endif // _INCLUDED_ASW_PICKUP_MONEY_H