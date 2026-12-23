//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Core of the GlaDOS computer.
//
//=====================================================================================//

#include "cbase.h"
#include "baseentity.h"
#include "portal_player.h"
#include "te_effect_dispatch.h"	// Sprite effect
#include "props.h"				// CPhysicsProp base class
#include "vcollide_parse.h"			// for solid_t struct
#include "saverestore_utlvector.h"
#include "fmtstr.h"
#include "player_pickup.h"
#include "physics_bone_follower.h"
#include "scriptevent.h"
#include "trigger_portal_cleanser.h"
#include "prop_monster_box.h"
#include "portal_gamestats.h"

#define BOX_MONSTER_MODEL_NAME "models/npcs/monsters/monster_a.mdl" 
#define BOX_MONSTER_RETRACTED_MODEL_NAME "models/npcs/monsters/monster_A_box.mdl" 

#define BOX_MONSTER_SHORT_CIRCUIT_SOUND "DoSparkSmaller"

static const char *s_pAnimateThinkContext = "Animate";

ConVar sv_monster_turret_velocity( "sv_monster_turret_velocity", "100.0f", FCVAR_CHEAT, "The amount of velocity the monster turret tries to move with." );

LINK_ENTITY_TO_CLASS( prop_monster_box, CPropMonsterBox );

//-----------------------------------------------------------------------------
// Save/load 
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CPropMonsterBox )

	DEFINE_FIELD( m_bHeld,					 FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsABox,				 FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsFlying,				 FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsShortcircuit,		 FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_bForcedAsBox,		 FIELD_BOOLEAN, "StartAsBox" ),
	DEFINE_KEYFIELD( m_flBoxSwitchSpeed,	 FIELD_FLOAT,   "BoxSwitchSpeed" ),
	DEFINE_FIELD( m_flPushStrength,			 FIELD_FLOAT ),
	DEFINE_FIELD( m_nBodyGroups,			 FIELD_INTEGER ),
	DEFINE_FIELD( m_nDeferredTransform,		 FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_bAllowSilentDissolve, FIELD_BOOLEAN, "AllowSilentDissolve" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "BecomeBox", InputBecomeBox ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BecomeMonster", InputBecomeMonster ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BecomeShortcircuit", InputBecomeShortcircuit ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SilentDissolve", InputSilentDissolve ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Dissolve", InputDissolve ),

	DEFINE_OUTPUT( m_OnFizzled, "OnFizzled" ),


	DEFINE_THINKFUNC( AnimateThink ),
	
END_DATADESC()

CPropMonsterBox::CPropMonsterBox()
{
	m_bIsShortcircuit = false;
	m_bIsFlying = false;
	m_bIsABox = false;
	m_bHeld = false;
	m_bForcedAsBox = false;
	m_flPushStrength = 1.0f;
	m_flBoxSwitchSpeed = 400.f;
	m_nDeferredTransform = DEFERRED_TRANSFORM_NONE;
	m_bAllowSilentDissolve = false;
}

CPropMonsterBox::~CPropMonsterBox()
{
}

void CPropMonsterBox::Spawn( void )
{
	SetModelName( MAKE_STRING( m_bForcedAsBox ? BOX_MONSTER_RETRACTED_MODEL_NAME : BOX_MONSTER_MODEL_NAME ) );

	Precache();

	SetModel( m_bForcedAsBox ? BOX_MONSTER_RETRACTED_MODEL_NAME : BOX_MONSTER_MODEL_NAME );

	SetSolid( SOLID_BBOX );
	AddEffects( EF_MARKED_FOR_FAST_REFLECTION ); // always draw in simple world models


#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
	g_PortalGameStats.Event_CubeSpawn();
#endif

	BaseClass::Spawn();
	if( m_bForcedAsBox )
	{
		ResetSequence(LookupSequence("hermit_idle"));
		SetCycle( 0.0f );
		m_bIsABox = true;
	}
	else
	{
		ResetSequence(LookupSequence("straight01"));
		SetCycle( 0.0f );
		m_bIsABox = false;
	}

	m_nBodyGroups = RandomInt( 0, 15 );
	m_nBodyGroups |= RandomInt( 0, 15 );
	m_nBodyGroups |= RandomInt( 0, 15 );

	SetBodygroup( 1, m_nBodyGroups & 0x1 ? 1 : 0 );
	SetBodygroup( 2, m_nBodyGroups & 0x2 ? 1 : 0 );
	SetBodygroup( 3, m_nBodyGroups & 0x4 ? 1 : 0 );
	SetBodygroup( 4, m_nBodyGroups & 0x8 ? 1 : 0 );

	SetMoveType( MOVETYPE_VPHYSICS );

	SetContextThink( &CPropMonsterBox::AnimateThink, gpGlobals->curtime + 0.1f, s_pAnimateThinkContext );

	IPhysicsObject *pPhysObject = VPhysicsGetObject();
	if( pPhysObject )
	{
		pPhysObject->SetMass( 40.0f );
	}

	UpdateObjectCapsCache();

	// Never let crucial game components fade out!
	SetFadeDistance( -1.0f, 0.0f );
	SetGlobalFadeScale( 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPropMonsterBox::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();
	
	if (nEvent == SCRIPT_EVENT_FIRE_INPUT && !m_bHeld)
	{
		IPhysicsObject *pPhysObject = VPhysicsGetObject();
		if ( pPhysObject )
		{
			
			Vector vecForward, vecUp;
			GetVectors( &vecForward, NULL, &vecUp );

			// are we vertical enough?
			if( vecUp.z < 0.1f )
			{
				return;
			}

			// Are we close enough to the ground?
			trace_t tr;
			UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - 32.f*vecUp, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
			if( tr.fraction == 1.0 )
			{
				return;
			}

			AngularImpulse angImpulse = RandomAngularImpulse( -0.5f, 0.5f );
			Vector vecVelocity = vecForward + Vector( RandomFloat(-0.2f, 0.2f), RandomFloat(-0.2f, 0.2f), RandomFloat(0.7f, 1.0f) );

			vecVelocity = vecVelocity*sv_monster_turret_velocity.GetFloat()*m_flPushStrength;

//			Msg("Velocity %f %f %f\n", XYZ(vecVelocity) );
//			Msg("AngImp %f %f %f\n", XYZ(angImpulse) );

			SetGroundEntity( NULL );

			pPhysObject->Wake();
			pPhysObject->SetVelocityInstantaneous( &vec3_origin, &angImpulse );
			pPhysObject->ApplyForceCenter( vecVelocity );

			ApplyAbsVelocityImpulse( vecVelocity );
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

void CPropMonsterBox::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( BOX_MONSTER_MODEL_NAME );
	PrecacheModel( BOX_MONSTER_RETRACTED_MODEL_NAME );

	PrecacheScriptSound( BOX_MONSTER_SHORT_CIRCUIT_SOUND );
}

//-----------------------------------------------------------------------------
// Purpose: Switch to box only mode. Do this so the monster will stay on buttons
// Input  : &inputdata - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::InputBecomeBox( inputdata_t &inputdata )
{
	BecomeBox( true );
}

void CPropMonsterBox::BecomeBox( bool bForce )
{
	if( m_bIsShortcircuit )
		return;

	m_bForcedAsBox |= bForce;

	// Don't bother if we're already a box
	if( m_bIsABox )
	{
		m_nDeferredTransform = DEFERRED_TRANSFORM_NONE;
		return;
	}

	if ( m_bHeld )
	{
		// Save this until we're dropped
		m_nDeferredTransform = DEFERRED_TRANSFORM_BOX;
		return;
	}

	m_bIsABox = true;
	
	IPhysicsObject *pPhysObject = VPhysicsGetObject();
	if( !pPhysObject )
		return;

	Vector vecVelocity, vecAngVelocity;
	pPhysObject->GetVelocity( &vecVelocity, &vecAngVelocity );
	
	SetModel( BOX_MONSTER_RETRACTED_MODEL_NAME );

	VPhysicsDestroyObject();
	CreateVPhysics();

	pPhysObject = VPhysicsGetObject();
	if( pPhysObject )
	{
		pPhysObject->SetVelocity( &vecVelocity, &vecAngVelocity );
	}

	ResetSequence(LookupSequence("hermit_in"));
}

void CPropMonsterBox::BecomeMonster( bool bForce )
{
	if( m_bIsShortcircuit )
		return;

	// Force him to be a monster?
	if( bForce )
	{
		m_bForcedAsBox = false;
	}
	// Don't force him, so test if he was forced to be a box
	else if( m_bForcedAsBox )
	{
		return;
	}

	// Don't bother if we're already a monster
	if( !m_bIsABox )
	{
		m_nDeferredTransform = DEFERRED_TRANSFORM_NONE;
		return;
	}

	if ( m_bHeld )
	{
		// Save this until we're dropped
		m_nDeferredTransform = DEFERRED_TRANSFORM_MONSTER;
		return;
	}

	m_bIsABox = false;

	IPhysicsObject *pPhysObject = VPhysicsGetObject();
	if( !pPhysObject )
		return;

	Vector vecVelocity, vecAngVelocity;
	pPhysObject->GetVelocity( &vecVelocity, &vecAngVelocity );

	SetModel( BOX_MONSTER_MODEL_NAME );

	VPhysicsDestroyObject();
	CreateVPhysics();

	pPhysObject = VPhysicsGetObject();
	if( pPhysObject )
	{
		pPhysObject->SetVelocity( &vecVelocity, &vecAngVelocity );
	}

	ResetSequence(LookupSequence("hermit_out"));
}

//-----------------------------------------------------------------------------
// Purpose: Switch to monster mode. Do this so the monster will stay on buttons
// Input  : &inputdata - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::InputBecomeMonster( inputdata_t &inputdata )
{
	BecomeMonster( true );
}

//-----------------------------------------------------------------------------
// Purpose: Switch to the broken down box mode. This is for when Glados hits them with a paradox.
// Input  : &inputdata - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::InputBecomeShortcircuit( inputdata_t &inputdata )
{
	BecomeShortcircuit();
}

void CPropMonsterBox::BecomeShortcircuit()
{
	IPhysicsObject *pPhysObject = VPhysicsGetObject();
	if( !pPhysObject )
		return;

	if( !m_bIsABox )
	{
		Vector vecVelocity, vecAngVelocity;
		pPhysObject->GetVelocity( &vecVelocity, &vecAngVelocity );
		
		SetModel( BOX_MONSTER_RETRACTED_MODEL_NAME );

		VPhysicsDestroyObject();
		CreateVPhysics();

		pPhysObject = VPhysicsGetObject();
		if( pPhysObject )
		{
			pPhysObject->SetVelocity( &vecVelocity, &vecAngVelocity );
		}
	}

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	if ( pPlayer )
	{
		pPlayer->ForceDropOfCarriedPhysObjects( this );
	}

	ResetSequence(LookupSequence("shortcircuit"));

	EmitSound( BOX_MONSTER_SHORT_CIRCUIT_SOUND );

	m_bIsABox = true;
	m_bIsShortcircuit = true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::OnFizzled( void )
{
	m_OnFizzled.FireOutput( this, this );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::InputDissolve( inputdata_t &in ) 
{ 
	CTriggerPortalCleanser::FizzleBaseAnimating( NULL, this );
}


void CPropMonsterBox::InputSilentDissolve( inputdata_t &in )
{
	if( m_bAllowSilentDissolve )
	{
		OnFizzled();
		UTIL_Remove( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::AnimateThink()
{
	StudioFrameAdvance();
	DispatchAnimEvents( this );
//	m_BoneFollowerManager.UpdateBoneFollowers( this );

	SetContextThink( &CPropMonsterBox::AnimateThink, gpGlobals->curtime + 0.1f, s_pAnimateThinkContext );

	if( m_bIsShortcircuit )
	{
		if ( IsSequenceFinished() )
		{
			ResetSequence(LookupSequence("shortcircuit"));
		}
		return;
	}
	
	Vector vecVelocity = vec3_origin;
	IPhysicsObject *pPhysObject = VPhysicsGetObject();
	if( pPhysObject )
	{
		pPhysObject->GetVelocity( &vecVelocity, NULL );
	} 

	bool bOverSpeedThreshhold = vecVelocity.LengthSqr() > m_flBoxSwitchSpeed*m_flBoxSwitchSpeed;

	if( bOverSpeedThreshhold && !m_bHeld && !m_bIsFlying )
	{
		m_bIsFlying = true;
		STEAMWORKS_SELFCHECK();
		BecomeBox( false );
	}
	else if( !bOverSpeedThreshhold && !m_bHeld && m_bIsFlying && !m_bForcedAsBox )
	{
		trace_t tr;
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin(), CollisionProp()->OBBMins(), CollisionProp()->OBBMaxs(), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
		if( (!tr.startsolid && !tr.allsolid ) )
		{
			m_bIsFlying = false;
			BecomeMonster( false );
		}
		else
		{
			Vector vecUp;
			GetVectors( NULL, NULL, &vecUp );

			AngularImpulse angImpulse = RandomAngularImpulse( -0.5f, 0.5f );
			Vector vecVelocity = vecUp + Vector( RandomFloat(-0.2f, 0.2f), RandomFloat(-0.2f, 0.2f), RandomFloat(1.7f, 2.0f) );

			vecVelocity = vecVelocity*sv_monster_turret_velocity.GetFloat();

			SetGroundEntity( NULL );

			pPhysObject->Wake();
			pPhysObject->SetVelocityInstantaneous( &vec3_origin, &angImpulse );
			pPhysObject->ApplyForceCenter( vecVelocity );

			ApplyAbsVelocityImpulse( vecVelocity );
		}
	}

	if ( IsSequenceFinished() )
	{
		if( m_bHeld || m_bForcedAsBox )
		{
			ResetSequence(LookupSequence("hermit_idle"));
		}
		else
		{
			Vector vecUp;
			GetVectors( NULL, NULL, &vecUp );
			if( vecUp.z < 0.6f )
			{
				ResetSequence(LookupSequence("fallover_idle"));
			}
			else
			{
				trace_t tr;
				UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - 32.f*vecUp, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
				if( tr.fraction == 1.0 )
				{
					ResetSequence(LookupSequence("intheair"));
				}
				else
				{
					switch( RandomInt( 0, 2 ) )
					{
					case 0:
						ResetSequence(LookupSequence("straight01"));
						m_flPushStrength = 1.0f;
						break;
					case 1:
						ResetSequence(LookupSequence("straight02"));
						m_flPushStrength = 0.7f;
						break;
					case 2:
						ResetSequence(LookupSequence("straight03"));
						m_flPushStrength = 1.1f;
						break;
					}
				}
			}
		}
	}
}

void CPropMonsterBox::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = ToBasePlayer( pActivator );
	if ( pPlayer )
	{
		pPlayer->PickupObject( this );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Set the monster to being held so it knows to play different anims
// Input  : pPhysGunUser - player picking up object
//			reason - type of pickup
//-----------------------------------------------------------------------------
void CPropMonsterBox::OnPhysGunPickup( CBasePlayer* pPhysGunUser, PhysGunPickup_t reason )
{
	if( !m_bHeld )
	{
		m_bHeld = true;
		
		if( !m_bIsShortcircuit )
			ResetSequence(LookupSequence("hermit_in"));

		BaseClass::OnPhysGunPickup ( pPhysGunUser, reason );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CPropMonsterBox::OnPhysGunDrop( CBasePlayer* pPhysGunUser, PhysGunDrop_t reason )
{
	m_bHeld = false;

	BaseClass::OnPhysGunDrop( pPhysGunUser, reason );

	if( m_bIsShortcircuit )
		return;

	// If we have a deferred transform, execute it
	if ( m_nDeferredTransform != DEFERRED_TRANSFORM_NONE )
	{
		switch( m_nDeferredTransform )
		{
		case DEFERRED_TRANSFORM_MONSTER:
			BecomeMonster( true );
			break;
		
		case DEFERRED_TRANSFORM_BOX:
			BecomeBox( true );
			break;
		};
		
		// Done
		m_nDeferredTransform = DEFERRED_TRANSFORM_NONE;
	}

	if( !m_bForcedAsBox )
	{
		ResetSequence(LookupSequence("hermit_out"));
	}
}