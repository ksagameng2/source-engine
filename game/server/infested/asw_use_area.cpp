#include "cbase.h"
#include "asw_shareddefs.h"
#include "asw_use_area.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "rope.h"
#include "rope_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


LINK_ENTITY_TO_CLASS( trigger_asw_trigger_area, CASW_Use_Area );


BEGIN_DATADESC( CASW_Use_Area )
	DEFINE_KEYFIELD( m_iUseTargetName, FIELD_STRING, "usetargetname" ),
	DEFINE_FIELD( m_hUseTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bUseAreaEnabled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bUnwantedForAlivePlayers, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_nPlayersRequired, FIELD_INTEGER, "playersrequired" ),
	DEFINE_KEYFIELD( m_nQuestItemsRequired, FIELD_INTEGER, "questitemsrequired" ),
	DEFINE_KEYFIELD( m_bShowRequirementHints, FIELD_BOOLEAN, "showrequirementhints" ),
	DEFINE_KEYFIELD( m_iszHintTouchCaption, FIELD_STRING, "hinttouchcaption" ),
	DEFINE_KEYFIELD( m_iszHintNoTouchCaption, FIELD_STRING, "hintnotouchcaption" ),
	DEFINE_FIELD( m_nPrevPlayersTouching, FIELD_INTEGER ),
	
	DEFINE_KEYFIELD( m_bSiblingsRequired, FIELD_BOOLEAN, "siblingsrequired" ),
	DEFINE_FIELD( m_nSiblingsUsed, FIELD_INTEGER ),
	DEFINE_FIELD( m_nNeedSiblingsUsed, FIELD_INTEGER ),

	DEFINE_OUTPUT( m_OnRequirementFailed, "OnRequirementFailed" ),
END_DATADESC()


IMPLEMENT_SERVERCLASS_ST( CASW_Use_Area, DT_ASW_Use_Area )	
	SendPropEHandle( SENDINFO(m_hUseTarget) ),
	SendPropBool( SENDINFO(m_bUseAreaEnabled) ),
	SendPropBool( SENDINFO(m_bUnwantedForAlivePlayers) ),
	SendPropInt( SENDINFO(m_nSiblingsUsed) ),
	SendPropInt( SENDINFO(m_nNeedSiblingsUsed) ),
END_SEND_TABLE()


CASW_Use_Area::CASW_Use_Area()
{
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	m_bUseAreaEnabled = true;
}

//-----------------------------------------------------------------------------
// Purpose: Called when spawning, after keyvalues have been handled.
//-----------------------------------------------------------------------------
void CASW_Use_Area::Spawn( void )
{
	m_bUseAreaEnabled = !m_bDisabled;
	m_bDisabled = false;	// don't allow normal triggerish disabling
	BaseClass::Spawn();

	InitTrigger();

	if (m_flWait <= 0)
	{		
		m_flWait = 0.2;
	}	

	ASSERTSZ(m_iHealth == 0, "trigger_multiple with health");
		
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	
	// find the target this use area is attached to
	m_hUseTarget = gEntList.FindEntityByName(NULL, m_iUseTargetName, NULL);
	//Assert(!m_hUseTarget);
}

int CASW_Use_Area::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Use_Area::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_ALWAYS );	
}

bool CASW_Use_Area::IsUsable(CBaseEntity *pUser)
{
	if ( m_bUseAreaEnabled.Get() )
	{
		if ( CollisionProp()->IsPointInBounds( pUser->WorldSpaceCenter() ) )
			return true;

		if ( pUser->Classify() == CLASS_ASW_MARINE )
		{
			CHandle< CASW_Marine > hMarine = dynamic_cast< CASW_Marine* >( pUser );
			if ( GetProp() && m_hAttachedMarines.Find( hMarine ) != m_hAttachedMarines.InvalidIndex() )
			{
				return true;
			}
		}
	}
	return false;
}

bool CASW_Use_Area::IsActive( void )
{
	if ( !RequirementsMet( NULL ) )
	{
		return false;
	}

	return ( m_hTouchingEntities.Count() > 0 );
}

bool CASW_Use_Area::RequirementsMet( CBaseEntity *pUser )
{
	int nQuestItemsRequired = MIN( m_nQuestItemsRequired, ASWGameResource()->GetTotalQuestItems() );
	int nQuestItems = ASWGameResource()->GetNumQuestItems();

	int nPlayersRequired = MIN( m_nPlayersRequired, ASWGameResource()->CountAllAliveMarines() );
	int nTouchingMarines = 1;

	if ( nPlayersRequired > 1 )
	{
		nTouchingMarines = 0;

		for ( int nEnt = 0; nEnt < m_hTouchingEntities.Count(); ++nEnt )
		{
			CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>( m_hTouchingEntities[ nEnt ].Get() );

			if ( pMarine && pMarine->IsAlive() && !pMarine->m_bKnockedOut )
			{
				nTouchingMarines++;
			}
		}
	}

	if ( nTouchingMarines >= nPlayersRequired && nQuestItems >= nQuestItemsRequired )
	{
		if ( m_nPrevPlayersTouching != nTouchingMarines )
		{
			// Requirements met!
			m_nPrevPlayersTouching = nTouchingMarines;

			if ( m_bShowRequirementHints )
			{
				IGameEvent * event = gameeventmanager->CreateEvent( "multiman_trigger_req_met" );
				if ( event )
				{
					event->SetInt( "entindex", entindex() );

					gameeventmanager->FireEvent( event );
				}
			}
		}

		return true;
	}

	if ( m_nPrevPlayersTouching != nTouchingMarines )
	{
		// Requirements not met!
		m_nPrevPlayersTouching = nTouchingMarines;

		if ( pUser )
		{
			m_OnRequirementFailed.FireOutput( pUser, this );
		}

		if ( m_bShowRequirementHints )
		{
			IGameEvent * event = gameeventmanager->CreateEvent( "multiman_trigger_req_failed" );
			if ( event )
			{
				CASW_Player *pPlayer = NULL;
				CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pUser );
				if ( pMarine )
				{
					pPlayer = pMarine->GetCommander();
				}

				event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
				event->SetInt( "entindex", entindex() );

				if ( m_iszHintTouchCaption.ToCStr() && m_iszHintTouchCaption.ToCStr()[0] )
				{
					// Set the optional custom caption
					event->SetString( "touchmessage", m_iszHintTouchCaption.ToCStr() );
				}

				if ( m_iszHintNoTouchCaption.ToCStr() && m_iszHintNoTouchCaption.ToCStr()[0] )
				{
					// Set the optional custom caption
					event->SetString( "notouchmessage", m_iszHintNoTouchCaption.ToCStr() );
				}

				event->SetBool( "questitemfail", ( nQuestItems < nQuestItemsRequired ) );

				gameeventmanager->FireEvent( event );
			}
		}
	}

	return false;
}

bool CASW_Use_Area::AllSiblingsBeingUsed( void )
{
	if ( !m_bSiblingsRequired )
	{
		return true;
	}

	int nTotalNeededSiblings = 0;
	int nNumInitiated = 0;

	CASW_Use_Area *pSibling = dynamic_cast<CASW_Use_Area*>(gEntList.FindEntityByName( NULL, GetEntityName().ToCStr() ));
	while ( pSibling )
	{
		if ( pSibling->m_bSiblingsRequired && !pSibling->m_bUnwantedForAlivePlayers )
		{
			nTotalNeededSiblings++;

			if ( pSibling->IsActive() )
			{
				nNumInitiated++;
			}
		}

		pSibling = dynamic_cast<CASW_Use_Area*>(gEntList.FindEntityByName( pSibling, GetEntityName().ToCStr() ));
	}

	m_nSiblingsUsed = nNumInitiated;
	m_nNeedSiblingsUsed = nTotalNeededSiblings;

	return ( nNumInitiated >= nTotalNeededSiblings );
}

void CASW_Use_Area::ActivateMultiTrigger( CBaseEntity *pActivator )
{
	if ( GetNextThink() > gpGlobals->curtime )
		return;         // still waiting for reset time

	if ( !m_bUseAreaEnabled || !RequirementsMet( pActivator ) )
	{
		if ( m_flWait > 0 )
		{
			SetThink( &CTriggerMultiple::MultiWaitOver );
			SetNextThink( gpGlobals->curtime + m_flWait );
		}

		return;
	}

	m_hActivator = pActivator;

	m_OnTrigger.FireOutput( m_hActivator, this );

	if ( m_flWait > 0 )
	{
		SetThink( &CTriggerMultiple::MultiWaitOver );
		SetNextThink( gpGlobals->curtime + m_flWait );
	}
}

void CASW_Use_Area::OnEndTouchAll( CBaseEntity *pOther )
{
	BaseClass::OnEndTouchAll( pOther );

	m_nPrevPlayersTouching = 0;

	int nPlayersRequired = MIN( m_nPlayersRequired, ASWGameResource()->CountAllAliveMarines() );
	int nQuestItemsRequired = MIN( m_nQuestItemsRequired, ASWGameResource()->GetTotalQuestItems() );

	if ( nPlayersRequired > 1 || nQuestItemsRequired > 0 )
	{
		if ( m_bShowRequirementHints )
		{
			IGameEvent * event = gameeventmanager->CreateEvent( "multiman_trigger_end_touch_all" );
			if ( event )
			{
				event->SetInt( "entindex", entindex() );

				gameeventmanager->FireEvent( event );
			}
		}
	}
}

void CASW_Use_Area::InputEnable( inputdata_t &inputdata )
{
	m_bUseAreaEnabled = true;
}

void CASW_Use_Area::InputDisable( inputdata_t &inputdata )
{
	m_bUseAreaEnabled = false;
}

void CASW_Use_Area::InputToggle( inputdata_t &inputdata )
{	
	m_bUseAreaEnabled = !(m_bUseAreaEnabled.Get());
}
void CASW_Use_Area::AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange )
{
	if ( !GetProp() || !pMarine )
		return;

	m_hRopes.AddToTail( CreateRope( pMarine, iPropAttachPoint, iMarineAttachPoint, flRange ) );
	m_hAttachedMarines.AddToTail( pMarine );

	// Tell the player to constrain his movement.
	pMarine->ActivateMovementConstraint( this, GetAbsOrigin(), flRange, 75.0f, 0.15f );
}

void CASW_Use_Area::DetachMarine( CASW_Marine *pMarine )
{
	if ( !pMarine )
		return;

	CHandle< CASW_Marine > hMarine = dynamic_cast< CASW_Marine* >( pMarine );
	int index = m_hAttachedMarines.Find( hMarine );
	if ( index == m_hAttachedMarines.InvalidIndex() )
	{
		//Warning( "CASW_Use_Area: Tried to detach marine who isn't in our attached marine list\n" );
		return;
	}

	CRopeKeyframe *pRope = m_hRopes[ index ].Get();
	if ( pRope )
	{
		pRope->DetachPoint( 1 );
		pRope->DieAtNextRest();
	}

	pMarine->DeactivateMovementConstraint();

	m_hAttachedMarines.Remove( index );
	m_hRopes.Remove( index );
}

#define USE_AREA_CABLE_MATERIAL					"cable/cable_lit"
//"cable/new_cable_lit"


CRopeKeyframe *CreateRopeEntToProp( CBaseEntity *pFromProp, CBaseEntity *pEntity, int iPropAttachPoint, int iMarineAttachPoint, float flRange )
{
	CRopeKeyframe *pRope = CRopeKeyframe::Create( pFromProp, pEntity, iPropAttachPoint, iMarineAttachPoint, 2, USE_AREA_CABLE_MATERIAL );
	if ( pRope )
	{
		pRope->m_RopeLength = flRange;
		pRope->m_Slack = 0.0f;
		pRope->m_nSegments = ROPE_MAX_SEGMENTS;
		pRope->m_RopeFlags |= ROPE_COLLIDE;
		//pRope->EnablePlayerWeaponAttach( true );
		pRope->ActivateStartDirectionConstraints( true );
	}

	return pRope;
}


CRopeKeyframe *CASW_Use_Area::CreateRope( CBaseEntity *pEntity, int iPropAttachPoint, int iMarineAttachPoint, float flRange )
{
	/*
	CRopeKeyframe *pRope = CRopeKeyframe::Create( GetProp(), pEntity, iPropAttachPoint, iMarineAttachPoint, 2, USE_AREA_CABLE_MATERIAL );
	if ( pRope )
	{
		pRope->m_RopeLength = flRange;
		pRope->m_Slack = 0.0f;
		pRope->m_nSegments = ROPE_MAX_SEGMENTS;
		pRope->m_RopeFlags |= ROPE_COLLIDE;
		//pRope->EnablePlayerWeaponAttach( true );
		pRope->ActivateStartDirectionConstraints( true );
	}

	return pRope;
	*/

	return CreateRopeEntToProp( GetProp(), pEntity, iPropAttachPoint, iMarineAttachPoint, flRange );
}

//INumAliveMarinesListener
void CASW_Use_Area::OnNumAliveMarinesChanged( int nNumAliveMarines )
{
	if ( m_bSiblingsRequired )
	{
		int nSibling = 0;

		CASW_Use_Area *pSibling = dynamic_cast<CASW_Use_Area*>(gEntList.FindEntityByName( NULL, GetEntityName().ToCStr() ));
		while ( pSibling )
		{
			if ( pSibling->m_bSiblingsRequired )
			{
				if ( pSibling == this )
					break;

				nSibling++;

				pSibling = dynamic_cast<CASW_Use_Area*>(gEntList.FindEntityByName( pSibling, GetEntityName().ToCStr() ));
			}
		}

		// We need this so that if there aren't enough players to activate all the consoles it scales down and powers off the extras
		m_bUnwantedForAlivePlayers = ( nSibling >= nNumAliveMarines );
	}
}