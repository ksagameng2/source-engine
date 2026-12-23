//========= Copyright � 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume which bumps portal placement. Keeps a global list loaded in from the map
//			and provides an interface with which prop_portal can get this list and avoid successfully
//			creating portals partially inside the volume.
//
// $NoKeywords: $
//======================================================================================//

#include "cbase.h"
#include "trigger_portal_cleanser.h"
#include "portal_player.h"
#include "weapon_portalgun.h"
#include "prop_portal_shared.h"
#include "portal_shareddefs.h"
#include "physobj.h"
#include "portal/weapon_physcannon.h"
#include "model_types.h"
#include "rumble_shared.h"
#include "fizzler_effects.h"
#include "portal_gamestats.h"
#include "utlsortvector.h"
#include "prop_weightedcube.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar swap_model_for_fizzler_fx("swap_model_for_fizzler_fx", "0", FCVAR_CHEAT | FCVAR_DEVELOPMENTONLY);
ConVar sv_portal_cleanser_think_rate( "sv_portal_cleanser_think_rate", "0.25f", FCVAR_DEVELOPMENTONLY, "How often, in seconds should the portal cleanser think." );
ConVar sv_portal_cleanser_vortex_distance( "sv_portal_cleanser_vortex_distance", "96", FCVAR_DEVELOPMENTONLY, "The distance from the fizzler at which an object is within range to create a vortex." );
ConVar debug_portal_cleanser_search_box( "debug_portal_cleanser_search_box", "0", FCVAR_DEVELOPMENTONLY );

CHandle< FizzlerMultiOriginSoundPlayer > CTriggerPortalCleanser::s_FizzlerAmbientSoundPlayer = NULL;

static char *g_pszPortalNonCleansable[] = 
{ 
	"func_door", 
	"func_door_rotating", 
	"prop_door_rotating",
	"func_tracktrain",
	"env_ghostanimating",
	"physicsshadowclone",
	"prop_energy_ball",

	"prop_paint_bomb",

	//don't destroy weapon if thrown through cleanser
	"weapon_portalgun",
	"weapon_paintgun",

	NULL,
};

const char *CTriggerPortalCleanser::s_szPlayerPassesTriggerFiltersThinkContext = "CTriggerPortalCleanser::PlayerPassesTriggerFiltersThink";

const char FIZZLER_LOOPING_SOUND[] = "VFX.FizzlerLp";
const char FIZZLER_START_SOUND[] = "VFX.FizzlerStart";
const char FIZZLER_STOP_SOUND[] = "VFX.FizzlerDestroy";

static char *g_pszFizzlingVortexObjects[] =
{
	"prop_weighted_cube",
	"npc_portal_turret_floor",
	//"player",
	"simple_physics_prop",
	"prop_monster_box",
	"hot_potato",

	NULL,
};

BEGIN_DATADESC( CTriggerPortalCleanser )

	DEFINE_FIELD( m_bVisible, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flPortalShotTime, FIELD_FLOAT ),

	DEFINE_FIELD( m_hObject1, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hObject2, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bObject1InRange, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bObject2InRange, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bUseScanline, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bPlayersPassTriggerFilters, FIELD_BOOLEAN ),

	// Outputs
	DEFINE_OUTPUT( m_OnDissolve, "OnDissolve" ),
	DEFINE_OUTPUT( m_OnFizzle, "OnFizzle" ),
	DEFINE_OUTPUT( m_OnDissolveBox, "OnDissolveBox" ),

	DEFINE_THINKFUNC( SearchThink ),
	DEFINE_THINKFUNC( PlayerPassesTriggerFiltersThink ),

	DEFINE_KEYFIELD( m_bVisible, FIELD_BOOLEAN, "Visible" ),
	DEFINE_KEYFIELD( m_bUseScanline, FIELD_BOOLEAN, "UseScanline" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "FizzleTouchingPortals", InputFizzleTouchingPortals ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CTriggerPortalCleanser, DT_TriggerPortalCleanser )
	SendPropBool( SENDINFO( m_bDisabled ) ),
	SendPropBool( SENDINFO( m_bVisible ) ),
	SendPropFloat( SENDINFO( m_flPortalShotTime ) ),
	SendPropBool( SENDINFO( m_bObject1InRange ) ),
	SendPropBool( SENDINFO( m_bObject2InRange ) ),
	SendPropEHandle( SENDINFO( m_hObject1 ) ),
	SendPropEHandle( SENDINFO( m_hObject2 ) ),
	SendPropBool( SENDINFO( m_bUseScanline ) ),
	SendPropBool( SENDINFO( m_bPlayersPassTriggerFilters ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( trigger_portal_cleanser, CTriggerPortalCleanser );

IMPLEMENT_AUTO_LIST( ITriggerPortalCleanserAutoList );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTriggerPortalCleanser::CTriggerPortalCleanser( void )
				: m_bObject1InRange( false ),
				  m_bObject2InRange( false ),
				  m_bVisible( false ),
				  m_bUseScanline( true ),
				  m_bPlayersPassTriggerFilters( true )
{
	m_hObject1 = NULL;
	m_hObject2 = NULL;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTriggerPortalCleanser::Spawn( void )
{
	BaseClass::Spawn();
	Precache();

	m_bClientSidePredicted = true;
	InitTrigger();

	if( s_FizzlerAmbientSoundPlayer == NULL )
	{
		CReliableBroadcastRecipientFilter filter;
		s_FizzlerAmbientSoundPlayer = FizzlerMultiOriginSoundPlayer::Create( filter, FIZZLER_LOOPING_SOUND );
		s_FizzlerAmbientSoundPlayer->SetAbsOrigin( GetAbsOrigin() );
	}

	if( m_bVisible )
	{
		RemoveEffects( EF_NODRAW );

		SetTransmitState( FL_EDICT_PVSCHECK );

		SetThink( &CTriggerPortalCleanser::SearchThink );
		SetNextThink( gpGlobals->curtime + sv_portal_cleanser_think_rate.GetFloat() );

		StartAmbientSounds();
	}

	SetContextThink( &CTriggerPortalCleanser::PlayerPassesTriggerFiltersThink, gpGlobals->curtime + 1.0f, s_szPlayerPassesTriggerFiltersThinkContext );
}


void CTriggerPortalCleanser::Precache( void )
{
	PrecacheScriptSound( FIZZLER_LOOPING_SOUND );
	PrecacheScriptSound( FIZZLER_START_SOUND );
	PrecacheScriptSound( FIZZLER_STOP_SOUND );
	PrecacheParticleSystem( "cleanser_scanline" );
}


void CTriggerPortalCleanser::UpdateOnRemove( void )
{
	StopAmbientSounds();

	BaseClass::UpdateOnRemove();
}


void CTriggerPortalCleanser::Activate( void )
{
	BaseClass::Activate();

	if( m_bVisible )
	{
		StartAmbientSounds();
	}
}


// Creates a base entity with model/physics matching the parameter ent.
// Used to avoid higher level functions on a dissolving entity, which should be inert
// and not react the way it used to (touches, etc).
// Uses simple physics entities declared in physobj.cpp
CBaseEntity* ConvertToDissolvingProp ( CBaseAnimating *pEnt )
{
	CBaseAnimating *pRetVal = NULL;
	int modelindex = pEnt->GetModelIndex();
	const model_t *model = modelinfo->GetModel( modelindex );
	if ( model && modelinfo->GetModelType(model) == mod_brush )
	{
		pRetVal = (CBaseAnimating *) CreateEntityByName( "simple_physics_brush" );
	}
	else
	{
		pRetVal = (CBaseAnimating *) CreateEntityByName( "simple_physics_prop" );
	}

	// Swap out the model for one with animating fizzler effects if it exists
	char const* modelName = STRING( pEnt->GetModelName() );
	char const* newModelName = modelName;
	char fizzlerModelName[MAX_PATH];
	if( swap_model_for_fizzler_fx.GetBool() )
	{
		char const* pPeriod = V_strrchr( modelName, '.' );
		pPeriod = pPeriod ? pPeriod : modelName;
		const int numToWrite = pPeriod - modelName + 1;
		const int numWritten = V_snprintf( fizzlerModelName, numToWrite, modelName );
		Assert( numWritten <= numToWrite && numWritten < ARRAYSIZE( fizzlerModelName ) );
		V_snprintf( fizzlerModelName + numWritten - 1, ARRAYSIZE( fizzlerModelName ) - numWritten, "_fx_fizzler.mdl" );
		newModelName = modelinfo->GetModelIndex( fizzlerModelName ) != -1 ? fizzlerModelName : modelName;
	}

	pRetVal->SetModel( newModelName );
	pRetVal->KeyValue( "model", newModelName );

	pRetVal->SetAbsOrigin( pEnt->GetAbsOrigin() );
	pRetVal->SetAbsAngles( pEnt->GetAbsAngles() );
	pRetVal->Spawn();
	pRetVal->VPhysicsInitNormal( SOLID_VPHYSICS, 0, false );
	pRetVal->m_nSkin = pEnt->m_nSkin;	// Keep the current entity's skin!
	const color24 color = pEnt->GetRenderColor();
	pRetVal->SetRenderColor( color.r, color.g, color.b );

	return pRetVal;
}

void CTriggerPortalCleanser::Touch( CBaseEntity *pOther )
{
	if ( !PassesTriggerFilters( pOther ) )
		return;


	// Check if this possible was a portal gun going through the fizzler
	const bool bIsPortalGun = FClassnameIs( pOther, "weapon_portalgun" );

	if ( pOther->IsPlayer() || bIsPortalGun )
	{
		CPortal_Player *pPlayer = ToPortalPlayer( pOther );

		if( gpGlobals->maxClients > 1 && pPlayer && pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) == NULL )
		{
			return;
		}

		if ( pPlayer || bIsPortalGun )
		{
			CWeaponPortalgun *pPortalgun = NULL;
			if ( pPlayer )
			{
				pPortalgun = dynamic_cast<CWeaponPortalgun*>( pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) );
			}
			else
			{
				pPortalgun = dynamic_cast<CWeaponPortalgun*>( pOther );
			}


			if ( pPortalgun )
			{
				bool bFizzledPortal = false;

				if ( pPortalgun->CanFirePortal1() )
				{
					CProp_Portal *pPortal = pPortalgun->GetAssociatedPortal( false ); //CProp_Portal::FindPortal( pPortalgun->GetLinkageGroupID(), false );

					if ( pPortal && pPortal->IsActive() )
					{
						pPortal->DoFizzleEffect( PORTAL_FIZZLE_KILLED, false );
						pPortal->Fizzle();
						// HACK HACK! Used to make the gun visually change when going through a cleanser!
						pPortalgun->m_fEffectsMaxSize1 = 50.0f;

						bFizzledPortal = true;
					}

					// Cancel portals that are still mid flight
					if ( pPortal && pPortal->GetNextThink( CProp_Portal::s_szDelayedPlacementThinkContext ) > gpGlobals->curtime )
					{
						pPortal->SetContextThink( NULL, gpGlobals->curtime, CProp_Portal::s_szDelayedPlacementThinkContext ); 
						pPortalgun->m_fEffectsMaxSize2 = 50.0f;
						bFizzledPortal = true;
					}
				}

				if ( pPortalgun->CanFirePortal2() )
				{
					CProp_Portal *pPortal = pPortalgun->GetAssociatedPortal( true ); //CProp_Portal::FindPortal( pPortalgun->GetLinkageGroupID(), true );

					if ( pPortal && pPortal->IsActive() )
					{
						pPortal->DoFizzleEffect( PORTAL_FIZZLE_KILLED, false );
						pPortal->Fizzle();
						// HACK HACK! Used to make the gun visually change when going through a cleanser!
						pPortalgun->m_fEffectsMaxSize2 = 50.0f;

						bFizzledPortal = true;
					}

					// Cancel portals that are still mid flight
					if ( pPortal && pPortal->GetNextThink( CProp_Portal::s_szDelayedPlacementThinkContext ) > gpGlobals->curtime )
					{
						pPortal->SetContextThink( NULL, gpGlobals->curtime, CProp_Portal::s_szDelayedPlacementThinkContext ); 
						pPortalgun->m_fEffectsMaxSize2 = 50.0f;
						bFizzledPortal = true;
					}
				}

				if ( bFizzledPortal )
				{
					pPortalgun->SendWeaponAnim( ACT_VM_FIZZLE );
					pPortalgun->EmitSound( "Portal.FizzlerShimmy" );
					pPortalgun->SetLastFiredPortal( 0 );
					pPortalgun->ClearPortalPositions();
					m_OnFizzle.FireOutput( pOther, this );
					if ( pPlayer )
					{
						pPlayer->RumbleEffect( RUMBLE_RPG_MISSILE, 0, RUMBLE_FLAG_RESTART );
					}
				}
			}
		}

		return;
	}

	CBaseAnimating *pBaseAnimating = pOther->GetBaseAnimating();
	CTriggerPortalCleanser::FizzleBaseAnimating( this, pBaseAnimating );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTriggerPortalCleanser::FizzleTouchingPortals( void )
{
	// Now walk through every portal we currently know about and kill it
	Vector vMin, vMax;
	CollisionProp()->WorldSpaceAABB( &vMin, &vMax );

	Vector vBoxCenter = ( vMin + vMax ) * 0.5f;
	Vector vBoxExtents = ( vMax - vMin ) * 0.5f;

	int iPortalCount = CProp_Portal_Shared::AllPortals.Count();
	if( iPortalCount != 0 )
	{
		CProp_Portal **pPortals = CProp_Portal_Shared::AllPortals.Base();
		for( int i = 0; i != iPortalCount; ++i )
		{
			CProp_Portal *pTempPortal = pPortals[i];

			//require that it's active and/or linked?
			if( UTIL_IsBoxIntersectingPortal( vBoxCenter, vBoxExtents, pTempPortal ) )
			{
				// Kill it!
				pTempPortal->DoFizzleEffect( PORTAL_FIZZLE_KILLED );
				pTempPortal->Fizzle();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTriggerPortalCleanser::Enable( void )
{
	BaseClass::Enable();

	FizzleTouchingPortals();

	if( m_bVisible )
	{
		StartAmbientSounds();
	}
}

void CTriggerPortalCleanser::Disable( void )
{
	BaseClass::Disable();

	if( m_bVisible )
	{
		StopAmbientSounds();
	}
}

void CTriggerPortalCleanser::FizzleBaseAnimating( CTriggerPortalCleanser* pFizzler, CBaseAnimating* pBaseAnimating )
{
	if ( pBaseAnimating && !pBaseAnimating->IsDissolving() )
	{
		if ( FClassnameIs( pBaseAnimating, "npc_personality_core" ) )
		{
			pBaseAnimating->OnFizzled();
#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
			g_PortalGameStats.Event_OnFizzled( pBaseAnimating->GetModelIndex(), pBaseAnimating->GetAbsOrigin(), (CPortal_Player *)GetPlayerHoldingEntity( pBaseAnimating )  );
#endif
			return;
		}

		int i = 0;
		while ( g_pszPortalNonCleansable[ i ] )
		{
			if ( FClassnameIs( pBaseAnimating, g_pszPortalNonCleansable[ i ] ) )
			{
				// Don't dissolve non cleansable objects
				return;
			}

			++i;
		}

		// The portal weight box, used for puzzles in the portal mod is differentiated by its name
		// always being 'box'. We use special logic when the cleanser dissolves a box so this is a special output for it.
		if ( pFizzler && pBaseAnimating->NameMatches( "box" ) )
		{
			pFizzler->m_OnDissolveBox.FireOutput( pBaseAnimating, pFizzler );
		}

		Vector vOldVel;
		AngularImpulse vOldAng;
		pBaseAnimating->GetVelocity( &vOldVel, &vOldAng );

		IPhysicsObject* pOldPhys = pBaseAnimating->VPhysicsGetObject();
		CPortal_Player *pPlayer = NULL;

		if ( pOldPhys && ( pOldPhys->GetGameFlags() & FVPHYSICS_PLAYER_HELD ) )
		{
			pPlayer = (CPortal_Player *)GetPlayerHoldingEntity( pBaseAnimating );
			if( pPlayer )
			{
				// Modify the velocity for held objects so it gets away from the player
				pPlayer->ForceDropOfCarriedPhysObjects( pBaseAnimating );

				pPlayer->GetAbsVelocity();
				vOldVel = pPlayer->GetAbsVelocity() + Vector( pPlayer->EyeDirection2D().x * 4.0f, pPlayer->EyeDirection2D().y * 4.0f, -32.0f );
			}
		}

#ifdef PORTAL2
		pBaseAnimating->OnFizzled();
#endif // PORTAL2

#if !defined( _GAMECONSOLE ) && !defined( NO_STEAM )
		g_PortalGameStats.Event_OnFizzled( pBaseAnimating->GetModelIndex(), pBaseAnimating->GetAbsOrigin(), pPlayer );
#endif


		// Swap object with an dissolving physics model to avoid touch logic
		CBaseEntity *pDissolvingObj = ConvertToDissolvingProp( pBaseAnimating );
		if ( pDissolvingObj )
		{
			// Remove old prop, transfer name and children to the new simple prop
			pDissolvingObj->SetName( pBaseAnimating->GetEntityName() );
			UTIL_TransferPoseParameters( pBaseAnimating, pDissolvingObj );
			TransferChildren( pBaseAnimating, pDissolvingObj );
			pDissolvingObj->SetCollisionGroup( COLLISION_GROUP_INTERACTIVE_DEBRIS );
			pBaseAnimating->AddSolidFlags( FSOLID_NOT_SOLID );
			pBaseAnimating->AddEffects( EF_NODRAW );

			if( pFizzler && pFizzler->m_bVisible )
			{
				//Set this as the new vortex object if it is already one
				if( pFizzler->m_bObject1InRange && pBaseAnimating == pFizzler->m_hObject1 )
				{
					pFizzler->m_hObject1 = pDissolvingObj;
				}
				else if( pFizzler->m_bObject2InRange && pBaseAnimating == pFizzler->m_hObject2 )
				{
					pFizzler->m_hObject2 = pDissolvingObj;
				}
			}

			IPhysicsObject* pPhys = pDissolvingObj->VPhysicsGetObject();
			if ( pPhys )
			{
				pPhys->EnableGravity( false );

				Vector vVel = vOldVel;
				AngularImpulse vAng = vOldAng;

				// Dissolving hurts, damp and blur the motion a little
				vVel *= 0.5f;
				vAng.z += 20.0f;

				pPhys->SetVelocity( &vVel, &vAng );
			}

			pBaseAnimating->AddFlag( FL_DISSOLVING );

			CPropWeightedCube *pTwin = UTIL_GetSchrodingerTwin( pBaseAnimating );
			if ( pTwin )
			{
				FizzleBaseAnimating( pFizzler, pTwin );
			}

			UTIL_Remove( pBaseAnimating );
		}

		CBaseAnimating *pDissolvingAnimating = dynamic_cast<CBaseAnimating*>( pDissolvingObj );
		if( pDissolvingAnimating ) 
		{
			if( !V_strcmp( STRING( pDissolvingAnimating->GetModelName() ), STRING( pBaseAnimating->GetModelName() ) ) )
			{
				pDissolvingAnimating->Dissolve( "", gpGlobals->curtime, false, ENTITY_DISSOLVE_NORMAL );
			}
			else
			{
				FizzlerEffects::Create( pDissolvingAnimating );
				pDissolvingAnimating->EmitSound( "Prop.Fizzled" );
			}
		}

		if( pFizzler )
			pFizzler->m_OnDissolve.FireOutput( pBaseAnimating, pFizzler );
	}
}


void CTriggerPortalCleanser::SetPortalShot( void )
{
	m_flPortalShotTime = gpGlobals->curtime;
}

class CFizzlerVortexObjectInfoLess
{
public:
	bool Less( const FizzlerVortexObjectInfo_t& lhs, const FizzlerVortexObjectInfo_t& rhs, void *pContext )
	{
		return lhs.m_flDistanceSq < rhs.m_flDistanceSq;
	}
};

class CleanserVortexTraceEnum : public ICountedPartitionEnumerator
{
public:
	CleanserVortexTraceEnum( CBaseEntity **pList, int listMax, CBaseTrigger *pCleanser );

	virtual IterationRetval_t EnumElement( IHandleEntity *pHandleEntity );
	virtual int GetCount() const;
	bool AddToList( CBaseEntity *pEntity );

private:
	CBaseEntity** m_pList;
	int	m_listMax;
	int	m_count;
	CBaseTrigger *m_pCleanser;
};

CleanserVortexTraceEnum::CleanserVortexTraceEnum( CBaseEntity **pList, int listMax, CBaseTrigger *pCleanser )
	: m_pList( pList ),
	  m_listMax( listMax ),
	  m_count( 0 ),
	  m_pCleanser( pCleanser )
{
}


IterationRetval_t CleanserVortexTraceEnum::EnumElement( IHandleEntity *pHandleEntity )
{
	CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );

	if ( pEntity )
	{
		if ( pEntity != m_pCleanser && ( !m_pCleanser || m_pCleanser->PassesTriggerFilters( pEntity ) ) )
		{
			int i = 0;
			while ( g_pszFizzlingVortexObjects[ i ] )
			{
				//If this object is of importance to the fizzler
				if ( FClassnameIs( pEntity, g_pszFizzlingVortexObjects[ i ] ) )
				{
					if ( !AddToList( pEntity ) )
					{
						return ITERATION_STOP;
					}
					break;
				}

				++i;
			}
		}
	}

	return ITERATION_CONTINUE;
}


int CleanserVortexTraceEnum::GetCount() const
{
	return m_count;
}


bool CleanserVortexTraceEnum::AddToList( CBaseEntity *pEntity )
{
	if( m_count >= m_listMax )
	{
		AssertMsgOnce( 0, "reached enumerated list limit.  Increase limit, decrease radius, or make it so entity flags will work for you" );
		return false;
	}
	m_pList[ m_count ] = pEntity;
	m_count++;

	return true;
}

void CTriggerPortalCleanser::SearchThink( void )
{
	Vector vecCenter = WorldSpaceCenter();
	CCollisionProperty *pCollisionProp = CollisionProp();
	float flVortexRange = sv_portal_cleanser_vortex_distance.GetFloat();

	CUtlSortVector< FizzlerVortexObjectInfo_t, CFizzlerVortexObjectInfoLess > vortexEntsSorted;

	Vector vMins, vMaxs;
	pCollisionProp->WorldSpaceAABB( &vMins, &vMaxs );

	vMins += Vector( -flVortexRange, -flVortexRange, -flVortexRange );
	vMaxs += Vector( flVortexRange, flVortexRange, flVortexRange );

	float flVortexRangeSqr = flVortexRange * flVortexRange;

	//Enumerate all the entities that are within range of this fizzler
	CBaseEntity *pList[ 32 ];
	CleanserVortexTraceEnum vortexEnum( pList, ARRAYSIZE( pList ), this );
	::partition->EnumerateElementsInBox( PARTITION_ENGINE_NON_STATIC_EDICTS, vMins, vMaxs, false, &vortexEnum );
	int count = vortexEnum.GetCount();

	for ( int i = 0; i < count; i++ )
	{
		CBaseEntity *pEntity = pList[i];

		if ( pEntity )
		{
			//Add this object to the list
			FizzlerVortexObjectInfo_t vortexObjectInfo;
			vortexObjectInfo.m_flDistanceSq = pCollisionProp->CalcSqrDistanceFromPoint( pEntity->WorldSpaceCenter() );
			vortexObjectInfo.m_hEnt = pEntity;
			vortexEntsSorted.InsertNoSort( vortexObjectInfo );
		}
	}

	//Sort the list after all the objects have been inserted into it
	vortexEntsSorted.RedoSort( true );

	ClearVortexObjects();

	int sortedObjCount = vortexEntsSorted.Count();
	for( int i = 0; i < sortedObjCount; ++i )
	{
		int iIndex = -1;
		if( IsCloserThanExistingObjects( vortexEntsSorted[i], iIndex ) )
		{
			m_VortexObjects[iIndex].m_flDistanceSq = vortexEntsSorted[i].m_flDistanceSq;
			m_VortexObjects[iIndex].m_hEnt = vortexEntsSorted[i].m_hEnt;
		}
	}

	if( m_VortexObjects[0].m_flDistanceSq < flVortexRangeSqr )
	{
		m_bObject1InRange = true;
		m_hObject1 = m_VortexObjects[0].m_hEnt;
	}
	else
	{
		m_bObject1InRange = false;
	}

	if( m_VortexObjects[1].m_flDistanceSq < flVortexRangeSqr )
	{
		m_bObject2InRange = true;
		m_hObject2 = m_VortexObjects[1].m_hEnt;
	}
	else
	{
		m_bObject2InRange = false;
	}

	//Debugging
	if( debug_portal_cleanser_search_box.GetBool() )
	{
		NDebugOverlay::Box( vec3_origin, vMins, vMaxs, 255, 0, 0, 64, sv_portal_cleanser_think_rate.GetFloat() );

		if( m_bObject1InRange )
		{
			NDebugOverlay::Line( vecCenter, m_hObject1->WorldSpaceCenter(), 0, 255, 0, true, sv_portal_cleanser_think_rate.GetFloat() );
		}

		if( m_bObject2InRange )
		{
			NDebugOverlay::Line( vecCenter, m_hObject2->WorldSpaceCenter(), 0, 0, 255, true, sv_portal_cleanser_think_rate.GetFloat() );
		}
	}

	SetNextThink( gpGlobals->curtime + sv_portal_cleanser_think_rate.GetFloat() );
}

void CTriggerPortalCleanser::ClearVortexObjects( void )
{
	//Init the vortex objects
	for( int i = 0; i < FIZZLER_VORTEX_COUNT_MAX; ++i )
	{
		m_VortexObjects[i].m_flDistanceSq = FLT_MAX;
		m_VortexObjects[i].m_hEnt = NULL;
	}
}


bool CTriggerPortalCleanser::IsCloserThanExistingObjects( const FizzlerVortexObjectInfo_t &info, int &iIndex )
{
	for( int i = 0; i < FIZZLER_VORTEX_COUNT_MAX; ++i )
	{
		if( info.m_flDistanceSq <= m_VortexObjects[i].m_flDistanceSq )
		{
			iIndex = i;
			return true;
		}
	}

	return false;
}


void CTriggerPortalCleanser::StartAmbientSounds( void )
{
	CPASFilter filter( GetAbsOrigin() );
	EmitSound( filter, entindex(), FIZZLER_START_SOUND, &GetAbsOrigin() );
}


void CTriggerPortalCleanser::StopAmbientSounds( void )
{
	CPASFilter filter( GetAbsOrigin() );
	EmitSound( filter, entindex(), FIZZLER_STOP_SOUND, &GetAbsOrigin() );
}


void CTriggerPortalCleanser::PlayerPassesTriggerFiltersThink( void )
{
	for( int i = 1; i != gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if( pPlayer && pPlayer->IsAlive() )
		{
			m_bPlayersPassTriggerFilters = PassesTriggerFilters( pPlayer );
			SetContextThink( NULL, TICK_NEVER_THINK, s_szPlayerPassesTriggerFiltersThinkContext ); //never test again
			return;
		}
	}

	SetContextThink( &CTriggerPortalCleanser::PlayerPassesTriggerFiltersThink, gpGlobals->curtime + 1.0f, s_szPlayerPassesTriggerFiltersThinkContext );
}
