//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "portal_player.h"
#include "indicator_panel.h"
#include "explode.h"
#include "physobj.h"
#include "portal/weapon_physcannon.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define HOT_POTATO_MODEL_NAME "models/props/futbol.mdl"
#define HOT_POTATO_SPAWNER_MODEL_NAME "models/props/futbol_dispenser.mdl"
#define	HOT_POTATO_SOCKET_MODEL_NAME "models/props/futbol_socket.mdl"

#define HOT_POTATO_SPAWNER_CATCH_BOX_HALF_DIAGONAL 20.0f
#define HOT_POTATO_SOCKET_CATCH_BOX_HALF_DIAGONAL 25.0f

#define HOT_POTATO_ANIM_THINK_RATE 0.1f

char *g_szHotPotatoAnimThinkContext = "HotPotatoAnimateThinkContext";
char *g_szHotPotatoTimerThinkContext = "HotPotatoTimerThinkContext";
char *g_szHotPotatoKillThinkContext = "HotPotatoKillThinkContext";

ConVar hot_potato_explosion_debug( "hot_potato_explosion_debug", "0", FCVAR_CHEAT, "Debug the explosion of the hot potato." );
ConVar hot_potato_use_cooldown_time( "hot_potato_use_cooldown_time", "0.7f", FCVAR_CHEAT, "The cooldown time for the use key after the player picks up the hot potato." );
ConVar hot_potato_explosion_radius( "hot_potato_explosion_radius", "200", FCVAR_CHEAT, "The radius of the explosion for the hot potato." );
ConVar hot_potato_explosion_magnitude( "hot_potato_explosion_magnitude", "0", FCVAR_CHEAT, "The magnitude of the explosion for the hot potato." );
ConVar hot_potato_explosion_damage( "hot_potato_explosion_damage", "25.0f", FCVAR_CHEAT, "The damage of the explosion for the hot potato." );
ConVar hot_potato_explosion_damage_falloff( "hot_potato_explosion_damage_falloff", "0.75f", FCVAR_CHEAT, "The percentage of damage taken at the edge of the explosion." );
ConVar hot_potato_start_color( "hot_potato_start_color", "255 255 255 255", FCVAR_CHEAT, "The starting color of the hot potato." );
ConVar hot_potato_end_color( "hot_potato_end_color", "255 106 0 255", FCVAR_CHEAT, "The ending color of the hot potato, before it starts the final explode sequence." );
ConVar hot_potato_flash_start_color( "hot_potato_flash_start_color", "255 255 0 255", FCVAR_CHEAT, "The start color for the hot potato flashing before it explodes." );
ConVar hot_potato_flash_end_color( "hot_potato_flash_end_color", "255 0 0 255", FCVAR_CHEAT, "The final color of the hot potato, right before it explodes." );
ConVar hot_potato_flash_start_time( "hot_potato_flash_start_time", "3.0f", FCVAR_CHEAT, "The time before the hot potato explodes when it start to flash." );
ConVar hot_potato_flash_duration( "hot_potato_flash_duration", "1.0f", FCVAR_CHEAT, "The flash duration of the hot potato, right before it explodes." );
ConVar hot_potato_hit_breakables( "hot_potato_hit_breakables", "1", FCVAR_CHEAT, "If the hot potato should hit breakable entities." );
ConVar hot_potato_explode_on_fizzle( "hot_potato_explode_on_fizzle", "0", FCVAR_CHEAT, "If the hot potato should explode when it fizzles." );
ConVar hot_potato_physics_punt_player( "hot_potato_physics_punt_player", "1", FCVAR_CHEAT, "Physically perturb the player when the explosion hits them" );
ConVar hot_potato_phys_mag( "hot_potato_phys_mag", "100", FCVAR_CHEAT, "Magnitude of physics force for an hot potato" );
ConVar hot_potato_phys_rad( "hot_potato_phys_rad", "45", FCVAR_CHEAT, "Magnitude of physics force for an hot potato" );

//The entities that are affected by the hot potato's explosion
static char *g_psxExplodableEntities[] = 
{
	"npc_portal_turret_floor",
	"prop_weighted_cube",
	"prop_physics",
	"func_breakable",
	"player",

	NULL,
};



class CFilterOnlyHotPotato : public ITraceFilter
{
public:

	bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		CBaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );
		return FClassnameIs( pEntity, "hot_potato" );
	}

	virtual TraceType_t GetTraceType() const
	{
		return TRACE_ENTITIES_ONLY;
	}
};

class CHotPotato;

class CHotPotatoCatcher : public CBaseAnimating
{
public:
	DECLARE_CLASS( CHotPotatoCatcher, CBaseAnimating );
	DECLARE_DATADESC();

	CHotPotatoCatcher( void );

	virtual void Spawn( void );

	virtual void DrawDebugGeometryOverlays( void );

protected:
	virtual void CatchThink( void );
	virtual void CaptureThink( void );

	virtual void CaptureHotPotato( CHotPotato *pHotPotato );

	EHANDLE m_hCaughtHotPotato;
	bool m_bDisableRecaptureOnPlayerGrab;

	//Bounding Box for the catcher
	Vector m_vecCatcherBoxMins;
	Vector m_vecCatcherBoxMaxs;
	Vector m_vecCatcherBoxOrigin;
	Vector m_vecCatcherBoxHalfDiagonal;

	COutputEvent m_OnHotPotatoReleased;
	COutputEvent m_OnHotPotatoCaught;
};

BEGIN_DATADESC( CHotPotatoCatcher )

	DEFINE_FIELD( m_hCaughtHotPotato, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecCatcherBoxMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecCatcherBoxMaxs, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecCatcherBoxOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_bDisableRecaptureOnPlayerGrab, FIELD_BOOLEAN ),

	DEFINE_OUTPUT( m_OnHotPotatoReleased, "OnHotPotatoReleased" ),
	DEFINE_OUTPUT( m_OnHotPotatoCaught, "OnHotPotatoCaught" ),

	DEFINE_THINKFUNC( CatchThink ),
	DEFINE_THINKFUNC( CaptureThink ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( hot_potato_catcher, CHotPotatoCatcher );


class CHotPotatoSpawner : public CHotPotatoCatcher
{
public:
	DECLARE_CLASS( CHotPotatoSpawner, CHotPotatoCatcher );
	DECLARE_DATADESC();

	CHotPotatoSpawner( void );

	virtual void Spawn( void );
	virtual void Precache( void );

	virtual void HotPotatoDestroyed( void );
	virtual void HotPotatoGrabbed( CHotPotato *pHotPotato, bool bSamePlayer );

	CPropIndicatorPanel* GetTimerPanel( void );

private:
	virtual void SpawnHotPotato( void );

	void InputForceSpawn( inputdata_t& data );


	COutputEvent m_OnHotPotatoSpawned;
	COutputEvent m_OnHotPotatoGrabbed;

	bool m_bHasHotPotato;
	bool m_bIsTimed;
	float m_flTimer;
	string_t m_strTimerIndicator;
};

BEGIN_DATADESC( CHotPotatoSpawner )

	DEFINE_KEYFIELD( m_bHasHotPotato, FIELD_BOOLEAN, "StartWithHotPotato" ),
	DEFINE_KEYFIELD( m_bIsTimed, FIELD_BOOLEAN, "IsTimed" ),
	DEFINE_KEYFIELD( m_flTimer, FIELD_FLOAT, "Timer" ),
	DEFINE_KEYFIELD( m_strTimerIndicator, FIELD_STRING, "TimerIndicatorName" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ForceSpawn", InputForceSpawn ),

	DEFINE_OUTPUT( m_OnHotPotatoSpawned, "OnHotPotatoSpawned" ),
	DEFINE_OUTPUT( m_OnHotPotatoGrabbed, "OnHotPotatoGrabbed" ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( hot_potato_spawner, CHotPotatoSpawner );


class CHotPotatoSocket : public CHotPotatoCatcher
{
public:
	DECLARE_CLASS( CHotPotatoSocket, CHotPotatoCatcher );

	CHotPotatoSocket( void );

	virtual void Precache( void );
	virtual void Spawn( void );

	virtual void CaptureHotPotato( CHotPotato *pHotPotato );
};

LINK_ENTITY_TO_CLASS( hot_potato_socket, CHotPotatoSocket );

enum HotPotatoHolderType_t
{
	HOT_POTATO_HELD_BY_NONE = 0,

	HOT_POTATO_HELD_BY_PLAYER,
	HOT_POTATO_HELD_BY_SPAWNER,
	HOT_POTATO_HELD_BY_CATCHER,

	HOT_POTATO_HELD_BY_COUNT
};

class CHotPotato : public CPhysicsProp
{
public:
	DECLARE_CLASS( CHotPotato, CPhysicsProp );
	DECLARE_DATADESC();

	CHotPotato( void );

	virtual void Precache( void );
	virtual void Spawn( void );

	virtual void Event_Killed( const CTakeDamageInfo &info );

	//Held state of the hot potato
	HotPotatoHolderType_t GetHolder( void );
	void SetHolder( HotPotatoHolderType_t holder );
	CPortal_Player* GetLastPlayerToHold( void );
	virtual void SetSpawner( CHotPotatoSpawner *pSpawner );
	CHotPotatoSpawner* GetSpawner( void );

	void KillThink( void );
	void AnimThink( void );
	void TimerThink( void );

	void ActivateHotPotatoTimer( float flTimer );
	void StopHotPotatoTimer( void );

	//Phys-Gun interactions of the hot potato
	virtual void OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason );
	virtual void OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t reason );

	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void OnFizzled( void );
	virtual void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );

private:
	void KillHotPotato( void );
	void DestroyHotPotato( bool bExplode );
	void ExplodeHotPotato( void );
	void DoExplosion( const Vector &vecCenter, float flExplosionRadius, CPortal_Base2D *pPortal = NULL );
	void DamageEntity( CBaseEntity *pEntity, const Vector &vecCenter, const Vector &vecForward );

	void InputExplode( inputdata_t &in );
	void InputDissolve( inputdata_t &in );

	HotPotatoHolderType_t m_Holder;
	CHandle<CHotPotatoSpawner> m_hSpawner;
	CHandle<CPortal_Player> m_hLastHeldByPlayer;
	CUtlVector<CBaseEntity*> m_ExplodedEntities;

	string_t m_strSpawnerName;
	bool m_bShouldRespawn;
	bool m_bExplodeOnTouch;

	bool m_bTimerActive;
	float m_flExplosionTimer;
	float m_flTotalTimer;
	float m_flLastTickTime;
	float m_flLastTimerSoundTime;
	float m_flLastFlashTime;
};


BEGIN_DATADESC( CHotPotato )
	DEFINE_KEYFIELD( m_strSpawnerName, FIELD_STRING, "SpawnerName" ),
	DEFINE_KEYFIELD( m_bShouldRespawn, FIELD_BOOLEAN, "ShouldRespawn" ),
	DEFINE_KEYFIELD( m_bExplodeOnTouch, FIELD_BOOLEAN, "ExplodeOnTouch" ),

	DEFINE_FIELD( m_hSpawner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_Holder, FIELD_INTEGER ),
	DEFINE_FIELD( m_hLastHeldByPlayer, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bTimerActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flExplosionTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTotalTimer, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLastTickTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastTimerSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastFlashTime, FIELD_TIME ),

	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_THINKFUNC( TimerThink ),
	DEFINE_THINKFUNC( KillThink ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Explode", InputExplode ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Dissolve", InputDissolve ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( hot_potato, CHotPotato );

CHotPotato::CHotPotato( void )
		: m_Holder( HOT_POTATO_HELD_BY_NONE ),
		  m_hSpawner( NULL ),
		  m_hLastHeldByPlayer( NULL ),
		  m_strSpawnerName( NULL_STRING ),
		  m_bTimerActive( false ),
		  m_flExplosionTimer( 0.0f ),
		  m_flTotalTimer( 0.0f ),
		  m_flLastTickTime( 0.0f ),
		  m_flLastTimerSoundTime( 0.0f ),
		  m_flLastFlashTime( 0.0f ),
		  m_bExplodeOnTouch( true )
{
}


void CHotPotato::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( HOT_POTATO_MODEL_NAME );

	PrecacheScriptSound( "NPC_FloorTurret.DeployingKlaxon" );
	PrecacheScriptSound( "Portal.room1_TickTock" );
	PrecacheScriptSound( "EnergyBall.Explosion" );
}


void CHotPotato::Spawn( void )
{
	SetModelName( MAKE_STRING( HOT_POTATO_MODEL_NAME ) );
	KeyValue( "model", HOT_POTATO_MODEL_NAME );

	if( m_bShouldRespawn )
	{
		//If this hot potato was placed in the map then check if it's spawner is set
		if( !m_hSpawner.Get() )
		{
			CBaseEntity *pEnt = NULL;
			if( m_strSpawnerName != NULL_STRING ) //If a spawner is set
			{
				pEnt = gEntList.FindEntityByName( NULL, STRING( m_strSpawnerName ) );

				if( pEnt )
				{
					CHotPotatoSpawner *pSpawner = dynamic_cast<CHotPotatoSpawner*>( pEnt );
					if( pSpawner )
					{
						m_hSpawner.Set( pSpawner );
					}
					else
					{
						Warning( "hot_potato has an invalid spawner set (%s: %s). It will not respawn.\n", pSpawner->GetClassname(), pSpawner->GetDebugName() );
					}
				}
			}
			else
			{
				Warning( "hot_potato has no spawner set. It will not respawn.\n" );
			}
		}

		Assert( m_hSpawner.Get() );
	}

	BaseClass::Spawn();

	ResetSequence( LookupSequence( "rot" ) );
	SetContextThink( &CHotPotato::AnimThink, gpGlobals->curtime + HOT_POTATO_ANIM_THINK_RATE, g_szHotPotatoAnimThinkContext );

	//Force these flags to allow pickup of motion disabled hot potatoes
	AddSpawnFlags( SF_PHYSPROP_ENABLE_PICKUP_OUTPUT | SF_PHYSPROP_ENABLE_ON_PHYSCANNON );
}


HotPotatoHolderType_t CHotPotato::GetHolder( void )
{
	return m_Holder;
}


void CHotPotato::SetHolder( HotPotatoHolderType_t holder )
{
	m_Holder = holder;
}


CPortal_Player* CHotPotato::GetLastPlayerToHold( void )
{
	return m_hLastHeldByPlayer.Get();
}


void CHotPotato::SetSpawner( CHotPotatoSpawner *pSpawner )
{
	Assert( !m_hSpawner.Get() );
	m_hSpawner.Set( pSpawner );
	m_bShouldRespawn = true;
	m_bExplodeOnTouch = true;
}

CHotPotatoSpawner* CHotPotato::GetSpawner( void )
{
	return m_hSpawner;
}


void CHotPotato::InputExplode( inputdata_t &in )
{
	KillHotPotato();
}

void CHotPotato::InputDissolve( inputdata_t &in )
{
	Dissolve( NULL, gpGlobals->curtime, false, ENTITY_DISSOLVE_NORMAL );	
}

void CHotPotato::KillHotPotato( void )
{
	//Kill the hot potato which will cause it explode
	CTakeDamageInfo info( this, this, GetHealth(), DMG_BLAST );

	info.SetDamagePosition( GetAbsOrigin() );
	info.SetDamageForce( Forward() * 500 );

	//TakeDamage( info );
	Event_Killed( info );
}


void CHotPotato::DestroyHotPotato( bool bExplode )
{
	if( bExplode )
	{
		ExplodeHotPotato();
	}

	if( m_bShouldRespawn )
	{
		//Tell the spawner that the hot potato has been destroyed
		Assert( m_hSpawner.Get() );
		if( m_hSpawner.Get() )
		{
			m_hSpawner->HotPotatoDestroyed();
		}
	}
}


void CHotPotato::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );

	DestroyHotPotato( IsDissolving() == false );
}


void CHotPotato::ExplodeHotPotato( void )
{
	float flExplosionRadius = hot_potato_explosion_radius.GetFloat();

	//Clear the list of exploded entities;
	m_ExplodedEntities.RemoveAll();

	//Create an explosion where the hot potato exploded
	ExplosionCreate( GetAbsOrigin(), GetAbsAngles(), GetOwnerEntity(),
					 hot_potato_explosion_magnitude.GetInt(),
					 flExplosionRadius,
					 SF_ENVEXPLOSION_NOSPARKS | SF_ENVEXPLOSION_NODLIGHTS | SF_ENVEXPLOSION_NOSMOKE,
					 hot_potato_explosion_damage.GetFloat(), this );


	if ( hot_potato_physics_punt_player.GetBool() )
	{
		CreatePhysExplosion( GetAbsOrigin(), hot_potato_phys_mag.GetFloat(), hot_potato_phys_rad.GetFloat(), NULL_STRING, 25, SF_PHYSEXPLOSION_RADIAL | SF_PHYSEXPLOSION_NODAMAGE | SF_PHYSEXPLOSION_PUSH_PLAYER | SF_PHYSEXPLOSION_DISORIENT_PLAYER | SF_PHYSEXPLOSION_TEST_LOS );
	}

	PortalRadiusExtensionVector portalRadiusExtensions;
	ExtendRadiusThroughPortals( GetAbsOrigin(), GetAbsAngles(), flExplosionRadius, portalRadiusExtensions );
	for( int i = 0; i < portalRadiusExtensions.Count(); ++i )
	{
		DoExplosion( portalRadiusExtensions[i].vecOrigin, flExplosionRadius, portalRadiusExtensions[i].pPortalTo );
	}
}


void CHotPotato::DamageEntity( CBaseEntity *pEntity, const Vector &vecCenter, const Vector &vecForward )
{
	Vector vecDamagePos = vecCenter - vecForward * 5.0f;

	//Damage the player
	if( pEntity->IsPlayer() )
	{
		float flDist = vecCenter.DistTo( pEntity->GetAbsOrigin() );

		//Calculate the amount of damage the player will take based on the distance from the explosion
		float flBaseDamage = hot_potato_explosion_damage.GetFloat();
		float flPercent = flDist / hot_potato_explosion_radius.GetFloat();
		float flDamage = Lerp( flPercent, flBaseDamage, flBaseDamage * hot_potato_explosion_damage_falloff.GetFloat() );

		if( hot_potato_explosion_debug.GetBool() )
		{
			CFmtStr msg;
			msg.sprintf( "Distance: %f, Percent: %f, Damage: %f\n", flDist, flPercent, flDamage );
			NDebugOverlay::Text( pEntity->GetAbsOrigin(), msg, true, 10.0f );
		}

		CTakeDamageInfo info( this, this, flDamage, DMG_BLAST );
		info.SetDamagePosition( vecDamagePos );

		pEntity->TakeDamage( info );
	}
	else
	{
		//Break any func_breakables 
		if( hot_potato_hit_breakables.GetBool() && FClassnameIs( pEntity, "func_breakable" ) )
		{
			CTakeDamageInfo info( this, this, pEntity->GetHealth(), DMG_BLAST );
			info.SetDamagePosition( vecCenter );
			info.SetDamageForce( vecForward * hot_potato_explosion_damage.GetFloat() );

			pEntity->TakeDamage( info );
		}
		else
		{
			//Apply force to any other objects
			CTakeDamageInfo info( this, this, hot_potato_explosion_damage.GetFloat(), DMG_BLAST );
			info.SetDamagePosition( vecDamagePos );
			CalculateExplosiveDamageForce( &info, ( pEntity->GetAbsOrigin() - vecDamagePos ), vecDamagePos );

			pEntity->VPhysicsTakeDamage( info );
		}
	}
}


void CHotPotato::DoExplosion( const Vector &vecCenter, float flExplosionRadius, CPortal_Base2D *pPortal /*= NULL*/ )
{
	bool bDebugging = hot_potato_explosion_debug.GetBool();
	Color debugColor( 0, 255, 255 );
	if( pPortal )
	{
		debugColor = Color( 255, 0, 255 );
	}

	CBaseEntity *pEnts[128];
	int nNumFound = UTIL_EntitiesInSphere( pEnts, ARRAYSIZE( pEnts ), vecCenter, flExplosionRadius, 0 );
	for( int i = 0; i < nNumFound; ++i )
	{
		if( pEnts[i] == NULL )
		{
			continue;
		}

		//Test if this entity is explodable
		bool bTestEntity = false;
		int x = 0;
		while ( g_psxExplodableEntities[x] )
		{
			if ( FClassnameIs( pEnts[i], g_psxExplodableEntities[x] ) )
			{
				bTestEntity = true;
				break;
			}

			++x;
		}

		if( !bTestEntity )
		{
			continue;
		}

		//Test if this entity has already been affected by this explosion
		//Entities can get exploded more than once since the explosion can go through a portal
		//and hit the same entity again
		int iExplodedEntitiesCount = m_ExplodedEntities.Count();
		for( int j = 0; j < iExplodedEntitiesCount; ++j )
		{
			if( m_ExplodedEntities[j] == pEnts[i] )
			{
				bTestEntity = false;
				break;
			}
		}

		bool bSuccess = false;

		//Test this entity
		if( bTestEntity )
		{
			Vector vecRayStart = vecCenter;
			Vector vecRayEnd = pEnts[i]->GetAbsOrigin();

			//Ignore all the entities that have already been damaged
			CTraceFilterSimpleList traceFilter( COLLISION_GROUP_NONE );
			traceFilter.AddEntityToIgnore( this );
			for( int j = 0; j < iExplodedEntitiesCount; ++j )
			{
				traceFilter.AddEntityToIgnore( m_ExplodedEntities[j] );
			}

			if( !pPortal )
			{
				//Trace from the position of the explosion to the position of the entity
				Ray_t entRay;
				entRay.Init( vecRayStart, vecRayEnd );
				trace_t trace;
				UTIL_TraceRay( entRay, MASK_SHOT, &traceFilter, &trace );

				//If the trace is blocked by the world then don't damage the entity
				if( !trace.m_pEnt->IsWorld() )
				{
					bSuccess = true;
					DamageEntity( pEnts[i], vecCenter, Forward() );
				}

			}
			else //Test if the explosion hit this entity
			{

				//Transform the position of the entity as if it were behind the in portal of the explosion
				CPortal_Base2D *pInPortal = pPortal->GetLinkedPortal();
				Vector vecEndPos = vecRayEnd;
				UTIL_Portal_PointTransform( pPortal->MatrixThisToLinked(), vecEndPos, vecEndPos );

				//Trace from the position of the explosion to the transformed position of the entity through the portal
				Ray_t portalRay;
				portalRay.Init( GetAbsOrigin(), vecEndPos );
				trace_t trace;
				bool bPortalTrace = UTIL_Portal_TraceRay_Bullets( pInPortal, portalRay, MASK_SHOT, &traceFilter, &trace );

				//If the trace hit the entity
				if( bPortalTrace )
				{
					UTIL_Portal_PointTransform( pInPortal->MatrixThisToLinked(), GetAbsOrigin(), vecRayStart );
					Vector vecForward = pEnts[i]->GetAbsOrigin() - vecRayStart;
					VectorNormalize( vecForward );

					bSuccess = true;

					DamageEntity( pEnts[i], vecRayStart, vecForward );
				}

				if( bDebugging )
				{
					NDebugOverlay::Sphere( vecEndPos, 5.0f, 128, 255, 128, false, 10.0f );
					NDebugOverlay::Line( GetAbsOrigin(), vecEndPos, 0, 0, 255, false, 10.0f );
				}
			}

			if( bDebugging )
			{
				Color lineColor( 255, 0, 0 );

				if( bSuccess )
				{
					lineColor = Color( 0, 255, 0 );
				}

				NDebugOverlay::Sphere( vecRayStart, 2.0f, 255, 255, 0, false, 10.0f );
				NDebugOverlay::Line( vecRayStart, vecRayEnd, lineColor.r(), lineColor.g(), lineColor.b(), false, 10.0f );
				NDebugOverlay::Sphere( vecRayEnd, 2.0f, 0, 0, 255, false, 10.0f );
			}

			//Add this entity to the list of exploded entities
			m_ExplodedEntities.AddToTail( pEnts[i] );
		}
	}

	if( bDebugging )
	{
		NDebugOverlay::Sphere( vecCenter, flExplosionRadius, debugColor.r(), debugColor.g(), debugColor.b(), false, 10.0f );
		NDebugOverlay::Sphere( vecCenter, 2.0f, debugColor.r(), debugColor.g(), debugColor.b(), false, 10.0f );
	}
}


void CHotPotato::ActivateHotPotatoTimer( float flTimer )
{
	m_flTotalTimer = flTimer;
	m_flExplosionTimer = flTimer;

	if( m_flExplosionTimer > 0.0f )
	{
		//Start the countdown timer if the hot potato is timed
		m_bTimerActive = true;
		m_flLastTickTime = gpGlobals->curtime;
		m_flLastTimerSoundTime = gpGlobals->curtime - 1.0f;
		m_flLastFlashTime = gpGlobals->curtime;

		//Reset the color of the hot potato
		Color hotPotatoColor = hot_potato_start_color.GetColor();
		SetRenderColor( hotPotatoColor.r(), hotPotatoColor.g(), hotPotatoColor.b() );

		SetContextThink( &CHotPotato::TimerThink, gpGlobals->curtime + TICK_INTERVAL, g_szHotPotatoTimerThinkContext );
	}
}


void CHotPotato::StopHotPotatoTimer( void )
{
	m_bTimerActive = false;

	//Reset the color of the hot potato
	Color hotPotatoColor = hot_potato_start_color.GetColor();
	SetRenderColor( hotPotatoColor.r(), hotPotatoColor.g(), hotPotatoColor.b() );
}


void CHotPotato::OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason )
{
	//Keep track of the player holding the hot potato
	CPortal_Player *pHoldingPlayer = ToPortalPlayer( pPhysGunUser );
	Assert( pHoldingPlayer );

	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	Assert( pPhysicsObject );
	if( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( true );
	}

	if( reason == PICKED_UP_BY_PLAYER )
	{
		if( pHoldingPlayer )
		{
			pHoldingPlayer->SetUseKeyCooldownTime( hot_potato_use_cooldown_time.GetFloat() );
		}
	}

	//Check if the same player is grabbing the hot potato
	bool bSamePlayer = false;
	if( GetLastPlayerToHold() == pHoldingPlayer && m_Holder == HOT_POTATO_HELD_BY_NONE )
	{
		bSamePlayer = true;
	}

	if( m_hSpawner.Get() )
	{
		m_hSpawner->HotPotatoGrabbed( this, bSamePlayer );
	}

	m_hLastHeldByPlayer = pHoldingPlayer;

	if( m_Holder == HOT_POTATO_HELD_BY_PLAYER )
	{
		CBasePlayer *pOtherPlayer = GetPlayerHoldingEntity( this );
		Assert( pOtherPlayer );
		if( pOtherPlayer )
		{
			pOtherPlayer->ForceDropOfCarriedPhysObjects();
		}
	}

	m_Holder = HOT_POTATO_HELD_BY_PLAYER;
}


void CHotPotato::OnPhysGunDrop(CBasePlayer *pPhysGunUser, PhysGunDrop_t reason)
{
	if( !pPhysGunUser )
	{
		return;
	}

	BaseClass::OnPhysGunDrop( pPhysGunUser, reason );

	//OnPhysGunDrop is called when the hot potato has been accepted in the catcher.
	//So we need to check if the hot potato is being held by the player before
	//setting the new holder to none

	//If the hot potato is being held by a player then drop it
	if( m_Holder == HOT_POTATO_HELD_BY_PLAYER )
	{
		m_Holder = HOT_POTATO_HELD_BY_NONE;
	}
}


int CHotPotato::OnTakeDamage( const CTakeDamageInfo &info )
{
	if( !m_bExplodeOnTouch ||
		m_Holder == HOT_POTATO_HELD_BY_SPAWNER || m_Holder == HOT_POTATO_HELD_BY_CATCHER )
	{
		return 0;
	}
	else
	{
		return BaseClass::OnTakeDamage( info );
	}
}


void CHotPotato::OnFizzled( void )
{
	BaseClass::OnFizzled();

	DestroyHotPotato( hot_potato_explode_on_fizzle.GetBool() );
}


void CHotPotato::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	if( m_bExplodeOnTouch )
	{
		if( m_Holder == HOT_POTATO_HELD_BY_NONE )
		{
			//Kill the hot potato the next time it thinks
			SetContextThink( &CHotPotato::KillThink, gpGlobals->curtime + TICK_INTERVAL, g_szHotPotatoKillThinkContext );
		}
	}

	BaseClass::VPhysicsCollision( index, pEvent );
}


void CHotPotato::KillThink( void )
{
	KillHotPotato();
}

void CHotPotato::AnimThink( void )
{
	if( m_bShouldRespawn )
	{
		Assert( m_hSpawner.Get() );
	}

	StudioFrameAdvance();
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL, g_szHotPotatoAnimThinkContext );
}

Color ColorLerp( float flPercent, const Color &startColor, const Color &endColor )
{
	float r = Lerp( flPercent, startColor.r(), endColor.r() );
	float g = Lerp( flPercent, startColor.g(), endColor.g() );
	float b = Lerp( flPercent, startColor.b(), endColor.b() );
	float a = Lerp( flPercent, startColor.a(), endColor.a() );

	return Color( r, g, b, a );
}


void CHotPotato::TimerThink( void )
{
	if( !m_bTimerActive )
	{
		return;
	}

	//Update the timers
	float flDeltaTime = gpGlobals->curtime - m_flLastTickTime;
	m_flLastTickTime = gpGlobals->curtime;
	m_flExplosionTimer -= flDeltaTime;

	//The tick-tock sound on the hot potato
	float flSoundDelay = 1.0f;
	string_t strSoundName = MAKE_STRING( "Portal.room1_TickTock" );

	Color startColor, endColor, currentColor;
	float flPercent = 0.0f;

	if( m_flExplosionTimer > hot_potato_flash_start_time.GetFloat() )
	{
		startColor = hot_potato_start_color.GetColor();
		endColor = hot_potato_end_color.GetColor();
		flPercent = ( m_flTotalTimer - m_flExplosionTimer ) / m_flTotalTimer;
	}
	else
	{
		//Change the sound to play depending on how much time is left before the hot potato explodes
		strSoundName = MAKE_STRING( "NPC_FloorTurret.DeployingKlaxon" );
		flSoundDelay = hot_potato_flash_duration.GetFloat();

		float flCurrentFlashDuration = gpGlobals->curtime - m_flLastFlashTime;

		//Flash the hot potato color between it's start color and the final color
		if( flCurrentFlashDuration > hot_potato_flash_duration.GetFloat() )
		{
			m_flLastFlashTime = gpGlobals->curtime;

			flCurrentFlashDuration = 0.0f;
		}

		startColor = hot_potato_flash_start_color.GetColor();
		endColor = hot_potato_flash_end_color.GetColor();
		flPercent = flCurrentFlashDuration / hot_potato_flash_duration.GetFloat();
	}

	//Play the sound if it is time to play it
	if( gpGlobals->curtime - m_flLastTimerSoundTime > flSoundDelay )
	{
		EmitSound( strSoundName.ToCStr() );
		m_flLastTimerSoundTime = gpGlobals->curtime;
	}

	//Lerp between the start and end colors of the hot potato
	currentColor = ColorLerp( flPercent, startColor, endColor );
	SetRenderColor( currentColor.r(), currentColor.g(), currentColor.b() );

	//If it is time to explode
	if( m_flExplosionTimer <= 0.0f )
	{
		EmitSound( "EnergyBall.Explosion" );

		KillHotPotato();

		StopHotPotatoTimer();;
	}

	if( m_bTimerActive )
	{
		SetNextThink( gpGlobals->curtime + TICK_INTERVAL, g_szHotPotatoTimerThinkContext );
	}
}


CHotPotatoCatcher::CHotPotatoCatcher( void )
		: m_hCaughtHotPotato( NULL ),
		  m_vecCatcherBoxMins( vec3_origin ),
		  m_vecCatcherBoxMaxs( vec3_origin ),
		  m_vecCatcherBoxOrigin( vec3_origin ),
		  m_bDisableRecaptureOnPlayerGrab( false ),
		  m_vecCatcherBoxHalfDiagonal( HOT_POTATO_SOCKET_CATCH_BOX_HALF_DIAGONAL, HOT_POTATO_SOCKET_CATCH_BOX_HALF_DIAGONAL, HOT_POTATO_SOCKET_CATCH_BOX_HALF_DIAGONAL )
{
}


void CHotPotatoCatcher::Spawn( void )
{
	BaseClass::Spawn();

	GetAttachment( "ball", m_vecCatcherBoxOrigin );
	Assert( m_vecCatcherBoxOrigin != vec3_origin );

	m_vecCatcherBoxMins = -m_vecCatcherBoxHalfDiagonal;
	m_vecCatcherBoxMaxs = m_vecCatcherBoxHalfDiagonal;

	SetThink( &CHotPotatoCatcher::CatchThink );
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}


void CHotPotatoCatcher::DrawDebugGeometryOverlays( void )
{
	BaseClass::DrawDebugGeometryOverlays();

	NDebugOverlay::Box( m_vecCatcherBoxOrigin, m_vecCatcherBoxMins, m_vecCatcherBoxMaxs, 255, 0, 0, 100, 0 );
}


void CHotPotatoCatcher::CatchThink( void )
{
	//Test for any hot potato in the catcher hands
	Ray_t ray;
	ray.Init( m_vecCatcherBoxOrigin, m_vecCatcherBoxOrigin, m_vecCatcherBoxMins, m_vecCatcherBoxMaxs );
	CFilterOnlyHotPotato filter;
	trace_t trace;
	UTIL_TraceRay( ray, MASK_SOLID, &filter, &trace );

	//If there is a hot potato within the catcher's bounds
	if( trace.m_pEnt && !trace.m_pEnt->IsWorld() && !m_bDisableRecaptureOnPlayerGrab )
	{
		//Capture the hot potato
		CHotPotato *pHotPotato = dynamic_cast<CHotPotato*>( trace.m_pEnt );
		Assert( pHotPotato );
		if( pHotPotato && ( pHotPotato->GetHolder() == HOT_POTATO_HELD_BY_NONE || pHotPotato->GetHolder() == HOT_POTATO_HELD_BY_PLAYER ) )
		{
			CaptureHotPotato( pHotPotato );
		}
	}

	if( trace.m_pEnt == NULL )
	{
		m_bDisableRecaptureOnPlayerGrab = false;
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}


void CHotPotatoCatcher::CaptureHotPotato( CHotPotato *pHotPotato )
{
	Assert( pHotPotato );
	if( !pHotPotato )
	{
		return;
	}

	//Get a handle to the captured hot potato
	Assert( !m_hCaughtHotPotato.Get() );
	m_hCaughtHotPotato.Set( pHotPotato );

	//Disable physics on the hot potato so the catcher can move it
	IPhysicsObject *pPhysicsObject = pHotPotato->VPhysicsGetObject();
	Assert( pPhysicsObject );
	if( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( false );
	}

	//Move the hot potato into the catcher
	pHotPotato->Teleport( &m_vecCatcherBoxOrigin, &vec3_angle, &vec3_origin );
	pHotPotato->SetHolder( HOT_POTATO_HELD_BY_CATCHER );

	//Stop the hot potato timer
	CHotPotatoSpawner *pSpawner = pHotPotato->GetSpawner();
	if( pSpawner )
	{
		CPropIndicatorPanel *pTimerPanel = pSpawner->GetTimerPanel();
		if( pTimerPanel )
		{
			pTimerPanel->ResetTimer();
		}
	}

	pHotPotato->StopHotPotatoTimer();

	m_OnHotPotatoCaught.FireOutput( pHotPotato, pHotPotato->GetLastPlayerToHold() );
	SetThink( &CHotPotatoCatcher::CaptureThink );
}


void CHotPotatoCatcher::CaptureThink( void )
{
	CHotPotato *pHotPotato = static_cast<CHotPotato*>( m_hCaughtHotPotato.Get() );
	Assert( pHotPotato );

	if( !pHotPotato || pHotPotato->GetHolder() != HOT_POTATO_HELD_BY_CATCHER )
	{
		//The hot potato is not held by the catcher anymore
		//Switch back to catch mode
		SetThink( &CHotPotatoCatcher::CatchThink );
		m_OnHotPotatoReleased.FireOutput( this, this );
		m_hCaughtHotPotato.Set( NULL );
		m_bDisableRecaptureOnPlayerGrab = true;
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}


CHotPotatoSpawner::CHotPotatoSpawner( void )
		: m_bHasHotPotato( false ),
		  m_bIsTimed( false ),
		  m_flTimer( 0.0f ),
		  m_strTimerIndicator( NULL_STRING )
{
	m_vecCatcherBoxHalfDiagonal = Vector( HOT_POTATO_SPAWNER_CATCH_BOX_HALF_DIAGONAL,
										  HOT_POTATO_SPAWNER_CATCH_BOX_HALF_DIAGONAL,
										  HOT_POTATO_SPAWNER_CATCH_BOX_HALF_DIAGONAL );
}


void CHotPotatoSpawner::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( HOT_POTATO_SPAWNER_MODEL_NAME );

	PrecacheScriptSound( "Portal.button_down" );
}


void CHotPotatoSpawner::Spawn( void )
{
	Precache();

	SetModel( HOT_POTATO_SPAWNER_MODEL_NAME );
	SetSolid( SOLID_VPHYSICS );

	//After SetModel(), before spawning the hot potato
	BaseClass::Spawn();

	if( m_bHasHotPotato )
	{
		SpawnHotPotato();
	}
}


void CHotPotatoSpawner::HotPotatoDestroyed( void )
{
	CPropIndicatorPanel *pTimerPanel = GetTimerPanel();
	if( pTimerPanel )
	{
		pTimerPanel->ResetTimer();
	}

	SpawnHotPotato();
}


void CHotPotatoSpawner::HotPotatoGrabbed( CHotPotato *pHotPotato, bool bSamePlayer )
{
	EmitSound( "Portal.button_down" );

	if( !bSamePlayer )
	{
		//Start the timer for this spawner if one is specified
		CPropIndicatorPanel *pTimerPanel = GetTimerPanel();
		if( pTimerPanel )
		{
			pTimerPanel->SetTimerDuration( m_flTimer );
			pTimerPanel->StartTimer();
		}

		if( m_bIsTimed )
		{
			pHotPotato->ActivateHotPotatoTimer( m_flTimer );
		}

		if( m_bHasHotPotato )
		{
			m_OnHotPotatoGrabbed.FireOutput( this, this );
		}
	}

	m_bHasHotPotato = false;
}


CPropIndicatorPanel* CHotPotatoSpawner::GetTimerPanel( void )
{
	//If a timer is set
	if( m_bIsTimed && m_strTimerIndicator != NULL_STRING )
	{
		//Try to find an entity with the matching name
		CBaseEntity *pEnt = NULL;
		pEnt = gEntList.FindEntityByName( NULL, STRING( m_strTimerIndicator ) );

		//If an entity was found
		if( pEnt )
		{
			CPropIndicatorPanel *pTimerPanel = dynamic_cast<CPropIndicatorPanel*>( pEnt );
			if( pTimerPanel )
			{
				return pTimerPanel;
			}
			else
			{
				Warning( "hot_potato_spawner has an invalid timer set (%s: %s). It will not respawn.\n", pTimerPanel->GetClassname(), pTimerPanel->GetDebugName() );
			}
		}
	}

	return NULL;
}


void CHotPotatoSpawner::InputForceSpawn( inputdata_t& data )
{
	SpawnHotPotato();
}


void CHotPotatoSpawner::SpawnHotPotato( void )
{
	CHotPotato *pHotPotato = static_cast<CHotPotato*>( CreateEntityByName( "hot_potato" ) );

	if( pHotPotato == NULL )
	{
		Assert( 0 );
		return;
	}

	m_OnHotPotatoSpawned.FireOutput( this, this );

	//Set the hot potato to be held by the spawner
	Vector vecHotPotatoSpawnPoint;
	GetAttachment( "ball", vecHotPotatoSpawnPoint );
	pHotPotato->SetAbsOrigin( vecHotPotatoSpawnPoint );
	pHotPotato->SetSpawner( this );
	pHotPotato->SetHolder( HOT_POTATO_HELD_BY_SPAWNER );


	m_bHasHotPotato = true;

	DispatchSpawn( pHotPotato );

	pHotPotato->UpdateObjectCapsCache();

	CaptureHotPotato( pHotPotato );
}


CHotPotatoSocket::CHotPotatoSocket( void )
{
}


void CHotPotatoSocket::Precache( void )
{
	BaseClass::Precache();
	PrecacheModel( HOT_POTATO_SOCKET_MODEL_NAME );
	PrecacheScriptSound( "Portal.elevator_ding" );
}

void CHotPotatoSocket::Spawn( void )
{
	Precache();

	SetModel( HOT_POTATO_SOCKET_MODEL_NAME );
	SetSolid( SOLID_VPHYSICS );
	SetSequence( LookupSequence( "hold" ) );

	BaseClass::Spawn();
}


void CHotPotatoSocket::CaptureHotPotato( CHotPotato *pHotPotato )
{
	EmitSound( "Portal.elevator_ding" );

	BaseClass::CaptureHotPotato( pHotPotato );
}
