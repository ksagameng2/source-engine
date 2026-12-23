#ifndef ASW_MARINE_H
#define ASW_MARINE_H
#pragma once

#include "asw_marine_shared.h"
#include "asw_vphysics_npc.h"
#include "asw_playeranimstate.h"
#include "asw_shareddefs.h"
#include "ihasattributes.h"
#include "asw_inventory_manager.h"
#include "asw_buff_manager.h"
#include "vguiscreen.h"
#include "iasw_server_usable_entity.h"


class CASW_Player;
class CASW_Marine_Resource;
class CASW_Marine_Profile;
class CASW_Weapon;
class CASW_MarineSpeech;
class CASW_SimpleAI;
class CASW_Pickup;
class CASW_Pickup_Weapon;
class CASW_Ammo;
//class CASW_Item_AmmoClip;
class CASW_Alien;
class CMoveData;
class IASW_Vehicle;
class CASW_Remote_Turret;
class CRagdollProp;
class CASW_Hack;
class CBeam;
class CASW_Body_Snatch_State;
class CASW_Harvester;
class CASW_Melee_Attack;
class CASW_Weapon_Ability_Buff;
class CASW_Weapon_Ability;
class CASW_Pet;
class CASW_Weapon_EffectVolume;
class CASW_Weapon_Ability_Hook;
class CASW_Pickup_Crystal;
extern ConVar asw_marine_death_parasite;
extern ConVar asw_marine_death_parasite_slowby;

// typedeffed to make it obvious where we are using the harvester as a body snatcher
// (since it may be replaced with some other class in the future):
// typedef CASW_Harvester CASW_BodySnatcher;
#define CASW_BodySnatcher CASW_Harvester

class CASW_Marine : public CASW_VPhysics_NPC, public IASWPlayerAnimStateHelpers, public IHasAttributes, public IBuffable, public IASW_Server_Usable_Entity
{
public:
	DECLARE_CLASS( CASW_Marine, CASW_VPhysics_NPC );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

#include "asw_marine_shared_enums.h"

	CASW_Marine();
	virtual ~CASW_Marine();

	virtual void Precache();
	virtual void PrecacheSpeech();
	
	virtual void	UpdateOnRemove( void );
	virtual void	Spawn( void );
	void	SetModelFromProfile();
	void	SelectModelFromProfile();
	void	SelectModel();
	
	CAI_Senses *CreateSenses();

	// determine if an arbitrary entity is a CASW_Marine
	static bool IsMarine( CBaseEntity* pEntity );

	// Thinking
	virtual void Think(void);
	void PostThink();	
	virtual void ASWThinkEffects();
	
	// Networking
	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int	UpdateTransmitState();	
	void SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways );

	// Camera
	virtual const QAngle& ASWEyeAngles( void );
	Vector EyePosition(void);	
	float m_fCameraShiftFraction;

	// Classification
	Class_T	Classify( void );
	virtual bool IsPlayerAlly( CBasePlayer *pPlayer );

	// Animation
	IASWPlayerAnimState *m_PlayerAnimState;
	void DoAnimationEvent( PlayerAnimEvent_t event );
	void DoAnimationEventToAll( PlayerAnimEvent_t event );
	void HandleAnimEvent( animevent_t *pEvent );
	
	// Marine resource
	void SetMarineResource(CASW_Marine_Resource *pMR);
	CASW_Marine_Resource* GetMarineResource() const;
	CASW_Marine_Profile* GetMarineProfile();
	EHANDLE m_MarineResource;

	// Commander/Inhabiting	
	virtual const char *GetPlayerName() const;
	void SetCommander(CASW_Player *player);		// sets which player commands this marine
	CASW_Player* GetCommander() const;
	bool IsInhabited();
	void SetInhabited(bool bInhabited);
	void InhabitedBy(CASW_Player *player);		// called when a player takes direct control of this marine
	void UninhabitedBy(CASW_Player *player);	// called when a player stops direct control of this marine	
	CNetworkHandle (CASW_Player, m_Commander); 	// the player in charge of this marine
	void SetInitialCommander(CASW_Player *player);
	char m_szInitialCommanderNetworkID[64];		// ASWNetworkID of the first commander for this marine in this mission
	void PerformResurrectionEffect( void );		///< issue any special effects or sounds on resurrection

	// Alien related
	bool IsAlienNear();	// is an alien nearby? (used by speech to know if we should shout urgent lines)
	void HurtAlien(CBaseEntity *pAlien, const CTakeDamageInfo &info);
	void HurtJunkItem(CBaseEntity *pAlien, const CTakeDamageInfo &info);
	float m_fMadFiringCounter;
	static float s_fNextMadFiringChatter;
	float m_fNextAlienWalkDamage;	// timer for pain from walking on aliens

	// Sound
	CASW_MarineSpeech* GetMarineSpeech() { return m_MarineSpeech; }		
	CASW_MarineSpeech* m_MarineSpeech;
	float m_fLastStillTime;
	float m_fIdleChatterDelay;
	static float s_fNextIdleChatterTime;	// team next chatter time
	
	// Light related
	virtual bool FlashlightTurnOn( bool playSound = false );
	virtual void FlashlightTurnOff( bool playSound = false );
	void FlashlightToggle();
	bool HasFlashlight();

	// Movement
	// these stop movement, doesn't actually do anything here on the server! but used for melee anims to keep in sync.
	float GetStopTime() { return m_fStopMarineTime; }
	void SetStopTime(float fTime) { m_fStopMarineTime = fTime; }
	CNetworkVar(float, m_fStopMarineTime);
	virtual bool ASWAnim_CanMove();
	virtual float MaxSpeed();
	void AvoidPhysicsProps( CUserCmd *pCmd );
	void    PhysicsSimulate( void );		
	virtual void InhabitedPhysicsSimulate();
	int m_nOldButtons;
	virtual bool ShouldPlayerAvoid( void );
	virtual float GetIdealSpeed() const;
	float m_fCachedIdealSpeed;
	virtual float GetIdealAccel( ) const;
	virtual float MaxYawSpeed( void );
	float	m_fLastStuckTime;	// gets set when we're stuck (used to turn on our phys shadow to push away phys objects)
	CNetworkVar(bool, m_bPreventMovement);	// if true, the player will send zeroed movement commands (used by queen tentacles)
	virtual void SetPlayerAvoidState();
	virtual unsigned int PhysicsSolidMaskForEntity() const;

	// Movement constraints
	void	ActivateMovementConstraint( CBaseEntity *pEntity, const Vector &vecCenter, float flRadius, float flConstraintWidth, float flSpeedFactor, bool constraintPastRadius = false );
	void	DeactivateMovementConstraint( );

	// Attached entity - the marine can attach itself to another entity which will generate usercmds client-side
	//  that push the player toward the attached entity
	//  this isn't sync'd - server needs to keep track of the attached entity just to avoid pushing it away in TryPlayerMove()
	void			SetAttachedEntity( CBaseEntity *pAttachEnt ) { m_hAttachEntity = pAttachEnt; };
	CBaseEntity*	GetAttachedEntity() { return m_hAttachEntity; };

	CNetworkHandle( CBaseEntity, m_hConstraintEntity );
	CNetworkVector( m_vecConstraintCenter );
	CNetworkVar( float, m_flConstraintRadius );
	CNetworkVar( float, m_flConstraintWidth );
	CNetworkVar( float, m_flConstraintSpeedFactor );
	CNetworkVar( bool, m_bConstraintPastRadius );

	// Texture names and surface data, used by CASW_MarineGameMovement
	int				m_surfaceProps;
	surfacedata_t*	m_pSurfaceData;
	float			m_surfaceFriction;
	char			m_chTextureType;
	char			m_chPreviousTextureType;	// Separate from m_chTextureType. This is cleared if the player's not on the ground.

	// melee
	void PhysicsShove();
	void DoMeleeDamageTrace( float flYawStart, float flYawEnd );
	void PlayMeleeImpactEffects( CBaseEntity *pEntity, trace_t *tr );
	void ApplyMeleeDamage( CBaseEntity *pHitEntity, CTakeDamageInfo &dmgInfo, Vector &vecAttackDir, trace_t *tr );
	void ApplyLifeSteal( CBaseEntity *pEntity, float flDamageDealt );
	CBaseEntity *MeleeTraceHullAttack( const Vector &vecStart, const Vector &vecEnd, const Vector &vecMins, const Vector &vecMaxs, bool bHitBehindMarine, float flAttackCone );
	
	// Keep track of recent melee hits so we can perform wide area of effect melee attacks without double-damaging entities
	CUtlVector<CBaseEntity*>	m_RecentMeleeHits;

	CNetworkVar(float, m_fNextMeleeTime);
	int GetAlienMeleeFlinch();
	CNetworkVar( int, m_iMeleeAttackID );
	CASW_Melee_Attack *GetCurrentMeleeAttack();
	Vector m_vecMeleeStartPos;
	float m_flMeleeStartTime, m_flMeleeLastCycle;
	float m_flMeleeYaw;
	bool m_bFaceMeleeYaw;
	bool m_bMeleeCollisionDamage;
	bool m_bMeleeComboKeypressAllowed;
	bool m_bMeleeComboKeyPressed;
	bool m_bMeleeComboTransitionAllowed;
	bool m_bMeleeMadeContact;
	int m_iMeleeAllowMovement;
	bool m_bMeleeKeyReleased; 
	bool m_bMeleeHeavyKeyHeld;
	bool m_bMeleeChargeActivate;
	int m_iUsableItemsOnMeleePress;
	CNetworkVar( float, m_flMeleeHeavyKeyHoldStart );
	virtual void HandlePredictedAnimEvent( int event, const char* options );
	int m_iPredictedEvent[ASW_MAX_PREDICTED_MELEE_EVENTS];
	float m_flPredictedEventTime[ASW_MAX_PREDICTED_MELEE_EVENTS];
	const char* m_szPredictedEventOptions[ASW_MAX_PREDICTED_MELEE_EVENTS];
	int m_iNumPredictedEvents;
	int m_iOnLandMeleeAttackID;
	float GetBaseMeleeDamage() { return m_flBaseMeleeDamage; }
	float m_flBaseMeleeDamage;

	CNetworkVar( bool, m_bNoAirControl );

	// jump jets
	CNetworkVar( int, m_iJumpJetting );
	CNetworkHandle( CASW_Weapon_EffectVolume, m_hHoverScorch );
	Vector m_vecJumpJetStart;
	Vector m_vecJumpJetEnd;
	float m_flJumpJetStartTime;
	float m_flJumpJetEndTime;
	float m_flHoverSpeedScale;
	CHandle<CASW_Weapon_Ability_Hook> m_hRetractingHook;
	
	// Custom conditions, schedules and tasks
	enum
	{
		COND_ASW_NEW_ORDERS = BaseClass::NEXT_CONDITION,
		COND_ASW_BEGIN_RAPPEL,
		NEXT_CONDITION,

		SCHED_ASW_HOLD_POSITION = BaseClass::NEXT_SCHEDULE,
		SCHED_ASW_RANGE_ATTACK1,
		SCHED_ASW_USING_OVER_TIME,
		SCHED_ASW_OVERKILL_SHOOT,
		SCHED_ASW_MOVE_TO_ORDER_POS,
		SCHED_ASW_FOLLOW_MOVE,
		SCHED_ASW_FOLLOW_WAIT,
		SCHED_ASW_FOLLOW_BACK_OFF,
		SCHED_ASW_RAPPEL_WAIT,
		SCHED_ASW_RAPPEL,
		SCHED_ASW_CLEAR_RAPPEL_POINT, // Get out of the way for the next guy		
		NEXT_SCHEDULE,

		TASK_ASW_TRACK_AND_FIRE = BaseClass::NEXT_TASK,		
		TASK_ASW_FACE_HOLDING_YAW,
		TASK_ASW_FACE_USING_ITEM,
		TASK_ASW_FACE_ENEMY_WITH_ERROR,
		TASK_ASW_OVERKILL_SHOOT,
		TASK_ASW_GET_PATH_TO_ORDER_POS,
		TASK_ASW_GET_PATH_TO_FOLLOW_TARGET,
		TASK_ASW_FACE_RANDOM_WAIT,
		TASK_ASW_GET_BACK_OFF_PATH,
		TASK_ASW_WAIT_FOR_FOLLOW_MOVEMENT,
		TASK_ASW_CHATTER_CONFIRM,
		TASK_ASW_RAPPEL,
		TASK_ASW_HIT_GROUND,
		TASK_ASW_ORDER_TO_DEPLOY_SPOT,
		NEXT_TASK,
	};

	// asw schedule stuff
	virtual int SelectSchedule();
	virtual int SelectFollowSchedule();
	virtual int TranslateSchedule( int scheduleType );
	virtual void RunTaskRangeAttack1( const Task_t *pTask );
	virtual void StartTaskRangeAttack1( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual void StartTask(const Task_t *pTask);
	virtual void UpdateEfficiency( bool bInPVS );
	
	// orders and holding position	
	virtual bool OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	float GetHoldingYaw() { return m_fHoldingYaw; }
	float m_fHoldingYaw;
	CNetworkVar(int, m_ASWOrders);
	ASW_Orders GetASWOrders() { return (ASW_Orders) m_ASWOrders.Get(); }
	void SetASWOrders(ASW_Orders NewOrders, float fHoldingYaw=-1, const Vector *pOrderPos=NULL);
	void OrdersFromPlayer(CASW_Player* pPlayer, ASW_Orders NewOrders, CBaseEntity *pMarine, bool bChatter, float fHoldingYaw=-1, Vector *pVecOrderPos = NULL);	// called by the player when ordering this marine about	
	virtual bool CreateBehaviors();
	CNetworkHandle(CBaseEntity, m_hMarineFollowTarget);   // the marine we're currently ordered to follow, to be shown on the scanner and used by custom follow code
	void ProjectBeam( const Vector &vecStart, const Vector &vecDir, int width, int brightness, float duration );
	void Scan();
	float m_flTimeNextScanPing;
	Vector m_vecMoveToOrderPos;
	bool m_bDoneOrderChatter;
	CASW_Marine* TooCloseToAnotherMarine();	// returns a marine we're standing too close to
	const Vector& GetFollowPosition();
	bool NeedToFollowMove();
	float m_fRandomFacing;
	float m_fNewRandomFacingTime;
			
	// Hacking
	CNetworkVar( bool,  m_bHacking );			// is this marine currently hacking a button panel or computer?
	CNetworkHandle( CASW_Hack, m_hCurrentHack );		// the current hack object (not the computer console itself) we're hacking

	// experience
	void IncrementXP( float flInc );
	void OnSkillPointAwarded();

	// ammo
	bool CarryingAGunThatUsesAmmo( int iAmmoIndex);
	virtual int	GiveAmmo( int iCount, int iAmmoIndex, bool bSuppressSound = false );
	virtual int	GiveAmmoToAmmoBag( int iCount, int iAmmoIndex, bool bSuppressSound = false );
	virtual int	Weapon_GetSlot( const char *pszWeapon, int iSubType = 0 ) const;  // Returns slot by actual inventory belt slot
	void Weapon_Equip( CBaseCombatWeapon *pWeapon );
	void Weapon_Equip_In_Index( CBaseCombatWeapon *pWeapon, int index );	// like weapon_equip, but tries to put the weapon in the specific index
	void Weapon_Equip_Post( CBaseCombatWeapon *pWeapon);
	void UpdateBodygroups();
	int GetWeaponIndex( CBaseCombatWeapon *pWeapon ) const;		// returns weapon's position in our myweapons array
	int GetNumberOfWeaponsUsingAmmo(int iAmmoType);
	virtual void TookAmmoPickup( const char *szAmmoType );
	int GetTotalAmmoCount(int iAmmoIndex);
	int GetTotalAmmoCount(char *szName);
	int GetWeaponAmmoCount(int iAmmoIndex);
	int GetWeaponAmmoCount(char *szName);
	void ThrowAmmo(int iInventorySlot, int iTargetMarine, int iAmmoType);	 // throwing ammo from the ammo bag
	bool CheckAutoWeaponSwitch();	// AI switching weapons automatically if hurt while using a non-offensive weapon
	int m_iHurtWithoutOffensiveWeapon;	// tracks how many times the AI marine's been hurt without a weapon selected
	virtual void OnOutOfAmmo(bool bChatter);

	// weapons
	void AddWeaponToScavengedList( CASW_Weapon *pWeapon );
	void RemoveWeaponFromScavengedList( CASW_Weapon *pWeapon );
	virtual bool Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex=0 ) ;
	virtual bool Weapon_CanSwitchTo( CBaseCombatWeapon *pWeapon );
	CASW_Weapon* GetASWWeapon(int index) const;	
	CASW_Ammo* GetASWEquippedAmmo(int index);	
	int GetWeaponPositionForPickup( const char* szWeaponClass, int iDesiredSlot = -1 );	// returns which slot in the m_hWeapons array this pickup should go in
	bool TakeWeaponPickup( CASW_Weapon* pWeapon, int iDesiredSlot = -1 );
	void CreateWeaponPickupIcon( CASW_Weapon* pWeapon );
	bool TakeAmmoPickup(CASW_Ammo* pAmmo);				// takes a clip from an ammo pickup
	int TakeAmmoPickup( CASW_Ammo* pAmmo, int iDesiredSlot = -1);			// picks up an ammo clip by dragging it, returns the number given
	void CreateAmmoPickupIcon( CASW_Ammo* pAmmo, int iAmount );		// created the animated icon that moves from the world item to your hud
	void CreateAmmoPickupIcon( const Vector &worldpos, const char *szAmmoIcon, int iAmount );		// created the animated icon that moves from the world item to your hud
	void CreateCrystalPickupIcon( CASW_Pickup_Crystal* pCrystal, int iType, int iAmount = 0  );
	bool HandleAmmoStack(CASW_Ammo* pNewAmmo, CASW_Ammo* pOldAmmo, int iNewAmmoIndex, int iOldAmmoIndex);
	bool CanStackAmmo( CASW_Ammo* pNewAmmo, CASW_Ammo* pOldAmmo );  // check if this is ammo, matches the same ammo type as the one we are trying to pick up and the old ammo is not at max stack size
	bool HasThisSpecialAbility( CASW_Weapon *pWeapon );
	bool DropWeapon(int iWeaponIndex, bool bNoSwap = false);		// drops the weapon on the ground as a weapon pickup
	bool DropWeapon(CASW_Weapon* pWeapon, bool bNoSwap, const Vector *pvecTarget=NULL, const Vector *pVelocity=NULL);
	bool MoveInventory( CASW_Weapon* pWeapon, int iDesiredSlot );		// moves a weapon in your inventory into a new slot
	bool CanMoveWithIdentifyRules( CASW_Weapon *pFromWeapon, CASW_Weapon *pToWeapon = NULL, int iFromSlot = -1, int iToSlot = -1 );
	virtual void Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget /* = NULL */, const Vector *pVelocity /* = NULL */ );	// HL version	
	virtual CBaseCombatWeapon* ASWAnim_GetActiveWeapon();
	CASW_Weapon* GetActiveASWWeapon( void ) const;	
	virtual Vector Weapon_ShootPosition();					// source point for firing weapons	
	
	virtual void FireBullets( const FireBulletsInfo_t &info );
	virtual void FireRegularBullets( const FireBulletsInfo_t &info );
	virtual void FirePenetratingBullets( const FireBulletsInfo_t &info, int iMaxPenetrate, float fPenetrateChance, int iSeedPlus, bool bAllowChange=true, Vector *pPiercingTracerEnd=NULL );
	virtual void FireBouncingBullets( const FireBulletsInfo_t &info, int iMaxBounce, int iSeedPlus=0 );
	void InitDamageAttributeEffects( CASW_Weapon *pWeapon, int iSeedPlus=0 );
	void DoDamageAttributeEffects( CBaseEntity *pTarget, CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	int m_iDamageAttributeEffects;
	CBaseCombatWeapon* GetLastWeaponSwitchedTo();
	EHANDLE m_hLastWeaponSwitchedTo;
	float m_fStartedFiringTime;
	virtual void AimGun();
	float m_fLastShotAlienTime;
	float m_fLastShotJunkTime;
	virtual void DoMuzzleFlash();
	virtual void DoImpactEffect( trace_t &tr, int nDamageType );
	void MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );
	void MakeUnattachedTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );	
	float GetFireRateModifier(); ///< return value gets multiplied against GetFireRate() for each weapon this marine fires
	float m_flLastAttributeExplosionSound;

	//crits
	CNetworkVar( bool, m_bFiringStoredCrit );

	bool HasSuitAbility( int nSuitAbilitySlot );
	void SelectSuitAbility( int nSuitAbilitySlot );
	void SelectNextSuitAbility( int nDelta ); // nDelta = +1 for next, -1 for prev
	void BeginCastSelectedSuitAbility();
	void EndCastSelectedSuitAbility();
	bool IsCastingSuitAbility() { return m_bCastingSuitAbility.Get(); }
	bool IsFiringInhibited();
	bool IsMeleeInhibited();
	void InhibitFiring( bool bInhibit ) { m_bInhibitFiring.Set( bInhibit ); }
	void InhibitMelee( bool bInhibit ) { m_bInhibitMelee.Set( bInhibit ); }
	CASW_Weapon_Ability* GetSelectedSuitAbility( void );
	CASW_Weapon_Ability* GetAbility(int iInventoryIndex) const;
	CNetworkHandle( CASW_Weapon_Ability, m_hSelectedSuitAbility );
	CNetworkVar( bool, m_bCastingSuitAbility );
	CNetworkVar( bool, m_bInhibitFiring );
	CNetworkVar( bool, m_bInhibitMelee );
	bool m_bFiredFromGamepad;

	// AI control of firing
	bool AIWantsToFire();
	bool AIWantsToFire2();
	bool AIWantsToReload();
	bool m_bWantsToFire, m_bWantsToFire2;
	float m_fMarineAimError;
	CNetworkVar(float, m_fAIPitch);	// pitch aim of the AI, so it can be shown by the clientside anims
	virtual bool SetNewAimError(CBaseEntity *pTarget);
	virtual void AddAimErrorToTarget(Vector &vecTarget);
	virtual Vector GetActualShootTrajectory( const Vector &shootOrigin );
	virtual Vector GetActualShootPosition( const Vector &shootOrigin );
	virtual bool FInViewCone( const Vector &vecSpot );
	virtual bool FInViewCone( CBaseEntity *pEntity ) { return FInViewCone( pEntity->WorldSpaceCenter() ); }
	virtual bool WeaponLOSCondition(const Vector &ownerPos, const Vector &targetPos, bool bSetConditions );
	virtual float GetFollowSightRange();
	virtual float GetCloseCombatSightRange();

	// overkill shooting (the AI marine firing for a period longer than strictly necessary)
	float m_fOverkillShootTime;
	Vector m_vecOverkillPos;


	// health related
	virtual void InitHealth();
	void AddSlowHeal( int iHealAmount, float flHealRateScale, CASW_Marine *pMedic );
	CNetworkVar(bool, m_bSlowHeal);
	CNetworkHandle( CVGuiScreen, m_hHealthPanel );
	int m_iSlowHealAmount;
	float m_flHealRateScale;
	float m_fNextSlowHealTick;
	float m_fNextSlowHurtTick;
	float m_fNextPassiveRegenTick;	
	void BecomeInfested(CASW_Alien* pAlien);
	void CureInfestation(CASW_Marine *pHealer, float fCureFraction);
	bool m_bPlayedCureScream;	// have we played a scream sound for our parasite?
	bool IsInfested() const;
	CNetworkVar(float, m_fInfestedTime);	// how much time left on the infestation
	int m_iInfestCycle;	
	CNetworkVar(float, m_fHealthRechargeStart);
	bool m_bHealthCharged;
	float GetHealthRechargeStart( void ) { return m_fHealthRechargeStart; }
	void SetHealthRechargeStart( float flStart );
	void ASWThinkHealthCharge();
	CNetworkVar(float, m_fHealthStationUseStart);
	float GetHealthStationUseStart( void ) { return m_fHealthStationUseStart; }
	void SetHealthStationUseStart( float flStart );

	virtual void ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker );
	virtual void Ignite( float flFlameLifetime, bool bNPCOnly = true, float flSize = 0.0f, bool bCalledByLevelDesigner = false );
	virtual void Extinguish();
	virtual	bool		AllowedToIgnite( void ) { return !IsInvulnerable(); }
	inline bool Flammable() { return AllowedToIgnite(); }
	float m_fNextPainSoundTime;
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual bool ShouldDropActiveWeaponWhenKilled() { return false; }
	virtual bool BecomeRagdollOnClient( const Vector &force );
	void Suicide();
	bool IsWounded() const;	// less than 60% health
	int OnTakeDamage_Alive( const CTakeDamageInfo &info );
	float AdjustDamageForArmor( const CTakeDamageInfo &info );
	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	virtual void Bleed( const CTakeDamageInfo &info, const Vector &vecPos, const Vector &vecDir, trace_t *ptr );
	
	// suit power
	CNetworkVar(int, m_iSuitPower);
	CNetworkVar(int, m_iMaxSuitPower);
	CNetworkVar(float, m_fSuitPowerRechargeStart);
	float m_fNextSuitPowerTick;
	bool m_bSuitPowerCharging;
	int	GetSuitPower( void ) { return m_iSuitPower; }
	void SetSuitPower( int nPower ) { m_iSuitPower = nPower; }
	void RemoveSuitPower( int nPower );
	void RefundSuitPower( int nPower );
	float GetSuitPowerRechargeStart( void ) { return m_fSuitPowerRechargeStart; }
	void SetSuitPowerRechargeStart( float flStart );
	void ASWThinkSuitPowerCharge();

	void SpawnHealthDisplayPanel( void );
	void DestroyHealthDisplayPanel( void );

	virtual bool ShouldGib( const CTakeDamageInfo &info );
	virtual bool Event_Gibbed( const CTakeDamageInfo &info );
	virtual bool HasHumanGibs() { return true; }
	//CNetworkVar(float, m_fDieHardTime);	// If set, marine is in DIE HARD mode, this is the time at which marine will die
	virtual float GetReceivedDamageScale( CBaseEntity *pAttacker );
	CNetworkVar(float, m_fFFGuardTime);	// if set, marine cannot fire any weapons for a certain amount of time
	virtual void ActivateFriendlyFireGuard(CASW_Marine *pVictim);
	virtual float GetFFAbsorptionScale();
	float m_fLastFriendlyFireTime;
	float m_fFriendlyFireAbsorptionTime;				// timer for friendly fire damage
	bool m_bDoneWoundedRebuke;
	float m_fFriendlyFireDamage;	// keeps track of friendly fire damage done to this marine (so healing medals don't reward healing of FF damage)
	CHandle<CASW_Marine> m_hInfestationCurer;	// the last medic to cure us of some infestation - give him some stats if I survive the infestation
	CNetworkVar(bool, m_bOnFire);
	virtual bool TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr );

	// using entities over time
	virtual bool StartUsing(CBaseEntity *pEntity);
	virtual void StopUsing();
	inline CBaseEntity *GetUsingEntity() const { return m_hUsingEntity.Get(); }
	CNetworkHandle( CBaseEntity, m_hUsingEntity );
	void SetFacingPoint(const Vector &vec, float fDuration);
	CNetworkVar(Vector, m_vecFacingPointFromServer);
	float m_fStopFacingPointTime;
	float m_fLastASWThink;
	virtual int DrawDebugTextOverlays();
	virtual void DrawDebugGeometryOverlays();
	float m_fUsingEngineeringAura;	// last time this tech marine had his engineering aura used

	// emote system
	void TickEmotes(float d);
	bool TickEmote(float d, bool bEmote, bool& bClientEmote, float& fEmoteTime);
	void DoEmote(int iEmote);
	CNetworkVar(bool, bEmoteMedic);
	CNetworkVar(bool, bEmoteAmmo);
	CNetworkVar(bool, bEmoteSmile);
	CNetworkVar(bool, bEmoteStop);
	CNetworkVar(bool, bEmoteGo);
	CNetworkVar(bool, bEmoteExclaim);
	CNetworkVar(bool, bEmoteAnimeSmile);
	CNetworkVar(bool, bEmoteQuestion);
	bool bClientEmoteMedic, bClientEmoteAmmo, bClientEmoteSmile, bClientEmoteStop,
		bClientEmoteGo, bClientEmoteExclaim, bClientEmoteAnimeSmile, bClientEmoteQuestion; 		// these are unused by the server.dll but are here for shared code purposes
	float fEmoteMedicTime, fEmoteAmmoTime, fEmoteSmileTime, fEmoteStopTime,
		fEmoteGoTime, fEmoteExclaimTime, fEmoteAnimeSmileTime, fEmoteQuestionTime;

	// driving
	virtual void StartDriving(IASW_Vehicle* pVehicle);
	virtual void StopDriving(IASW_Vehicle* pVehicle);
	IASW_Vehicle* GetASWVehicle();
	bool IsDriving() { return m_bDriving; }
	bool IsInVehicle() { return m_bIsInVehicle; }
	CNetworkHandle( CBaseEntity, m_hASWVehicle );
	CNetworkVar( bool, m_bDriving );
	CNetworkVar( bool, m_bIsInVehicle );

	// controlling a turret
	bool IsControllingTurret();
	CASW_Remote_Turret* GetRemoteTurret();
	CNetworkHandle( CASW_Remote_Turret, m_hRemoteTurret );

	// freezing (disabled for marines)
	virtual void		Freeze( float flFreezeAmount = -1.0f, CBaseEntity *pFreezer = NULL, Ray_t *pFreezeRay = NULL );
	virtual bool		ShouldBecomeStatue();

	// fear (for controlling camera distance, etc.)
	float GetFearCameraFraction();
	CNetworkVar( float, m_flFear );

	// incapacitation and death.
	void SetKnockedOut(bool bKnockedOut);
	inline void SetDevourStartTime( float flTime ) { m_flDevourStartTime = flTime; }
	inline void SetDevourEndTime( float flTime ) { m_flDevourEndTime = flTime; }
	float GetDevourEndTime() { return m_flDevourEndTime.Get(); }
	float GetDevourStartTime() { return m_flDevourStartTime.Get(); }
	CRagdollProp* GetRagdollProp();
	CASW_Body_Snatch_State *GetBodySnatchState( void ) const; ///< may return NULL
	inline CASW_BodySnatcher *GetBodySnatcher( void ) const; ///< may return NULL
	CASW_BodySnatcher *MakeBodySnatcher( void );
	void SetInvulnerabilityTimer( float secs ); ///< make this marine invulnerable for n seconds into the future
	inline bool IsInvulnerable() const ; 
	void StartInfestationIncap(); ///< make the marine infested as part of a deferred incap sequence 
	// see also: void OnStopInfestationIncap(CASW_Marine *pHealer);
	bool IsIncap() const; ///< is the marine incapacitated (via bodysnatching or infestation)
	CNetworkHandle( CASW_Marine, m_hDisinfestor );
	inline CASW_Marine *GetDisinfestor() { return m_hDisinfestor.Get(); } ///< return the person uninfesting me, if any exists.
	CNetworkVar( float, m_flDisinfestmentTime );		// if I'm being disinfested, the time at which that finishes.

	CNetworkVar( bool, m_bKnockedOut ); 
	CNetworkVar( float, m_flDevourEndTime );		// time at which harvester will kill the marine  (hijacked for infestation incap)
	CNetworkVar( float, m_flDevourStartTime );		// time at which devour timer started (hijacked for infestation incap)
	CNetworkHandle( CBaseEntity, m_hKnockedOutRagdoll );
	float m_fUnfreezeTime;

	// IASW_Server_Usable_Entity
#pragma region IASW_Server_Usable_Entity 
	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool RequirementsMet(CBaseEntity *pUser) { return true; } // redundant with IsUsable
	virtual void ActivateUseIcon(CASW_Player* pPlayer); // called when thing is used
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime);
	virtual bool NeedsLOSCheck() { return false; }
#pragma endregion

	// custom rappeling
	bool IsWaitingToRappel() { return m_bWaitingToRappel; }
	void BeginRappel();
	void SetDescentSpeed();
	void CreateZipline();
	void CutZipline();
	virtual void CleanupOnDeath( CBaseEntity *pCulprit, bool bFireDeathOutput );

	// We want to do this on our marines even when they're not using move type step (i.e. inhabited by the player)
	virtual bool ShouldCheckPhysicsContacts( void ) { return ( (GetMoveType() == MOVETYPE_STEP || Classify() == CLASS_ASW_MARINE) && VPhysicsGetObject() ); }

	virtual float		StepHeight() const			{ return 24.0f; }

	bool	m_bWaitingToRappel;
	bool	m_bOnGround;
	CHandle<CBeam> m_hLine;
	Vector	m_vecRopeAnchor;

	virtual void PhysicsLandedOnGround( float fFallSpeed );
	
	// vars from parent that we're networking
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_hGroundEntity );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iHealth );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iMaxHealth );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_vecBaseVelocity );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_vecVelocity );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_fFlags );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iAmmo );

	int m_iLightLevel;

	// skill related
	bool IsReflectingProjectiles() { return m_bReflectingProjectiles.Get(); }
	CNetworkVar( bool, m_bReflectingProjectiles );

	// buff related
	CHandle<CASW_Weapon_Ability_Buff> m_hAbilityAwaitingAnimEvent;

	// pets
	CASW_Pet* GetPet() const;
	void SetPet( CASW_Pet *pPet );
	CNetworkHandle( CASW_Pet, m_hPet );

	// stumbling
	void Stumble( CBaseEntity *pSource, const Vector &vecStumbleDir, bool bShort );
	void Knockdown( CBaseEntity *pSource, const Vector &vecKnockdownDir );
	int GetForcedActionRequest() { return m_iForcedActionRequest.Get(); }
	void ClearForcedActionRequest() { m_iForcedActionRequest = 0; }
	bool CanDoForcedAction( int iForcedAction );		// check if we're allowed to perform a forced action (certain abilities limit this)
	CNetworkVar( int, m_iForcedActionRequest );

	void SetNextStumbleTime( float flStumbleTime ) { m_flNextStumbleTime = flStumbleTime; }
	float m_flNextStumbleTime;

	// target slots
	// TODO: Move this to our BaseNPC2
	void FreeTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType );
	bool OccupyTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType );
	bool CanOccupyTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType, int *iReplaceIndex = NULL );
	bool IsInTargetSlot( CASW_Alien *pAttacker, TargetSlot_t nTargetSlotType );
	int GetNumEntitiesTargeting( TargetSlot_t nTargetSlotType );
	CBaseEntity *GetEntityInTargetSlot( TargetSlot_t nTargetSlotType, int iTargetSlotIndex );

public:
	// IHasAttributes
	CAttributeManager		*GetAttributeManager( void ) { return &m_AttributeManager; }
	CAttributeContainer		*GetAttributeContainer( void ) { return NULL; }
	CBaseEntity				*GetAttributeOwner( void ) { return NULL; }

	// IBuffable
	CASW_Buff_Manager		*BuffManager( void ) { return &m_AttributeManager; }
	virtual void			OnBuffAdded( CASW_Buff* pBuff ) { }
	virtual void			OnBuffRemoved( CASW_Buff* pBuff ) { }
	virtual bool			CanAddBuff( int nBuffID ) { return true; }
protected:
	CNetworkVarEmbedded(	CASW_Buff_Manager, m_AttributeManager );

	// per-frame work done on both uninhabited and inhabited marines
	inline void ASWThinkHealOverTime();
	inline void ASWThinkIncapacitation(); ///< deal with eg the incap parasite.
	inline void ASWThinkPassiveRegeneration();
	inline void ASWThinkBodysnatchFailsafe();
	inline void ASWThinkUsingEntity();
	inline void ASWThinkMarineFear();
	inline void ASWThinkUpdateMarineResource();
	inline void ASWThinkFriendlyFireTimers();
	inline void ASWThinkFreezeThaw();
	inline void ASWThinkMadFiring();
	inline void ASWThinkChatter();
	inline void ASWThinkBreadcrumbs();
	
	// callbacks/entry points
	void OnStopInfestationIncap(CASW_Marine *pHealer); ///< I was incapped, and have been rescued by this guy.


private:
	float m_fInvulnerabilityTimeout; ///< marines are invulnerable for n seconds after being body snatched. This is the time of revulnerabilification.
	void ExpireInvulnerabilityTimer(  ); ///< function gets called when invuln timer runs out

	CASW_Body_Snatch_State *GetBodySnatchStateEvenIfInvalid( void ) const; 
	float m_flNextBreadcrumbTime;

	// Attached entity - the marine can attach itself to another entity which will generate usercmds 
	//  that push the player toward the attached entity
	//  this isn't sync'd - server needs to keep track of the attached entity just to avoid pushing it away in TryPlayerMove()
	EHANDLE m_hAttachEntity;

	// Target slots
	// TODO: Move this to our BaseNPC2
	CUtlVector<EHANDLE> m_hEnemiesTargetingMe[ NUM_TARGET_SLOT_TYPES ];
	int m_iMaxEnemies[ NUM_TARGET_SLOT_TYPES ];
};


inline bool CASW_Marine::IsInvulnerable() const 
{
	return ( m_takedamage != DAMAGE_NO ) && ( m_fInvulnerabilityTimeout < gpGlobals->curtime );
}


#endif /* ASW_MARINE_H */
