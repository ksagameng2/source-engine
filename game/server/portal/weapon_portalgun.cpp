//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#include "game_timescale_shared.h"
#include "basepropdoor.h"
#include "portal_player.h"
#include "te_effect_dispatch.h"
#include "gameinterface.h"
#include "prop_combine_ball.h"
#include "portal_shareddefs.h"
#include "triggers.h"
#include "collisionutils.h"
#include "cbaseanimatingprojectile.h"
#include "weapon_physcannon.h"
#include "prop_portal_shared.h"
#include "portal_placement.h"
#include "weapon_portalgun_shared.h"
#include "physicsshadowclone.h"
#include "particle_parse.h"
#include "portal_mp_gamerules.h"

#ifdef PORTAL2
#include "portal2/info_placement_helper.h"
#endif // PORTAL2

#define BLAST_SPEED_NON_PLAYER 1000.0f
#define BLAST_SPEED 3000.0f

#if defined( PORTAL2 ) && defined( USE_SLOWTIME )
extern ConVar slowtime_speed;
#endif // PORTAL2 && USE_SLOWTIME

const char *CWeaponPortalgun::s_szGunEffectsThinkContext = "CWeaponPortalgun::GunEffectsThink";
const char *CWeaponPortalgun::s_szTogglePotatosThinkContext = "CWeaponPortalgun::TogglePotatosThink";

bool UTIL_TimeScaleIsNonStandard( void )
{
	return ( GameTimescale()->GetCurrentTimescale() != 1.0f );
}

IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPortalgun, DT_WeaponPortalgun )

BEGIN_NETWORK_TABLE( CWeaponPortalgun, DT_WeaponPortalgun )
	SendPropBool( SENDINFO( m_bCanFirePortal1 ) ),
	SendPropBool( SENDINFO( m_bCanFirePortal2 ) ),
	SendPropInt( SENDINFO( m_iLastFiredPortal ) ),
	SendPropBool( SENDINFO( m_bOpenProngs ) ),
	SendPropFloat( SENDINFO( m_fEffectsMaxSize1 ) ), // HACK HACK! Used to make the gun visually change when going through a cleanser!
	SendPropFloat( SENDINFO( m_fEffectsMaxSize2 ) ),
	SendPropInt( SENDINFO( m_EffectState ) ),
	SendPropEHandle( SENDINFO( m_hPrimaryPortal ) ),
	SendPropEHandle( SENDINFO( m_hSecondaryPortal ) ),
	SendPropVector( SENDINFO( m_vecBluePortalPos ) ),
	SendPropVector( SENDINFO( m_vecOrangePortalPos ) ),
END_NETWORK_TABLE()

BEGIN_DATADESC( CWeaponPortalgun )

	DEFINE_KEYFIELD( m_bCanFirePortal1, FIELD_BOOLEAN, "CanFirePortal1" ),
	DEFINE_KEYFIELD( m_bCanFirePortal2, FIELD_BOOLEAN, "CanFirePortal2" ),
	DEFINE_KEYFIELD( m_bShowingPotatos, FIELD_BOOLEAN, "ShowingPotatos" ),
	DEFINE_KEYFIELD( m_nStartingTeamNum, FIELD_INTEGER, "StartingTeamNum" ),
	DEFINE_FIELD( m_iLastFiredPortal, FIELD_INTEGER ),
	DEFINE_FIELD( m_bOpenProngs, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fEffectsMaxSize1, FIELD_FLOAT ),
	DEFINE_FIELD( m_fEffectsMaxSize2, FIELD_FLOAT ),
	DEFINE_FIELD( m_EffectState, FIELD_INTEGER ),
	DEFINE_FIELD( m_iPortalLinkageGroupID, FIELD_CHARACTER ),
	DEFINE_FIELD( m_hFreezeEntity, FIELD_EHANDLE ),

	DEFINE_FIELD( m_vecBluePortalPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecOrangePortalPos, FIELD_VECTOR ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ChargePortal1", InputChargePortal1 ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ChargePortal2", InputChargePortal2 ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FirePortal1", FirePortal1Helper ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FirePortal2", FirePortal2Helper ),
	DEFINE_INPUTFUNC( FIELD_VECTOR, "FirePortalDirection1", FirePortalDirection1 ),
	DEFINE_INPUTFUNC( FIELD_VECTOR, "FirePortalDirection2", FirePortalDirection2 ),

	DEFINE_SOUNDPATCH( m_pMiniGravHoldSound ),

	DEFINE_OUTPUT ( m_OnFiredPortal1, "OnFiredPortal1" ),
	DEFINE_OUTPUT ( m_OnFiredPortal2, "OnFiredPortal2" ),

	DEFINE_THINKFUNC( GunEffectsThink ),
	DEFINE_THINKFUNC( TogglePotatosThink ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_portalgun, CWeaponPortalgun );
PRECACHE_WEAPON_REGISTER(weapon_portalgun);


extern ConVar sv_portal_placement_debug;
extern ConVar sv_portal_placement_never_fail;


void CWeaponPortalgun::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SetThink( NULL );
	SetContextThink( &CWeaponPortalgun::GunEffectsThink, gpGlobals->curtime + 0.1, s_szGunEffectsThinkContext );

	if( GameRules()->IsMultiplayer() )
	{
		CBaseEntity *pOwner = GetOwner();
		if( pOwner && pOwner->IsPlayer() )
		{
			m_iPortalLinkageGroupID = pOwner->entindex();

			m_hPrimaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false, true );
			m_hSecondaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true, true );
		}

		Assert( (m_iPortalLinkageGroupID >= 0) && (m_iPortalLinkageGroupID < 256) );
	}	

	ChangeTeam( m_nStartingTeamNum );
}

void CWeaponPortalgun::Activate()
{
	BaseClass::Activate();

	CreateSounds();

	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );

	if ( pPlayer )
	{
		CBaseEntity *pHeldObject = GetPlayerHeldEntity( pPlayer );
		OpenProngs( ( pHeldObject ) ? ( false ) : ( true ) );
		OpenProngs( ( pHeldObject ) ? ( true ) : ( false ) );

		if( GameRules()->IsMultiplayer() )
		{
			m_iPortalLinkageGroupID = pPlayer->entindex();

			m_hPrimaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false, true );
			m_hSecondaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true, true );
		}

		Assert( (m_iPortalLinkageGroupID >= 0) && (m_iPortalLinkageGroupID < 256) );
	}

	UpdatePortalAssociation();

	// HACK HACK! Used to make the gun visually change when going through a cleanser!
	m_fEffectsMaxSize1 = 4.0f;
	m_fEffectsMaxSize2 = 4.0f;
}

void CWeaponPortalgun::OnPickedUp( CBaseCombatCharacter *pNewOwner )
{
	if( GameRules()->IsMultiplayer() )
	{
		if( pNewOwner && pNewOwner->IsPlayer() )
			m_iPortalLinkageGroupID = pNewOwner->entindex();

		Assert( (m_iPortalLinkageGroupID >= 0) && (m_iPortalLinkageGroupID < 256) );
	}

	m_hPrimaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false, true );
	m_hSecondaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true, true );

	ChangeTeam( pNewOwner->GetTeamNumber() );

	EmitSound( "Portal.PortalgunActivate" );

	BaseClass::OnPickedUp( pNewOwner );		
}

void CWeaponPortalgun::ChangeTeam( int iTeamNum )
{
	BaseClass::ChangeTeam( iTeamNum );

	if( m_hPrimaryPortal )
	{
		m_hPrimaryPortal->ChangeTeam( iTeamNum );
	}

	if( m_hSecondaryPortal )
	{
		m_hSecondaryPortal->ChangeTeam( iTeamNum );
	}
}

void CWeaponPortalgun::SetLinkageGroupID( unsigned char iNewID )
{
	m_iPortalLinkageGroupID = iNewID;

	m_hPrimaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false, true );
	m_hSecondaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true, true );
}

void CWeaponPortalgun::UpdatePortalAssociation( void )
{
	CProp_Portal *pPrimaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false );
	if ( !pPrimaryPortal || !pPrimaryPortal->IsActive() )
	{
		m_vecBluePortalPos = vec3_invalid;
		if ( GetLastFiredPortal() == 1 )
			SetLastFiredPortal( 0 );
	}

	CProp_Portal *pSecondaryPortal = CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true );
	if ( !pSecondaryPortal || !pSecondaryPortal->IsActive() )
	{
		m_vecOrangePortalPos = vec3_invalid;
		if ( GetLastFiredPortal() == 2 )
			SetLastFiredPortal( 0 );
	}
}


void CWeaponPortalgun::CreateSounds()
{
#if 0
	// Why are we playing a sound at zero volume?
	if (!m_pMiniGravHoldSound)
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

		CPASAttenuationFilter filter( this );

		m_pMiniGravHoldSound = controller.SoundCreate( filter, entindex(), "Weapon_Portalgun.HoldSound" );
		controller.Play( m_pMiniGravHoldSound, 0, 100 );
	}
#endif 
}

void CWeaponPortalgun::StopLoopingSounds()
{
	CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

	controller.SoundDestroy( m_pMiniGravHoldSound );
	m_pMiniGravHoldSound = NULL;

	BaseClass::StopLoopingSounds();
}

//-----------------------------------------------------------------------------
// Purpose: Allows a generic think function before the others are called
// Input  : state - which state the turret is currently in
//-----------------------------------------------------------------------------
bool CWeaponPortalgun::PreThink( void )
{
	//Animate
	StudioFrameAdvance();

	//Do not interrupt current think function
	return false;
}

void CWeaponPortalgun::GunEffectsThink( void )
{
	//Allow descended classes a chance to do something before the think function
	if ( PreThink() )
		return;

	SetContextThink( &CWeaponPortalgun::GunEffectsThink, gpGlobals->curtime + 0.1, s_szGunEffectsThinkContext );
	
#if 0
	// Draw obtained portal color chips
	int iSlot1State = ( ( m_bCanFirePortal1 ) ? ( 0 ) : ( 1 ) ); // FIXME: Portal gun might have only red but not blue;
	int iSlot2State = ( ( m_bCanFirePortal2 ) ? ( 0 ) : ( 1 ) );
	SetBodygroup( 1, iSlot1State );
	SetBodygroup( 2, iSlot2State );
#endif

	CPortal_Player *pPlayer = ToPortalPlayer( GetOwner() );
	if ( pPlayer == NULL )
		return;

	if ( pPlayer->GetViewModel() )
	{
#if 0
		pPlayer->GetViewModel()->SetBodygroup( 1, iSlot1State );
		pPlayer->GetViewModel()->SetBodygroup( 2, iSlot2State );
#endif
		if( GameRules()->IsMultiplayer() )
		{
			int nTeam = pPlayer->GetTeamNumber();
			if ( nTeam == 2 )
				m_nSkin = 2;
			else
				m_nSkin = 1;

			pPlayer->GetViewModel()->m_nSkin = m_nSkin;
		}
	}

	// HACK HACK! Used to make the gun visually change when going through a cleanser!
	if ( m_fEffectsMaxSize1 > 4.0f )
	{
		m_fEffectsMaxSize1 -= gpGlobals->frametime * 400.0f;
		if ( m_fEffectsMaxSize1 < 4.0f )
			m_fEffectsMaxSize1 = 4.0f;
	}

	if ( m_fEffectsMaxSize2 > 4.0f )
	{
		m_fEffectsMaxSize2 -= gpGlobals->frametime * 400.0f;
		if ( m_fEffectsMaxSize2 < 4.0f )
			m_fEffectsMaxSize2 = 4.0f;
	}
}

void CWeaponPortalgun::OpenProngs( bool bOpenProngs )
{
	if ( m_bOpenProngs == bOpenProngs )
	{
		return;
	}

	m_bOpenProngs = bOpenProngs;

	DoEffect( ( m_bOpenProngs ) ? ( EFFECT_HOLDING ) : ( EFFECT_READY ) );

	SendWeaponAnim( ( m_bOpenProngs ) ? ( ACT_VM_PICKUP ) : ( ACT_VM_RELEASE ) );
}

void CWeaponPortalgun::InputChargePortal1( inputdata_t &inputdata )
{
	DispatchParticleEffect( "portal_1_charge", PATTACH_POINT_FOLLOW, this, "muzzle" );
}

void CWeaponPortalgun::InputChargePortal2( inputdata_t &inputdata )
{
	DispatchParticleEffect( "portal_2_charge", PATTACH_POINT_FOLLOW, this, "muzzle" );
}

void CWeaponPortalgun::FreezeEntity( CBaseEntity *pFreezeEntity )
{
	if ( pFreezeEntity->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		IPhysicsObject *pPhysObj = pFreezeEntity->VPhysicsGetObject();
		if ( pPhysObj )
		{
			pPhysObj->EnableMotion(false);
			m_hFreezeEntity = pFreezeEntity;
		}
	}
}

void CWeaponPortalgun::UnfreezeEntity( )
{
	CBaseEntity *pFreezeEntity = m_hFreezeEntity.Get();
	if ( pFreezeEntity )
	{
		IPhysicsObject *pPhysObj = pFreezeEntity->VPhysicsGetObject();
		if ( pPhysObj )
		{
			pPhysObj->EnableMotion(true);
			pPhysObj->Wake();
		}
	}
	m_hFreezeEntity = NULL;
}

void CWeaponPortalgun::FirePortalDirection1( inputdata_t &inputdata )
{
	Vector vDirection;
	inputdata.value.Vector3D( vDirection );
	PortalPlacementResult_t eResult = FirePortal( false, &vDirection );
	if ( PortalPlacementSucceeded( eResult ) )
	{
		CProp_Portal *pPortal = m_hPrimaryPortal.Get();//CProp_Portal::FindPortal( m_iPortalLinkageGroupID, false );
		if ( pPortal )
		{
			m_vecBluePortalPos = pPortal->m_vDelayedPosition;
		}

		SetLastFiredPortal( 1 );
	}
	
	CBaseCombatCharacter *pOwner = GetOwner();
	if ( pOwner && pOwner->IsPlayer() )
	{
		WeaponSound( SINGLE );
	}
	else
	{
		WeaponSound( SINGLE_NPC );
	}
}

void CWeaponPortalgun::FirePortalDirection2( inputdata_t &inputdata )
{
	Vector vDirection;
	inputdata.value.Vector3D( vDirection );
	PortalPlacementResult_t eResult = FirePortal( true, &vDirection );
	if ( PortalPlacementSucceeded( eResult ) )
	{
		CProp_Portal *pPortal = m_hSecondaryPortal.Get(); //CProp_Portal::FindPortal( m_iPortalLinkageGroupID, true );
		if ( pPortal )
		{
			m_vecOrangePortalPos = pPortal->m_vDelayedPosition;
		}

		SetLastFiredPortal( 2 );
	}
	
	CBaseCombatCharacter *pOwner = GetOwner();
	if ( pOwner && pOwner->IsPlayer() )
	{
		WeaponSound( WPN_DOUBLE );
	}
	else
	{
		WeaponSound( DOUBLE_NPC );
	}
}

void CWeaponPortalgun::PortalPlaced( void )
{
	CPortalMPGameRules *pRules = PortalMPGameRules();
	if ( !pRules )
		return;

	pRules->PortalPlaced();
}

ConVar sv_portal_shot_push( "sv_portal_shot_push", "-1", 0, "[PORTALMP] Amount of force to apply to a player if your shot hits them. <= 0 passes through the player" );
ConVar sv_portal_shot_fizzles_enemy_portals( "sv_portal_shot_fizzles_enemy_portals", "0", 0, "[PORTALMP] Your portal shots will fizzle any enemy player portals that they hit" );
ConVar sv_portal_shot_fizzles_friendly_portals( "sv_portal_shot_fizzles_friendly_portals", "1", 1, "[PORTALMP] Your portal shots will fizzle any friendly player portals that they hit" );



//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CWeaponPortalgun::StartEffects( void )
{
}

void CWeaponPortalgun::DestroyEffects( void )
{
	// Stop everything
	StopEffects();
}

//-----------------------------------------------------------------------------
// Purpose: Ready effects
//-----------------------------------------------------------------------------
void CWeaponPortalgun::DoEffectReady( void )
{
	if ( m_pMiniGravHoldSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

		controller.SoundChangeVolume( m_pMiniGravHoldSound, 0.0, 0.1 );
	}
}


//-----------------------------------------------------------------------------
// Holding effects
//-----------------------------------------------------------------------------
void CWeaponPortalgun::DoEffectHolding( void )
{
	if ( m_pMiniGravHoldSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

		controller.SoundChangeVolume( m_pMiniGravHoldSound, 1.0, 0.1 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Shutdown for the weapon when it's holstered
//-----------------------------------------------------------------------------
void CWeaponPortalgun::DoEffectNone( void )
{
	if ( m_pMiniGravHoldSound )
	{
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();

		controller.SoundChangeVolume( m_pMiniGravHoldSound, 0.0, 0.1 );
	}
}

void CC_GivePortalGun( void )
{
	CPortal_Player *pPlayer = ToPortalPlayer( UTIL_GetCommandClient() );
	if ( pPlayer == NULL )
	{
		return;
	}

	pPlayer->GivePlayerPortalGun(false, true);
}

void CC_UpgradePortalGun( void )
{
	CPortal_Player *pPlayer = ToPortalPlayer( UTIL_GetCommandClient() );
	if ( pPlayer == NULL )
	{
		return;
	}

	CWeaponPortalgun *pPortalGun = static_cast<CWeaponPortalgun*>( pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) );
	if ( pPortalGun )
	{
		DevMsg( "Upgrading Portalgun\n");
		pPortalGun->SetCanFirePortal1();
		pPortalGun->SetCanFirePortal2();
	}
	else
	{
		DevMsg( "Portalgun upgrade failed! Player not holding a portalgun.\n");
	}
}

void CC_UpgradePotatoGun( void )
{
	CPortal_Player *pPlayer = ToPortalPlayer( UTIL_GetCommandClient() );
	if ( pPlayer == NULL )
	{
		return;
	}

	CWeaponPortalgun *pPortalGun = static_cast<CWeaponPortalgun*>( pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) );
	if ( pPortalGun )
	{
		DevMsg( "Upgrading Portalgun with Potato\n");
		pPortalGun->SetCanFirePortal1();
		pPortalGun->SetCanFirePortal2();
		pPortalGun->SetPotatosOnPortalgun( true );
	}
	else
	{
		DevMsg( "Potatogun upgrade failed! Player not holding a portalgun.\n");
	}
}

static ConCommand give_portalgun("give_portalgun", CC_GivePortalGun, "Equips the player with a single portal portalgun.\n\tArguments:   	none ", FCVAR_CHEAT);
static ConCommand upgrade_portal("upgrade_portalgun", CC_UpgradePortalGun, "Upgrades the portalgun to a dual portalgun.\n\tArguments:   	none ", FCVAR_CHEAT);
static ConCommand upgrade_potatogun("upgrade_potatogun", CC_UpgradePotatoGun, "Upgrades to the portalgun to the dual portalgun with potatos attached", FCVAR_CHEAT);

static void change_portalgun_linkage_id_f( const CCommand &args )
{
	if( sv_cheats->GetBool() == false ) //heavy handed version since setting the concommand with FCVAR_CHEATS isn't working like I thought
		return;

	if( args.ArgC() < 2 )
		return;

	CPortal_Player *pPlayer = (CPortal_Player *)UTIL_GetCommandClient();

	int iWeaponCount = pPlayer->WeaponCount();
	for( int i = 0; i != iWeaponCount; ++i )
	{
		CBaseCombatWeapon *pWeapon = pPlayer->GetWeapon(i);
		if( pWeapon == NULL )
			continue;

		if( dynamic_cast<CWeaponPortalgun *>(pWeapon) != NULL )
		{
			CWeaponPortalgun *pPortalGun = (CWeaponPortalgun *)pWeapon;

			unsigned char iNewID;
			if( args.ArgC() > 2 )
			{
				unsigned char iLow = (unsigned char)atoi( args[1] );
				unsigned char iHigh = (unsigned char)atoi( args[2] );
				int iIncrement = (args.ArgC() >= 4) ? atoi( args[3] ) : 1;

				int iTest = pPortalGun->GetLinkageGroupID() + iIncrement;
				if( iTest > iHigh )
				{
					iNewID = iLow;
				}
				else if( iTest < iLow )
				{
					iNewID = iHigh;
				}
				else
				{
					iNewID = iTest;
				}
			}
			else
			{
				iNewID = (unsigned char)atoi( args[1] );
			}

			pPortalGun->SetLinkageGroupID( iNewID );
			break;
		}
	}
}

ConCommand change_portalgun_linkage_id( "change_portalgun_linkage_id", change_portalgun_linkage_id_f, "Changes the portal linkage ID for the portal gun held by the commanding player. Give it three numbers to cycle through a range (low, high, increment)", FCVAR_CHEAT );

void CWeaponPortalgun::SetPotatosOnPortalgun( bool bShowPotatos )
{
	if ( bShowPotatos == m_bShowingPotatos )
		return;

	m_bShowingPotatos = bShowPotatos;
	Holster();
	SetContextThink( &CWeaponPortalgun::TogglePotatosThink, gpGlobals->curtime + 2.0f, CWeaponPortalgun::s_szTogglePotatosThinkContext );
}

void CWeaponPortalgun::TogglePotatosThink( void )
{
	SetContextThink( NULL, TICK_NEVER_THINK, CWeaponPortalgun::s_szTogglePotatosThinkContext );	
	CPortal_Player *pPlayer = (CPortal_Player*)GetOwner();
	Assert ( pPlayer && pPlayer->GetViewModel() );
	if ( !pPlayer || !pPlayer->GetViewModel() )
		return;

	int iToggle = m_bShowingPotatos ? 1 : 0;
	int iBodyGroup = pPlayer->GetViewModel()->FindBodygroupByName( "potatos_vmodel" );
	// Toggle vmodel
	pPlayer->GetViewModel()->SetBodygroup( iBodyGroup, iToggle );
	
	// Toggle wmodel
	iBodyGroup = FindBodygroupByName( "potatos_vmodel" );
	SetBodygroup( iBodyGroup, iToggle );

	Deploy();
}