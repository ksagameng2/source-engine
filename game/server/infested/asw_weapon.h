#ifndef _INCLUDED_ASW_WEAPON_H
#define _INCLUDED_ASW_WEAPON_H
#pragma once

#include "asw_weapon_shared.h"
#include "basecombatweapon_shared.h"
#include "iasw_server_usable_entity.h"

class CASW_Player;
class CASW_Marine;
class CASW_WeaponInfo;

static const char *s_pWeaponSpawnFlipThink = "WeaponSpawnFlipThink";

class CASW_Weapon : public CBaseCombatWeapon, public IASW_Server_Usable_Entity
{
public:
	DECLARE_CLASS( CASW_Weapon, CBaseCombatWeapon );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
	DECLARE_PREDICTABLE();

	CASW_Weapon();
	virtual ~CASW_Weapon();	
	virtual void Precache();
	bool DestroyIfEmpty( bool bDestroyWhenActive, bool bCheckSecondaryAmmo=false );
	bool DestroyHeldItem( void );

	virtual void ItemPostFrame(void);
	virtual void ItemBusyFrame(void);

	virtual bool HasAmmo();

	virtual void SetClip1(int i) { m_iClip1 = i; }
	virtual void SetClip2(int i) { m_iClip2 = i; }
	virtual int GetNumPellets() { return 1; }	// how many projectiles are fired off per firerate

	int	UpdateTransmitState();
	int ShouldTransmit( const CCheckTransmitInfo *pInfo );

	void DiffPrint(  char const *fmt, ... );

	// shared code	
	virtual bool IsCarriedByLocalPlayer();
	virtual const char *GetASWShootSound( int iIndex, int &iPitch );
	virtual void WeaponSound( WeaponSound_t sound_type, float soundtime = 0.0f );
	virtual void PrimaryAttack(void);
	virtual void SecondaryAttack();
	virtual bool IsPredicted( void ) const;
	virtual void StudioFrameAdvance();
	
	virtual bool IsConsumable( void );		// returns if this item is consumed upon use
	virtual bool DestroyOnButtonRelease() { return false; }  // whether this item should destroy on release of the fire button or not

	virtual bool ShouldMarineMoveSlow();		// is the weapon in slow mode (when firing or reloading)
	virtual void AdjustMovementScale( float &flMovementScale );			// get overall current movement scale (incorporates slowdown from heavy weapons, reloading, firing)
	virtual float GetTurnRateModifier();
	virtual bool CanDoForcedAction( int iForcedAction ) { return true; }		// check if we're allowed to perform a forced action (certain abilities limit this)
	virtual bool IsMeleeInhibited() { return false; }
	virtual bool IsFiringInhibited() { return false; }
	virtual float GetMadFiringBias() { return 1.0f; }	// scales the rate at which the mad firing counter goes up when we shoot aliens with this weapon
	virtual bool IsFiring();// const;
	virtual void ClearIsFiring();
	virtual void OnStoppedFiring();
	virtual void GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload );
	bool Holster( CBaseCombatWeapon *pSwitchingTo );
	virtual void Equip(CBaseCombatCharacter *pOwner);
	virtual void SetWeaponVisible( bool visible );
	virtual void HideMarineBodyGroups();
	virtual void ApplyWeaponSwitchTime();
	virtual void SendWeaponSwitchEvents();
	virtual const float GetAutoAimAmount();
	virtual const float GetVerticalAdjustOnlyAutoAimAmount();
	virtual void MarineDropped(CASW_Marine* pMarine);
	virtual bool ASWCanBeSelected( void );
	virtual bool ShouldFlareAutoaim() { return false; }
	virtual int GetEquipmentListIndex() { return m_iEquipmentListIndex; }
	const CASW_WeaponInfo* GetWeaponInfo() const;
	virtual bool OffhandActivate() { return false; };
	virtual bool SendWeaponAnim( int iActivity );
	virtual int WeaponRangeAttack1Condition( float flDot, float flDist );
	virtual bool IsOffensiveWeapon() { return true; }		// is this weapon an offensive gun type weapon (as opposed to a utility item)
	virtual bool IsRapidFire() { return true; }
	virtual int AmmoClickPoint(); // when this many rounds or less left in the gun, it will click when firing
	virtual int ASW_SelectWeaponActivity(int idealActivity);
	virtual bool SupportsBayonet();
	
	virtual float GetWeaponDamage( CBaseEntity *pTarget = NULL );
	virtual float GetBurnDamage( void );
	virtual float GetBurnDuration( void );
	virtual float GetWeaponRange( void ) { return 800; }
	
	// Crits
	CNetworkArray(int, m_iCrits, ASW_MAX_STORED_CRITS);
	CNetworkVar(float, m_fLastStoredCrit);
	void FireStoredCrit();
	void AddStoredCrit( int iType );
	int GetStoredCrit( int nIndex );
	void UseStoredCrit();
	bool HasStoredCrits();

	//virtual void ApplyExtraWeaponDamage( float &flDamage, CBaseEntity *pTarget = NULL );
	virtual bool ShouldAlienFlinch(CBaseEntity *pEntity, const CTakeDamageInfo &info);	
	virtual bool AllowsAutoSwitchFrom( void ) const;
	virtual bool WeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions );	
	virtual void InitWeaponVisibility();
	virtual const char *GetPrintName( void ) const;
	virtual const char *GetEquipIconName();

	virtual bool WeaponShouldProvideAttributes();
	virtual void CheckProvideAttributes();		// call when weapon is equipped to provide attributes
	virtual void CheckRemoveAttributes();		// call when weapon is unequipped to stop providing

	bool ASWIsMeleeWeapon( void ) { return m_bASWIsMeleeWeapon; }

	CNetworkVar(bool, m_bIsFiring);	

	// info that we get from the item or weapon scripts
	const char	*m_pPlayerWeaponModel;
	const char	*m_pWorldWeaponModel;
	float		m_flDamage;					// damage that each shot of the primary ammo does
	float		m_flFireRate;				// how frequently the weapon fires its primary ammo
	float		m_flReloadTime;				// base time it takes to reload the weapon
	float		m_flReloadFailTime;			// time from when you fail an active reload until you can shoot again
	int			m_iNumPellets;				// number of pellets this weapon fires per shot
	int			m_iMaxClip1;				// max number of bullets in clip1

	float		m_flBurnDamage;
	float		m_flBurnDuration;

	CASW_Player* GetCommander();
	CASW_Marine* GetMarine();
	virtual void OnMarineDamage(const CTakeDamageInfo &info) { }	// marine was hurt when holding this weapon

	// delayed firing (flares, hand grenades, etc.)
	virtual void DelayedAttack() { }
	bool m_bShotDelayed;
	float m_flDelayedFire;
	int m_iBurstShotsRemaining;

	virtual int GetMaxClip1( void ) const;
	virtual int GetDefaultClip1( void ) const;

	virtual float GetFireRate( void );

	// getting model info from the item or weapon script
	virtual const char *GetViewModel( int viewmodelindex = 0 ) const;
	virtual const char *GetWorldModel( void ) const;
	virtual int GetPlayerModelSkin( void );
	virtual int GetWorldModelSkin( void );

	// reloading
	virtual float GetReloadTime();
	virtual float GetReloadFailTime();
	virtual bool Reload();
	virtual bool ASWReload( int iClipSize1, int iClipSize2, int iActivity );
	virtual void SendReloadEvents();
	bool ReloadOrSwitchWeapons(void);
	bool IsReloading() const;
	virtual void FinishReload( void );
	virtual int DrawDebugTextOverlays( void );
	float m_fReloadClearFiringTime;
	// fast reload
	CNetworkVar(float, m_fReloadStart);
	CNetworkVar(float, m_fFastReloadStart);
	CNetworkVar(float, m_fFastReloadEnd);

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iClip1 );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iClip2 );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iPrimaryAmmoType );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iSecondaryAmmoType );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flNextPrimaryAttack );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flNextSecondaryAttack );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_nNextThinkTick );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flTimeWeaponIdle );

	// effects
	virtual const char* GetUTracerType();
	virtual int LookupAttachment( const char *pAttachmentName );

	// Item attributes
	virtual void Spawn();
	virtual void InitWeaponData();
	virtual void UpdateOnRemove();
	virtual void BecomeStoreItem();

	// Functions for weapons on the ground
	virtual void PlayLootDropSound();
	virtual void DefaultTouch( CBaseEntity *pOther );
	virtual void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual void FallInit( void );						// prepare to fall to the ground
	virtual void Drop( const Vector &vecVelocity );
	virtual bool AllowedToPickup(CASW_Marine *pMarine);
	CNetworkVar(float, m_fAssignedPickupDenyTime);
	CNetworkVar(int, m_iAssignedToPlayer);
	bool IsBeingCarried() const;
	void SetSpawnFlipStartPos( Vector vecStartPos ) { m_vecSpawnFlipStartPos = vecStartPos; }
	void SetSpawnFlipEndPos( Vector vecEndPos ) { m_vecSpawnFlipEndPos = vecEndPos; }
	void StartSpawnFlipping( Vector vecStart, Vector vecEnd, float flDuration );
	virtual void SpawnFlipThink();
	float m_flDelayedPushAway;
	int m_iPushAwayCount;
	bool m_bWasAsleep;
	bool m_bPlayDropSound;
	bool m_bIsSpawnFlipping;
	float m_flSpawnFlipStartTime;
	float m_flSpawnFlipEndTime;
	Vector m_vecSpawnFlipStartPos;
	Vector m_vecSpawnFlipEndPos;
	EHANDLE m_WeaponDropReserveEnt;

	// if this bool is true, player's cannot pickup the item
	// this gets set to false after ASW_ITEM_SPAWN_PICKUP_DELAY expires after spawn
	bool m_bSpawnDelayDenyPickup;

	// Identification
	CNetworkVar( bool, m_bIsIdentified );
	void	SetIdentified( bool bIdentified ) { m_bIsIdentified = bIdentified; }
	bool	IsIdentified( void );

	// IASW_Server_Usable_Entity implementation
	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable( CBaseEntity *pUser );
	virtual bool RequirementsMet( CBaseEntity *pUser ) { return true; }
	virtual void ActivateUseIcon( CASW_Player* pPlayer );
	virtual void MarineUsing( CASW_Marine* pMarine, float deltatime ) { }
	virtual void MarineStartedUsing( CASW_Marine* pMarine ) { }
	virtual void MarineStoppedUsing( CASW_Marine* pMarine ) { }
	virtual bool NeedsLOSCheck() { return true; }

	// Outputs
	COutputEvent m_OnPickup;
	COutputEvent m_OnDrop;

protected:
	int m_iEquipmentListIndex;
	bool m_bASWIsMeleeWeapon;
};

#endif /* _INCLUDED_ASW_WEAPON_H */