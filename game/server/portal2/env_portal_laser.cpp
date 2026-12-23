//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: A special kind of beam effect that traces from its start position to
//			its end position and stops if it hits anything.
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "env_portal_laser.h"
#include "decals.h"
#include "portal_base2d_shared.h"
#include "soundenvelope.h"			// for looping sound effects
#include "ai_utils.h"
#include "ai_network.h"
#include "ieffects.h"
#include "utlsortvector.h"
#include "physicsshadowclone.h"
#include "info_placement_helper.h"
#include "point_laser_target.h"
#include "portal_player.h"
#include "prop_weightedcube.h"
#include "npc_portal_turret_floor.h"
#include "portal2/portal_grabcontroller_shared.h"
#include "collisionutils.h"


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define MAX_PORTAL_LASER 30


ConVar sv_player_collide_with_laser( "sv_player_collide_with_laser", "1", FCVAR_CHEAT );

// FIX THIS! new laser work (remove these convar and old code when we are done)
ConVar new_portal_laser("new_portal_laser", "1", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar portal_laser_normal_update( "portal_laser_normal_update","0.05f", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar portal_laser_high_precision_update("portal_laser_high_precision_update", "0.03f", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar sv_debug_laser("sv_debug_laser", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar sv_laser_cube_autoaim("sv_laser_cube_autoaim", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
ConVar sv_laser_tight_box("sv_laser_tight_box", "1.25f", FCVAR_DEVELOPMENTONLY );
// FIXME: Bring back for DLC2
//ConVar sv_schrodinger_laser_world_aligned("sv_schrodinger_world_aligned", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY );
extern ConVar hitbox_damage_enabled;


IMPLEMENT_AUTO_LIST( IPortalLaserAutoList );


IMPLEMENT_SERVERCLASS_ST( CPortalLaser, DT_PortalLaser )
	SendPropEHandle( SENDINFO( m_hReflector ) ),
	SendPropVector( SENDINFO( m_vStartPoint ), SPROP_COORD ),
	SendPropVector( SENDINFO( m_vEndPoint ), SPROP_COORD ),
	SendPropBool( SENDINFO( m_bLaserOn ) ),
	SendPropBool( SENDINFO( m_bIsLethal ) ),
	SendPropBool( SENDINFO( m_bIsAutoAiming ) ),
	SendPropBool( SENDINFO( m_bShouldSpark ) ),
	SendPropBool( SENDINFO( m_bUseParentDir ) ),
	SendPropQAngles( SENDINFO( m_angParentAngles ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_portal_laser, CPortalLaser );

BEGIN_DATADESC( CPortalLaser )

	// Function Pointers
	DEFINE_THINKFUNC( StrikeThink ),

		// m_vecNearestSoundSource
		// m_pAmbientSound
	DEFINE_FIELD( m_vStartPoint, FIELD_VECTOR ),
	DEFINE_FIELD( m_vEndPoint, FIELD_VECTOR ),
	DEFINE_FIELD( m_bShouldSpark, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bUseParentDir, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_angParentAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_angPortalExitAngles, FIELD_VECTOR ),

	DEFINE_FIELD( m_bLaserOn,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsAutoAiming,		FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_bFromReflectedCube,	FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hReflector,			FIELD_EHANDLE ),
	DEFINE_FIELD( m_pParentLaser,		FIELD_CLASSPTR ),
	DEFINE_FIELD( m_pChildLaser,		FIELD_CLASSPTR ),
	DEFINE_AUTO_ARRAY( m_pSoundProxy,	FIELD_CLASSPTR ),
	DEFINE_FIELD( m_pPlacementHelper,	FIELD_CLASSPTR ),
	DEFINE_FIELD( m_iLaserAttachment,	FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_ModelName,		FIELD_MODELNAME, "model" ),
	DEFINE_KEYFIELD( m_bStartOff,		FIELD_BOOLEAN,	"StartState" ),
	DEFINE_KEYFIELD( m_bIsLethal,		FIELD_BOOLEAN,	"LethalDamage" ),
	DEFINE_KEYFIELD( m_bAutoAimEnabled,	FIELD_BOOLEAN, "AutoAimEnabled" ),
	DEFINE_KEYFIELD( m_bNoPlacementHelper, FIELD_BOOLEAN, "NoPlacementHelper" ),

	// Input functions
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),

END_DATADESC()


const char LASER_LOOPING_SOUND[] = "Laser.BeamLoop";
const char LETHAL_LASER_LOOPING_SOUND[] = "LaserGreen.BeamLoop";
const char LASER_FLESH_BURN_SOUND[] = "Flesh.LaserBurn";
const char PLAYER_LASER_BURN_PAIN_SOUND[] = "Player.PainSmall";
const char LASER_GLOW_EFFECT[] = "laser_start_glow";
const char REFLECTOR_GLOW_EFFECT[] = "reflector_start_glow";

const float LASER_DAMAGE_AMOUNT_LETHAL = 100000.0f;

#define PORTAL_LASER_DEFAULT_MODEL_NAME "models/props/laser_emitter.mdl"


CPortalLaser::CPortalLaser()
			: m_bFromReflectedCube( false ),
			  m_pParentLaser( NULL ),
			  m_pChildLaser( NULL ),
			  m_hReflector( NULL ),
			  m_bLaserOn( false ),
			  m_bIsAutoAiming( false ),
			  m_bIsLethal( false ),
			  m_bShouldSpark( false ),
			  m_bAutoAimEnabled( true ),
			  m_bNoPlacementHelper( false )
{
	m_vStartPoint = vec3_origin;
	m_vEndPoint = vec3_origin;
}

CPortalLaser::~CPortalLaser()
{
}



//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	m_bGlowInitialized = false;

	if ( !m_bFromReflectedCube )
	{
		if( (m_ModelName.ToCStr() != NULL) && (m_ModelName.ToCStr()[0] != '\0') )
		{
			SetModel( STRING( m_ModelName ) );
		}
		else
		{
			SetModel( PORTAL_LASER_DEFAULT_MODEL_NAME );
		}
		SetSolid( SOLID_VPHYSICS );

		m_iLaserAttachment = LookupAttachment( "laser_attachment" );

		if( !m_iLaserAttachment )
		{
			Warning("env_portal_laser '%s' : model named '%s' does not have attachment 'laser_attachment'\n", STRING( this->GetEntityName() ), STRING( m_ModelName ) );
		}

		CreateVPhysics();
	}
	
	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		m_pAmbientSound[ i ] = NULL;
	}

	CreateHelperEntities();

	// Start up if laser is supposed to be on by default
	if ( !m_bStartOff )
	{
		TurnOn();
	}

	SetFadeDistance( -1.0f, 0.0f );
	SetGlobalFadeScale( 0.0f );
}


int CPortalLaser::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS ); 
//	return SetTransmitState( m_bFromReflectedCube ? FL_EDICT_ALWAYS : FL_EDICT_PVSCHECK );
}


Vector CPortalLaser::ClosestPointOnLineSegment( const Vector &vPos )
{
	Vector vecNearestPoint;
	CalcClosestPointOnLineSegment( vPos, m_vStartPoint, m_vEndPoint, vecNearestPoint );

	return vecNearestPoint;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::CreateHelperEntities( void )
{
	// Create a placement helper we'll move around with us
	if ( !m_bNoPlacementHelper && m_pPlacementHelper == NULL )
	{
		m_pPlacementHelper = (CInfoPlacementHelper *) CreateEntityByName( "info_placement_helper" );
		m_pPlacementHelper->SetAbsOrigin( GetAbsOrigin() );
		m_pPlacementHelper->SetAbsAngles( GetAbsAngles() );
		m_pPlacementHelper->KeyValue( "radius", "16" );
		m_pPlacementHelper->KeyValue( "hide_until_placed", "0" );
		DispatchSpawn( m_pPlacementHelper );
	}

	CreateSoundProxies();
}

void CPortalLaser::CreateSoundProxies( void )
{
	// Create a sound proxy entity we'll tag our ambient sound to
	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );

		if ( !pPlayer )
		{
			continue;
		}

		if ( !pPlayer->IsConnected() )
		{
			continue;
		}

		// HACK: Don't create proxies for split screen players. This is technically
		// incorrect, but until now, sounds with only split screen players as recipients
		// were never playing, i.e. this will sound the same as before I fixed that issue.
		// Nobody has noticed this sound playing from the wrong origin in split screen yet,
		// so the perf concerns of doubling the number of laser sounds outweigh any concerns
		// about correctness, at this point. A better fix would be to use a multi-origin
		// sound and override the client laser's sound spatialization to find the nearest
		// point on the laser to the listener, instead.
		// -Ted R (1/27/2011)
		if( pPlayer->IsSplitScreenPlayer() )
		{
			continue;
		}

		if ( m_pSoundProxy[ i ] == NULL )
		{
			m_pSoundProxy[ i ] = CreateEntityByName( "info_target" );
			m_pSoundProxy[ i ]->SetAbsOrigin( GetAbsOrigin() );
			m_pSoundProxy[ i ]->AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
		}

		// Create a looping sound we'll track
		if ( m_pAmbientSound[ i ] == NULL )
		{
			CSingleUserRecipientFilter filter( pPlayer );
			if( !m_bIsLethal )
			{
				m_pAmbientSound[ i ] = controller.SoundCreate( filter, m_pSoundProxy[ i ]->entindex(), LASER_LOOPING_SOUND );
			}
			else
			{
				m_pAmbientSound[ i ] = controller.SoundCreate( filter, m_pSoundProxy[ i ]->entindex(), LETHAL_LASER_LOOPING_SOUND );
			}

			controller.Play( m_pAmbientSound[ i ], 1.0, 100 );
		}	
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::Activate( void )
{
	// Make sure this is setup from the get-go
	CreateHelperEntities();

	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::UpdateOnRemove( void )
{
	if ( m_pPlacementHelper != NULL )
	{
		UTIL_Remove( m_pPlacementHelper );
	}

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		if( m_pSoundProxy[i] )
		{
			UTIL_Remove( m_pSoundProxy[i] );
		}
	}

	// turn off the laser so the sprites and beam disappear
	TurnOff();

	BaseClass::UpdateOnRemove();
}
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::Precache( void )
{
	// Grab the sound name
	if( !m_bIsLethal )
	{
		PrecacheScriptSound( LASER_LOOPING_SOUND );
	}
	else
	{
		PrecacheScriptSound( LETHAL_LASER_LOOPING_SOUND );
	}
	
	PrecacheScriptSound( LASER_FLESH_BURN_SOUND );
	PrecacheScriptSound( PLAYER_LASER_BURN_PAIN_SOUND );
	PrecacheParticleSystem( LASER_GLOW_EFFECT );
	PrecacheParticleSystem( REFLECTOR_GLOW_EFFECT );
	// Precache the laser model
	if ( !m_bFromReflectedCube )
	{
		if( (m_ModelName.ToCStr() != NULL) && (m_ModelName.ToCStr()[0] != '\0') )
		{
			PrecacheModel( STRING( m_ModelName ) );
		}
		else
		{
			//no model name set
			PrecacheModel( PORTAL_LASER_DEFAULT_MODEL_NAME );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: This function is called by physics save restore because scaled objects
//			handle the creation of their own physics.
//-----------------------------------------------------------------------------
bool CPortalLaser::CreateVPhysics( void )
{
	// create vphysics
	VPhysicsInitStatic();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Returns whether the laser is currently active.
//-----------------------------------------------------------------------------
bool CPortalLaser::IsOn( void )
{
	return ( m_pfnThink != NULL );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::InputTurnOn( inputdata_t &inputdata )
{
	if ( IsOn() == false )
	{
		TurnOn();
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::InputTurnOff( inputdata_t &inputdata )
{
	if ( IsOn() )
	{
		TurnOff();
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::InputToggle( inputdata_t &inputdata )
{
	if ( IsOn() )
	{
		TurnOff();
	}
	else
	{
		TurnOn();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::TurnOff( void )
{
	m_bLaserOn = false;

	RemoveChildLaser();

	// Turn off the laser glow sprite
	TurnOffGlow();

	// Stop the laser sounds
	TurnOffLaserSound();

	SetNextThink( TICK_NEVER_THINK );
	SetThink( NULL );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::TurnOn( void )
{
	m_bLaserOn = true;
	if( !IsOn() )
	{
		SetThink( &CPortalLaser::StrikeThink );
		float flNextUpdate = ( m_bFromReflectedCube ) ? portal_laser_normal_update.GetFloat() : portal_laser_high_precision_update.GetFloat();
		SetNextThink( gpGlobals->curtime + flNextUpdate );

	}
}


void CPortalLaser::BeamDamage( trace_t *ptr )
{
	CEG_GCV_PRE();
	static const float CEG_LASER_DAMAGE_AMOUNT = CEG_GET_CONSTANT_VALUE( LaserDamageAmount );
	CEG_GCV_POST();

	if ( ptr->fraction != 1.0 && ptr->m_pEnt != NULL )
	{
		CBaseEntity *pHit = ptr->m_pEnt;
		if ( pHit )
		{
			ClearMultiDamage();
			Vector dir = ptr->endpos - GetAbsOrigin();
			VectorNormalize( dir );
			int nDamageType = DMG_BURN;

			CTakeDamageInfo info( this, this, CEG_LASER_DAMAGE_AMOUNT * gpGlobals->frametime, nDamageType );
			CalculateMeleeDamageForce( &info, dir, ptr->endpos );
			pHit->DispatchTraceAttack( info, dir, ptr );
			ApplyMultiDamage();
			// Disabled - trying out particles instead
			//UTIL_DecalTrace( ptr, "RedGlowFade" );

			CBaseAnimating *pAnim = pHit->GetBaseAnimating();
			if ( pAnim && ( FClassnameIs( pAnim, "npc_portal_turret_floor" ) || 
							FClassnameIs( pAnim, "npc_hover_turret" ) ) )
			{
				// HACK: Die when taking hitbox damage.
				if( hitbox_damage_enabled.GetBool() )
				{
					CTakeDamageInfo	info;
					info.SetDamage( 1 );
					info.SetDamageType( DMG_CRUSH );
					CNPC_Portal_FloorTurret* pTurret = assert_cast<CNPC_Portal_FloorTurret*>(pAnim);
					pTurret->Event_Killed( info );
					pTurret->DisabledThink();
					pTurret->ThinkSet( static_cast <void (CBaseEntity::*)(void)>(0), 0, NULL );
				}
				// Burn!
				else
				{
					pAnim->Ignite( 30.0f );
				}
			}
			else if ( pHit->GetMoveType() == MOVETYPE_VPHYSICS )
			{
				CPhysicsProp *pProp = dynamic_cast<CPhysicsProp*>( pHit );
				if ( pProp )
				{
					pProp->Ignite( 30.0f, false );
				}
			}

			// turn on spark
			m_bShouldSpark = true;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::TurnOnGlow( void )
{
	if ( m_bGlowInitialized )
		return;

	m_bGlowInitialized = true;
	
	if ( !( /*FIXME: Bring back for DLC2 sv_schrodinger_laser_world_aligned.GetBool() &&*/ UTIL_IsSchrodinger( m_hReflector.Get() ) ) )
	{
		if ( m_bFromReflectedCube )
		{
			CBaseEntity *pReflector = m_hReflector.Get();
			DispatchParticleEffect( REFLECTOR_GLOW_EFFECT, PATTACH_ABSORIGIN_FOLLOW, pReflector, NULL, true, -1, 0, true );
		}
		else
		{
			DispatchParticleEffect( LASER_GLOW_EFFECT, PATTACH_POINT_FOLLOW, this, m_iLaserAttachment, true, -1, 0, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::TurnOffGlow( void )
{
	m_bGlowInitialized = false;
	if ( m_bFromReflectedCube )
	{
		CBaseEntity *pReflector = m_hReflector.Get();
		StopParticleEffects( pReflector );
	}
	else
	{
		StopParticleEffects( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::TurnOffLaserSound( void )
{
	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		if ( m_pAmbientSound[ i ] )
		{
			CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

			controller.SoundDestroy( m_pAmbientSound[ i ] );
			m_pAmbientSound[ i ] = NULL;

			BaseClass::StopLoopingSounds();
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::UpdateSoundPosition( const Vector &vecStart, const Vector &vecEnd )
{
	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );

		if ( !pPlayer )
		{
			m_vecNearestSoundSource[ i ] = GetAbsOrigin();
			continue;
		}

		if ( !pPlayer->IsConnected() )
		{
			m_vecNearestSoundSource[ i ] = GetAbsOrigin();
			continue;
		}

		Vector vecPlayer = pPlayer->EyePosition();
		Vector vecNearestPoint;
		CalcClosestPointOnLineSegment( vecPlayer, vecStart, vecEnd, vecNearestPoint );

		float flDistToPlayerSqr = ( vecPlayer - vecNearestPoint ).LengthSqr();
		float flNearestToPlayerSqr = ( vecPlayer - m_vecNearestSoundSource[ i ] ).LengthSqr();

		// Updated
		if ( flDistToPlayerSqr < flNearestToPlayerSqr || m_vecNearestSoundSource[ i ] == vec3_invalid )
		{
			m_vecNearestSoundSource[ i ] = vecNearestPoint;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::DamageEntity( CBaseEntity *pVictim, float flAmount )
{
	CTakeDamageInfo info( this, this, flAmount * gpGlobals->frametime, DMG_BURN );
	CalculateMeleeDamageForce( &info, Vector(1,0,0), pVictim->WorldSpaceCenter() );
	pVictim->TakeDamage( info );
}

typedef struct 
{
	CBaseEntity *pVictim;
	float		flFraction;
} LaserVictimInfo_t;

class CLaserVictimLess
{
public:
	bool Less( const LaserVictimInfo_t& lhs, const LaserVictimInfo_t& rhs, void *pContext )
	{
		return lhs.flFraction < rhs.flFraction;
	}
};
#define PLAYER_MIN_LASER_DIST_SQR (16.0f*16.0f)

//-----------------------------------------------------------------------------
// Purpose: 
// Return: Whether to terminate at this point
//-----------------------------------------------------------------------------
bool CPortalLaser::StrikeEntitiesAlongLaser( const Vector &vecStart, const Vector &vecEnd, Vector *pVecOut )
{	

	// Get the trace's direction
	Vector vecDirection = ( vecEnd - vecStart );

	// we try to strike along a longer beam based on the distance of this shot.
	float flLaserWidth = 16.0f;
	clamp( flLaserWidth += vecDirection.Length() / 256.f, 16.f, 128.f );

	VectorNormalize( vecDirection );

	Vector vecMins( -flLaserWidth, -flLaserWidth, -flLaserWidth );
	Vector vecMaxs( flLaserWidth,  flLaserWidth,  flLaserWidth );

	// Collect entities touching the laser
	CBaseEntity	*list[512];
	Ray_t ray;
	ray.Init( vecStart, vecEnd, vecMins, vecMaxs );
	int nCount = UTIL_EntitiesAlongRay( list, ARRAYSIZE(list), ray, FL_OBJECT|FL_CLIENT|FL_NPC );
	CBaseEntity *pEntity = NULL;

	CUtlSortVector<LaserVictimInfo_t, CLaserVictimLess> vsrtVictims;

	// Place all interesting entities into a list sorted by their position on the laser's line
	for ( int i = 0; i < nCount; i++ )
	{
		// Entity that we've hit
		pEntity = list[i];
		
		// Filter the entity;
		if ( FClassnameIs( pEntity, "point_laser_target" ) == false &&
			 FClassnameIs( pEntity, "npc_portal_turret_floor" ) == false && 
			 pEntity->IsPlayer() == false )
			continue;

		if ( pEntity->IsAlive() == false )
			continue;

		Vector vecNearest;
		float flFraction;
		CalcClosestPointOnLineSegment( pEntity->GetAbsOrigin(), vecStart, vecEnd, vecNearest, &flFraction );

		float flNearestDistSqr = ( vecNearest - pEntity->GetAbsOrigin() ).Length2DSqr();
		
		if( flNearestDistSqr > PLAYER_MIN_LASER_DIST_SQR && !m_bFromReflectedCube )
		{
			continue;
		}

		// Don't hit jumping players!
		if ( pEntity->IsPlayer() )
		{
			//Don't collide with laser if convar is off
			if( !sv_player_collide_with_laser.GetBool() )
			{
				continue;
			}

			bool bIsJumping = ( pEntity->GetGroundEntity() == NULL ); // FIXME: This needs to be more precise
			if ( bIsJumping )
			{
				// Don't hit a jumping player!
				float flZDist = pEntity->WorldSpaceCenter().z - vecNearest.z;
				if ( flZDist >= 0.0f )
					continue;
			}

			// are we standing / ducking under the laser ?
			CPortal_Player *pPlayer = ToPortalPlayer( pEntity );
			if( pPlayer->GetAbsOrigin().z + pPlayer->GetHullMaxs().z < vecNearest.z )
			{
				continue;
			}
			
			// Players have a large grace area for colliding with the laser
			if ( flNearestDistSqr > PLAYER_MIN_LASER_DIST_SQR )
				continue;
		}

		if( flFraction > 0.0f )
		{
			// Take this entity
			LaserVictimInfo_t victim = { pEntity, flFraction };
			vsrtVictims.InsertNoSort( victim );	// We don't care about the sort order until we're finished
		}
	}

	// Sort the finished list
	vsrtVictims.RedoSort( true );

	bool bBestIsTurret = false;

	// Now deal with each item in the sorted list, in order of how we hit them
	for ( int i = 0; i < vsrtVictims.Count(); i++ )
	{
		// Get the first victim in order
		pEntity = vsrtVictims[i].pVictim;

		if ( FClassnameIs( pEntity, "point_laser_target" ) && !bBestIsTurret )
		{
			DamageEntity( pEntity, 1.0f );
			CPortalLaserTarget *pLaserTarget = dynamic_cast<CPortalLaserTarget *>(pEntity);
			if ( pLaserTarget && pLaserTarget->IsTerminalPoint() )
			{
				if ( pVecOut )
				{
					*pVecOut = pLaserTarget->WorldSpaceCenter();
				}

				// This is the end of the laser's path.
				return true;
			}
		}
		else if ( FClassnameIs( pEntity, "npc_portal_turret_floor" ) )
		{
			bBestIsTurret = true;
		}
		else if ( pEntity->IsPlayer() && pEntity->GetMoveType() != MOVETYPE_NOCLIP )
		{
			// Use the player's velocity as their entrance vector
			Vector vecPlayerVelocity = pEntity->GetAbsVelocity();
			VectorNormalize( vecPlayerVelocity );

			// Find the nearest point to the laser from the player
			Vector vecNearestPoint;
			CalcClosestPointOnLineSegment( pEntity->GetAbsOrigin(), vecStart, vecEnd, vecNearestPoint );

			// Level the player with the laser to make the reflection flat in the z dimension
			Vector vecPlayerPos = pEntity->GetAbsOrigin();
			vecPlayerPos[2] = vecNearestPoint[2];

			// The line from the laser to the player will describe the bounce vector
			Vector vecLineToLaser = ( vecPlayerPos - vecNearestPoint );
			VectorNormalize( vecLineToLaser );
			vecLineToLaser[2] = 0.0f;

			Vector vecBounce;

			// If the player is standing still (used a portal to hit themselves), help them by bumping
			// them away from the center of the laser
			if ( vecPlayerVelocity.LengthSqr() < (FLT_EPSILON*FLT_EPSILON) )
			{
				vecBounce = CrossProduct( vecDirection, Vector(0,0,1) );
			}
			else
			{
				// Find our angle to the laser
				float flDot = DotProduct( vecPlayerVelocity, vecLineToLaser );

				// "Bounce" the velocity of the player off the laser
				vecBounce = -2.0f * vecLineToLaser * flDot + vecPlayerVelocity;
				VectorNormalize( vecBounce );
				vecBounce[2] = 0.0f; // In 2-D

				// Sometimes the player can re-touch the laser one frame after being repelled.  In that case, they've
				// got a velocity that will already take them away from the laser, so don't apply another force
				if ( DotProduct( vecBounce, vecLineToLaser ) < 0.0f )
					continue;
			}

			// Send a player recoiling
			Vector vecPushVelocity = vecBounce * 100.0f;

			// Send us flying
			if ( pEntity->GetFlags() & FL_ONGROUND )
			{
				pEntity->SetGroundEntity( NULL );
				pEntity->SetGroundChangeTime( gpGlobals->curtime + 0.5f );
				vecPushVelocity *= 2.0f;
			}

			pEntity->SetAbsVelocity( vecPushVelocity );

			// Hurt the player as well
			DamageEntity( pEntity, m_bIsLethal ? 100000.f : 150.0f );

			// Start burn sound
			pEntity->EmitSound( LASER_FLESH_BURN_SOUND );
			pEntity->EmitSound( PLAYER_LASER_BURN_PAIN_SOUND );
		}
	}

	if ( pVecOut )
	{
		*pVecOut = vecEnd;
	}

	return false;
}


void CPortalLaser::DamageEntitiesAlongLaser( const PortalLaserInfoList_t& infoList, bool bAutoAim /*= false*/ )
{
	bool bBlockTarget = false;

	for ( int i=0; i<infoList.Count(); ++i )
	{
		const CUtlVector<CBaseEntity*>& victimList = infoList[i].sortedEntList;
		const Vector& vecStart = infoList[i].vecStart;
		const Vector& vecEnd = infoList[i].vecEnd;
		const Vector vecDirection = ( vecEnd - vecStart ).Normalized();

		// Now deal with each item in the sorted list, in order of how we hit them
		for ( int j = 0; j < victimList.Count(); j++ )
		{
			// Get the first victim in order
			CBaseEntity *pEntity = victimList[j];

			if ( sv_debug_laser.GetBool() )
			{
				ICollideable *pCollision = pEntity->GetCollideable();
				if ( pCollision )
				{
					NDebugOverlay::BoxAngles( pCollision->GetCollisionOrigin(), pCollision->OBBMins(), pCollision->OBBMaxs(), pCollision->GetCollisionAngles(), 255, 255, 0, 0, 0.1f );
				}
			}

			if ( FClassnameIs( pEntity, "point_laser_target" ) && !bBlockTarget )
			{
				CPortalLaserTarget *pTarget = assert_cast< CPortalLaserTarget* >( pEntity );
				if ( pTarget && pTarget->IsTerminalPoint() )
				{
					if ( !m_bAutoAimEnabled )
					{
						DamageEntity( pEntity, 1.0f );
					}
					else if ( bAutoAim || m_bFromReflectedCube )
					{
						DamageEntity( pEntity, 1.0f );
					}
				}
				else
				{
					DamageEntity( pEntity, 1.0f );
				}
			}
			else if ( FClassnameIs( pEntity, "npc_portal_turret_floor" ) )
			{
				bBlockTarget = true;
			}
			else if ( pEntity->IsPlayer() && pEntity->GetMoveType() != MOVETYPE_NOCLIP )
			{
				// if the player is in the air and the laser is somewhat horizontal, don't hurt the player
				if ( pEntity->GetGroundEntity() == NULL && fabs( vecDirection.z ) < 0.2f )
					continue;

				// Use the player's velocity as their entrance vector
				Vector vecPlayerVelocity = pEntity->GetAbsVelocity();
				VectorNormalize( vecPlayerVelocity );

				// Find the nearest point to the laser from the player
				Vector vecNearestPoint;
				CalcClosestPointOnLineSegment( pEntity->GetAbsOrigin(), vecStart, vecEnd, vecNearestPoint );

				// Level the player with the laser to make the reflection flat in the z dimension
				Vector vecPlayerPos = pEntity->GetAbsOrigin();
				vecPlayerPos[2] = vecNearestPoint[2];

				// The line from the laser to the player will describe the bounce vector
				Vector vecLineToLaser = ( vecPlayerPos - vecNearestPoint );
				VectorNormalize( vecLineToLaser );
				vecLineToLaser[2] = 0.0f;

				Vector vecBounce;

				// If the player is standing still (used a portal to hit themselves), help them by bumping
				// them away from the center of the laser
				if ( vecPlayerVelocity.LengthSqr() < (FLT_EPSILON*FLT_EPSILON) )
				{
					vecBounce = CrossProduct( vecDirection, Vector(0,0,1) );
				}
				else
				{
					// Find our angle to the laser
					float flDot = DotProduct( vecPlayerVelocity, vecLineToLaser );

					// "Bounce" the velocity of the player off the laser
					vecBounce = -2.0f * vecLineToLaser * flDot + vecPlayerVelocity;
					VectorNormalize( vecBounce );
					vecBounce[2] = 0.0f; // In 2-D

					// Sometimes the player can re-touch the laser one frame after being repelled.  In that case, they've
					// got a velocity that will already take them away from the laser, so don't apply another force
					if ( DotProduct( vecBounce, vecLineToLaser ) < 0.0f )
						continue;
				}

				// Send a player recoiling
				Vector vecPushVelocity = vecBounce * 100.0f;

				// Send us flying
				if ( pEntity->GetFlags() & FL_ONGROUND )
				{
					pEntity->SetGroundEntity( NULL );
					pEntity->SetGroundChangeTime( gpGlobals->curtime + 0.5f );
					vecPushVelocity *= 2.0f;
				}

				pEntity->SetAbsVelocity( vecPushVelocity );

				// Hurt the player as well
				DamageEntity( pEntity, m_bIsLethal ? 100000.f : 150.0f );

				// Start burn sound
				pEntity->EmitSound( LASER_FLESH_BURN_SOUND );
				pEntity->EmitSound( PLAYER_LASER_BURN_PAIN_SOUND );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
// Return: Whether to terminate at this point
//-----------------------------------------------------------------------------
CBaseEntity* CPortalLaser::GetEntitiesAlongLaser( const Vector &vecStart, const Vector &vecEnd, Vector* pVecOut, PortalLaserInfoList_t& infoList, bool bIsFirstTrace )
{	
	// add laser info to the list
	infoList.AddToTail();
	PortalLaserInfo_t& info = infoList[ infoList.Count() - 1 ];
	info.vecStart = vecStart;
	info.vecEnd = vecEnd;

	// Get the trace's direction
	Vector vecDirection = ( vecEnd - vecStart );

	// we try to strike along a longer beam based on the distance of this shot.
	float flLaserWidth = 16.0f;

	// only bloat the box for the first trace, then use tighter box for 2nd trace to damage things with more accuracy
	if ( bIsFirstTrace )
	{
		clamp( flLaserWidth += vecDirection.Length() / 256.f, 16.f, 128.f );
	}
	else
	{
		flLaserWidth = sv_laser_tight_box.GetFloat();
	}

	Vector vecMins( -flLaserWidth, -flLaserWidth, -flLaserWidth );
	Vector vecMaxs( flLaserWidth,  flLaserWidth,  flLaserWidth );

	if ( sv_debug_laser.GetBool() )
	{
		QAngle angles;
		VectorAngles( vecDirection, angles );
		if ( bIsFirstTrace )
		{
			NDebugOverlay::SweptBox( vecStart, vecEnd, vecMins, vecMaxs, angles, 255, 0, 0, 0, 0.1f );
		}
		else
		{
			NDebugOverlay::SweptBox( vecStart, vecEnd, vecMins, vecMaxs, angles, 0, 255, 0, 0, 0.1f );
		}
	}


	// Collect entities touching the laser
	CBaseEntity	*list[512];
	Ray_t ray;
	ray.Init( vecStart, vecEnd, vecMins, vecMaxs );
	int nCount = UTIL_EntitiesAlongRay( list, ARRAYSIZE(list), ray, FL_OBJECT|FL_CLIENT|FL_NPC );
	CBaseEntity *pEntity = NULL;

	CUtlSortVector<LaserVictimInfo_t, CLaserVictimLess> vsrtVictims;

	// Place all interesting entities into a list sorted by their position on the laser's line
	for ( int i = 0; i < nCount; i++ )
	{
		// Entity that we've hit
		pEntity = list[i];
		
		// Filter the entity;
		if ( FClassnameIs( pEntity, "point_laser_target" ) == false &&
			 FClassnameIs( pEntity, "npc_portal_turret_floor" ) == false && 
			 pEntity->IsPlayer() == false )
			continue;

		if ( pEntity->IsAlive() == false )
			continue;

		Vector vecNearest;
		float flFraction;
		CalcClosestPointOnLineSegment( pEntity->WorldSpaceCenter(), vecStart, vecEnd, vecNearest, &flFraction );

		// Don't hit jumping players!
		if ( pEntity->IsPlayer() )
		{
			//Don't collide with laser if convar is off
			if( !sv_player_collide_with_laser.GetBool() )
			{
				continue;
			}
		}

		if( flFraction > 0.0f )
		{
			// Take this entity
			LaserVictimInfo_t victim = { pEntity, flFraction };
			vsrtVictims.InsertNoSort( victim );	// We don't care about the sort order until we're finished
		}
	}

	// Sort the finished list
	vsrtVictims.RedoSort( true );

	bool bBlockTarget = false;

	// Now deal with each item in the sorted list, in order of how we hit them
	for ( int i = 0; i < vsrtVictims.Count(); i++ )
	{
		// Get the first victim in order
		pEntity = vsrtVictims[i].pVictim;

		info.sortedEntList.AddToTail( pEntity );

		if ( FClassnameIs( pEntity, "point_laser_target" ) && !bBlockTarget )
		{
			CPortalLaserTarget *pLaserTarget = dynamic_cast<CPortalLaserTarget *>(pEntity);
			if ( pLaserTarget && pLaserTarget->IsTerminalPoint() )
			{
				if ( pVecOut )
				{
					*pVecOut = pLaserTarget->WorldSpaceCenter();
				}

				// This is the end of the laser's path.
				return pEntity;
			}
		}
		else if ( FClassnameIs( pEntity, "npc_portal_turret_floor" ) )
		{
			bBlockTarget = true;
		}
	}

	if ( pVecOut )
	{
		*pVecOut = vecEnd;
	}

	return NULL;
}


bool CPortalLaser::ShouldAutoAim( CBaseEntity* pEntity )
{
	if ( !m_bAutoAimEnabled )
		return false;

	if ( !pEntity )
		return false;

	if ( FClassnameIs( pEntity, "point_laser_target" ) )
	{
		CPortalLaserTarget *pLaserTarget = dynamic_cast<CPortalLaserTarget *>(pEntity);
		bool bShouldAutoAimTarget = pLaserTarget && pLaserTarget->IsTerminalPoint();
		if ( m_bFromReflectedCube )
		{
			return ( sv_laser_cube_autoaim.GetBool() || GameRules()->IsMultiplayer() ) && bShouldAutoAimTarget;
		}
		else
		{
			return bShouldAutoAimTarget;
		}
	}

	return false;
}


CBaseEntity* CPortalLaser::TraceLaser(  bool bIsFirstTrace, const Vector& vecStart, const Vector& vecDirection, float& flTotalBeamLength, trace_t& tr, PortalLaserInfoList_t& infoList, Vector* pVecAutoAimOffset )
{
	flTotalBeamLength = 0;

	Vector vStart = vecStart;
	Vector vDir = vecDirection;

	CTraceFilterSimpleClassnameList traceFilter( m_hReflector.Get(), COLLISION_GROUP_NONE );
	traceFilter.AddClassnameToIgnore( "projected_wall_entity" );
	traceFilter.AddClassnameToIgnore( "player" );
	traceFilter.AddClassnameToIgnore( "point_laser_target" );

	CUtlVector< CPortal_Base2D* > portalList;

	CBaseEntity* pHitEntity = NULL;
	bool bGoingThroughPortal = true;
	bool bHittingPaint = false;
	while ( bGoingThroughPortal || bHittingPaint )
	{
		UTIL_ClearTrace( tr );
		Ray_t ray;
		ray.Init( vStart, vStart + ( vDir * MAX_TRACE_LENGTH ) );

		UTIL_TraceRay( ray, (MASK_SHOT & ~(CONTENTS_WINDOW|CONTENTS_GRATE)), &traceFilter, &tr );

		UpdateSoundPosition( tr.startpos, tr.endpos );

		CPortal_Base2D *pFirstPortal = NULL;
		bGoingThroughPortal = UTIL_DidTraceTouchPortals( ray, tr, &pFirstPortal ) && pFirstPortal && pFirstPortal->IsActivedAndLinked();
		bHittingPaint = false;
		if ( bGoingThroughPortal )
		{
			Vector vStrike;
			pHitEntity = GetEntitiesAlongLaser( tr.startpos, tr.endpos, &vStrike, infoList, bIsFirstTrace );

			Vector vPointOnLine;
			CalcClosestPointOnLineSegment( vStrike, tr.startpos, tr.endpos, vPointOnLine );
			flTotalBeamLength += ( vPointOnLine - tr.startpos ).Length();

			if ( pHitEntity )
			{
				if ( pVecAutoAimOffset )
				{
					*pVecAutoAimOffset = pHitEntity->WorldSpaceCenter() - vPointOnLine;
				}

				break;
			}

			// Transform the ray into the new portal's space
			Ray_t rayTransformed;
			UTIL_Portal_RayTransform( pFirstPortal->MatrixThisToLinked(), ray, rayTransformed );
			vDir = rayTransformed.m_Delta;
			VectorNormalize( vDir );
			UTIL_Portal_PointTransform( pFirstPortal->MatrixThisToLinked(), tr.endpos, vStart );
		}
		else
		{
			Vector vStrike;
			pHitEntity = GetEntitiesAlongLaser( tr.startpos, tr.endpos, &vStrike, infoList, bIsFirstTrace );
			if ( pHitEntity )
			{
				Vector vPointOnLine;
				CalcClosestPointOnLineSegment( vStrike, tr.startpos, tr.endpos, vPointOnLine );

				flTotalBeamLength += ( vPointOnLine - tr.startpos ).Length();

				if ( pVecAutoAimOffset )
				{
					*pVecAutoAimOffset = pHitEntity->WorldSpaceCenter() - vPointOnLine;
				}

				break;
			}
			else
			{
				flTotalBeamLength += ( tr.endpos - tr.startpos ).Length();

				// check for reflect paint
				bHittingPaint = UTIL_Paint_Reflect( tr, vStart, vDir );
			}
		}

		// transform auto aim vector later
		if ( bGoingThroughPortal )
		{
			portalList.AddToHead( pFirstPortal->GetLinkedPortal() );
		}
	} // while should trace

	if ( pHitEntity == NULL && ShouldAutoAim( tr.m_pEnt ) )
	{
		pHitEntity = CPhysicsShadowClone::IsShadowClone( tr.m_pEnt ) ? ( CBaseEntity * )((CPhysicsShadowClone *)tr.m_pEnt)->GetClonedEntity() : tr.m_pEnt; 

		if ( pVecAutoAimOffset )
		{
			Vector vPointOnLine;
			CalcClosestPointOnLine( pHitEntity->WorldSpaceCenter(), tr.startpos, tr.endpos, vPointOnLine );

			// no need to recompute length to go to the center of the object
			*pVecAutoAimOffset = pHitEntity->WorldSpaceCenter() - vPointOnLine;
		}
	}

	// transform auto aim vector
	if ( ShouldAutoAim( pHitEntity ) && pVecAutoAimOffset )
	{
		Vector vAutoAimOffset = *pVecAutoAimOffset;
		for ( int i=0; i<portalList.Count(); ++i )
		{
			CPortal_Base2D *pPortal = portalList[i];
			UTIL_Portal_VectorTransform( pPortal->MatrixThisToLinked(), vAutoAimOffset, vAutoAimOffset );
		}

		*pVecAutoAimOffset = vAutoAimOffset;
	}

	m_angPortalExitAngles = GetAbsAngles();
	for ( int i= portalList.Count() - 1; i >= 0; --i )
	{
		CPortal_Base2D *pPortal = portalList[i];
		UTIL_Portal_AngleTransform( pPortal->GetLinkedPortal()->MatrixThisToLinked(), m_angPortalExitAngles, m_angPortalExitAngles );
	}

	return pHitEntity;
}


void CPortalLaser::RemoveChildLaser()
{
	if ( m_pChildLaser != NULL )
	{
		m_pChildLaser->m_pParentLaser = NULL;
		UTIL_Remove( m_pChildLaser );
		m_pChildLaser = NULL;
	}
}


void CPortalLaser::UpdateNextLaser( const Vector& vecStart, const Vector& vecDirection, CBaseEntity *pReflector )
{
	// cap number of laser that can be created
	if ( IPortalLaserAutoList::AutoList().Count() >= MAX_PORTAL_LASER )
	{
		AssertMsg( 0, "Creating too many lasers." );
		return;
	}

	if ( !m_pChildLaser )
	{
		m_pChildLaser = assert_cast< CPortalLaser* >( CreateEntityByName( "env_portal_laser" ) );

		CPropWeightedCube* pCube = assert_cast< CPropWeightedCube* >( pReflector );
		m_pChildLaser->m_hReflector = pCube;
		m_pChildLaser->m_bFromReflectedCube = true;
		pCube->SetLaser( m_pChildLaser );
		m_pChildLaser->TurnOnGlow();
		m_pChildLaser->m_pParentLaser = this;

		m_pChildLaser->m_bUseParentDir = /*FIXME: Bring this back for DLC2 sv_schrodinger_laser_world_aligned.GetBool() &&*/ UTIL_GetSchrodingerTwin( pReflector ) != NULL;
		m_pChildLaser->m_angParentAngles = m_angParentAngles;

		DispatchSpawn( m_pChildLaser );
	}
	else
	{
		// release the laser from the old cube
		CBaseEntity *pOldReflector = m_pChildLaser->m_hReflector.Get();
		CPropWeightedCube* pOldCube = assert_cast< CPropWeightedCube* >( pOldReflector );
		pOldCube->SetLaser( NULL );

		m_pChildLaser->TurnOffGlow();
		m_pChildLaser->m_hReflector = pReflector;
		m_pChildLaser->m_bFromReflectedCube = true;
		m_pChildLaser->TurnOnGlow();

		// set laser for new parent
		CPropWeightedCube* pNewCube = assert_cast< CPropWeightedCube* >( pReflector );
		pNewCube->SetLaser( m_pChildLaser );
	}

	m_pChildLaser->m_bAutoAimEnabled = m_bAutoAimEnabled;
	m_pChildLaser->FireLaser( vecStart, vecDirection, pReflector );
}


ConVar reflector_cube_disable_when_on_laser( "reflector_cube_disable_when_on_laser", "1", FCVAR_DEVELOPMENTONLY, "If the reflector cube should get disabled when left on the ground with a laser going through it." );
bool CPortalLaser::ReflectLaserFromEntity( CBaseEntity *pReflector )
{
	if ( pReflector == m_hReflector.Get() )
	{
		RemoveChildLaser();
		return true;
	}

	if ( pReflector && ( UTIL_IsReflectiveCube( pReflector ) || UTIL_IsSchrodinger( pReflector ) ) )
	{
		CPropWeightedCube *pCube = assert_cast< CPropWeightedCube* >( pReflector );
		if ( pCube->HasLaser() )
		{
			CPortalLaser* pCubeLaser = assert_cast< CPortalLaser* >( pCube->GetLaser() );
			if ( pCubeLaser != m_pChildLaser )
			{
				RemoveChildLaser();
			}

			if( !pCube->IsMovementDisabled() && reflector_cube_disable_when_on_laser.GetBool() && pCube->ShouldEnterDisabledState() )
			{
				pCube->EnterDisabledState();
			}
			return true;
		}

		// Absorb into the box and re-fire out the front!
		Vector vecForward;

		CPropWeightedCube *pTwin = UTIL_GetSchrodingerTwin( pReflector );
		if ( pTwin /*&& FIXME: Bring this back for DLC2 sv_schrodinger_laser_world_aligned.GetBool()*/ )
		{
			AngleVectors( m_angPortalExitAngles, &vecForward );
		}
		else
		{
			AngleVectors( pReflector->GetAbsAngles(), &vecForward );
		}

		Vector vecOffset = pReflector->WorldSpaceCenter() + ( vecForward * 22.0f );

		//Detect and handle the case where our attachment is behind a portal
		{
			CPortalSimulator *pSimulator = CPortalSimulator::GetSimulatorThatOwnsEntity( pReflector );
			if( pSimulator && pSimulator->EntityIsInPortalHole( pReflector ) )
			{
				if( (pSimulator->GetInternalData().Placement.PortalPlane.DistTo( vecOffset ) < 0.0f) && 
					(pSimulator->GetInternalData().Placement.PortalPlane.DistTo( pReflector->WorldSpaceCenter() ) > 0.0f) )
				{
					vecOffset = pSimulator->GetInternalData().Placement.matThisToLinked * vecOffset;
					vecForward = pSimulator->GetInternalData().Placement.matThisToLinked.ApplyRotation( vecForward );
				}
			}
		}

		// Prevent the box's forward to tilt down if z is lower than some threshold
		UTIL_Portal_Laser_Prevent_Tilting( vecForward );

		UpdateNextLaser( vecOffset, vecForward, pReflector );

		// the cube projects child laser
		if( !pCube->IsMovementDisabled() && reflector_cube_disable_when_on_laser.GetBool() && pCube->ShouldEnterDisabledState() )
		{
			pCube->EnterDisabledState();
		}

		return true;
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::FireLaser( const Vector &vecStart, const Vector &vecDirection, CBaseEntity *pReflector /*=NULL*/ )
{
	if ( new_portal_laser.GetBool() )
	{
		float flTotalBeamLength = 0.f;
		trace_t tr;
		Vector vAutoAimOffset;
		Vector vDir = vecDirection;

		// do the first trace to see what we are hitting with bloated box
		bool bAutoAimSuccess = false;
		CBaseEntity* pHitTarget = NULL;
		if ( m_bAutoAimEnabled )
		{
			PortalLaserInfoList_t firstInfoList;
			pHitTarget = TraceLaser( true, vecStart, vDir, flTotalBeamLength, tr, firstInfoList, &vAutoAimOffset );
			if ( ShouldAutoAim( pHitTarget ) )
			{
				trace_t tempTrace;
				Vector vNewEndPoint = vecStart + vecDirection * flTotalBeamLength + vAutoAimOffset;
				Vector vNewDirection = ( vNewEndPoint - vecStart ).Normalized();
				float flNewBeamLength;
				// if auto aim hit the same target, do the auto aim
				// else just miss the target with straight trace
				PortalLaserInfoList_t secondInfoList;
				CBaseEntity *pSecondHitTarget = TraceLaser( false, vecStart, vNewDirection, flNewBeamLength, tempTrace, secondInfoList );
				if ( pHitTarget == pSecondHitTarget )
				{
					tr = tempTrace;
					flTotalBeamLength = flNewBeamLength;
					vDir = vNewDirection;

					DamageEntitiesAlongLaser( secondInfoList, true );
					bAutoAimSuccess = true;
				}
			}
		}
		
		// if we failed to auto-aim, do precise trace
		if ( !bAutoAimSuccess )
		{
			// retrace with tighter box
			PortalLaserInfoList_t secondInfoList;
			UTIL_ClearTrace( tr );
			pHitTarget = TraceLaser( false, vecStart, vDir, flTotalBeamLength, tr, secondInfoList );
			DamageEntitiesAlongLaser( secondInfoList );
		}

		Assert( flTotalBeamLength > 0.f );

		// init start and end point of the laser
		m_vStartPoint = vecStart;
		m_vEndPoint = vecStart + vDir * flTotalBeamLength;

		m_bIsAutoAiming = bAutoAimSuccess;

		if ( tr.m_pEnt != NULL )
		{
			CBaseEntity *pEnt = CPhysicsShadowClone::IsShadowClone( tr.m_pEnt ) ? ( CBaseEntity * )((CPhysicsShadowClone *)tr.m_pEnt)->GetClonedEntity() : tr.m_pEnt;

			CPropWeightedCube *pTwin = UTIL_GetSchrodingerTwin( pEnt );
			if ( pTwin )
			{
				pEnt = pTwin;
			}

			if ( ReflectLaserFromEntity( pEnt ) )
			{
				return;
			}
		}

		RemoveChildLaser();

		if ( pHitTarget && FClassnameIs( pHitTarget, "point_laser_target" ) )
		{
			return;
		}
	
		if( m_pPlacementHelper )
		{
			UTIL_SetOrigin( m_pPlacementHelper, tr.endpos );
		}

		// Do damage at that point
		BeamDamage( &tr );
	}
	else
	{
		CTraceFilterSimpleClassnameList traceFilter( pReflector, COLLISION_GROUP_NONE );
		traceFilter.AddClassnameToIgnore( "projected_wall_entity" );
		traceFilter.AddClassnameToIgnore( "player" );
		traceFilter.AddClassnameToIgnore( "point_laser_target" );

		Ray_t ray;
		ray.Init( vecStart, vecStart + ( vecDirection * MAX_TRACE_LENGTH ) );

		trace_t tr;

		UTIL_TraceRay( ray, (MASK_SHOT & ~(CONTENTS_WINDOW|CONTENTS_GRATE)), &traceFilter, &tr );

		// Move our laser sound
		UpdateSoundPosition( tr.startpos, tr.endpos );

		CPortal_Base2D *pFirstPortal = NULL;
		if ( UTIL_DidTraceTouchPortals( ray, tr, &pFirstPortal ) && pFirstPortal && pFirstPortal->IsActivedAndLinked() )
		{
			// Hit players or relay points along this line
			Vector vecNewTermPoint;
			if ( StrikeEntitiesAlongLaser( tr.startpos, tr.endpos, &vecNewTermPoint ) )
			{
				// init start and end point of the laser
				m_vStartPoint = vecStart;
				m_vEndPoint = vecNewTermPoint;

				// TODO: Do magical effect at the point instead of sparks
				return;
			}

			// Set our laser to go from our point here to the portal
			m_vStartPoint = vecStart;
			m_vEndPoint = tr.endpos;

			// Do damage along the line
			BeamDamage( &tr );

			// Transform the ray into the new portal's space
			Ray_t rayTransformed;
			UTIL_Portal_RayTransform( pFirstPortal->MatrixThisToLinked(), ray, rayTransformed );
			Vector vecDirection = rayTransformed.m_Delta;
			VectorNormalize( vecDirection );

			Vector vecStartPos;
			UTIL_Portal_PointTransform( pFirstPortal->MatrixThisToLinked(), tr.endpos, vecStartPos );

			UpdateNextLaser( vecStartPos, vecDirection );

			return;
		}

		// Now trace against the player to try and form a blocking wall
		Vector vecNewTermPoint;
		if ( StrikeEntitiesAlongLaser( tr.startpos, tr.endpos, &vecNewTermPoint ) )
		{
			// init start and end point of the laser
			m_vStartPoint = vecStart;
			m_vEndPoint = vecNewTermPoint;

			return;
		}

		m_vStartPoint = vecStart;
		m_vEndPoint = tr.endpos;

		if ( tr.m_pEnt != NULL )
		{
			CBaseEntity *pEnt = CPhysicsShadowClone::IsShadowClone( tr.m_pEnt ) ? ( CBaseEntity * )((CPhysicsShadowClone *)tr.m_pEnt)->GetClonedEntity() : tr.m_pEnt;

			CPropWeightedCube *pTwin = UTIL_GetSchrodingerTwin( pEnt );
			if ( pTwin )
			{
				pEnt = pTwin;
			}

			if ( ReflectLaserFromEntity( pEnt ) )
			{
				return;
			}
		}

		RemoveChildLaser();
		
		if( m_pPlacementHelper )
		{
			UTIL_SetOrigin( m_pPlacementHelper, tr.endpos );
		}



		// Do damage at that point
		BeamDamage( &tr );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Determine if we're in the PVS or not
//-----------------------------------------------------------------------------
inline bool CPortalLaser::InPVS( void )
{
	// FIXME: While we wait for a better query solution, always let lasers think they're in the PVS
	return true;

	/*
	// Check all players for being within our connectable area
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == NULL )
			continue;

		const int nPlayerArea = engine->GetArea( pPlayer->GetAbsOrigin() );
		const int nLaserArea = engine->GetArea( GetAbsOrigin() );
		if ( engine->CheckAreasConnected( nPlayerArea, nLaserArea ) )
			return true;
	}

	return false;
	*/
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalLaser::StrikeThink( void )
{
	VPROF_BUDGET( "CPortalLaser::StrikeThink", VPROF_BUDGETGROUP_GAME );

	// If no one can see us, then don't do the expensive work here
	if ( InPVS() == false )
		return;

	// turn off spark
	m_bShouldSpark = false;

	// Mark this as needing a new position
	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		m_vecNearestSoundSource[ i ] = vec3_invalid;
	}

	// Get the direction we're shooting from the model attachment
	Vector vecDir;
	Vector vecOrigin;
	CBaseEntity *pReflector = m_hReflector.Get();
	if ( pReflector && m_bFromReflectedCube )
	{
		CPropWeightedCube *pTwin = UTIL_GetSchrodingerTwin( pReflector );
		if ( pTwin /*FIXME: Bring this back for DLC2 && sv_schrodinger_laser_world_aligned.GetBool()*/ )
		{
			m_bUseParentDir = true;
			m_angParentAngles = m_pParentLaser->m_angPortalExitAngles;
			AngleVectors( m_angParentAngles, &vecDir );
		}
		else
		{
			m_bUseParentDir = false;
			AngleVectors( pReflector->GetAbsAngles(), &vecDir );
		}

		vecOrigin = pReflector->WorldSpaceCenter() + ( vecDir * 22.0f );

		//Detect and handle the case where our attachment is behind a portal
		{
			CPortalSimulator *pSimulator = CPortalSimulator::GetSimulatorThatOwnsEntity( pReflector );
			if( pSimulator && pSimulator->EntityIsInPortalHole( pReflector ) )
			{
				if( (pSimulator->GetInternalData().Placement.PortalPlane.DistTo( vecOrigin ) < 0.0f) && 
					(pSimulator->GetInternalData().Placement.PortalPlane.DistTo( pReflector->WorldSpaceCenter() ) > 0.0f) )
				{
					vecOrigin = pSimulator->GetInternalData().Placement.matThisToLinked * vecOrigin;
					vecDir = pSimulator->GetInternalData().Placement.matThisToLinked.ApplyRotation( vecDir );
				}
			}
		}

		// do high precision update
		SetNextThink( gpGlobals->curtime + portal_laser_high_precision_update.GetFloat() );
	}
	else
	{
		GetAttachment( m_iLaserAttachment, vecOrigin, &vecDir );

		SetNextThink( gpGlobals->curtime + portal_laser_normal_update.GetFloat() );
	}

	UTIL_Portal_Laser_Prevent_Tilting( vecDir );

	TurnOnGlow();

	FireLaser( vecOrigin, vecDir, pReflector );

	// Update where our ambient sound is playing from
	CreateSoundProxies();

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		if ( m_pSoundProxy[ i ] )
		{
			UTIL_SetOrigin( m_pSoundProxy[ i ], m_vecNearestSoundSource[ i ] );
		}
	}

	if ( sv_debug_laser.GetBool() )
	{
		engine->Con_NPrintf( 0, "num lasers = %d", IPortalLaserAutoList::AutoList().Count() );
	}
}
