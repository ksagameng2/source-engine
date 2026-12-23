/** Functions for asw_body_snatch_state.h */
#include "cbase.h"
#include "asw_body_snatch_state.h"
#include "physics_shared.h"
#include "physics_prop_ragdoll.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// because placement news are icky
void CASW_Body_Snatch_State::Init( CASW_Marine * RESTRICT pMarine, CASW_BodySnatcher * RESTRICT pSnatcher, const float startTime ) RESTRICT
{
	Assert( pMarine );
	Assert( pSnatcher );
	m_hMarine = pMarine;
	m_hSnatcher.Set(pSnatcher);
	m_fStartTime = startTime;
}

CASW_Body_Snatch_State::~CASW_Body_Snatch_State( void )
{
	Invalidate();
}


void CASW_Body_Snatch_State::ReleaseConstraint() RESTRICT
{
	if ( !IsAttached() )
		return;

#if ASW_HARVESTER_USES_PHYSICS_CONSTRAINT
	CASW_Marine  *pMarine = static_cast<CASW_Marine *>(m_hMarine.Get());
	CRagdollProp *pRagdoll = pMarine ? pMarine->GetRagdollProp() : NULL ;
	if ( pRagdoll )
	{
		/*
		pRagdoll->SetParent(NULL);
		pRagdoll->SetOwnerEntity( NULL );
		pRagdoll->SetAbsAngles( vec3_angle );
		pRagdoll->SetMoveType( MOVETYPE_VPHYSICS );
		*/

		pRagdoll->SetParent(NULL);
		pRagdoll->SetOwnerEntity( NULL );
		pRagdoll->RemoveSolidFlags( FSOLID_NOT_SOLID );
		
		
		/*
		const float dampingScale = 1.0f / ATTACHED_DAMPING_SCALE;
		for ( int i = 0; i < m_ragdoll.listCount; i++ )
		{
			float damping, rotdamping;
			m_ragdoll.list[i].pObject->GetDamping( &damping, &rotdamping );
			damping *= dampingScale;
			rotdamping *= dampingScale;
			m_ragdoll.list[i].pObject->SetDamping( &damping, &damping );
		}

		// Go non-solid
		SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		RecheckCollisionFilter();
		*/
	}

	physenv->DestroyConstraint( m_pAttachConstraint );
	m_pAttachConstraint = NULL;
#else 

	CASW_Marine  *pMarine = static_cast<CASW_Marine *>(m_hMarine.Get());
	CRagdollProp *pRagdoll = pMarine ? pMarine->GetRagdollProp() : NULL ;

	pRagdoll->SetParent(NULL);
	pRagdoll->SetOwnerEntity( NULL );
	pRagdoll->RemoveSolidFlags( FSOLID_NOT_SOLID );
	pRagdoll->SetMoveType( MOVETYPE_VPHYSICS );

	m_bIsParented = false;
#endif
};


void CASW_Body_Snatch_State::OnSnatcherKilled()
{
	ReleaseConstraint();
	CASW_Marine *pMarine = static_cast<CASW_Marine *>(m_hMarine.Get());
	Assert(pMarine);
	if ( pMarine )
	{
		CBaseEntity *pSnatcher = m_hSnatcher.Get();
		if ( pSnatcher )
		{
			pMarine->SetAbsOrigin( pSnatcher->GetAbsOrigin() );
		}
		else
		{
			AssertMsg( pSnatcher , "CASW_Body_Snatch_State::OnSnatcherKilled called but without a snatcher?!\n" );
		}
		pMarine->SetKnockedOut(false);
		pMarine->SetHealth( pMarine->GetMaxHealth() >> 1 );
		if ( asw_marine_body_snatch_invuln.GetFloat() > 0 )
		{
			pMarine->SetInvulnerabilityTimer( asw_marine_body_snatch_invuln.GetFloat() );
		}
	}
	Invalidate();
}