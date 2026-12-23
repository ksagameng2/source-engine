#ifndef DOTA_BASE_CHARACTER_H
#define DOTA_BASE_CHARACTER_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "soundent.h"
#include "dota_shareddefs.h"

#include "NextBot.h"
#include "NextBotBehavior.h"
#include "bot/dota_locomotor.h"
#include "bot/dota_body.h"
#include "dota_utils.h"
#include "dota_unit_inventory.h"

#include "physics_prop_ragdoll.h"

#include "dota_modifier_manager.h"
#include "dota_attack_records.h"
#include "dota_obstructionmanager.h"

class CDOTAPlayer;
class CDOTABaseAbility;
class CDOTA_ModifierManager;
class CDOTA_Item;
class CUnitOrders;
class CDOTA_UnitInventory;
class CDotaDict;

#define DOTA_MAX_ABILITY_COUNT	5
#define DOTA_UNIT_NUM_OVERLAYS 4

enum DOTAUnitMoveCapability_t 
{
	DOTA_UNIT_CAP_MOVE_NONE				= 0x00000000, 
	DOTA_UNIT_CAP_MOVE_GROUND			= 0x00000001, // walk/run
	DOTA_UNIT_CAP_MOVE_FLY				= 0x00000002, // can fly, move all around
};

enum DOTAUnitAttackCapability_t 
{
	DOTA_UNIT_CAP_MELEE_ATTACK			= 0x00000001, // can attack (melee)
	DOTA_UNIT_CAP_RANGED_ATTACK			= 0x00000002, // can attack (ranged)
};

enum Attributes
{
	DOTA_ATTRIBUTE_STRENGTH = 0,
	DOTA_ATTRIBUTE_AGILITY,
	DOTA_ATTRIBUTE_INTELLECT,
};

enum DOTA_HULL_SIZES
{
	DOTA_HULL_SIZE_SMALL = 0,
	DOTA_HULL_SIZE_REGULAR,
	DOTA_HULL_SIZE_HERO,
    DOTA_HULL_SIZE_TOWER,
	DOTA_HULL_SIZE_LAST,
};

extern float g_flDOTAHullSizes[DOTA_HULL_SIZE_LAST];

enum CombatClass
{
	DOTA_NPC_COMBAT_CLASS_NONE = 0,
	DOTA_NPC_COMBAT_CLASS_MELEE,
	DOTA_NPC_COMBAT_CLASS_RANGE,
	DOTA_NPC_COMBAT_CLASS_HERO,
	DOTA_NPC_COMBAT_CLASS_MECHANICAL,
	DOTA_NPC_COMBAT_CLASS_LAST,
};

enum DOTAUNITACTION
{
	DOTA_UNIT_ACTION_IDLE = 0,
	DOTA_UNIT_ACTION_DROPPING_ITEM,
	DOTA_UNIT_ACTION_PICKING_ITEM,
};

class CDOTA_UnitCombatClass
{
public:
	float m_flDamageModifier;
};

void ResetCombatTypeProficiency( void );
void DefineCombatTypeProficiency( int iUnit1, int iUnit2, float flDamageMod );

enum UnitRelationshipType
{
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_NONE = 0,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TEAM_NPC,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_NEUTRAL_NPC,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_HERO,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_TOWER,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_SIEGE,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_BOSS,
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LOW_PRIORITY, // Chicken, Wards, etc.
	DOTA_NPC_UNIT_RELATIONSHIP_TYPE_LAST,
};

enum ObstructionProperty
{
	DOTA_OBSTRUCTION_PROPERTY_MOVING    = 1 << 0,
	DOTA_OBSTRUCTION_PROPERTY_DEAD      = 1 << 1,
	DOTA_OBSTRUCTION_PROPERTY_PHASED    = 1 << 2,
	DOTA_OBSTRUCTION_PROPERTY_BUILDING  = 1 << 3,
	DOTA_OBSTRUCTION_PROPERTY_NPC       = 1 << 4
};

static const float DOTA_UNIT_COLLISION_PADDING = 16.0f;


class CDOTA_BaseNPC;
CDOTA_BaseNPC *ToDOTABaseNPC( CBaseEntity *pEntity );


// stub NextBot vision interface to prevent spending redundant cycles on computations we dont need
class CDOTAVision : public IVision
{
public:
	CDOTAVision( INextBot *bot ) : IVision( bot )
	{
	}

	virtual ~CDOTAVision() { }

	virtual void Update( void ) { }
};


class CDOTA_BaseNPC : public NextBotCombatCharacter
{
	DECLARE_CLASS( CDOTA_BaseNPC, NextBotCombatCharacter );

public:

	// script description
	DECLARE_ENT_SCRIPTDESC();
	DECLARE_DATADESC();
	DECLARE_NETWORKCLASS();

	CDOTA_BaseNPC();
	virtual ~CDOTA_BaseNPC();

	// NextBot -------------------------------------------------------------------------
	DECLARE_INTENTION_INTERFACE( CDOTA_BaseNPC )
	virtual CDOTALocomotor	*GetLocomotionInterface( void ) const	{ return m_locomotor; }
	virtual CDOTABody		*GetBodyInterface( void ) const			{ return m_body; }
	virtual CDOTAVision		*GetVisionInterface( void ) const		{ return m_vision; }		// empty stub vision interface for now

	virtual bool IsDebugging( unsigned int type ) const;		// return true if this bot is debugging any of the given types

	void SetInitialGoalEntity( CBaseEntity *goal );			// for creeps heading toward the enemy base
	CBaseEntity *GetInitialGoalEntity( void ) const;

	CDOTA_BaseNPC *GetBestEnemy( float flRange );
	void SetTarget ( CDOTA_BaseNPC *pTarget ) { m_hTarget = pTarget; }
	CDOTA_BaseNPC *GetTarget( void ) { return ToDOTABaseNPC( m_hTarget ); }
	virtual CBaseEntity *GetEnemy( void ) { return m_hTarget; }

	//----------------------------------------------------------------------------------

	//BASE AI FUNCTIONS
	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void UnitThink( void );
 	virtual float GetIdealSpeed( );
	virtual void DeathComplete( void );

	bool CanAttack( CDOTA_BaseNPC *pEnemy ); // Returns whether it's valid for me to attack pEnemy, reverse may not be true

	virtual void InitialSpawn( void );
	virtual int	ShouldTransmit( const CCheckTransmitInfo *pInfo );

	float	GetTurnRate( void );
	
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void RunVScripts();
 	virtual int	DrawDebugTextOverlays(void);
 	virtual int	UpdateTransmitState( void );
	virtual bool IsNPC() const { return true; }
	virtual CAI_BaseNPC	*MyNPCPointer( void ) { return NULL; } 

	int GetHull( void ) const {  return m_iHullSize; }
	float GetHullRadius( void );
	float GetUnitCollisionRadius( void ) { return GetHullRadius() + DOTA_UNIT_COLLISION_PADDING; }

	void SendHealthMessage();

	void	SetHealth( int amt );
 	virtual int OnTakeDamage_Alive( const CTakeDamageInfo &info );
 	virtual int OnTakeDamage( const CTakeDamageInfo &info );

	float HealthFraction() const;

	void ScriptSetModel( const char *szModelName, int iActivity );
	void ScriptSetAnimation( int iActivity );
	void ScriptAddGesture( int iActivity );
	void ScriptAddGestureWeighted( int iActivity, float fWeight );
	void ScriptAddGestureByName( const char *pName);
	void ScriptRemoveGesture( int iActivity );

		// This sends the unit to either attack or move somewhere.
	void	SetDestinationPosition( Vector vDest, CDOTA_BaseNPC *pNPC, bool bHostileMove, bool bAttackTarget = false );

	// Drops an item at the desired position
	void	DropItemAtPosition( Vector vDest, CBaseEntity *pItem );

	void	PickupDroppedItem( CBaseEntity *pItem );

	void	SellItem( CDOTA_Item *pItem );

	virtual void SetStartingValues( void );
	virtual void LoadScriptKeyValues( void );
	
	void	SetMana( float flMana ) { m_flMana = flMana; }
	void	SetMaxMana( float flMaxMana ){ m_flMaxMana = flMaxMana; }
	float	GetMana( void ) { return m_flMana; }
	float	GetMaxMana( void ) { return m_flMaxMana; }

	void	ReduceMana( float flAmount );
	void	IncreaseMana( float flAmount );

	void	Heal( int iAmount );

	void	GiveMana( float flMana );
	void	SpendMana( float flManaSpent );

	void	SetAcquisitionRange( int iRange );
	float   GetAcquisitionRange( void ) const	{ return (float)m_iAcquisitionRange; }
	void	SetStartingTeam( void );
	
	float	GetAttackRange( void ) { return (float)m_iAttackRange; }
	int		GetAttackDamage( void );

	float	GetThreatRange( void );

	inline float	GetRemainingSequenceDuration( void ) { return SequenceDuration( GetSequence() ) * (1.0 - GetCycle()) * (1.0 / GetPlaybackRate()); }

	bool	ShouldDrawPath( );

	// Whether this unit should automatically be targeted by npcs
	bool ShouldBeTargeted( void );

	// Creates an attack record containing info on the attack like damage and target, etc.
	CDOTA_AttackRecord	*CreateAttackRecord( CBaseEntity *pTarget );

	// This function does all the attack steps
	// This includes armor reduction, crits, orbs, etc.
	void	ProcessAttackFrame( CDOTA_AttackRecord *record );

	// This creates an attack
	void	PerformAttack( CDOTA_AttackRecord *pRecord );

	void	ApplyDamage( CBaseEntity *pTarget, int iDamage, int iDamageType );
	void	ApplyDamageInflictor( CBaseEntity *pTarget, int iDamage, int iDamageType, CBaseEntity *pInflictor );
	void	HurtTarget( CDOTA_AttackRecord *pRecord );
	
	void	ApplyRangedDamageCallback( CDOTA_AttackRecord *pRecord );

	virtual bool IsHero( void ) { return false; }
	virtual bool IsTower( void ) { return false; }
	virtual bool IsMechanical( void ) { return GetCombatClass()==DOTA_NPC_COMBAT_CLASS_MECHANICAL; }
	virtual bool IsBuilding( void ) { return false; }

	void	UpdateMiniMapState( void );

	// Fog of War system just told us that this unit is visible to a team
	void	TagAsSeenByTeam( int iTeam );
	void	RemoveSeenByTeamTag( int iTeam );

	// Returns which teams can see this unit
	int		GetTeamVisibilityTag( void ) { return m_iTaggedAsVisibleByTeam; }
	bool	CanUnitBeSeenByMyTeam( CDOTA_BaseNPC *pNPC );
	bool	CanBeSeenByTeam( int iTeam );

	int		GetDayTimeVisionRange( void ) { return m_iDayTimeVisionRange; }
	void	SetDayTimeVisionRange( int iRange ) { m_iDayTimeVisionRange = iRange; }

	int		GetCombatClass( void ) { return m_iCombatClass; }
	int		GetUnitRelationshipClass( void ) { return m_iUnitRelationshipClass; }

	float	GetArmorForDamageType( int iDamageType );
	
	// How much XP is this unit worth
	virtual int		GetXPBounty( void ) { return m_iXPBounty; }

	// How much gold is this unit worth
	virtual int		GetGoldBounty( bool bHandOfMidas = false ) { return bHandOfMidas ? RandomInt( m_iGoldBountyMidasMin, m_iGoldBountyMidasMax ) : RandomInt( m_iGoldBountyMin, m_iGoldBountyMax ); }

	// Is this a controllable unit
	virtual bool IsControllableByAnyPlayer( void ) { return m_iIsControllableByPlayer > 0; }

	// Can this unit be controllable by player
	virtual bool IsControllableByPlayer( int iIndex ) { return !!(m_iIsControllableByPlayer & ( 1 << iIndex ) ); }

	// Mark this unit as controllable by player
	void	SetControllableByPlayer( int iIndex ) { m_iIsControllableByPlayer |= ( 1 << iIndex ); }

	void	ResetPlayerControls( void ) { m_iIsControllableByPlayer = 0; }
	
	// Check whether this npc is in range of the fountain or shops
	bool IsInRangeOfFountain();
	bool IsInRangeOfShop( DOTA_SHOP_TYPE iShopType );

	CBaseEntity *GetFountain();

	//Since health is an int, we use this counter to store any fraction 
	//once that fraction reaches the next int it gets applied the next time we regen
	void	AddToHealthRegenCounter ( float flRegen ) { m_flHealthRegenCounter += flRegen; }
	virtual void	StatsRegenerationThink( void );

	virtual int GetBaseDamageMin( void ) { return m_iBaseDamageMin; }
	virtual int GetBaseDamageMax( void ) { return m_iBaseDamageMax; }

	virtual float GetPhysicalArmorValue( void );
	virtual float GetMagicalArmorValue( void );

	// This is a script hook. Modifiers the value of Magical Armor
	void	ModifyMagicalArmorValue( float flArmor );

	// This Mana regen is derived from Intellect
	virtual float GetStatsBasedManaRegen( void ) { return 1.0f * DOTA_DEFAULT_REGEN_PER_INTELLECT; }
	// This Mana regen is derived from % bonuses (from items like Void Stone)
	virtual float GetPercentageBasedManaRegen( void );
	// This Mana regen is derived from constant regen bonuses (like Ring of Basilius with its flat 0.65 regen).
	virtual float GetConstantBasedManaRegen( void );

	virtual float GetHealthRegen();
	virtual float GetManaRegen() const { return m_flManaRegen; }

	// Attack Speed Bonus 

	// Base Attack Rate (Default is 1.7 for most heroes)
	float GetBaseAttackRateFactor( void );

	virtual float GetAttackSpeedModifier( void );
	float GetBaseAttackPerSeconds( void );
	float GetTotalAttackPerSeconds( void );
	float GetTotalSecondsPerAttack( void );
	
	float GetMoveSpeedModifier( const float flBaseSpeed );

	bool IsEnemyPriorityGreater( CDOTA_BaseNPC *pNPC1, CDOTA_BaseNPC *pNPC2 );
	bool IsEnemyPriorityEqual( CDOTA_BaseNPC *pNPC1, CDOTA_BaseNPC *pNPC2 );
	bool IsEnemyTopPriority( CDOTA_BaseNPC* pEnemy );


	//==================
	//Abilities
	//==================
	// This creates ALL abilities on the hero at spawn
	void	CreateAbilities( void );

	// Finds an ability by name
	CDOTABaseAbility *FindAbilityByName( const char *pAbilityName );

	// Finds an ability by index (ent index not ability index)
	CDOTABaseAbility *GetAbilityByIndex( int iIndex );

	// Gets the current active ability (this ability is in the process of being cast)
	CDOTABaseAbility *GetCurrentActiveAbility( void );
	
	// Sets the current active ability
	void SetCurrentActiveAbility( CBaseEntity* pEntity );

	// Casts this ability on a position
	void CastAbilityOnPosition( Vector vPosition, CDOTABaseAbility *pAbility );

	// Casts this ability on a target
	void CastAbilityOnTarget( CBaseEntity* pEntity, CDOTABaseAbility *pAbility );

	// Is the unit in range to cast the current active ability
	bool CheckForAbilityRange( Vector vPosition );
	//==================
	///Abilities
	//==================

	void SetCursorCastTarget( CBaseEntity *pEnt ) { m_hCursorTarget = pEnt; }
	void SetCursorCastPosition( Vector vLocation ) { m_vCursorLocation = vLocation; }

	EHANDLE GetCursorCastTarget( void ) { return m_hCursorTarget; }
	Vector GetCursorCastPosition( void );

	//Modifier Manager
	CDOTA_ModifierManager *GetModifierManager( void );

	//Inventory
	CDOTA_UnitInventory *GetInventory( void );

	bool IsAllowedToMove( void );
	bool IsAllowedToAttack( void );
	bool IsAllowedToBeAttacked( void );
	bool IsAllowedToCast( void );
	bool IsAllowedToReceiveOrders( void );

	bool IsPhased( void );
	bool IsInvisible( void );
	bool IsInvulnerable( void );
	bool IsMagicImmune( void );

	bool HasItemInInventory( const char *pItemName );

	// Is the unit in a hostile move (moving to a position while attacking things)
	bool IsInHostileMove( void )			{ return m_bInHostileMove; }

	bool HasGroundMovementCapability( void ) { return (m_iMoveCapabilities & DOTA_UNIT_CAP_MOVE_GROUND); }
	bool HasFlyMovementCapability( void ) { return (m_iMoveCapabilities & DOTA_UNIT_CAP_MOVE_FLY) != 0; }
	bool HasMovementCapability( void )	{ return HasGroundMovementCapability() || HasFlyMovementCapability(); }
	bool HasAttackCapability( void ) { return (m_iAttackCapabilities & DOTA_UNIT_CAP_MELEE_ATTACK) || (m_iAttackCapabilities & DOTA_UNIT_CAP_RANGED_ATTACK); }

	bool IsRangedAttacker( void ){ return (m_iAttackCapabilities & DOTA_UNIT_CAP_RANGED_ATTACK) != 0; }

	HSCRIPT	GetScriptEnemy( void );
	void SetScriptEnemy( HSCRIPT hEnemy );

	void CheckAbilityChargeTime( void );
	void CheckAbilityChannel( void );

	void SetUnitName( const char *pName ) { m_iszUnitName = AllocPooledString( pName ); }
	const char *GetUnitName( void ) { return STRING( m_iszUnitName.Get() ); }
	string_t GetUnitString() { return m_iszUnitName; }

	void ForceKill( void );

	int		GetFoWViewerID( ) { return m_FoWViewID; }
	void	SetFoWViewerID( int FoWViewID ) { m_FoWViewID = FoWViewID; }

	void SetHold( void );

	bool AttackReady( void ) { return m_flAttackRegulator <= gpGlobals->curtime; }
	void AttackNoEarlierThan( float flTime ) { m_flAttackRegulator = gpGlobals->curtime + flTime; }

	float GetCastPoint( bool bAttack );

	float GetHasteFactor();

	void AngerNearbyUnits( );

	bool IsAttacking( CDOTA_BaseNPC *npc ) { return m_bAttacking && GetTarget() == npc; }
	void SetAttacking( bool bAttacking ) { m_bAttacking = bAttacking; }

	bool HasAngerTimerExpired( void ) { return m_AngerTimer.IsElapsed(); }
	CDOTA_BaseNPC *GetAngerTarget() { return ToDOTABaseNPC( m_hAngerTarget ); }
	void ClearAngerTarget() { m_hAngerTarget = NULL; }

	void AlertNearbyUnits( CDOTA_BaseNPC *pAttacker );

	bool HasAlertTimerExpired( void ) { return m_AlertTimer.IsElapsed(); }
	CDOTA_BaseNPC *GetAlertTarget() { return ToDOTABaseNPC( m_hAlertTarget ); }
	bool IsSelfAlerting() { return m_bSelfAlert; }

	float GetRangeToUnit( CDOTA_BaseNPC *pNPC );
	bool IsEntityInRange( CBaseEntity *pEntity, float flRange );

	void SetQueuedOrders( CUnitOrders &orders );
	CUnitOrders *GetQueuedOrders( void ) { return &m_QueuedOrders; }
	void ClearQueuedOrders( void );

	// Add a new buff to the modifier
	CDOTA_Buff *AddNewModifier( CBaseEntity *pCaster, CBaseEntity *pAbility, const char *pszScriptName, KeyValues *pKV );

	// Removes a modifier by name
	void	RemoveModifierByName( const char *pszScriptName );

	CDOTA_Buff *FindModifierByName( const char *pszScriptName );

	virtual void	GainedModifier( CDOTA_Buff *pBuff );
	virtual void	LostModifier( CDOTA_Buff *pBuff );
	
	//HACK HACK
	bool m_bIgnoreMoveCommands;

	void GatherStates( void );
	void AddState( int nState );
	void RemoveState( int nState );
	bool InState( int nState );

	CBaseEntity *GetDropItem( void ) { return m_hItemToDrop; }
	void SetDropItem( CBaseEntity *pEntity ) { m_hItemToDrop = pEntity; }

	void MakeVisibleToEnemyTeam( float flDuration );
	
	float BoundingRadius2D( void );

	void SetUnitAction( int action );
	int GetUnitAction( void ) { return m_nUnitAction; }
	void LeavingUnitAction( int action );
	void EnteringUnitAction( int action );

	void SetPhantomState( bool bState ){ m_bIsPhantom = bState; }
	virtual bool IsPhantom( void ) { return m_bIsPhantom; }

	ObstructionType_t GetObstructionShape() const { return cObstructionTypeCircle; }
	ObstructionRecord_t* GetCurrentObstructionRecord() const { return m_pObstructionRecord; }
	void AssignObstructionRecord( ObstructionRecord_t *pRecord ) { m_pObstructionRecord = pRecord; }
	int GetObstructionProperties() const { return m_nObstructionProperties; }
	void AddObstructionProperty( int propertyID ) { m_nObstructionProperties |= propertyID; }
	void RemoveObstructionProperty( int propertyID ) { m_nObstructionProperties &= ~propertyID; }

	CRagdollProp *CreateRagdollProp();
	HSCRIPT ScriptCreateRagdollProp();

	CRagdollProp *CreateRagdollPropAttached( CBaseAnimating *pAttachToEntity, int iAttachToBone, int iRagdollBone );
	HSCRIPT ScriptCreateRagdollPropAttached( HSCRIPT hAttachToEntity, int iAttachToBone, int iRagdollBone );

	void ScriptSetHidden( bool bHidden );
	
protected:

	// Loading NPC Data.
	virtual void LoadNPCData( int nVersion, KeyValues *pKV, CDotaDict *pDict = NULL );
	void ClearAbilities();

private:

	// Loading NPC(Units) data.
	bool LoadUnitsFile();

protected:

	//SHARED PROPERTIES
	//int m_iHealth and m_iMaxHealth are part of CBaseEntity
	int m_iNPCHealth;

	string_t m_iszBaseClass;

	int m_iStartingMaxHealth;
	int m_iStartingMaxMana;

	CNetworkVar( float, m_flMana );
	CNetworkVar( float, m_flMaxMana );
	CNetworkVar( float, m_flManaThinkRegen );

	CNetworkVar( float, m_flHealth );
	CNetworkVar( float, m_flHealthThinkRegen );

	CNetworkVar( bool, m_bIsPhantom );

	float m_flHealthRegen;
		
	float m_flManaRegen;
		
	float m_flHealthRegenCounter;

	int m_iBaseDamageMin;
	int m_iBaseDamageMax;

	int m_iAttackRange;

	int m_iMoveSpeed;

	float m_flTurnRate;

	int m_iAcquisitionRange;

	float m_flAttackAnimationPoint;

	int	m_iHullSize;

	int m_iProjectileMoveSpeed;
	string_t m_iszAutoAttackRangedParticle;

	string_t m_iszParticleFile;
	string_t m_iszGameSoundsFile;

	float m_flBaseAttackTime;

	CNetworkVar( int, m_iDayTimeVisionRange );
	int m_iNightTimeVisionRange;

	int m_iCombatClass;
	int m_iUnitRelationshipClass;

	float m_flPhysicalArmorValue;
	float m_flMagicalArmorValue;

	int m_iTeamName;
	
	int	m_iAttackCapabilities;
	int m_iMoveCapabilities;
	int	m_iXPBounty;

	int	m_iGoldBountyMin;
	int m_iGoldBountyMax;
	int	m_iGoldBountyMidasMin;
	int m_iGoldBountyMidasMax;

	string_t m_iszAbilityList[DOTA_DEFAULT_MAX_NUMBER_ABILITIES];

	int		m_FoWViewID;

	int		m_iAttackDamageType;

	bool	m_bHold;

	EHANDLE m_hTarget;

	CountdownTimer m_AngerTimer;
	CountdownTimer m_AlertTimer;

	EHANDLE m_hAngerTarget;
	EHANDLE m_hAlertTarget;
	
	bool m_bSelfAlert;

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_lifeState );

	float m_flLastAttackTime;

	CNetworkVar( Vector, m_vClickMins );
	CNetworkVar( Vector, m_vClickMaxs );

	CNetworkVar( int, m_nUnitState );


	int m_nUnitAction;

	bool m_bFirstSpawn;
	bool m_bSentToClients;

	bool m_bAttacking;

protected:

	float m_flAttackRegulator;

	bool m_bInHostileMove;
	bool m_bInAttackMove;

	float m_flPositionUpdateTime;
	Vector m_vLastPositionSent;

	CNetworkVar( bool, m_bIsHero );

	CNetworkVar( int, m_iTaggedAsVisibleByTeam );

	CNetworkVar( int, m_iIsControllableByPlayer );

	CNetworkArray( EHANDLE, m_hAbilities, DOTA_DEFAULT_MAX_NUMBER_ABILITIES );
		
	EHANDLE m_hActiveAbility;

	Vector m_vCursorLocation;
	EHANDLE m_hCursorTarget;

	CNetworkVarEmbedded( CDOTA_ModifierManager, m_ModifierManager );
	CNetworkVar( float, m_flInvisibilityLevel );

	CNetworkVar( string_t, m_iszUnitName );

	CNetworkVar( int, m_iDamageMin );
	CNetworkVar( int, m_iDamageMax );
	CNetworkVar( int, m_iDamageBonus );
	CNetworkVar( float, m_flFinalArmorValue );

	CNetworkVar( string_t, m_iszSoundSet );

	// NextBot --------------------------------------------------------
	CDOTALocomotor *m_locomotor;
	CDOTABody *m_body;
	CDOTAVision *m_vision;

	CHandle< CBaseEntity > m_initialGoalEntity;

	CUnitOrders m_QueuedOrders;

	HSCRIPT m_hCanAttack;
	HSCRIPT m_hOnDeath;
	HSCRIPT m_hOnTakeDamage;

	friend class CDOTA_UnitInventory;
	CDOTA_UnitInventory m_Inventory;

	EHANDLE m_hItemToDrop;

	ObstructionRecord_t *m_pObstructionRecord;
	int m_nObstructionProperties;

	DOTA_SHOP_TYPE m_iCurShop;

public:


		CNetworkVar( float, m_anglediff );
};

inline void CDOTA_BaseNPC::SetInitialGoalEntity( CBaseEntity *goal )
{
	m_initialGoalEntity = goal;
}

inline CBaseEntity *CDOTA_BaseNPC::GetInitialGoalEntity( void ) const
{
	return m_initialGoalEntity;
}


inline CDOTA_BaseNPC *ToDOTABaseNPC( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return NULL;

	if ( !pEntity->IsNPC() )
		return NULL;

	return static_cast< CDOTA_BaseNPC* >( pEntity );
}


// for use with TheNextBots().ForEachBot()
class CDOTABaseNPCCollector
{
public:
	CDOTABaseNPCCollector( int flags = FIND_ENEMY, int myTeam = TEAM_ANY )
	{
		m_flags = flags;
		m_myTeam = myTeam;
	}

	bool operator() ( INextBot *bot )
	{
	
		if ( DoesEntityPassFilter(bot->GetEntity(), m_flags, m_myTeam) )
		{
			// collect this NPC
			CDOTA_BaseNPC *pNPC = ToDOTABaseNPC( bot->GetEntity() );
			m_who.AddToTail( pNPC );
		}

		return true;
	}

	CUtlVector< CDOTA_BaseNPC * > m_who;
	int m_flags;
	int m_myTeam;
};


void DOTA_ExecuteOrders( CUnitOrders &orders, int nPlayerIndex = -1 );

#endif //DOTA_BASE_CHARACTER_H
