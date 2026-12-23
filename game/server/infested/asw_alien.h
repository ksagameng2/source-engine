#ifndef _INCLUDED_ASW_ALIEN_H
#define _INCLUDED_ASW_ALIEN_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien_shared.h"
#include "asw_baseai.h"
#include "ai_blended_movement.h"
#include "ai_behavior_actbusy.h"
#include "iasw_spawnable_npc.h"
#include "asw_lag_compensation.h"
#include "ihasattributes.h"
#include "asw_buff_manager.h"

class CASW_AI_Senses;
class TakeDamageInfo;
class CASW_Spawner;
class CASW_Combat_Arena;
class CASW_Swarm_NPCInstance;
class CAI_ASW_ProtectBehavior;
class CAI_ASW_FlinchBehavior;
class CAI_ASW_Behavior;
enum BehaviorEvent_t;

// Base class for all Alien Swarm alien npcs

DECLARE_LOGGING_CHANNEL( LOG_ASW_AI );
#define ASW_AI_MSG(string, ...) ASW_MSG( LOG_ASW_AI, ##string, ##__VA_ARGS__ )
#define ASW_AI_WAR(string, ...) ASW_WAR( LOG_ASW_AI, ##string, ##__VA_ARGS__ )


enum ASW_Sight_Range
{
	ASW_SIGHT_RANGE_INVALID = -1,
	ASW_SIGHT_RANGE_SHORT = 0,
	ASW_SIGHT_RANGE_DEFAULT,
	ASW_SIGHT_RANGE_LONG,
	ASW_SIGHT_RANGE_EXTRA_LONG,
};

// Temp macros for concatenating speed modifiers (GetMovementSpeedModifier()) - 
// either add the modifiers as slowdown percentages or just multiply them together
//#define ASW_CONCAT_SPEED_ADD( mod ) (1.0f - clamp((1.0f - BaseClass::GetMovementSpeedModifier()) + (1.0f - (mod)), 0.0f, 1.0f ))
#define ASW_CONCAT_SPEED_ADD( mod ) ( MAX(BaseClass::GetMovementSpeedModifier() + (mod) - 1.0f, 0.0f ) )
#define ASW_CONCAT_SPEED_MUL( mod ) ( MAX(BaseClass::GetMovementSpeedModifier() * (mod), 0.0f ) )

#define ASW_ALIEN_FROZEN_TIME 4.0f

// Keep track of recent damage events for use in asw_ai_behavior_combat_stun.cpp
static const int ASW_NUM_RECENT_DAMAGE = 8;

//=============================================================================
// All aliens in Infested are based on CASW_Alien.
//
// AI class chain below CASW_Alien...
//
// CASW_Alien
//		|-----> CAI_BaseAlienBase (CAI_BehaviorHost<CAI_BaseNPC>)
//		|			|-----> CAI_BehaviorHostBase<CAI_BaseNPC>
//		|						|-----> CAI_BaseNPC
//		|									|-----> CBaseCombatCharacter
//		|									|			|-----> CBaseFlex
//		|									|						|-----> CBaseAnimatingOverlay
//		|									|									|-----> CBaseAnimating
//		|									|												|------> CBaseEntity
//		|									|															|------> IServerEntity
//		|									|																		|-----> IServerUnknown
//		|									|																					|-----> IHandleEntity
//		|									|-----> CAI_DefMovementSink
//		|									|			|-----> IAI_MovementSink
//		|									|-----> IAI_BehaviorBridge
//		|-----> IASW_Spawnable_NPC
//
class CASW_Alien : public CASW_BaseAI, public IASW_Spawnable_NPC, public IHasAttributes, public IBuffable, public IDifficultyListener
{
	DECLARE_CLASS( CASW_Alien, CASW_BaseAI );
	DECLARE_SERVERCLASS();

public:

	// script description
	DECLARE_ENT_SCRIPTDESC();
	DECLARE_DATADESC();

	// shared class members
	#include "asw_alien_shared_classmembers.h"

	CASW_Alien();
	virtual ~CASW_Alien();
	virtual void PostConstructor( const char *szClassname );
	virtual void UpdateOnRemove();

	virtual void Spawn();
	virtual void Precache();

	virtual void NPCInit();	
	virtual void NPCThink();
	virtual void PrescheduleThink();
	virtual void OnRestore();
	virtual bool CreateVPhysics();
	virtual void CallBehaviorThink();
	virtual void StartTouch( CBaseEntity *pOther );
	float m_flLastThinkTime;

	// custom sensing through walls
	virtual void OnSwarmSensed(int iDistance);
	virtual void OnSwarmSenseEntity(CBaseEntity* pEnt) { }
	CAI_Senses* CreateSenses();
	CASW_AI_Senses* GetASWSenses();
	void SetDistSwarmSense( float flDistSense );
	bool MarineNearby(float radius, bool bCheck3D = false);
	bool FInViewCone( const Vector &vecSpot );
	bool Knockback( Vector vecThrowVel );
	virtual Vector	GetNodeViewOffset()					{ return vec3_origin; }
	virtual bool QueryHearSound( CSound *pSound ) { return false; }		// aliens are deaf

	// make the aliens wake up when a marine gets within a certain distance
	void UpdateSleepState( bool bInPVS );
	void UpdateEfficiency( bool bInPVS );
	float m_fLastSleepCheckTime;
	bool m_bVisibleWhenAsleep;
	virtual void StartTask(const Task_t *pTask);
	virtual void RunTask(const Task_t *pTask);
	virtual int	TranslateSchedule( int scheduleType );
	virtual int SelectMotive();
	virtual void HandleAnimEvent( animevent_t *pEvent );

	CBaseEntity* BestEnemy( void );
	virtual	bool IsValidEnemy( CBaseEntity *pEnemy );
	virtual bool QuerySeeEntity( CBaseEntity *pEntity, bool bOnlyHateOrFearIfNPC );
	virtual void OnEnemyChanged( CBaseEntity *pOldEnemy, CBaseEntity *pNewEnemy );
	TargetSlot_t GetTargetSlotType() { return m_nTargetSlotType; }
	virtual bool CanYieldTargetSlot( CASW_Marine *pTarget, CASW_Alien *pNewAttacker );

	virtual void BuildScheduleTestBits();

	// zig zagging
	void AddZigZagToPath();
	bool m_bPerformingZigZag;
	bool ShouldUpdateEnemyPos();
	float GetGoalRepathTolerance( CBaseEntity *pGoalEnt, GoalType_t type, const Vector &curGoal, const Vector &curTargetPos );

	bool m_bRunAtChasingPathEnds;
	
	// movement
	virtual bool ShouldMoveSlow() const;	// has this alien been hurt and so should move slow?
	virtual bool ModifyAutoMovement( Vector &vecNewPos );
	virtual float GetIdealSpeed() const;
	virtual float GetMovementSpeedModifier();
	virtual float MaxYawSpeed( void ); // so we can use movement speed modifiers to override yaw speed
	virtual void SetSlowFactor( float flSlowFactor ) { m_flSlowFactor = clamp( flSlowFactor, 0.0f, 1.0f ); }
	virtual float GetSlowFactor( void ) { return m_flSlowFactor; }
	float m_flSlowFactor;

	virtual bool ShouldPlayerAvoid( void );

	// Sound.
	virtual bool ShouldPlayIdleSound( void ) { return false; }

	// soft drone collision
	virtual bool CanBePushedAway();
	virtual void PerformPushaway();
	virtual void SetupPushawayVector();
	Vector m_vecLastPushAwayOrigin;
	Vector m_vecLastPush;
	bool m_bPushed;

	// bleeding
	virtual CBaseEntity		*CheckTraceHullAttack( float flDist, const Vector &mins, const Vector &maxs, float flDamage, int iDmgType, float forceScale = 1.0f, bool bDamageAnyNPC = false );
	virtual CBaseEntity		*CheckTraceHullAttack( const Vector &vStart, const Vector &vEnd, const Vector &mins, const Vector &maxs, float flDamage, int iDmgType, float flForceScale = 1.0f, bool bDamageAnyNPC = false );
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	bool CheckSphereAttack( float flRadius, int nDamage, int nDmgType, float flForceScale, CUtlVector<CBaseEntity*> &aEntityList );
	int OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual	bool		AllowedToIgnite( void ) { return true; }
	virtual void		PainSound( const CTakeDamageInfo &info );
	virtual void		DeathSound( const CTakeDamageInfo &info );
	float	m_fNextPainSound;
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual Vector	CalcDeathForceVector( const CTakeDamageInfo &info );
	float m_fHurtSlowMoveTime;
	CNetworkVar(bool, m_bElectroStunned);

	// return false on ShouldGib for all aliens because the model disapears before the effect happens if CorpseGib is used
	// so there is a delay in the feedback and it feels very bad.  Instead, we want the ragdoll to be created to fill the gap
	// and have the gibs and effects follow the ragdoll
	virtual bool		ShouldGib( const CTakeDamageInfo &info ) { return false; }

	// shocks from electricity
	virtual void ElectroShockSmall( void );
	// this shock causes a stumble and a bigger slow move time
	virtual void ElectroShockBig( Vector vecForce, Vector vecPos );
	// electro shocked
	CNetworkVar(bool, m_bElectroShockSmall);
	float m_flElectroShockSmallTime;
	CNetworkVar(bool, m_bElectroShockBig);
	float m_flElectroShockBigTime;
	CNetworkVar(bool, m_bWeakFront);
	CNetworkVar(bool, m_bWeakBehind);

	CNetworkVar( DeathStyle_t, m_nDeathStyle );

	virtual void ForceFlinch( const Vector &vecSrc );	

	virtual bool IsHeavyDamage( const CTakeDamageInfo &info );

	CUtlQueueFixed< CTakeDamageInfo, ASW_NUM_RECENT_DAMAGE >	m_RecentDamage;
	CUtlMap< CHandle<CASW_Marine>, float > m_ThreatMap;
	void AddThreatFromDamage( const CTakeDamageInfo &info );
	int AddThreat( CASW_Marine *pMarine, float flThreat, bool bDelayThreat = true );
	void UpdateThreatRelationship( int nThreatIndex );
	int GetHighestThreatIndex();
	void SenseThreat();
	void ClearThreat( CASW_Marine *pException = NULL );

	float m_flNextSenseThreatTime;
	float m_flNextThreatSwitchTime;
	// act busy
	int					SelectSchedule();
	virtual int			SelectScriptSchedule();
	void				InputBreakWaitForScript( inputdata_t &inputdata );

	virtual bool IsMeleeAttacking();
	virtual void MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove );

	// footstepping
	//void PlayStepSound( Vector &vecOrigin, surfacedata_t *psurface, float fvol, bool force );
	//surfacedata_t* GetGroundSurface();

	virtual void Land( void ) {}	// defined by subclasses

	// IASW_Spawnable_NPC implementation
	bool m_bFromSpawner;
	CHandle<CASW_Spawner> m_hSpawner;
	virtual void SetSpawner(CASW_Spawner* spawner);
	virtual CASW_Spawner* GetSpawner() { return m_hSpawner.Get(); }
	virtual CASW_Combat_Arena* GetCombatArena() { return m_pCombatArena; }
	virtual void SetCombatArena( CASW_Combat_Arena *pArena ) { m_pCombatArena = pArena; }
	virtual CAI_BaseNPC* GetNPC() { return this; }
	virtual bool CanStartBurrowed() { return false; }
	virtual void StartBurrowed( int iBurrowType );
	virtual void OnMovementComplete();
	virtual bool ShouldClearOrdersOnMovementComplete();
	virtual void GatherConditions();
	virtual void IgnoreMarines(bool bIgnoreMarines);
	virtual void MoveAside();
	virtual void ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker );
	virtual bool CanIgnite( CBaseEntity *pAttacker, const Vector &vecBurnDamagePos ) { return true; }
	virtual void Ignite( float flFlameLifetime, bool bNPCOnly = true, float flSize = 0.0f, bool bCalledByLevelDesigner = false );
	virtual void Extinguish();
	virtual void ElectroStun( float flStunTime );

	CNetworkVar(bool, m_bOnFire);
	virtual void SetNPCGroup( CASW_NPC_Group* pGroup ) { m_pNPCGroup = pGroup; }
	virtual CASW_NPC_Group* GetNPCGroup() { return m_pNPCGroup; }
	CASW_NPC_Group* m_pNPCGroup;

	// Screaming.
	void SetScreaming( bool bScream )			{ m_bScreaming = bScream; }
	bool IsScreaming()							{ return m_bScreaming; }
	CNetworkVar( bool, m_bScreaming );


	// monster level
	int GetLevel() const { return m_iLevel; }
	CNetworkVar( int, m_iLevel );

	virtual void OnDifficultyChanged( int iDifficulty );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_iHealth );
	virtual void Freeze( float flFreezeAmount, CBaseEntity *pFreezer, Ray_t *pFreezeRay );
	virtual bool ShouldBecomeStatue( void );
	float m_flHealthDegenerationAccumulator;
	float m_flHealthDegenerationTime;

	// last damage ent
	CNetworkVar( EHANDLE, m_hLastDamageInflictor );
	bool m_bDamagedByMarine;			// have we been damaged by a marine?

	CASW_Lag_Compensation m_LagCompensation;
	virtual void Bleed( const CTakeDamageInfo &info, const Vector &vecPos, const Vector &vecDir, trace_t *ptr );
	virtual void DoBloodDecal( float flDamage, const Vector &vecPos, const Vector &vecDir, trace_t *ptr, int bitsDamageType );

	void SetTargetPainted( bool bPainted, float flDamageScale = 0.0f );
	bool IsTargetPainted() { return m_bTargetPainted; }
	bool m_bTargetPainted;
	float m_flTargetPaintDamageScale;

	// IHasAttributes
	CAttributeManager		*GetAttributeManager( void ) { return &m_AttributeManager; }
	CAttributeContainer		*GetAttributeContainer( void ) { return NULL; }
	CBaseEntity				*GetAttributeOwner( void ) { return NULL; }

	// IBuffable
	CASW_Buff_Manager		*BuffManager( void ) { return &m_AttributeManager; }
	virtual void			OnBuffAdded( CASW_Buff* pBuff );
	virtual void			OnBuffRemoved( CASW_Buff* pBuff ) { }
	virtual bool			CanAddBuff( int nBuffID );

	// Cache off some indices so we don't have to dynamic_cast<> all over the place...
	void					CacheIds();
	static int				sm_nCombatStunBuffID;
	int						m_nHasCombatStunBehavior;
	
	CASW_Buff_Manager		m_AttributeManager;

	// can a marine see us?
	bool MarineCanSee(int padding, float interval);
	float m_fLastMarineCanSeeTime;
	bool m_bLastMarineCanSee;
	
	int m_iNumASWOrderRetries;

	// notification that an alien we spawned has been killed (used by Harvesters/Queens, which spawn new aliens as part of their attacks)
	virtual void ChildAlienKilled(CASW_Alien *pAlien) { }

	virtual float		StepHeight() const			{ return 24.0f; }

	// dropping loot
	virtual void DropLoot( const CTakeDamageInfo &info );

	// alien quality level 
	virtual void SetAlienQuality( ENPCQuality_t quality );
	ENPCQuality_t GetAlienQuality() { return (ENPCQuality_t) m_iAlienQuality.Get(); }
	CNetworkVar( int, m_iAlienQuality );
	CNetworkVar( int, m_iAlienNameIndex );

	// champion specific multipliers
	#define CHAMPION_HEALTH 2
	#define CHAMPION_DAMAGE 4
	#define CHAMPION_ATTACK_RATE 1.2
	#define CHAMPION_EXPERIENCE 3
	#define CHAMPION_SPEED 1.2
	#define CHAMPION_FREEZE_RESIST 0.75

	// elite specific multipliers
	#define ELITE_HEALTH 4
	#define ELITE_DAMAGE 6
	#define ELITE_ATTACK_RATE 2.5
	#define ELITE_EXPERIENCE 5
	#define ELITE_SPEED 1.5
	#define ELITE_FREEZE_RESIST 0.85


	// alien quality modifiers
	float m_flMultDamage;
	float m_flMultSpeed;
	float m_flMultExp;
	float m_flMultAttackRate;
	float m_flFreezeResistance;

	virtual int GetExperience() { return m_nExperience; }

	void SetSpawnType( int iSpawnType ) { m_nSpawnType = iSpawnType; }
	int GetSpawnType() { return m_nSpawnType; }

	// View.
	virtual void InitSightRange();
	virtual void SetSightRange( ASW_Sight_Range range );
	virtual ASW_Sight_Range GetSightRange() { return m_SightRange; }
	virtual void WakeUpNeighbours();
	ASW_Sight_Range m_SightRange;
	void SetInView( int nTestCount )				{ m_nInView = nTestCount; }
	bool IsInView( int nTestCount )					{ return ( m_nInView == nTestCount ); }

	// VScripts.
	virtual void RunVScripts();
	virtual void SetScriptTier();								// Finds the appropriate tier for this alien on this mission and passes the data to our script files
	static void LinkEnumsToScope( CScriptScope &hScope );

	// Called by vscripts.
	int		FromScript_GetSkill();
	int		FromScript_GetDifficulty();
	int		FromScript_GetStartingMarines();
	int		FromScript_GetAlienQuality();
	void	FromScript_AddBehavior( const char *pBehaviorName, HSCRIPT hTable );
	void	FromScript_UpdateBehaviorParameter( const char *pBehaviorName, const char *pBehaviorParameter, const char *pBehaviorValue );
	int		FromScript_AddAnimEvent( const char *pszAnimEventName );
	void	FromScript_AddBehaviorEvent( const char *pszAnimEventName, int nBehaviorEvent ) ;
	void	FromScript_AddBehaviorParam( const char *pszParmName, int nDefaultValue );
	float	FromScript_GetPercent();
	void	FromScript_AddShotType( const char *pszShotName, HSCRIPT hTable );
	void	FromScript_AddVolleyType( const char *pszVolleyName, HSCRIPT hTable );

	CASW_AlienVolley *GetVolley( const char *pszVolleyName );
	int				GetVolleyIndex( const char *pszVolleyName );
	CASW_AlienShot *GetShot( const char *pszShotName );
	int				GetShotIndex( const char *pszShotName );
	void			CalcMissileVelocity( const Vector &vTargetPos, Vector &vVelocity, float flSpeed, float flAngle );
	virtual void	UpdateRangedAttack();
	void			LaunchMissile( const char *pszVolleyName, Vector &vTargetPosition );

	bool	GetFloatFromScriptTable( HSCRIPT hTable, const char *pszVarName, float &flValue );
	bool	GetIntFromScriptTable( HSCRIPT hTable, const char *pszVarName, int &nValue );
	bool	GetBoolFromScriptTable( HSCRIPT hTable, const char *pszVarName, bool &bValue );
	bool	GetStringFromScriptTable( HSCRIPT hTable, const char *pszVarName, CUtlString &sValue );

	void	AddBehaviorParam( const char *pszParmName, int nDefaultValue );
	int		GetBehaviorParam( CUtlSymbol ParmName );
	void	SetBehaviorParam( CUtlSymbol ParmName, int nValue );
	CAI_ASW_Behavior	*GetPrimaryASWBehavior();

	virtual void	OnChangeRunningBehavior( CAI_BehaviorBase *pOldBehavior, CAI_BehaviorBase *pNewBehavior );
	virtual bool	HandleScriptedAnimEvent( animevent_t *pEvent );
	virtual bool	HandleBehaviorAnimEvent( animevent_t *pEvent );

	void	SendBehaviorEvent( CBaseEntity *pInflictor, BehaviorEvent_t Event, int nParm, bool bToAllBehaviors );

	CASW_Swarm_NPCInstance	*m_SwarmNPCInstance;

	virtual int DrawDebugTextOverlays();

	// stuns - this is for non-behavior driven stuns for NPCs on the old system
	float m_flCombatStunDuration;
	float m_flCombatStunEndTime;

	// Spawn
	int		m_iStartBurrowed;
	bool	m_bCreateVPhysics;

protected:	

	static float sm_flLastHurlTime;	
	bool m_bBehaviorParameterChanged;

	// Script variables...
	HSCRIPT	m_HandleAnimEventFunction;
	int	m_nSpeedWalk;
	int	m_nSpeedRun;
	int	m_nExperience;
	int m_nBodyPart;
	float m_flBaseThawRate;
	float m_flFrozenTime;
	Capability_t m_fScriptCapabilities;
	int m_nSpawnPoints;
	int m_nSpawnType;		// the spawntype of this alien (e.g. ASW_NPC_SPAWN_TYPE_WANDERER)
	TargetSlot_t m_nTargetSlotType;
	// script - sounds
	string_t	m_PainSound;
	string_t	m_PainSoundCrit;
	string_t	m_DeathSound;
	string_t	m_DeathSoundCrit;

	// View.
	int	m_nInView;

	// Firing
	int		m_nVolleyType;
	float	m_flRangeAttackStartTime;
	float	m_flRangeAttackLastUpdateTime;
	Vector	m_vecRangeAttackTargetPosition;

	// Scripting.
	void LoadScriptKeyValues();

	CUtlMap< unsigned short, int >	m_AnimEventToBehaviorEvent;
	CUtlMap< CUtlSymbol, int >		m_BehaviorParms;

	CAI_BehaviorBase	*m_pPreviousBehavior;

	CAI_ASW_ProtectBehavior* m_pProtectBehavior;
	CAI_ASW_FlinchBehavior* m_pFlinchBehavior;

	CUtlVector<CASW_AlienVolley>	m_volleys;
	CUtlVector<CASW_AlienShot>		m_shots;

	CASW_Combat_Arena* m_pCombatArena;

	DEFINE_CUSTOM_AI;
};

// activities
extern int ACT_MELEE_ATTACK1_HIT;
extern int ACT_MELEE_ATTACK2_HIT;

//typedef CAI_BlendingHost< CAI_BehaviorHost<CASW_Alien> > CASW_BlendedAlien;
typedef CASW_Alien  CASW_BlendedAlien;

//class CASW_BlendedAlien : public CAI_BlendingHost<CASW_Alien>
//{
	//DECLARE_CLASS( CASW_BlendedAlien, CAI_BlendingHost<CASW_Alien> );
//};

enum
{
	SCHED_ASW_ALIEN_CHASE_ENEMY = LAST_SHARED_SCHEDULE,
	SCHED_ASW_SPREAD_THEN_HIBERNATE,
	SCHED_ASW_ORDER_MOVE,
	SCHED_ASW_RETRY_ORDERS,
	SCHED_ASW_ALIEN_MELEE_ATTACK1,
	SCHED_ASW_ALIEN_SLOW_MELEE_ATTACK1,
	SCHED_ASW_SWARM_PATH,
	SCHED_ASW_COMBAT_STUN,
	LAST_ASW_ALIEN_SHARED_SCHEDULE,
};

enum 
{
	TASK_ASW_ALIEN_ZIGZAG = LAST_SHARED_TASK,
	TASK_ASW_SPREAD_THEN_HIBERNATE,
	TASK_ASW_BUILD_PATH_TO_ORDER,
	TASK_ASW_ORDER_RETRY_WAIT,
	TASK_ASW_REPORT_BLOCKING_ENT,
	TASK_ASW_SWARM_WAIT,
	TASK_ASW_SWARM_PATH,
	TASK_ASW_COMBAT_STUN,
	LAST_ASW_ALIEN_SHARED_TASK,
};

enum
{
	COND_ASW_BEGIN_COMBAT_STUN = LAST_SHARED_CONDITION,
	COND_PROTECT_TOO_FAR,
	COND_ASW_FLINCH,
	LAST_ASW_ALIEN_SHARED_CONDITION
};

extern ConVar asw_alien_speed_scale_easy;
extern ConVar asw_alien_speed_scale_normal;
extern ConVar asw_alien_speed_scale_hard;
extern ConVar asw_alien_speed_scale_insane;

// general groundchecks flag used by our alien classes
#define	SF_ANTLION_USE_GROUNDCHECKS		( 1 << 17 )
#define SF_NPC_SHORT_RANGE				( 1 << 18 )

#endif // _INCLUDED_ASW_ALIEN_H
