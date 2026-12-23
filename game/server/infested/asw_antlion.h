#ifndef _INCLUDED_ASW_ANTLION_H
#define _INCLUDED_ASW_ANTLION_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"

#define	ANTLION_FOLLOW_DISTANCE	350
#define	ANTLION_FOLLOW_DISTANCE_SQR	(ANTLION_FOLLOW_DISTANCE*ANTLION_FOLLOW_DISTANCE)
#define ANTLION_SKIN_COUNT 4

class CASW_Antlion : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Antlion, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CASW_Antlion( void );

	virtual float		InnateRange1MinRange( void ) { return 50*12; }
	virtual float		InnateRange1MaxRange( void ) { return 250*12; }

	virtual void		Spawn();
	virtual void		Precache();

	virtual void		StartTask( const Task_t *pTask );
	virtual void		IdleSound( void );
	virtual void		PainSound( const CTakeDamageInfo &info );

	virtual float		GetIdealAccel( void ) const;
	virtual float		MaxYawSpeed( void );

	virtual bool		ShouldPlayIdleSound( void );
	virtual void		NotifyDeadFriend( CBaseEntity *pFriend );

	virtual int			SelectDeadSchedule();
	virtual void		BuildScheduleTestBits();
	virtual void		PrescheduleThink( void );
	void				ZapThink( void );

	virtual void		Touch( CBaseEntity *pOther );
	virtual bool		ShouldGib( const CTakeDamageInfo &info );
	virtual bool		CorpseGib( const CTakeDamageInfo &info );

	virtual bool		CurrentWeaponLOSCondition(const Vector &targetPos, bool bSetConditions) { return true; }
	virtual void		HandleAnimEvent( animevent_t *pEvent );

	virtual void		Land( void );
	virtual bool		IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const;
	virtual float		GetMaxJumpSpeed() const { return 1024.0f; }
	virtual bool		IsLightDamage( const CTakeDamageInfo &info );

	virtual int			GetSoundInterests( void ) { return (BaseClass::GetSoundInterests())|(SOUND_DANGER|SOUND_PHYSICS_DANGER|SOUND_THUMPER|SOUND_BUGBAIT); }

	virtual int			RangeAttack1Conditions( float flDot, float flDist );
	virtual int			MeleeAttack1Conditions( float flDot, float flDist );
	virtual int			MeleeAttack2Conditions( float flDot, float flDist );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_ANTLION; }

	virtual void		Event_Killed( const CTakeDamageInfo &info );

private:
	CBaseEntity *		EntityToWatch( void );
	void				UpdateHead( void );

	bool				IsUnusableNode(int iNodeID, CAI_Hint *pHint);
	void				LockJumpNode( void );
	bool				OnObstructionPreSteer( AILocalMoveGoal_t *pMoveGoal, float distClear, AIMoveResult_t *pResult );
	bool				AllowedToBePushed( void );

	virtual void		StopLoopingSounds( void );

	void				SetWings( bool state );
	void				CreateDust( bool placeDecal = true );

protected:
	virtual void		PopulatePoseParameters( void );

public:
	float				m_flNextJumpPushTime;

protected:
	int					m_poseHead_Yaw;
	int					m_poseHead_Pitch;

private:
	Vector				m_vecSavedJump;
	Vector				m_vecLastJumpAttempt;

	float				m_flIdleDelay;

	float				m_flPounceTime;
	bool				m_bAgitatedSound;	//Playing agitated sound?
	bool				m_bWingsOpen;		//Are the wings open?

	EHANDLE				m_hFollowTarget;
	bool				m_bLoopingStarted;
	bool				m_bSuppressUnburrowEffects;	// Don't kick up dust when spawning
	bool				m_bHasDoneAirAttack;  ///< only allowed to apply this damage once per glide

	HSOUNDSCRIPTHANDLE	m_hFootstep;

	float				m_flZapDuration;

	DEFINE_CUSTOM_AI;

};

#endif	//_INCLUDED_ASW_ANTLION_H
