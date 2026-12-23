#include "cbase.h"
#include "asw_weapon.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "in_buttons.h"
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"
#include "asw_weapon_parse.h"
#include "util_shared.h"
#include "asw_inventory_manager.h"
#include "asw_weapon_shared.h"
#include "asw_persistent_items.h"
#include "asw_gamerules.h"
#include "asw_info_weapon_drop_spot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define WEAPON_PUSHAWAY_FORCE 175.0f


void* SendProxy_SendASWLocalWeaponDataTable( const SendProp *pProp, const void *pStruct, const void *pVarData, CSendProxyRecipients *pRecipients, int objectID )
{
	// Get the weapon entity
	CASW_Weapon *pWeapon = (CASW_Weapon*)pVarData;
	if ( pWeapon )
	{
		// Only send this chunk of data to the commander of the marine carrying this weapon
		CASW_Player *pPlayer = pWeapon->GetCommander();
		if ( pPlayer )
		{
			pRecipients->SetOnly( pPlayer->GetClientIndex() );
		}
		else
		{
			pRecipients->ClearAllRecipients();
		}
	}
	
	return (void*)pVarData;
}
REGISTER_SEND_PROXY_NON_MODIFIED_POINTER( SendProxy_SendASWLocalWeaponDataTable );


//-----------------------------------------------------------------------------
// Purpose: Only send to local player if this weapon is the active weapon and this marine is the active marine
// Input  : *pStruct - 
//			*pVarData - 
//			*pRecipients - 
//			objectID - 
// Output : void*
//-----------------------------------------------------------------------------
void* SendProxy_SendASWActiveLocalWeaponDataTable( const SendProp *pProp, const void *pStruct, const void *pVarData, CSendProxyRecipients *pRecipients, int objectID )
{
	// Get the weapon entity
	CASW_Weapon *pWeapon = (CASW_Weapon*)pVarData;
	if ( pWeapon )
	{
		// Only send this chunk of data to the commander of the marine carrying this weapon
		CASW_Player *pPlayer = pWeapon->GetCommander();
		if ( pPlayer && pPlayer->GetMarine() == pWeapon->GetOwner() )
		{
			pRecipients->SetOnly( pPlayer->GetClientIndex() );
		}
		else
		{
			pRecipients->ClearAllRecipients();
		}
	}

	return (void*)pVarData;
}
REGISTER_SEND_PROXY_NON_MODIFIED_POINTER( SendProxy_SendASWActiveLocalWeaponDataTable );

LINK_ENTITY_TO_CLASS( asw_weapon, CASW_Weapon );

BEGIN_NETWORK_TABLE_NOBASE( CASW_Weapon, DT_ASWLocalWeaponData )
	SendPropIntWithMinusOneFlag( SENDINFO(m_iClip1 ), 9 ),
	SendPropIntWithMinusOneFlag( SENDINFO(m_iClip2 ), 9 ),
	SendPropInt( SENDINFO(m_iPrimaryAmmoType ), 8 ),
	SendPropInt( SENDINFO(m_iSecondaryAmmoType ), 8 ),

	SendPropFloat(SENDINFO(m_fReloadStart)),
	SendPropFloat(SENDINFO(m_fFastReloadStart)),
	SendPropFloat(SENDINFO(m_fFastReloadEnd)),
END_NETWORK_TABLE()

BEGIN_NETWORK_TABLE_NOBASE( CASW_Weapon, DT_ASWActiveLocalWeaponData )
	SendPropTime( SENDINFO( m_flNextPrimaryAttack ) ),
	SendPropTime( SENDINFO( m_flNextSecondaryAttack ) ),
	SendPropInt( SENDINFO( m_nNextThinkTick ) ),
	SendPropTime( SENDINFO( m_flTimeWeaponIdle ) ),
END_NETWORK_TABLE()

IMPLEMENT_SERVERCLASS_ST(CASW_Weapon, DT_ASW_Weapon)
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),	
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),	
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude( "DT_ServerAnimationData" , "m_flCycle" ),	
	SendPropExclude( "DT_AnimTimeMustBeFirst" , "m_flAnimTime" ),
	SendPropBool(SENDINFO(m_bIsFiring)),
	SendPropBool(SENDINFO(m_bInReload)),
	SendPropBool( SENDINFO( m_bIsIdentified ) ),	
	SendPropExclude( "DT_BaseCombatWeapon", "LocalWeaponData" ),
	SendPropExclude( "DT_BaseCombatWeapon", "LocalActiveWeaponData" ),
	SendPropDataTable("ASWLocalWeaponData", 0, &REFERENCE_SEND_TABLE(DT_ASWLocalWeaponData), SendProxy_SendASWLocalWeaponDataTable ),
	SendPropDataTable("ASWActiveLocalWeaponData", 0, &REFERENCE_SEND_TABLE(DT_ASWActiveLocalWeaponData), SendProxy_SendASWActiveLocalWeaponDataTable ),
	SendPropArray3	( SENDINFO_ARRAY3( m_iCrits ), SendPropInt( SENDINFO_ARRAY( m_iCrits ), ASW_MAX_STORED_CRITS, SPROP_UNSIGNED ) ),
	SendPropFloat(SENDINFO(m_fLastStoredCrit)),
	SendPropInt( SENDINFO(m_iAssignedToPlayer )),
	SendPropFloat(SENDINFO(m_fAssignedPickupDenyTime)),
END_SEND_TABLE()

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon )
	DEFINE_FIELD(m_iEquipmentListIndex, FIELD_INTEGER),
	DEFINE_FIELD( m_bShotDelayed,	FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flDelayedFire,	FIELD_TIME ),	
	DEFINE_FIELD( m_fReloadStart, FIELD_TIME ),
	DEFINE_FIELD( m_fFastReloadStart, FIELD_TIME ),
	DEFINE_FIELD( m_fFastReloadEnd, FIELD_TIME ),
	DEFINE_FIELD( m_flDelayedPushAway, FIELD_TIME ),
	DEFINE_FIELD( m_iPushAwayCount, FIELD_INTEGER ),
	DEFINE_FIELD( m_bWasAsleep, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iBurstShotsRemaining, FIELD_INTEGER ),
	DEFINE_FIELD( m_bPlayDropSound, FIELD_BOOLEAN ),
	DEFINE_ARRAY( m_iCrits, FIELD_INTEGER, ASW_MAX_STORED_CRITS ), //m_AmmoCount.Set(ASW_BAG_SLOT_RIFLE, 5);
	DEFINE_FIELD( m_fLastStoredCrit, FIELD_TIME ),
	DEFINE_OUTPUT( m_OnPickup, "OnPickup" ),
	DEFINE_OUTPUT( m_OnDrop, "OnDrop" ),
END_DATADESC()

ConVar asw_weapon_safety_hull("asw_weapon_safety_hull", "0", FCVAR_CHEAT, "Size of hull used to check for AI shots going too near a friendly");
ConVar asw_item_spawn_flip_time( "asw_item_spawn_flip_time", "0.85f", FCVAR_CHEAT | FCVAR_REPLICATED, "The time it take for an item to fly through the air and land when spawning" );
extern ConVar asw_debug_alien_damage;
extern ConVar sv_gravity;

CASW_Weapon::CASW_Weapon()
{
	SetPredictionEligible(true);
	m_iEquipmentListIndex = -1;

	m_fMinRange1	= 0;
	m_fMaxRange1	= 1024;
	m_fMinRange2	= 0;
	m_fMaxRange2	= 1024;
	
	m_bShotDelayed = 0;
	m_flDelayedFire = 0;
	m_fReloadClearFiringTime = 0;

	m_flDamage		= 1;
	m_flFireRate	= 0.1;
	m_flReloadTime	= 1.0;
	m_flReloadFailTime = 1.0;
	m_iNumPellets	= 1;
	m_iMaxClip1		= 1;
	m_iBurstShotsRemaining = 0;

	m_flBurnDamage		= 0;
	m_flBurnDuration	= 0;

	m_pPlayerWeaponModel = NULL;
	m_pWorldWeaponModel = NULL;

	m_bSpawnDelayDenyPickup = true;
	m_bIsSpawnFlipping = false;
	m_vecSpawnFlipStartPos = Vector( 0, 0, 0 );
	m_vecSpawnFlipEndPos = Vector( 0, 0, 0 );
	m_WeaponDropReserveEnt = NULL;

	m_bIsIdentified = false;
	m_bASWIsMeleeWeapon = false;
}


CASW_Weapon::~CASW_Weapon()
{

}

int CASW_Weapon::WeaponRangeAttack1Condition( float flDot, float flDist )
{
	if (!IsOffensiveWeapon())
		return	COND_NO_WEAPON;	// make sure the AI doesn't try to attack with this

 	if ( UsesPrimaryAmmo() && !HasPrimaryAmmo() )
 	{
 		return COND_NO_PRIMARY_AMMO;
 	}
 	else if ( flDist < m_fMinRange1) 
 	{
 		return COND_TOO_CLOSE_TO_ATTACK;
 	}
 	else if (flDist > m_fMaxRange1) 
 	{
 		return COND_TOO_FAR_TO_ATTACK;
 	}

 	return COND_CAN_RANGE_ATTACK1;
}

void CASW_Weapon::MarineDropped(CASW_Marine* pMarine)
{
	ClearIsFiring();

	m_OnDrop.FireOutput( pMarine, pMarine );

	if ( ASWInventoryManager() && pMarine )
	{
		ASWInventoryManager()->PreItemDestroy( pMarine->GetCommander(), this );
	}
}

int	CASW_Weapon::UpdateTransmitState()
{	
	return SetTransmitState( FL_EDICT_ALWAYS );
}

int CASW_Weapon::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	// asw temp
	return FL_EDICT_ALWAYS;
}

bool CASW_Weapon::ShouldAlienFlinch(CBaseEntity *pAlien, const CTakeDamageInfo &info)
{
	if ( !GetWeaponInfo() )
		return false;
	float fFlinchChance = GetWeaponInfo()->m_fFlinchChance;
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(GetOwner());
	if (asw_debug_alien_damage.GetBool())
		Msg("BaseFlinch chance %f ", fFlinchChance);
	if ( pMarine && pMarine->GetMarineProfile() && pMarine->GetMarineProfile()->GetMarineClass() == MARINE_CLASS_SPECIAL_WEAPONS )
	{
		// this is a special weapons marine, so we need to add our flinch bonus onto it
		fFlinchChance += GetWeaponInfo()->m_fStoppingPowerFlinchBonus * 1.0f; //MarineSkills()->GetSkillBasedValueByMarine(pMarine, ASW_MARINE_SKILL_STOPPING_POWER);
		if (asw_debug_alien_damage.GetBool())
			Msg("Boosted by specialweaps to %f ", fFlinchChance);
	}

	if (pAlien)
	{
		int iHealth = pAlien->GetHealth();
		int iDamage = info.GetDamage();
		float fAlienHealth = float(iHealth + iDamage) / float(pAlien->GetMaxHealth());
		fFlinchChance *= fAlienHealth;
		if (asw_debug_alien_damage.GetBool())
			Msg("adjusted by alien health (%f) to %f ", fAlienHealth, fFlinchChance);
	}

	float f = random->RandomFloat();
	bool bResult = ( f < fFlinchChance);
	if (asw_debug_alien_damage.GetBool())
		Msg("random float is %f shouldflinch = %d\n", f, bResult);
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose: Weapons ignore other weapons when LOS tracing
//-----------------------------------------------------------------------------
class CASWWeaponLOSFilter : public CTraceFilterSkipTwoEntities
{
	DECLARE_CLASS( CASWWeaponLOSFilter, CTraceFilterSkipTwoEntities );
public:
	CASWWeaponLOSFilter::CASWWeaponLOSFilter( IHandleEntity *pHandleEntity, IHandleEntity *pHandleEntity2, int collisionGroup ) :
		CTraceFilterSkipTwoEntities( pHandleEntity, pHandleEntity2, collisionGroup )
	{
	}
	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		CBaseEntity *pEntity = (CBaseEntity *)pServerEntity;

		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_WEAPON )
			return false;

		return BaseClass::ShouldHitEntity( pServerEntity, contentsMask );
	}
};

//-----------------------------------------------------------------------------
// Purpose: Check the weapon LOS for an owner at an arbitrary position
//			If bSetConditions is true, LOS related conditions will also be set
//-----------------------------------------------------------------------------
bool CASW_Weapon::WeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
{
	bool bHasLOS = BaseClass::WeaponLOSCondition(ownerPos, targetPos, bSetConditions);

	// if the weapon has LOS, then do another wider trace to check we don't hit any friendlies
	//   this is to stop the AI marines shooting way too close to other marines, which stops the player thinking about positioning so much
	if (bHasLOS && GetOwner() && asw_weapon_safety_hull.GetFloat() > 0)
	{
		CAI_BaseNPC* npcOwner = GetOwner()->MyNPCPointer();	
		Vector vecRelativeShootPosition;
		VectorSubtract( npcOwner->Weapon_ShootPosition(), npcOwner->GetAbsOrigin(), vecRelativeShootPosition );	// Find its relative shoot position
		Vector barrelPos = ownerPos + vecRelativeShootPosition;	
		CASWWeaponLOSFilter traceFilter( GetOwner(), npcOwner->GetEnemy(), COLLISION_GROUP_BREAKABLE_GLASS );	// Use the custom LOS trace filter
		trace_t tr;
		UTIL_TraceHull( barrelPos, targetPos, Vector(-asw_weapon_safety_hull.GetFloat(), -asw_weapon_safety_hull.GetFloat(), -asw_weapon_safety_hull.GetFloat()),
						Vector(asw_weapon_safety_hull.GetFloat(), asw_weapon_safety_hull.GetFloat(), asw_weapon_safety_hull.GetFloat()),	MASK_SHOT, &traceFilter, &tr );

		if ( tr.fraction == 1.0 || tr.m_pEnt == npcOwner->GetEnemy() )	
			return true;

		// if a friendly is in the way, then we report failure
		CBaseCombatCharacter *pBCC = ToBaseCombatCharacter( tr.m_pEnt );
		if ( pBCC ) 
		{
			if ( npcOwner->IRelationType( pBCC ) == D_HT )
				return true;

			if ( bSetConditions )
			{
				npcOwner->SetCondition( COND_WEAPON_BLOCKED_BY_FRIEND );
			}
			return false;
		}
	}

	return bHasLOS;
}

bool CASW_Weapon::DestroyIfEmpty( bool bDestroyWhenActive, bool bCheckSecondaryAmmo )
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return false;

	bool bActive = (pMarine->GetActiveASWWeapon() == this);
	if ( bActive && !bDestroyWhenActive )
		return false;

	if ( bCheckSecondaryAmmo && (m_iClip2 || pMarine->GetAmmoCount(m_iSecondaryAmmoType) > 0) )
		return false;

	if ( !m_iClip1 && pMarine->GetAmmoCount(m_iPrimaryAmmoType) <= 0)
	{
#ifndef CLIENT_DLL
		return DestroyHeldItem();
#endif
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Destroys the item and removes it from the player's inventory.
//-----------------------------------------------------------------------------
bool CASW_Weapon::DestroyHeldItem( void )
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return false;

	bool bThisActive = (pMarine && pMarine->GetActiveWeapon() == this);
	pMarine->Weapon_Detach(this);
	if (bThisActive)
		pMarine->SwitchToNextBestWeapon(NULL);

	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
	}

	if ( ASWInventoryManager() )
	{
		ASWInventoryManager()->PreItemDestroy( pMarine->GetCommander(), this );
	}
	
	Kill();
	return true;
}

void CASW_Weapon::PlayLootDropSound()
{
	if ( m_bPlayDropSound )
	{
		CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
		if ( pItem )
		{
			for ( int i = 0; i < ASW_MAX_PLAYERS; i++ )
			{
				CBasePlayer *pPlayer = UTIL_PlayerByIndex( i + 1 );
				// no player?  don't play a sound
				if ( !pPlayer )
					continue;

				// find the player's marine
				CASW_Player *pASWPlayer = assert_cast<CASW_Player*>(pPlayer);
				if ( !pASWPlayer )
					continue;

				CASW_Marine* pMarine = pASWPlayer->GetMarine();

				const char *soundbase = GetWeaponInfo()->m_szLootDropSound;
				char soundname[128];
				// if this marine can use this item, play a different sound for him
				if ( pMarine && pItem->IsUsableByMarineClass( pMarine ) )
				{
					Q_snprintf(soundname, sizeof(soundname), "%s%s", soundbase, "_usable" );
				}
				else
				{
					Q_snprintf(soundname, sizeof(soundname), "%s", soundbase );
				}

				CSingleUserRecipientFilter localfilter( pPlayer );
				localfilter.MakeReliable();
				EmitSound( localfilter, entindex(), soundname );
			}
		}

		m_bPlayDropSound = false;
	}
}

void CASW_Weapon::DefaultTouch( CBaseEntity *pOther )
{

	BaseClass::DefaultTouch( pOther );
}

void CASW_Weapon::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	BaseClass::VPhysicsCollision( index, pEvent );

	if ( m_iPushAwayCount > 3 || gpGlobals->curtime < m_flDelayedPushAway )
	{
		// Pushed away recently or too many times total
		return;
	}

	IPhysicsObject *pOtherPhys = pEvent->pObjects[!index];

	CBaseEntity *pOther = static_cast<CBaseEntity *>(pOtherPhys->GetGameData());

	CASW_Weapon *pOtherWeapon = dynamic_cast<CASW_Weapon*>( pOther );

	// Don't need to do anything if it's being held or touching something other than another weapon
	if ( !pOtherWeapon || pOtherWeapon->IsBeingCarried() || IsBeingCarried() )
	{
		return;
	}

	IPhysicsObject *pWeaponPhys = VPhysicsGetObject();

	if ( pWeaponPhys )
	{
		// Get a lateral impulse
		Vector vVelocityImpulse = GetAbsOrigin() - pOther->GetAbsOrigin();

		bool bAbove = ( vVelocityImpulse.z > 0.0f );

		if ( vVelocityImpulse.Length2DSqr() < 100.0f )
		{
			// We have to go some direction if it's mostly above
			vVelocityImpulse.x = 1.0f;
			vVelocityImpulse.y = 1.0f;
			vVelocityImpulse.z = bAbove ? 1.0f : 0.0f;
		}
		else
		{
			vVelocityImpulse.z = bAbove ? 5.0f : 0.0f;
		}

		VectorNormalize( vVelocityImpulse );

		vVelocityImpulse *= WEAPON_PUSHAWAY_FORCE;
		pWeaponPhys->AddVelocity( &vVelocityImpulse, NULL );

		// Allow next pushaway at a slightly random interval
		m_flDelayedPushAway = gpGlobals->curtime + RandomFloat( 0.5, 1.0f );
		m_iPushAwayCount++;
	}
}

//====================================================================================
// FALL TO GROUND
//====================================================================================
//-----------------------------------------------------------------------------
// Purpose: Setup for the fall
//-----------------------------------------------------------------------------
void CASW_Weapon::FallInit( void )
{
	// we set the model, skin and movetype in the spawn function 
	// (after it called to the baseclass and after we get the weapon data from the ScriptCreatedItem)
	VPhysicsDestroyObject();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_TRIGGER );

	SetPickupTouch();
}

//-----------------------------------------------------------------------------
// Purpose: Drop/throw the weapon with the given velocity.
//-----------------------------------------------------------------------------
void CASW_Weapon::Drop( const Vector &vecVelocity )
{
	if ( WeaponShouldProvideAttributes() )
	{
		IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
		if ( pOwnerAttribInterface )
		{
			pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
		}
	}

	StopAnimation();
	StopFollowingEntity( );
	SetMoveType( MOVETYPE_NOCLIP );

	m_iState = WEAPON_NOT_CARRIED;
	RemoveEffects( EF_NODRAW );

	SetGroundEntity( NULL );
	SetTouch(NULL);
	SetSolidFlags( 0 );

	m_iPushAwayCount = 0;

	if ( GetOwner() )
		SetAbsOrigin( GetOwner()->GetAbsOrigin() + Vector( 0, 0, 16 ) );
	
	Vector vecDropPos;
	ASWGameRules()->GetDropPositionForSpawnedItem( this, GetAbsOrigin(), 20.0f, &vecDropPos );
	StartSpawnFlipping( GetAbsOrigin(), vecDropPos, 0.5f );

	//SetNextThink( gpGlobals->curtime + 1.0f );
	SetOwnerEntity( NULL );
	SetOwner( NULL );
	SetModel( GetWorldModel() );
	m_nSkin	= GetWorldModelSkin();
}


// player has used this item
void CASW_Weapon::ActivateUseIcon(CASW_Player* pPlayer)
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	pMarine->TakeWeaponPickup(this);
}

//-----------------------------------------------------------------------------
// Is anyone carrying it?
//-----------------------------------------------------------------------------
bool CASW_Weapon::IsBeingCarried() const
{
	return ( GetOwner() != NULL );
}

void CASW_Weapon::StartSpawnFlipping( Vector vecStart, Vector vecEnd, float flDuration )
{
	// create the reserve entity so no other weapons try to land here while we are flipping
	CInfoWeaponReserveSpot *pSpot = (CInfoWeaponReserveSpot *)CreateEntityByName( "info_weapon_drop_spot" );	
	if ( pSpot )
	{
		pSpot->SetAbsOrigin( vecEnd );
		DispatchSpawn( pSpot );
		m_WeaponDropReserveEnt = pSpot;
	}

	SetSpawnFlipStartPos( vecStart );
	SetSpawnFlipEndPos( vecEnd );

	m_bPlayDropSound = true;

	m_flSpawnFlipStartTime = gpGlobals->curtime;
	m_flSpawnFlipEndTime = gpGlobals->curtime + flDuration;
	SetContextThink( &CASW_Weapon::SpawnFlipThink, gpGlobals->curtime, s_pWeaponSpawnFlipThink );

	QAngle angVel( 0, random->RandomFloat ( 200, 400 ), 0 );
	SetLocalAngularVelocity( angVel );

	m_bIsSpawnFlipping = true;
}

// this is the think that flips the weapon into the world when it is spawned
void CASW_Weapon::SpawnFlipThink()
{
	// we are still flagged as spawn flipping in the air
	if ( m_bIsSpawnFlipping == false )
	{
		// if we are still flagged  as not being pick-up-able, but 2 seconds have expired, just make it pick-up-able
		if ( m_bSpawnDelayDenyPickup && m_flSpawnFlipStartTime + 2.0f <= gpGlobals->curtime )
		{
			SetContextThink( NULL, 0, s_pWeaponSpawnFlipThink );
			m_bSpawnDelayDenyPickup = false;
		}
		else
		{
			// we get here if we spawned, but haven't started spawn flipping yet, please try again!
			SetContextThink( &CASW_Weapon::SpawnFlipThink, gpGlobals->curtime, s_pWeaponSpawnFlipThink );
		}			
		return;
	}

	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>(GetAttributeContainer()->GetItem());
	if ( !pItem || !pItem->IsValid() )
		return;

	// when we should hit the ground
	float flEndTime = m_flSpawnFlipEndTime + (0.04 * pItem->GetItemQuality());

	// the total time it takes for us to flip
	float flFlipTime = flEndTime - m_flSpawnFlipStartTime;
	float flFlipProgress = ( gpGlobals->curtime - m_flSpawnFlipStartTime ) / flFlipTime;
	flFlipProgress = clamp( flFlipProgress, 0.0f, 1.0f );
	
	// double gravity, it looks more satisfying
	float flGravity = sv_gravity.GetFloat() * 2;
	
	float flInitialZVelocity = (m_vecSpawnFlipEndPos.z - m_vecSpawnFlipStartPos.z)/flFlipTime + (flGravity/2) * flFlipTime;
	float flZVelocity = flInitialZVelocity - flGravity * (gpGlobals->curtime - m_flSpawnFlipStartTime);

	float flXDiff = (m_vecSpawnFlipEndPos.x - m_vecSpawnFlipStartPos.x) / flFlipTime;
	float flYDiff = (m_vecSpawnFlipEndPos.y - m_vecSpawnFlipStartPos.y) / flFlipTime;

	Vector vecVelocity( flXDiff, flYDiff, flZVelocity );

	SetAbsVelocity( vecVelocity );

	// angular velocity
	QAngle angCurAngVel = GetLocalAngularVelocity();
	float flXAngDiff = 360 / flFlipTime;
	// keep the Y angular velocity that was given to it at the start (it's random)
	SetLocalAngularVelocity( QAngle( flXAngDiff, angCurAngVel.y, 0 ) );

	if ( flFlipProgress >= 1.0f )
	{
		// remove the entity that we placed down to reserve our drop spot for us
		if ( m_WeaponDropReserveEnt.Get() )
		{
			UTIL_Remove( m_WeaponDropReserveEnt.Get() );
			m_WeaponDropReserveEnt = NULL;
		}

		Vector vecVelStop( 0,0,0 );
		SetAbsVelocity( vecVelStop );

		SetAbsOrigin( m_vecSpawnFlipEndPos );

		QAngle angVel( 0, 0, 0 );
		SetLocalAngularVelocity( angVel );
		// get the current angles of the item so we can use them to determine the final angles
		QAngle angPrevAngles = GetAbsAngles();
		float flYAngles = angPrevAngles.y;
		QAngle angFlat( 0, flYAngles, 0 );
		SetAbsAngles( angFlat );

		SetContextThink( NULL, 0, s_pWeaponSpawnFlipThink );
		// clear the deny bool so it can be picked up
		m_bSpawnDelayDenyPickup = false;

		PlayLootDropSound();
		return;
	}

	SetContextThink( &CASW_Weapon::SpawnFlipThink, gpGlobals->curtime, s_pWeaponSpawnFlipThink );
}

bool CASW_Weapon::IsCarriedByLocalPlayer()
{
	if ( engine->IsDedicatedServer() )
		return false;

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwner() );
	return ( pMarine && pMarine->IsInhabited() && pMarine->GetCommander() == UTIL_GetListenServerHost() );
}

void CASW_Weapon::InitWeaponVisibility()
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwner() );
	if ( pMarine && pMarine->GetActiveWeapon() == this )
	{
		SetWeaponVisible( true );
	}
	else
	{
		SetWeaponVisible( false );
	}
}

void CASW_Weapon::BecomeStoreItem()
{
	AddEffects( EF_NODRAW );
	SetTouch( NULL );
	SetThink( NULL );
	SetAbsVelocity( vec3_origin );
	RemoveSolidFlags( FSOLID_TRIGGER );
	RemoveEffects( EF_ITEM_BLINK );
	VPhysicsDestroyObject();
}

// hides bodyparts as requested by this item
void CASW_Weapon::HideMarineBodyGroups()
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( GetOwner() );
	if ( !pMarine )
		return;

	CASWScriptCreatedItem *pItem = static_cast<CASWScriptCreatedItem*>( GetAttributeContainer()->GetItem() );
	if ( pItem )
	{
		for ( int k = 0; k < HIDDEN_BODYGROUPS_PER_ITEM; k++ )
		{
			const char *pszHiddenBodyGroup = pItem->GetHiddenBodyGroup( k );
			if ( pszHiddenBodyGroup )
			{
				int index = pMarine->FindBodygroupByName( pszHiddenBodyGroup );
				if ( index >= 0 )
				{
					pMarine->SetBodygroup( index, 1 );
				}
			}
		}
	}
}