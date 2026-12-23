//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "asw_item_crate_multi.h"
#include "iasw_server_usable_entity.h"
#include "cvisibilitymonitor.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_loot_manager.h"
#include "asw_gamerules.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_multicrate_use_radius("asw_multicrate_use_radius", "300", FCVAR_CHEAT, "how far you can be from a multicrate before using it.");
ConVar asw_multicrate_cheat( "asw_multicrate_cheat", "0", FCVAR_CHEAT, "If true you only need a single person to open a cooperative crate." );
ConVar asw_teamcrate_cheat( "asw_teamcrate_cheat", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY , "If >0 team crates need this many marines to open, regardless of how many actually exist." );

LINK_ENTITY_TO_CLASS( asw_item_crate_multi, CASW_Item_Crate_TwoMan );

BEGIN_DATADESC( CASW_Item_Crate_TwoMan )	
END_DATADESC()



PRECACHE_REGISTER( asw_item_crate_multi );



#define ASW_ITEM_COOP_CRATE_MODEL "models/props/crates/CoopCrate.mdl"
#define ASW_ITEM_TEAM_CRATE_MODEL "models/props/crates/4_player_coop_crate.mdl"


void CASW_Item_Crate_TwoMan::OnDifficultyChanged( int iDifficulty )
{
	// doesn't actually do anything for now becasue the item doesn't
	// get any harder to use with difficulty level and the loot scaling is
	// done by the loot manager.

	// AssertMsg( false, "Need to implement CASW_Item_Crate_TwoMan::OnDifficultyChanged" );
}

void CASW_Item_Crate_TwoMan::CreateSlaves()
{
	Assert( m_hSlaves.Count() == 0 );
	CASW_Item_Crate_TwoMan_Model *pCrate = (CASW_Item_Crate_TwoMan_Model *)CreateEntityByName( "asw_item_crate_multi_model" );
	UTIL_SetOrigin( pCrate, GetAbsOrigin() );
	pCrate->SetAbsAngles( GetAbsAngles() );
	pCrate->SetMaster( this );
	pCrate->SetOwnerEntity( this );
	pCrate->NetworkStateChanged();
	m_hSlaves.AddToTail(pCrate);
	pCrate->Spawn();
}


void CASW_Item_Crate_TwoMan::RegisterAddUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	BaseClass::RegisterAddUser( slaveIdx, pUser )	;

	UpdateSlaveUsability();

	// Fire event
	IGameEvent * event = gameeventmanager->CreateEvent( "multiman_object_used" );
	if ( event )
	{
		CASW_Player *pPlayer = pUser->GetCommander();

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "highlightslot0", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "numusers", GetNumUsers() );
		event->SetBool( "atlimit", ( GetNumUsers() >= GetNumUsersRequired() ) );
		
		gameeventmanager->FireEvent( event );
	}
}

void CASW_Item_Crate_TwoMan::RegisterRemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	BaseClass::RegisterRemoveUser( slaveIdx, pUser )	;

	UpdateSlaveUsability();

	// Fire event
	IGameEvent * event = gameeventmanager->CreateEvent( "multiman_object_used_stop" );
	if ( event )
	{
		CASW_Player *pPlayer = pUser->GetCommander();

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "highlightslot0", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "numusers", GetNumUsers() );

		gameeventmanager->FireEvent( event );
	}
}


void CASW_Item_Crate_TwoMan::SetNumUsersRequired( int numUsers ) RESTRICT
{
	m_nMaxUsers = numUsers;

	UpdateSlaveUsability();
}


void CASW_Item_Crate_TwoMan::SetAllSlavesUsable( bool bEnabled )
{
	for (int i = 0 ; i < m_hSlaves.Count() ; ++i )
	{
		static_cast<CASW_Item_Crate_TwoMan_Model *>( m_hSlaves[i].Slave() )->SetUsable( bEnabled );
	}
}

void CASW_Item_Crate_TwoMan::Spawn()
{
	BaseClass::Spawn();
	CreateSlaves();
	UpdateSlaveUsability();
}

void CASW_Item_Crate_TwoMan::UpdateSlaveUsability()
{
	if ( GetNumUsersRequired() > 0 && GetNumUsers() < GetNumUsersRequired() )
	{
		SetAllSlavesUsable( true );
	}
	else
	{
		SetAllSlavesUsable( false );

	}
}

void CASW_Item_Crate_TwoMan::DispenseGoodiesAndGoAway()
{
	// tell the crate to shatter, and make teh lootz 
	for (int i = 0 ; i < m_hSlaves.Count() ; ++i )
	{
		CASW_Item_Crate_TwoMan_Model * pSlave = static_cast<CASW_Item_Crate_TwoMan_Model *>(m_hSlaves[i].Slave());
		Assert(pSlave); 
		if (!pSlave) 
			continue;
		
		CTakeDamageInfo fakedamageinfo( m_hUsers[0], m_hUsers[0], 100000, DMG_GENERIC );
		pSlave->m_takedamage = DAMAGE_YES;
		pSlave->TakeDamage( fakedamageinfo );

		ASWLootManager()->SpawnLoot( pSlave, fakedamageinfo, GetClassname() );
	}

	Disable();

	// go away
	SetThink(NULL); // no more thinking
	UTIL_Remove(this);
}


void CASW_Item_Crate_TwoMan::OnThinkWithUsers()
{
	if ( GetNumUsers() >= GetNumUsersRequired() &&
		 static_cast<CBaseAnimating *>(m_hSlaves[0].Entity())->IsSequenceFinished()
		 )
	{
		DispenseGoodiesAndGoAway();
	}
}

/////////////////////////////////////////////////////////////////////
//                                                                //
///////////////////////////////////////////////////////////////////


BEGIN_DATADESC( CASW_Item_Crate_TwoMan_Model )	
	DEFINE_THINKFUNC( AnimThink ),
END_DATADESC()


LINK_ENTITY_TO_CLASS( asw_item_crate_multi_model, CASW_Item_Crate_TwoMan_Model );
PRECACHE_REGISTER( asw_item_crate_multi_model );

IMPLEMENT_SERVERCLASS_ST( CASW_Item_Crate_TwoMan_Model, DT_ASW_Item_Crate_Multi_Model )	
	SendPropBool( SENDINFO(m_bUsable) ),
	SendPropEHandle( SENDINFO(m_hSlot0User) ),
	SendPropEHandle( SENDINFO(m_hSlot1User) ),
END_SEND_TABLE()



CASW_Item_Crate_TwoMan_Model::CASW_Item_Crate_TwoMan_Model()
{

}

CASW_Item_Crate_TwoMan_Model::~CASW_Item_Crate_TwoMan_Model()
{

}

void CASW_Item_Crate_TwoMan_Model::Spawn( void )
{
	DisableAutoFade();
	SetModelName( AllocPooledString( ASW_ITEM_COOP_CRATE_MODEL ) );
	Precache();
	SetModel( ASW_ITEM_COOP_CRATE_MODEL );
	// AddSpawnFlags(SF_PHYSPROP_AIMTARGET);
	BaseClass::Spawn();
	m_nSkin = 2;
	
	static bool bStaticsInitialized = false;
	if ( !bStaticsInitialized )
	{
		bStaticsInitialized = true;
		m_nSeqHalfwayOpen	= LookupSequence( "opening_half" );
		m_nSeqFullOpen		= LookupSequence( "opening_full" );
	}

	// InitHealth();
	m_takedamage = DAMAGE_NO;

	VisibilityMonitor_AddEntity( this, USABLE_VISIBILITY_RANGE, NULL, NULL );
}

bool CASW_Item_Crate_TwoMan_Model::IsMarineAttached( CASW_Marine *pMarine )
{
	return m_hAttachedMarines.Find(pMarine) != m_hAttachedMarines.InvalidIndex();
}


void CASW_Item_Crate_TwoMan_Model::Precache()
{
	PrecacheModel( ASW_ITEM_COOP_CRATE_MODEL );
	BaseClass::Precache();
}

bool CASW_Item_Crate_TwoMan_Model::IsUsable(CBaseEntity *pUser)
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>(pUser);
	if ( !pMarine )
	{
		AssertMsg1( false, "Multicrate user %s is not a marine!", pUser->GetDebugName() );
		return false;
	}

	// an in-range marine is permitted to use this object if he is in 
	// range and either: it is flagged usable (meaning not full), or
	// he is already using it.
	bool bInRange = GetProp()->GetAbsOrigin().DistToSqr( pMarine->GetAbsOrigin() ) <= Sqr(asw_multicrate_use_radius.GetFloat());

	return bInRange && !pMarine->IsIncap() && !pMarine->IsInfested() && ( IsMarineAttached(pMarine) || m_bUsable );
}


void CASW_Item_Crate_TwoMan_Model::AnimThink( void )
{
	StudioFrameAdvance(); 
	if ( IsSequenceFinished() )
	{
		SetThink(NULL);
	}
	else
	{
		SetNextThink(gpGlobals->curtime + 0.1f);
	}
}

extern CRopeKeyframe *CreateRopeEntToProp( CBaseEntity *pFromProp, CBaseEntity *pEntity, int iPropAttachPoint, int iMarineAttachPoint, float flRange );

void CASW_Item_Crate_TwoMan_Model::AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange )
{
	if ( !GetProp() || !pMarine )
		return;

	m_hRopes.AddToTail( CreateRopeEntToProp( GetProp(), pMarine, iPropAttachPoint, iMarineAttachPoint, flRange ) );
	m_hAttachedMarines.AddToTail( pMarine );

	// Tell the player to constrain his movement.
	pMarine->ActivateMovementConstraint( this, GetAbsOrigin(), flRange, 75.0f, 0.15f );
}

void CASW_Item_Crate_TwoMan_Model::DetachMarine( CASW_Marine *pMarine )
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

	m_hRopes[ index ]->DetachPoint( 1 );
	m_hRopes[ index ]->DieAtNextRest();

	pMarine->DeactivateMovementConstraint();

	m_hAttachedMarines.Remove( index );
	m_hRopes.Remove( index );
	if ( m_hSlot0User.Get() == pMarine )
	{
		m_hSlot0User = NULL;
	}
	if ( m_hSlot1User.Get() == pMarine )
	{
		m_hSlot1User = NULL;
	}
}

void CASW_Item_Crate_TwoMan_Model::MarineStartedUsing(CASW_Marine* pMarine) RESTRICT
{
	IASW_Usable_Coop_Slave::MarineStartedUsing( pMarine );

	// quick hack: just attach marine to closest point, whether it's used or not
	static int iAttachmentPts[2]  = { LookupAttachment( "monitor0" ), LookupAttachment( "monitor1" ) };
	Vector vAttachmentLocs[2];
	GetAttachment( iAttachmentPts[0], vAttachmentLocs[0] );
	GetAttachment( iAttachmentPts[1], vAttachmentLocs[1] );

	int iAttachmentPointToUse = ( pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[0] ) < pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[1] ) ) ? 0 : 1;
	
	AttachMarineToProp( pMarine, iAttachmentPts[iAttachmentPointToUse], 0, asw_multicrate_use_radius.GetFloat() );

	switch ( iAttachmentPointToUse )
	{
	case 0:
		Assert( m_hSlot0User.Get() == NULL );
		m_hSlot0User = pMarine;
		break;
	
	case 1:
		Assert( m_hSlot1User.Get() == NULL );
		m_hSlot1User = pMarine;
		break;

	default:
		AssertMsg1( false, "Bad crate attach point %d", iAttachmentPointToUse);
	}

	int ct = m_hAttachedMarines.Count();
	UpdateCurrentAnimation(  ct - 1, ct );
}

void CASW_Item_Crate_TwoMan_Model::MarineStoppedUsing(CASW_Marine* pMarine) RESTRICT
{
	IASW_Usable_Coop_Slave::MarineStoppedUsing( pMarine );

	DetachMarine( pMarine );

	int ct = m_hAttachedMarines.Count();
	UpdateCurrentAnimation(  ct + 1, ct );
}

void CASW_Item_Crate_TwoMan_Model::MarineUsing( CASW_Marine* pMarine, float fDeltaTime ) RESTRICT
{
	GetMaster()->OnThinkPerMarinePerTick( pMarine, fDeltaTime );
}

void CASW_Item_Crate_TwoMan_Model::ActivateUseIcon( CASW_Player* pPlayer )
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	if ( GetMaster()->IsBeingUsedByMarine(pMarine) )
		return;

	pMarine->StartUsing(this);
	// pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
}


void CASW_Item_Crate_TwoMan_Model::UpdateCurrentAnimation( int nOldMarines, int nNuMarines ) 
{
	Assert( nOldMarines >= 0 && nOldMarines <= 2);
	Assert( nNuMarines >= 0 && nNuMarines <= 2);
	const float flPlaybackRate = 0.5f; // the time to crack this crate is animation driven

	// just a big switch now for simplicity's sake
	switch ( nOldMarines )
	{
	case 0:
	{
		switch ( nNuMarines )
		{
		case 0: break;
		case 1:
			{
				// play halfway open anim
				ResetSequence( m_nSeqHalfwayOpen );
				SetPlaybackRate( flPlaybackRate );
				break;
			}
		case 2:
			{
				// play allway open anim
				ResetSequence( m_nSeqFullOpen );
				SetPlaybackRate( flPlaybackRate );
				break;
			}
		default: break;
		}
	}
	break;
	case 1:
	{
		switch ( nNuMarines )
		{
		case 0:
			{
				// play halfway close anim (open in reverse)
				ResetSequence( m_nSeqHalfwayOpen );
				SetPlaybackRate( -flPlaybackRate );
				break;
			}
		case 1: break;
		case 2:
			{
				// play allway open anim
				ResetSequence( m_nSeqFullOpen );
				SetPlaybackRate( flPlaybackRate );
				break;
			}
		default: break;
		}
	}
	break;
	case 2:
	{
		switch ( nNuMarines )
		{
		case 0: break; // means crate has delivered lewts
		case 1:
			{
				// play allway open anim in reverse
				ResetSequence( m_nSeqFullOpen );
				SetPlaybackRate( -flPlaybackRate );
				break;
			}
		case 2: break;
		default: break;
		}
	}
	break;
	default: break;
	}
	SetThink(&CASW_Item_Crate_TwoMan_Model::AnimThink);
	SetNextThink(gpGlobals->curtime);
}

int CASW_Item_Crate_TwoMan_Model::m_nSeqHalfwayOpen = ACT_INVALID;
int CASW_Item_Crate_TwoMan_Model::m_nSeqFullOpen    = ACT_INVALID;



/////////////////////////////////////////////////////////////////////////////////
// Team crates must be opened by *all* players. If one's dead, you're screwed. /
///////////////////////////////////////////////////////////////////////////////

LINK_ENTITY_TO_CLASS( asw_item_crate_team, CASW_Item_Crate_Team );
BEGIN_DATADESC( CASW_Item_Crate_Team )	
END_DATADESC()
PRECACHE_REGISTER( asw_item_crate_team_model );



CASW_Item_Crate_Team::CASW_Item_Crate_Team(  ) : BaseClass( ASWGameResource() ? ASWGameResource()->CountAllMarinesAliveOrDead() : 0 ) 
{};


void CASW_Item_Crate_Team::Spawn()
{
	BaseClass::Spawn();
	// defer creating models until mission has started.
	if ( ASWGameRules()->GetGameState() == ASW_GS_INGAME )
	{
		CreateSlaves();
	}
	else
	{
		ListenForGameEvent( "asw_mission_start" );
	}
}

void CASW_Item_Crate_Team::FireGameEvent( IGameEvent *event )
{
	// we are only expecting one kind of event.
	AssertMsg( Q_stricmp(event->GetName(),"asw_mission_start") == 0, "CASW_Item_Crate_Team received an event other than asw_mission_start!\n" );
	CreateSlaves();
}

void CASW_Item_Crate_Team::CreateSlaves()
{
	Assert( m_hSlaves.Count() == 0 );
	
	if ( asw_teamcrate_cheat.GetBool() )
	{
		SetNumUsersRequired( asw_teamcrate_cheat.GetInt() );
	}
	else
	{
		SetNumUsersRequired( ASWGameResource() ? ASWGameResource()->CountAllMarinesAliveOrDead() : 0  );
	}
	
	CASW_Item_Crate_Team_Model *pCrate = (CASW_Item_Crate_Team_Model *)CreateEntityByName( "asw_item_crate_team_model" );
	UTIL_SetOrigin( pCrate, GetAbsOrigin() );
	pCrate->SetAbsAngles( GetAbsAngles() );
	pCrate->SetMaster( this );
	pCrate->SetOwnerEntity( this );
	pCrate->NetworkStateChanged();
	m_hSlaves.AddToTail(pCrate);
	pCrate->Spawn();

	UpdateSlaveUsability(); // called from SetNumUsers...
}


void CASW_Item_Crate_Team::OnDifficultyChanged( int iDifficulty )
{
	// doesn't actually do anything for now becasue the item doesn't
	// get any harder to use with difficulty level and the loot scaling is
	// done by the loot manager.

	// AssertMsg( false, "Need to implement CASW_Item_Crate_TwoMan::OnDifficultyChanged" );
}


void CASW_Item_Crate_Team::RegisterAddUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	BaseClass::RegisterAddUser( slaveIdx, pUser )	;

	UpdateSlaveUsability();

	// Fire event
	IGameEvent * event = gameeventmanager->CreateEvent( "multiman_object_used" );
	if ( event )
	{
		CASW_Player *pPlayer = pUser->GetCommander();

		event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
		event->SetInt( "entindex", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "highlightslot0", m_hSlaves[slaveIdx].Entity()->entindex() );
		event->SetInt( "numusers", GetNumUsers() );
		event->SetBool( "atlimit", ( GetNumUsers() >= GetNumUsersRequired() ) );

		gameeventmanager->FireEvent( event );
	}
}

void CASW_Item_Crate_Team::RegisterRemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser )
{
	BaseClass::RegisterRemoveUser( slaveIdx, pUser )	;

	UpdateSlaveUsability();

	if ( GetNumUsers() == 0 )
	{
		// Fire event
		IGameEvent * event = gameeventmanager->CreateEvent( "multiman_object_used_stop" );
		if ( event )
		{
			CASW_Player *pPlayer = pUser->GetCommander();

			event->SetInt( "userid", ( pPlayer ? pPlayer->GetUserID() : 0 ) );
			event->SetInt( "entindex", m_hSlaves[slaveIdx].Entity()->entindex() );
			event->SetInt( "highlightslot0", m_hSlaves[slaveIdx].Entity()->entindex() );
			event->SetInt( "numusers", GetNumUsers() );
			event->SetBool( "wasatlimit", ( GetNumUsers() + 1 >= GetNumUsersRequired() ) );

			gameeventmanager->FireEvent( event );
		}
	}
}

void CASW_Item_Crate_Team::SetNumUsersRequired( int numUsers ) RESTRICT
{
	// cap to four users (so if a fifth is spectating, you're don't need a ghost to push the button)
	m_nMaxUsers = MIN( CASW_Item_Crate_Team_Model::kNumExpectedMaxPlayers, numUsers );

	UpdateSlaveUsability();
}

void CASW_Item_Crate_Team::UpdateSlaveUsability()
{
	if ( GetNumUsersRequired() > 0 && GetNumUsers() < GetNumUsersRequired() )
	{
		SetAllSlavesUsable( true );
	}
	else
	{
		SetAllSlavesUsable( false );

	}
}


void CASW_Item_Crate_Team::SetAllSlavesUsable( bool bEnabled )
{
	for (int i = 0 ; i < m_hSlaves.Count() ; ++i )
	{
		static_cast<CASW_Item_Crate_TwoMan_Model *>( m_hSlaves[i].Slave() )->SetUsable( bEnabled );
	}
}

void CASW_Item_Crate_Team::DispenseGoodiesAndGoAway()
{
	// tell the crate to shatter, and make teh lootz 
	for (int i = 0 ; i < m_hSlaves.Count() ; ++i )
	{
		CASW_Item_Crate_Team_Model * pSlave = static_cast<CASW_Item_Crate_Team_Model *>(m_hSlaves[i].Slave());
		Assert(pSlave); 
		if (!pSlave) 
			continue;

		CTakeDamageInfo fakedamageinfo( m_hUsers[0], m_hUsers[0], 100000, DMG_GENERIC );
		pSlave->m_takedamage = DAMAGE_YES;
		pSlave->TakeDamage( fakedamageinfo );

		ASWLootManager()->SpawnLoot( this, fakedamageinfo );
	}

	Disable();

	// go away
	SetThink(NULL); // no more thinking
	UTIL_Remove(this);
}


void CASW_Item_Crate_Team::OnThinkWithUsers()
{
	if ( GetNumUsers() >= GetNumUsersRequired() &&
		static_cast<CBaseAnimating *>(m_hSlaves[0].Entity())->IsSequenceFinished()
		)
	{
		DispenseGoodiesAndGoAway();
	}
}

/////////////////////////////////////////////////////////////////////
//                                                                //
///////////////////////////////////////////////////////////////////


BEGIN_DATADESC( CASW_Item_Crate_Team_Model )	
DEFINE_THINKFUNC( AnimThink ),
END_DATADESC()


LINK_ENTITY_TO_CLASS( asw_item_crate_team_model, CASW_Item_Crate_Team_Model );

IMPLEMENT_SERVERCLASS_ST( CASW_Item_Crate_Team_Model, DT_ASW_Item_Crate_Team_Model )	
SendPropBool( SENDINFO(m_bUsable) ),
SendPropArray3( SENDINFO_ARRAY3( m_hSlotUsers ), SendPropEHandle( SENDINFO_ARRAY( m_hSlotUsers ) ) ),
SendPropArray3( SENDINFO_ARRAY3( m_bEnabledSlots ), SendPropBool( SENDINFO_ARRAY( m_bEnabledSlots ) ) ),
END_SEND_TABLE()


int CASW_Item_Crate_Team_Model::m_nOpenAnimations[ kNumExpectedMaxPlayers ] = {ACT_INVALID,ACT_INVALID,ACT_INVALID,ACT_INVALID}; // the expected stages of opening and their associated anims.
int CASW_Item_Crate_Team_Model::m_nIdleAnim = ACT_INVALID;
int CASW_Item_Crate_Team_Model::m_nFinishedAnim = ACT_INVALID;
signed char CASW_Item_Crate_Team_Model::s_nRopeAttachmentPoints[ kNumExpectedMaxPlayers ] = { -1, -1, -1, -1 };
signed char CASW_Item_Crate_Team_Model::s_nLightAttachmentPoints[ kNumExpectedMaxPlayers ] = { -1, -1, -1, -1 };

void CASW_Item_Crate_Team_Model::Spawn( void )
{
	DisableAutoFade();
	SetModelName( AllocPooledString( ASW_ITEM_TEAM_CRATE_MODEL ) );
	Precache();
	SetModel( ASW_ITEM_TEAM_CRATE_MODEL );
	// AddSpawnFlags(SF_PHYSPROP_AIMTARGET);
	BaseClass::Spawn();
	// m_nSkin = 2;
	UpdateUsableSlots();

	static bool bStaticsInitialized = false;
	if ( !bStaticsInitialized )
	{
		bStaticsInitialized = true;
		InitializeStatics();
	}

	// InitHealth();
	m_takedamage = DAMAGE_NO;

	VisibilityMonitor_AddEntity( this, USABLE_VISIBILITY_RANGE, NULL, NULL );
}

void CASW_Item_Crate_Team_Model::InitializeStatics()
{
	COMPILE_TIME_ASSERT( kNumExpectedMaxPlayers == 4 );
	m_nIdleAnim = LookupSequence( "idle" );
	m_nFinishedAnim = LookupSequence( "open" );
	m_nOpenAnimations[0] = LookupSequence( "stage_1" );
	m_nOpenAnimations[1] = LookupSequence( "stage_2" );
	m_nOpenAnimations[2] = LookupSequence( "stage_3" );
	m_nOpenAnimations[3] = LookupSequence( "stage_4" );

	// there's a way to save memory here by fiddling the string by hand, but is it worth it?

	s_nRopeAttachmentPoints[0] = LookupAttachment( "monitor0" );
	s_nRopeAttachmentPoints[1] = LookupAttachment( "monitor1" );
	s_nRopeAttachmentPoints[2] = LookupAttachment( "monitor2" );
	s_nRopeAttachmentPoints[3] = LookupAttachment( "monitor3" );

	s_nLightAttachmentPoints[0] = LookupAttachment( "light0" );
	s_nLightAttachmentPoints[1] = LookupAttachment( "light1" );
	s_nLightAttachmentPoints[2] = LookupAttachment( "light2" );
	s_nLightAttachmentPoints[3] = LookupAttachment( "light3" );
}

bool CASW_Item_Crate_Team_Model::IsMarineAttached( CASW_Marine *pMarine )
{
	return m_hAttachedMarines.Find(pMarine) != m_hAttachedMarines.InvalidIndex();
}

void CASW_Item_Crate_Team_Model::Precache()
{
	PrecacheModel( ASW_ITEM_TEAM_CRATE_MODEL );
	BaseClass::Precache();
}

bool CASW_Item_Crate_Team_Model::IsUsable(CBaseEntity *pUser)
{
#pragma message("TODO: require marine to be in correct quadrant.")
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>(pUser);
	if ( !pMarine )
	{
		AssertMsg1( false, "Multicrate user %s is not a marine!", pUser->GetDebugName() );
		return false;
	}

	// an in-range marine is permitted to use this object if he is in 
	// range and either: it is flagged usable (meaning not full), or
	// he is already using it.
	bool bInRange = GetProp()->GetAbsOrigin().DistToSqr( pMarine->GetAbsOrigin() ) <= Sqr(asw_multicrate_use_radius.GetFloat());

	return bInRange && !pMarine->IsIncap() && !pMarine->IsInfested() && ( IsMarineAttached(pMarine) || m_bUsable );
}

void CASW_Item_Crate_Team_Model::AnimThink( void )
{
	StudioFrameAdvance(); 
	if ( IsSequenceFinished() )
	{
		SetThink(NULL);
	}
	else
	{
		SetNextThink(gpGlobals->curtime + 0.1f);
	}
}

void CASW_Item_Crate_Team_Model::AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange )
{
	if ( !GetProp() || !pMarine )
		return;

	m_hRopes.AddToTail( CreateRopeEntToProp( GetProp(), pMarine, iPropAttachPoint, iMarineAttachPoint, flRange ) );
	m_hAttachedMarines.AddToTail( pMarine );

	// Tell the player to constrain his movement.
	pMarine->ActivateMovementConstraint( this, GetAbsOrigin(), flRange, 75.0f, 0.15f );
}


void CASW_Item_Crate_Team_Model::DetachMarine( CASW_Marine *pMarine )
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

	m_hRopes[ index ]->DetachPoint( 1 );
	m_hRopes[ index ]->DieAtNextRest();

	pMarine->DeactivateMovementConstraint();

	m_hAttachedMarines.Remove( index );
	m_hRopes.Remove( index );

	int nGotOne = -1;
	for ( int i = m_hSlotUsers.Count() - 1 ; i >= 0; --i )
	{
#if DEBUG
#endif
		if ( m_hSlotUsers[i] == pMarine )
		{
			AssertMsg2( nGotOne == -1, "Team crate has same marine in two network slots, %d and %d", i, nGotOne );
			m_hSlotUsers.GetForModify(i) = NULL;
			nGotOne = i;
		}
	}
	AssertMsg1( nGotOne > -1 , "Team crate detached marine %d but didn't find him in m_hSlotUsers", pMarine->GetDebugName() );
}

void CASW_Item_Crate_Team_Model::MarineStartedUsing(CASW_Marine* RESTRICT pMarine) RESTRICT
{
	IASW_Usable_Coop_Slave::MarineStartedUsing( pMarine );

#if 0
	// quick hack: just attach marine to closest point, whether it's used or not
	static int iAttachmentPts[2]  = { LookupAttachment( "monitor0" ), LookupAttachment( "monitor1" ) };
	Vector vAttachmentLocs[2];
	GetAttachment( iAttachmentPts[0], vAttachmentLocs[0] );
	GetAttachment( iAttachmentPts[1], vAttachmentLocs[1] );

	int iAttachmentPointToUse = ( pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[0] ) < pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[1] ) ) ? 0 : 1;

	AttachMarineToProp( pMarine, iAttachmentPts[iAttachmentPointToUse], 0, asw_multicrate_use_radius.GetFloat() );

	switch ( iAttachmentPointToUse )
	{
	case 0:
		Assert( m_hSlot0User.Get() == NULL );
		m_hSlot0User = pMarine;
		break;

	case 1:
		Assert( m_hSlot1User.Get() == NULL );
		m_hSlot1User = pMarine;
		break;

	default:
		AssertMsg1( false, "Bad crate attach point %d", iAttachmentPointToUse);
	}
#else
	// find closest unused point to marine
	Vector vAttachmentLocs[kNumExpectedMaxPlayers];
	for ( int i = 0 ; i < kNumExpectedMaxPlayers ; ++i )
	{
		GetAttachment( s_nRopeAttachmentPoints[i], vAttachmentLocs[i] );
	}
	// find the first clear spot (counting backwards)
	int iAttachmentPointToUse;
	for ( iAttachmentPointToUse = kNumExpectedMaxPlayers - 1; 
		  m_bEnabledSlots[iAttachmentPointToUse]  
		  && m_hSlotUsers.Get(iAttachmentPointToUse).Get() != NULL 
		  && iAttachmentPointToUse >= 0 ; 
		  --iAttachmentPointToUse );

	float flDistSqrToClosestAttachment = pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[kNumExpectedMaxPlayers - 1] );
	for ( int i = iAttachmentPointToUse - 1 ; i >= 0 ; i-- )
	{
		float flDistSq = pMarine->GetAbsOrigin().DistToSqr( vAttachmentLocs[i] );
		// ick, fcmp
		if ( m_bEnabledSlots[i] &&
			 m_hSlotUsers.Get(i).Get() == NULL &&
			 flDistSq < flDistSqrToClosestAttachment )
		{
			flDistSqrToClosestAttachment = flDistSq;
			iAttachmentPointToUse = i;
		}
	}

	AttachMarineToProp( pMarine, s_nRopeAttachmentPoints[iAttachmentPointToUse], 0, asw_multicrate_use_radius.GetFloat() );

	m_hSlotUsers.GetForModify(iAttachmentPointToUse) = pMarine;
#endif

	int ct = m_hAttachedMarines.Count();
	UpdateCurrentAnimation(  ct - 1, ct );
}

void CASW_Item_Crate_Team_Model::MarineStoppedUsing(CASW_Marine* pMarine) RESTRICT
{
	IASW_Usable_Coop_Slave::MarineStoppedUsing( pMarine );

	DetachMarine( pMarine );

	int ct = m_hAttachedMarines.Count();
	UpdateCurrentAnimation(  ct + 1, ct );
}

void CASW_Item_Crate_Team_Model::MarineUsing( CASW_Marine* pMarine, float fDeltaTime ) RESTRICT
{
	GetMaster()->OnThinkPerMarinePerTick( pMarine, fDeltaTime );
}

void CASW_Item_Crate_Team_Model::ActivateUseIcon( CASW_Player* pPlayer )
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	if ( GetMaster()->IsBeingUsedByMarine(pMarine) )
		return;

	pMarine->StartUsing(this);
	// pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
}


void CASW_Item_Crate_Team_Model::UpdateCurrentAnimation( int nOldMarines, int nNuMarines ) 
{
	Assert( nOldMarines >= 0 && nOldMarines <= kNumExpectedMaxPlayers);
	Assert( nNuMarines >= 0 && nNuMarines <= kNumExpectedMaxPlayers);

	if ( nOldMarines != nNuMarines )
	{
		// the time to crack this crate is animation driven, but depends on going forward or backward.
		const float flPlaybackRate = nNuMarines > nOldMarines ? 0.5f : -0.5f ; 
		// play the appropriate anim to land us in the correct state
		ResetSequence( m_nOpenAnimations[ nNuMarines > nOldMarines ? nNuMarines-1 : nOldMarines-1 ] );
		SetPlaybackRate( flPlaybackRate );
	}

	SetThink(&CASW_Item_Crate_Team_Model::AnimThink);
	SetNextThink(gpGlobals->curtime);
}

// update the map of which slots may be used.
void CASW_Item_Crate_Team_Model::UpdateUsableSlots( )
{
	if ( !GetMaster() )
	{
		AssertMsg1( false, "%s has no master! FAIL!\n", GetEntity()->GetDebugName() );
		return;
	}

	Assert( m_bEnabledSlots.Count() == kNumExpectedMaxPlayers );

	unsigned int numUsers = GetMaster()->GetNumUsersRequired();
	if ( numUsers == 0 )
	{
		AssertMsg1( false, "team crate %d is set to require zero users", GetEntity()->GetDebugName() );
		for ( int i = 0 ; i < kNumExpectedMaxPlayers ; ++i )
		{
			m_bEnabledSlots.GetForModify(i) = false;
		}
	}
	else if ( numUsers == kNumExpectedMaxPlayers )
	{
		// don't need to do any math, just all slots are enabled
		for ( int i = 0 ; i < kNumExpectedMaxPlayers ; ++i )
		{
			m_bEnabledSlots.GetForModify(i) = true;
		}
	}
	else
	{
		// eliminate slots one at a time, starting with those furthest away from camera
		Vector forward;
		AngleVectors( ASWGameRules()->GetTopDownMovementAxis(), &forward );
		// work out the order in which to knock off vectors
		struct slotinfo_t
		{
			int idx;
			float flDot;
			// Vector vDirection;  // don't need this

			slotinfo_t( int _idx, int _flDot /*, Vector _vDirection*/ ) 
				: idx(_idx), flDot(_flDot) //, vDirection(_vDirection)
			{}

			class LessFunc
			{
			public:
				bool Less( slotinfo_t const & lhs, slotinfo_t const & rhs, void *pContext )
				{
					return lhs.flDot < rhs.flDot ;
				}
			};
		};

		CUtlSortVector< slotinfo_t, slotinfo_t::LessFunc > vvSlotInfoQ( 0, kNumExpectedMaxPlayers );
		for ( int i = 0; i < kNumExpectedMaxPlayers ; ++i )
		{
			// get this slot's attachment and compute a z-flattened direction from origin
			Vector dir;
			GetAttachment( s_nRopeAttachmentPoints[i], dir );
			dir -= GetAbsOrigin();
			dir.z = 0;
			vvSlotInfoQ.Insert( slotinfo_t( i, dir.Dot(forward) ) );
		}

		// first enable all slots, then knock off the furthest ones from the camera until
		// the appropriate number are enabled.

		for ( int i = 0 ; i < kNumExpectedMaxPlayers ; ++i )
		{
			m_bEnabledSlots.GetForModify(i) = true;
		}

		while ( numUsers++ < kNumExpectedMaxPlayers ) //postfix important here
		{
			const int last = vvSlotInfoQ.Count() - 1;
			m_bEnabledSlots.GetForModify( vvSlotInfoQ[last].idx ) = false;
			vvSlotInfoQ.Remove( last );
		}
	}
}
