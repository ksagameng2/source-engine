#include "cbase.h"
#include "props.h"
#include "asw_firewall_piece.h"
#include "asw_marine.h"
#include "asw_alien.h"
#include "asw_fire.h"
#include "ndebugoverlay.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_firewall_piece, CASW_Firewall_Piece );
PRECACHE_REGISTER( asw_firewall_piece );
//---------------------------------------------------------
// 
//---------------------------------------------------------
IMPLEMENT_SERVERCLASS_ST(CASW_Firewall_Piece, DT_ASW_Firewall_Piece)

END_SEND_TABLE()


//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Firewall_Piece )
	DEFINE_THINKFUNC( FireThink ),
	DEFINE_ENTITYFUNC( FireTouch ),
	DEFINE_FIELD( m_iLeftFire, FIELD_INTEGER ),
	DEFINE_FIELD( m_iRightFire, FIELD_INTEGER ),
	DEFINE_FIELD( m_fSpawnTime, FIELD_TIME ),
	DEFINE_FIELD( m_fFireDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flSpreadInterval, FIELD_FLOAT ),
END_DATADESC()

ConVar asw_debug_fire_walls( "asw_debug_fire_walls", "0", FCVAR_CHEAT, "Show debug lines for firewalls" );


CASW_Firewall_Piece::CASW_Firewall_Piece()
{
	m_iLeftFire = 0;
	m_iRightFire = 0;
	m_fFireDuration = 30.0f;
	m_flSpreadInterval = 0.2f;
}


CASW_Firewall_Piece::~CASW_Firewall_Piece()
{

}

#define ASW_FIREWALL_SPACING 38.0f

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Firewall_Piece::Spawn( void )
{
	Precache();
	
	SetSolid( SOLID_BBOX );
	SetCollisionBounds( Vector(-26,-26,0), Vector(26,26,60));
	//SetCollisionGroup( COLLISION_GROUP_WEAPON );
	SetCollisionGroup( ASW_COLLISION_GROUP_PASSABLE );
	CollisionProp()->UseTriggerBounds( true, 24 );
	
	
	//SetCollisionGroup( ASW_COLLISION_GROUP_PASSABLE );
	AddSolidFlags( FSOLID_TRIGGER);	  // FSOLID_NOT_SOLID || 
	//SetMoveType( MOVETYPE_FLYGRAVITY );
	
	//BaseClass::Spawn();

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );	
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	AddEffects( EF_NODRAW );
	
	SetThink( &CASW_Firewall_Piece::FireThink );
	SetNextThink( gpGlobals->curtime + m_flSpreadInterval );
	m_fSpawnTime = gpGlobals->curtime;
	SetTouch( &CASW_Firewall_Piece::FireTouch );

	// spawn our env fire
	//CFire *pFire = (CFire *)CreateEntityByName( "env_fire" );	
	//pFire->SetAbsAngles( GetAbsAngles() );
	//UTIL_SetOrigin( pFire, GetAbsOrigin() );
	//pFire->Spawn();		
	//pFire->SetAbsVelocity( vec3_origin );

	trace_t tr;
	Vector vecStart = GetAbsOrigin() + Vector( 0, 0, 75 );
	Vector vecEnd = GetAbsOrigin() - Vector( 0, 0, 100 );
	UTIL_TraceLine( vecStart, vecEnd, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr);
	if ( asw_debug_fire_walls.GetBool() )
	{
		Msg( "CASW_Firewall_Piece::Spawn spawning fire\n");
		NDebugOverlay::Line( vecStart, GetAbsOrigin(), 0, 0, 128, true, 10.0f );
		NDebugOverlay::Line( GetAbsOrigin(), tr.endpos, 0, 0, 255, true, 10.0f );
	}

	SetAbsOrigin( tr.endpos );

#ifdef INFESTED_FIRE		// ASWTODO - whatever new fire system we use, has to support flagging fires from mines, for stat collection?
	FireSystem_StartFire(tr.endpos, 64, 4, m_fFireDuration, SF_FIRE_START_ON | SF_FIRE_SMOKELESS | SF_FIRE_MINE_FIRE, GetOwnerEntity(), FIRE_NATURAL);
#else
	FireSystem_StartFire(tr.endpos, 64, 4, m_fFireDuration, SF_FIRE_START_ON | SF_FIRE_SMOKELESS, GetOwnerEntity(), FIRE_NATURAL);
#endif
}

void CASW_Firewall_Piece::Precache()
{
	BaseClass::Precache();
}


int CASW_Firewall_Piece::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	//return FL_EDICT_ALWAYS;
	return FL_EDICT_DONTSEND;
}

int CASW_Firewall_Piece::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

void CASW_Firewall_Piece::FireThink( void )
{
	// check for spawning out fire to either side
	if ( m_iLeftFire > 0 || m_iRightFire> 0 )
	{
		if ( gpGlobals->curtime - m_fSpawnTime >= m_flSpreadInterval )
		{
			if ( m_iLeftFire > 0 )
			{
				// spawn another firewall piece to the left
				CASW_Firewall_Piece* pFirewall = CreateAnotherPiece(false);
				if (pFirewall)
				{
					pFirewall->SetSideFire(m_iLeftFire-1, 0);
				}
				m_iLeftFire = 0;
			}
			if ( m_iRightFire > 0 )
			{
				// spawn another firewall piece to the right
				CASW_Firewall_Piece* pFirewall = CreateAnotherPiece(true);
				if (pFirewall)
				{
					pFirewall->SetSideFire(0, m_iRightFire-1);
				}
				m_iRightFire = 0;
			}
		}
		SetNextThink( gpGlobals->curtime + 0.001f );
	}
	else
	{
		// if we're done spawning all our children, remove ourself
		SetThink( &CASW_Firewall_Piece::SUB_Remove );
		SetNextThink( gpGlobals->curtime );
	}
}

CASW_Firewall_Piece* CASW_Firewall_Piece::CreateAnotherPiece(bool bRight)
{
	Vector offset;
	QAngle ang = GetAbsAngles();
	if (bRight)
		ang.y+=90;
	else
		ang.y-=90;
	AngleVectors(ang, &offset);
	offset *= ASW_FIREWALL_SPACING;
	float flHeight = 50.0f;
	Vector start = GetAbsOrigin() + Vector( 0, 0, flHeight );
	Vector dest = start + offset;
	//todo: trace from abs to dest
	trace_t tr;
	UTIL_TraceLine(start, dest, MASK_SOLID_BRUSHONLY, this, ASW_COLLISION_GROUP_IGNORE_NPCS, &tr);
	if (tr.fraction < 1.0f)
	{
		if ( asw_debug_fire_walls.GetBool() )
		{
			NDebugOverlay::Line( start, dest, 255, 0, 0, true, 10.0f );
		}
		flHeight = 100.0f;
		start = GetAbsOrigin() + Vector( 0, 0, flHeight );
		dest = start + offset;
		UTIL_TraceLine(start, dest, MASK_SOLID_BRUSHONLY, this, ASW_COLLISION_GROUP_IGNORE_NPCS, &tr);
		if (tr.fraction < 1.0f)
		{
			if ( asw_debug_fire_walls.GetBool() )
			{
				NDebugOverlay::Line( start, dest, 255, 0, 0, true, 10.0f );
			}
			Msg( "Failed to spawn fireline as trace was blocked" );
			return NULL;
		}
	}

	dest -= Vector( 0, 0, flHeight );

	// trace down to the ground
	//UTIL_TraceLine( dest, dest - Vector( 0, 0, flHeight ), MASK_SHOT, this, COLLISION_GROUP, &tr);
	//dest = tr.endpos;
	
	CASW_Firewall_Piece* pFirewall = (CASW_Firewall_Piece *)CreateEntityByName( "asw_firewall_piece" );	
	if (pFirewall)
	{
		pFirewall->SetAbsAngles( GetAbsAngles() );
		pFirewall->SetOwnerEntity(GetOwnerEntity());
		if ( asw_debug_fire_walls.GetBool() )
		{
			NDebugOverlay::Line( GetAbsOrigin(), dest, 128, 128, 128, true, 10.0f );
		}
		pFirewall->SetAbsOrigin( dest );
		pFirewall->SetDuration( m_fFireDuration );
		pFirewall->SetSpreadInterval( m_flSpreadInterval );
		pFirewall->Spawn();		
		pFirewall->SetAbsVelocity( vec3_origin );
	}
	else
	{
		//Msg("Failed to create firewall piece!");
	}

	return pFirewall;
}

// redundant now, just let the env_fires set people alight
void CASW_Firewall_Piece::FireTouch(CBaseEntity* pOther)
{
	/*
	//Msg("fire touched by %s\n", pOther->GetClassname());
	//todo: set other on fire
	CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(pOther);
	if (pMarine)
	{
		pMarine->Ignite(30.0f);
		//Msg("OUCH OUCH BURNING MARINE\n");
	}
	CASW_Alien* pAlien = dynamic_cast<CASW_Alien*>(pOther);
	if (pAlien)
	{
		pAlien->Ignite(30.0f);
	}
	*/
}