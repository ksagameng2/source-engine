#include "cbase.h"
#include "asw_pickup_money.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "Sprite.h"
#include "SpriteTrail.h"
#include "asw_game_resource.h"
#include "asw_marine_resource.h"
#include "asw_gamerules.h"
#include "cvisibilitymonitor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ITEM_PICKUP_BOX_BLOAT_MONEY		38

#define PICKUP_MODEL  "models/items/aliendrop/aliendrop.mdl"

#define PICKUP_MONEY_VISIBILITY_RANGE 500.0f


int CASW_Pickup_Crystal::m_nTrailSprite = 0;

IMPLEMENT_SERVERCLASS_ST(CASW_Pickup_Crystal, DT_ASW_Pickup_Money)
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( asw_pickup_random, CASW_Pickup_Crystal );
LINK_ENTITY_TO_CLASS( asw_pickup_money, CASW_Pickup_Crystal );
LINK_ENTITY_TO_CLASS( asw_pickup_health, CASW_Pickup_Crystal );
LINK_ENTITY_TO_CLASS( asw_pickup_power, CASW_Pickup_Crystal );

PRECACHE_REGISTER( asw_pickup_money );

ConVar asw_money_friction( "asw_money_friction", "-0.5f", FCVAR_CHEAT );
ConVar asw_money_gravity( "asw_money_gravity", "1.0f", FCVAR_CHEAT );
ConVar asw_money_elasticity( "asw_money_elasticity", "0.6f", FCVAR_CHEAT );
ConVar asw_money_pickup_value( "asw_money_pickup_value", "5", FCVAR_CHEAT );
ConVar asw_health_drop( "asw_health_drop", "0", FCVAR_CHEAT );
ConVar asw_power_drop( "asw_power_drop", "1", FCVAR_CHEAT );
ConVar asw_health_pickup_value( "asw_health_pickup_value" , "3", FCVAR_CHEAT );
ConVar asw_health_drop_percent( "asw_health_drop_percent", ".15", FCVAR_CHEAT );
ConVar asw_power_pickup_value( "asw_power_pickup_value" , "1", FCVAR_CHEAT );
ConVar asw_power_drop_percent( "asw_power_drop_percent", ".15", FCVAR_CHEAT );


CASW_Pickup_Crystal::CASW_Pickup_Crystal()
{
	m_flCanPickupMaxTime = 0;
	m_bSpawnDelayDenyPickup = true;
}

CASW_Pickup_Crystal::~CASW_Pickup_Crystal()
{

}

void CASW_Pickup_Crystal::Spawn( void )
{

	BaseClass::Spawn();

	float flHealthChance = RandomFloat(0, 1);
	float flPowerChance = RandomFloat(0, 1);
	SetModel( PICKUP_MODEL );

	if ( FClassnameIs(this, "asw_pickup_random" ) )
	{
		if ( flHealthChance < asw_health_drop_percent.GetFloat() && asw_health_drop.GetBool() == 1 )
		{
			m_nSkin = 1;
			m_nCrystalType = kTYPE_HEALTH;
			SetName( MAKE_STRING( "pickup_health" ) );
		}
		else if ( flPowerChance < asw_power_drop_percent.GetFloat() && asw_power_drop.GetBool() == 1 )
		{
			m_nSkin = 2;
			m_nCrystalType = kTYPE_POWER;
			SetName( MAKE_STRING( "pickup_power" ) );
		}
		else
		{
			m_nSkin = 0;
			m_nCrystalType = kTYPE_MONEY;
			SetName( MAKE_STRING( "pickup_money" ) );
		}
	}
	else if ( FClassnameIs(this, "asw_pickup_money" ) )
	{
		m_nSkin = 0;
		m_nCrystalType = kTYPE_MONEY;
		SetName( MAKE_STRING( "pickup_money" ) );
	}
	else if ( FClassnameIs(this, "asw_pickup_health" ) )
	{
		m_nSkin = 1;
		m_nCrystalType = kTYPE_HEALTH;
		SetName( MAKE_STRING( "pickup_health" ) );
	}
	else if ( FClassnameIs(this, "asw_pickup_power" ) )
	{
		m_nSkin = 2;
		m_nCrystalType = kTYPE_POWER;
		SetName( MAKE_STRING( "pickup_power" ) );
	}

	// This will make them not collide with the player, but will collide
	// against other items + weapons
	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	CollisionProp()->UseTriggerBounds( true, ITEM_PICKUP_BOX_BLOAT_MONEY );
	SetTouch(&CASW_Pickup_Crystal::ItemTouch);

	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );
	// Tumble in air
	QAngle vecAngVelocity( 0, random->RandomFloat( -100, 100 ), 0 );
	SetLocalAngularVelocity( vecAngVelocity );
	
	//CreateEffects();
	SetGravity( asw_money_gravity.GetFloat() );
	SetFriction( asw_money_friction.GetFloat() );
	SetElasticity( asw_money_elasticity.GetFloat() );

	VisibilityMonitor_AddEntity( this, PICKUP_MONEY_VISIBILITY_RANGE, NULL, NULL );
}

void CASW_Pickup_Crystal::Precache( void )
{
	BaseClass::Precache( );

	PrecacheModel( PICKUP_MODEL );
	PrecacheModel( "sprites/redglow1.vmt" );
	PrecacheModel( "sprites/bluelaser1.vmt" );
	PrecacheScriptSound( "ASW_Money.Pickup" );
	PrecacheScriptSound( "ASW_Health.Pickup" );
	PrecacheScriptSound( "ASW_Power.Pickup" );
	m_nTrailSprite = PrecacheModel( "sprites/twinkle01.vmt" );
}

void CASW_Pickup_Crystal::SetIsSpawnFlipping( float flMaxPickupDelay )
{
	m_flCanPickupMaxTime = gpGlobals->curtime + flMaxPickupDelay;

	// can't rotate because the model is not authored around the center
	//QAngle angVel( random->RandomFloat ( 100, 300 ), random->RandomFloat ( 100, 400 ), random->RandomFloat ( 10, 100 ) );
	//SetLocalAngularVelocity( angVel );
}

void CASW_Pickup_Crystal::ItemTouch( CBaseEntity *pOther )
{

	if ( (pOther->IsWorld() || m_flCanPickupMaxTime <= gpGlobals->curtime) && m_bSpawnDelayDenyPickup == true  )
	{
		m_bSpawnDelayDenyPickup = false;
		//Msg( "crystal hit ground\n" );
		EmitSound("ASW_Crystal.Drop");	
		return;
	}

	if ( !pOther || pOther->Classify() != CLASS_ASW_MARINE )
		return;
    
	if ( m_bSpawnDelayDenyPickup == true && m_flCanPickupMaxTime > gpGlobals->curtime )
		return;

	CASW_Marine * RESTRICT pMarine = assert_cast<CASW_Marine*>( pOther );

	// incapacitated or nonexistent marines cannot pick up crystals.
	if ( !pMarine || pMarine->IsIncap() )
		return;

	int iFXType = 0;
	// iAmount is used to tell the pickup icon how much to display
	int iAmount = 0;

	switch ( m_nCrystalType )
	{
	case kTYPE_HEALTH: // health pickup
	{
		// if you are at full health then don't pickup the model
		int iCurHealth = pMarine->GetHealth();
		if ( iCurHealth == pMarine->m_iMaxHealth )
			return;

			// Play a satisfying sound and increment the player's health
			EmitSound("ASW_Health.Pickup");	
			int iHealth = asw_health_pickup_value.GetInt();
			const float flHealthGrowth = 0.15f;
			iHealth = iHealth + iHealth * flHealthGrowth * ( ASWGameRules()->GetMissionDifficulty() - 1 );
			pMarine->AddSlowHeal( iHealth, asw_health_pickup_value.GetInt(), pMarine  );
		iAmount = iHealth;
	}
		break;
	case kTYPE_POWER:	// suit power pickup
	{
		// if you are at full suit power then don't pickup the model
		int iCurPower = pMarine->GetSuitPower();
		if ( iCurPower >= pMarine->m_iMaxSuitPower )
			return;

			// Play a satisfying sound and increment the player's suit power
			EmitSound("ASW_Power.Pickup");	
			int iAddPower = pMarine->GetSuitPower() + asw_power_pickup_value.GetInt();
			// don't set the suit power higher than the max suit power
			if ( iAddPower >= pMarine->m_iMaxSuitPower )
				pMarine->SetSuitPower( pMarine->m_iMaxSuitPower );
			else
				pMarine->SetSuitPower( iAddPower );

		iFXType = 1;
	}
		break;
	case kTYPE_MONEY:	// money pickup
	{
		if ( ASWGameResource() )
		{
			// Disappear with a satisfying sound and increment the player's money
			EmitSound("ASW_Money.Pickup");	
			int iMoney = asw_money_pickup_value.GetInt();
			if ( pMarine->GetActiveWeapon() )
			{
				CALL_ATTRIB_HOOK_INT_ON_OTHER( pMarine->GetActiveWeapon(), iMoney, mod_money_earned );
			}
			CASW_Marine_Resource *pMR = pMarine->GetMarineResource();
			if ( pMR )
			{
				pMR->m_TimelineMoneyTotal.RecordValue( iMoney );
			}
			ASWGameResource()->IncrementTeamMoney( iMoney );
			iAmount = iMoney;
		}

		iFXType = 2;
	}
		break;
	default:
		AssertMsg1( false, "Unknown crystal type %d!\n", m_nCrystalType );
	}

	// send a message to c_asw_fx to show the particle effect
	CRecipientFilter filter;
	filter.AddAllPlayers();
	UserMessageBegin( filter, "ASWPickupPowerBall" );
	WRITE_SHORT( pOther->entindex() );
	WRITE_SHORT( iFXType );
	WRITE_FLOAT( WorldSpaceCenter().x );
	WRITE_FLOAT( WorldSpaceCenter().y );
	WRITE_FLOAT( WorldSpaceCenter().z );
	MessageEnd();

	pMarine->CreateCrystalPickupIcon( this, iFXType, iAmount );

	// tell it to remove itself
	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	SetTouch( NULL );
	SetMoveType( MOVETYPE_NONE );

	//UTIL_Remove( this );
	SetThink( &CASW_Pickup_Crystal::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.5f );
}

void CASW_Pickup_Crystal::CreateEffects()
{
	// Start up the eye glow
	m_pMainGlow = CSprite::SpriteCreate( "sprites/redglow1.vmt", GetLocalOrigin(), false );

	int	nAttachment = LookupAttachment( "fuse" );

	if ( m_pMainGlow != NULL )
	{
		m_pMainGlow->FollowEntity( this );
		m_pMainGlow->SetAttachment( this, nAttachment );
		m_pMainGlow->SetTransparency( kRenderGlow, 255, 255, 255, 200, kRenderFxNoDissipation );
		m_pMainGlow->SetScale( 0.6f );
		m_pMainGlow->SetGlowProxySize( 4.0f );
	}

	// Start up the eye trail
	m_pGlowTrail	= CSpriteTrail::SpriteTrailCreate( "sprites/bluelaser1.vmt", GetLocalOrigin(), false );

	if ( m_pGlowTrail != NULL )
	{
		m_pGlowTrail->FollowEntity( this );
		m_pGlowTrail->SetAttachment( this, nAttachment );
		m_pGlowTrail->SetTransparency( kRenderTransAdd, 255, 0, 0, 255, kRenderFxNone );
		m_pGlowTrail->SetStartWidth( 8.0f );
		m_pGlowTrail->SetEndWidth( 1.0f );
		m_pGlowTrail->SetLifeTime( 0.5f );
	}
}
