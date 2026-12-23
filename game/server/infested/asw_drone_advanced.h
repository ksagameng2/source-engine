#ifndef _DEFINED_ASW_DRONE_ADVANCED_H
#define _DEFINED_ASW_DRONE_ADVANCED_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien_jumper.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "asw_ai_behavior_protect.h"

typedef CAI_BlendingHost< CASW_Alien_Jumper > CASW_Drone_Advanced_Base;

class CASW_Door;
class CASW_Drone_Movement;

class CASW_Drone_Advanced : public CASW_Drone_Advanced_Base
{
public:

	DECLARE_CLASS( CASW_Drone_Advanced, CASW_Drone_Advanced_Base  );
	DECLARE_SERVERCLASS();
	//DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	// script description
	DECLARE_ENT_SCRIPTDESC();

	CASW_Drone_Advanced( void );
	virtual ~CASW_Drone_Advanced( void );

	void Spawn();
	void Precache();
	CAI_Navigator* CreateNavigator();

	virtual int			MeleeAttack1Conditions( float flDot, float flDist );	
	virtual int			MeleeAttack2Conditions( float flDot, float flDist );	
	void MeleeAttack( float distance, float damage, QAngle &viewPunch, Vector &shove );
	virtual bool ShouldStopBeforeMeleeAttack() { return !m_bHasAttacked; }
	bool m_bHasAttacked;

	virtual bool MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, float *pCost );
	
	virtual float GetMovementSpeedModifier();
	virtual float GetIdealAccel() const;
	virtual float MaxYawSpeed();
	virtual bool ModifyAutoMovement( Vector &vecNewPos );
	virtual void NPCThink();
	virtual bool ShouldMoveSlow() const;
	Class_T		Classify( void ) { return (Class_T) CLASS_ASW_DRONE; }
	void HandleAnimEvent( animevent_t *pEvent );
	bool IsHeavyDamage( const CTakeDamageInfo &info );
	void BuildScheduleTestBits( void );
	bool OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	void GatherEnemyConditions( CBaseEntity *pEnemy );
	Activity NPC_TranslateActivity( Activity eNewActivity );
	void RunTaskOverlay();
	void RunTask( const Task_t *pTask );
	int OnTakeDamage_Alive( const CTakeDamageInfo &info );
	void Event_Killed( const CTakeDamageInfo &info );
	//void RunAttackTask( int task );
	//void ReachedEndOfSequence();
	void LeapThink();
	void LeapTouch( CBaseEntity* pOther );

	virtual bool ValidBlockingDoor();
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode );
	virtual int SelectFlinchSchedule_ASW();
	virtual void CheckFlinches();
	virtual void ForceFlinch( const Vector &vecSrc );
	virtual Activity GetFlinchActivity( bool bHeavyDamage, bool bGesture );
	virtual int TranslateSchedule( int scheduleType );
	virtual void StartTask( const Task_t *pTask );
	virtual bool IsCurTaskContinuousMove();
	virtual bool OnObstructionPreSteer( AILocalMoveGoal_t *pMoveGoal,
										float distClear,
										AIMoveResult_t *pResult );
	virtual bool OnObstructingASWDoor( AILocalMoveGoal_t *pMoveGoal, 
								 CASW_Door *pDoor,
								 float distClear, 
								 AIMoveResult_t *pResult );
	virtual bool OnObstructingFuncBreakable( CBaseEntity *pBreakable );
	Activity SelectDoorBash();
	void SetSmallDoorBashHull(bool bSmall);
	bool m_bUsingSmallDoorBashHull;
	float LinearDistanceToDoor();
	void MoveAwayFromDoor();
	bool IsBehindDoor(CBaseEntity *pOther);
	void SetDoorBashYaw();
	virtual bool ShouldClearOrdersOnMovementComplete();
	int m_iDoorPos;	// which part of the door we're going to head towards (0=middle, 1 and 2 are the sides)

	virtual void StartTouch( CBaseEntity *pOther );
	float m_fLastTouchHurtTime;

	// sounds
	//virtual void PainSound( const CTakeDamageInfo &info );
	virtual void AlertSound();
	//virtual void DeathSound( const CTakeDamageInfo &info );
	
	// overriden movement
	virtual bool OverrideMove( float flInterval );
	virtual bool MoveExecute_Alive(float flInterval);
	Vector m_vecSavedVelocity;
	float m_flSavedSpeed;	
	virtual bool IsMoving();
	bool IsPerformingOverrideMove() const;
	bool m_bPerformingOverride;
	bool FailedOverrideMove() const;	// did we get stuck last time we tried to do an override move?
	bool m_bFailedOverrideMove;
	float m_fFailedOverrideTime;
	virtual bool HasOverridePathTo(CBaseEntity *pEnt);
	bool CheckStuck();
	Vector m_vecLastGoodPosition;
	virtual bool CanBePushedAway();

	// jumping
	virtual bool ShouldJump();
	bool IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const;

	// burrowing
	int		m_iStartBurrowed;
	void	Unburrow( void );
	void	ClearBurrowPoint( const Vector &origin );
	void	CreateDust( bool placeDecal = true );
	float	m_flBurrowTime;
	Activity GetBurrowIdleActivity();
	Activity GetBurrowOutActivity();

	virtual bool CanStartBurrowed() { return true; }
	virtual void StartBurrowed( int iBurrowType ) { m_iStartBurrowed = iBurrowType; }

	// Screaming.
	void DetermineScreamer();
	bool IsScreamer()				{ return m_bScreamer; }

	virtual int DrawDebugTextOverlays();

	static float s_fNextTooCloseChatterTime;

	virtual void SetFood( CBaseEntity *pFood ) { m_hFood = pFood; }		// if set, drone will play a feeding animation whenever he idles near the food
	EHANDLE m_hFood;

	// VScript.
	bool FromScript_IsScreamer();

protected:
	CHandle< CASW_Door > m_hBlockingDoor;
	float				 m_flDoorBashYaw;
	bool				m_bJumper;	// can this drone jump?

	CHandle< CBaseEntity > m_hBlockingBreakable;
	
	CSimTimer 		 m_DurationDoorBash;
	bool m_bDoneAlienCloseChatter;	// has this alien made a marine shout out in fear yet?

	Activity m_FlinchActivity;

	float m_fLastLostLOSTime;
	bool m_bLastSoftLOS;

	Vector m_vecEnemyStandoffPosition;

	// Behaviors
	CAI_ASW_ProtectBehavior m_ProtectBehavior;

	virtual void PounceAttack( bool bRandomJump, const Vector &vecPos = vec3_origin, bool bThrown = false, float flBaseHeight = 60.0f, float flAdditionalHeight = 8.0f );
	void Leap( const Vector &vecVel );

	void SetIgnoreCollisionTime(float f) { m_flIgnoreWorldCollisionTime = f; }
	float	m_flIgnoreWorldCollisionTime;
	virtual bool HasHeadroom();

	bool	m_bScreamer;
	float	m_flPounceTime;
	float	m_flNextHopTime;
	bool	m_bMidPounce;
	float	m_flNextNPCThink;

	DEFINE_CUSTOM_AI;	
};

enum
{
	TASK_DRONE_YAW_TO_DOOR = LAST_ASW_ALIEN_JUMPER_SHARED_TASK,
	TASK_DRONE_ATTACK_DOOR,
	TASK_DRONE_WAIT_FOR_OVERRIDE_MOVE,
	TASK_DRONE_UNBURROW,
	TASK_DRONE_CHECK_FOR_UNBORROW,
	TASK_DRONE_BURROW_WAIT,
	TASK_DRONE_GET_PATH_TO_DOOR,
	TASK_DRONE_WAIT_FOR_DOOR_MOVEMENT,
	TASK_DRONE_DOOR_WAIT,
	TASK_DRONE_GET_CIRCLE_PATH,
	TASK_DRONE_WAIT_FACE_ENEMY,
	TASK_DRONE_FACE_FOOD,
	TASK_DRONE_YAW_TO_BREAKABLE,
	LAST_ASW_DRONE_SHARED_TASK,
};

class CDroneTraceFilterLOS : public CTraceFilterSimple
{
public:
	CDroneTraceFilterLOS( IHandleEntity *pHandleEntity, int collisionGroup );
	bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask );
};


#endif // _DEFINED_ASW_DRONE_ADVANCED_H
