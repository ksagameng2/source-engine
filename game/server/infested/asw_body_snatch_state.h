/************************************************************************/
/* Structure containing state on the body-snatcher sequence, wherein    */
/* an incapacitated marine is dragged off to a harvester's lair for     */
/* evil (instead of dying immediately)                                  */
/* This may end up being an entity for persistent state keeping         */
/************************************************************************/

#ifndef ASW_BODY_SNATCH_STATE_H
#define ASW_BODY_SNATCH_STATE_H
#pragma once

#ifdef CLIENT_DLL
#error Do not compile this file on the client.
#endif

#include "asw_marine.h"

// if one, bodysnatcher uses physics to glue marine to its shnoz
// if none, bodysnatcher just parents marine to itself
#define ASW_HARVESTER_USES_PHYSICS_CONSTRAINT 1

extern ConVar asw_marine_body_snatch_invuln;

/**
Structure containing state on the body-snatcher sequence, wherein   
an incapacitated marine is dragged off to a harvester's lair for
evil (instead of dying immediately)                  
This may end up being an entity for persistent state keeping, right
now I hide it inside the harvester
*/
class CASW_Body_Snatch_State
{
public:
	EHANDLE m_hMarine;   ///< the marine being snatched
	EHANDLE m_hSnatcher; ///< the alien snatching him
	float m_fStartTime; ///< time at which marine fell KOd
	

	bool IsValid();
	void OnSnatcherKilled();

	CASW_Body_Snatch_State( void );
	~CASW_Body_Snatch_State( void );
	void Init( CASW_Marine *pMarine, CASW_BodySnatcher *pSnatcher, const float startTime = gpGlobals->curtime );
	void Invalidate( void );
	void ReleaseConstraint( void );

#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT 
	void SetConstraint( IPhysicsConstraint	* const pConstraint );
#else
	void SetConstraint( bool bIsConstrained );
#endif

	/// does there exist a constraint between snatcher and marine
	inline bool IsAttached( void );

protected:
#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT
	IPhysicsConstraint	*m_pAttachConstraint; ///< ragdoll attachment
#else
	bool m_bIsParented;
#endif
};

#include "asw_harvester.h"

inline bool CASW_Body_Snatch_State::IsValid()
{
	return m_hMarine.Get() && m_hSnatcher.Get();
}

inline CASW_Body_Snatch_State::CASW_Body_Snatch_State( void ) :
	m_hMarine(), m_hSnatcher(), 
#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT
		m_pAttachConstraint(NULL) 
#else
		m_bIsParented(false)
#endif
{};

inline void CASW_Body_Snatch_State::Invalidate( void ) RESTRICT
{
	m_hMarine = NULL;
	m_hSnatcher = NULL;
	m_fStartTime = 0;
	ReleaseConstraint();
}

inline CASW_BodySnatcher *CASW_Marine::GetBodySnatcher( void ) const RESTRICT
{
	CASW_Body_Snatch_State * RESTRICT pSnatchState = GetBodySnatchState();
	CBaseEntity *pRet = pSnatchState ? pSnatchState->m_hSnatcher.Get() : NULL;
	if (pRet) AssertMsg1( dynamic_cast<CASW_BodySnatcher *>(pRet), "%s's body snatcher is not a CASW_BodySnatcher!\n", const_cast<CASW_Marine *>(this)->GetDebugName( ) );
		
	return static_cast<CASW_BodySnatcher *>(pRet);
}

inline bool CASW_Body_Snatch_State::IsAttached( void )
{
#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT
	return m_pAttachConstraint != NULL;
#else
	return m_bIsParented;
#endif
}


#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT 
inline void CASW_Body_Snatch_State::SetConstraint( IPhysicsConstraint	* const pConstraint )
{
	Assert( !m_pAttachConstraint );
	m_pAttachConstraint = pConstraint;
}
#else
inline void CASW_Body_Snatch_State::SetConstraint( bool bIsConstrained )
{
	Assert( m_bIsParented != bIsConstrained );
	m_bIsParented = bIsConstrained;
}
#endif


#endif