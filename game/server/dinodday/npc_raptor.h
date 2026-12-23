//=========================================================
//=========================================================
#define		RAPTOR_MELEE_REACH		65;

class CRaptorNPC : public CAI_BaseNPC
{
	DECLARE_CLASS( CRaptorNPC, CAI_BaseNPC );
	DECLARE_DATADESC();

private:
	float m_fJustJumped;
	float m_flJumpStartAltitude;
	float	m_flNextMeleeAttack;
	bool  m_bLoseHead;
	bool  m_bAttached;
	bool  m_bShouldReport;
	bool  m_bReachedUtahraptor;

	CAI_BaseNPC *m_pMyMaster;
	Vector	m_vecGoalFromMaster;
	//bool	m_bGotSquad;

	//bool	m_bIsLeader;
	//bool	m_bIsFlankRight;
	//bool	m_bIsFlankLeft;

	//CAI_BaseNPC *m_pMyFriend1;
	//CAI_BaseNPC *m_pMyFriend2;

public:
	void	Precache( void );
	void	Spawn( void );
	CBaseEntity *ClawAttack( float flDist, int iDamage, QAngle &qaViewPunch, Vector &vecVelocityPunch, int BloodOrigin  );
	float	GetClawAttackRange() const { return RAPTOR_MELEE_REACH; }
	Class_T Classify( void );
	int		SelectSchedule();
	int		TranslateSchedule( int scheduleType );
	void	GatherConditions( void );
	void	GatherEnemyConditions( CBaseEntity *pEnemy );
	void	StartTask( const Task_t *pTask );
	void	RunTask( const Task_t *pTask );
	void	HandleAnimEvent( animevent_t *pEvent );
	float	InnateRange1MaxRange( void );
	int		RangeAttack1Conditions( float flDot, float flDist );
	void	BeginAttackJump( void );
	void	LeapAttack( void );
	void 	LeapAttackTouch( CBaseEntity *pOther );
	void	BuildScheduleTestBits( void );
	//bool	DoSquadChecks( void );
	//bool	FormSquad( void );
	void    Think();
	int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	void	AttachToPlayer( CBaseEntity *pOther );
	float	GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info );
	bool	ReachedUtahraptor( void ) { return m_bReachedUtahraptor; };

	void	LeapAttackSound( void );
	void	AttackHitSound( void );
	void	AttackMissSound( void );
	void	FootstepSound( bool fRightFoot );
	float	GetJumpGravity() const		{ return 3.0f; }

	void	ReportToUtahraptor( CAI_BaseNPC *pUtahraptor, Vector vecGoal );
	void 	DoUtahraptorRagdoll( Vector force );

protected:
	bool			m_fIsNavJumping;
	bool			m_fIsAttackJumping;

	// This is a dummy field. In order to provide save/restore
	// code in this file, we must have at least one field
	// for the code to operate on. Delete this field when
	// you are ready to do your own save/restore for this
	// character.
	int		m_iDeleteThisField;

	DEFINE_CUSTOM_AI;
};