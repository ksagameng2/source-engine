//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#include "c_portal_player.h"
#include "c_te_effect_dispatch.h"
#include "iviewrender_beams.h"
#include "model_types.h"
#include "fx_interpvalue.h"
#include "precache_register.h"
#include "bone_setup.h"
#include "c_rumble.h"
#include "rumble_shared.h"
#include "toolframework/itoolframework.h"
#include "toolframework_client.h"
#include "tier1/keyvalues.h"
#include "iefx.h"

#include "weapon_portalgun_shared.h"


#define	SPRITE_SCALE 128.0f

ConVar cl_portalgun_effects_min_alpha ("cl_portalgun_effects_min_alpha", "16", FCVAR_CLIENTDLL );
ConVar cl_portalgun_effects_max_alpha ("cl_portalgun_effects_max_alpha", "32", FCVAR_CLIENTDLL );

ConVar cl_portalgun_effects_min_size ("cl_portalgun_effects_min_size", "2.0", FCVAR_CLIENTDLL );
ConVar cl_portalgun_beam_size ("cl_portalgun_beam_size", "0.04", FCVAR_CLIENTDLL );

// HACK HACK! Used to make the gun visually change when going through a cleanser!
//ConVar cl_portalgun_effects_max_size ("cl_portalgun_effects_max_size", "2.5", FCVAR_REPLICATED );



IMPLEMENT_NETWORKCLASS_ALIASED( WeaponPortalgun, DT_WeaponPortalgun )

BEGIN_NETWORK_TABLE( C_WeaponPortalgun, DT_WeaponPortalgun )
	RecvPropBool( RECVINFO( m_bCanFirePortal1 ) ),
	RecvPropBool( RECVINFO( m_bCanFirePortal2 ) ),
	RecvPropInt( RECVINFO( m_iLastFiredPortal ) ),
	RecvPropBool( RECVINFO( m_bOpenProngs ) ),
	RecvPropFloat( RECVINFO( m_fEffectsMaxSize1 ) ), // HACK HACK! Used to make the gun visually change when going through a cleanser!
	RecvPropFloat( RECVINFO( m_fEffectsMaxSize2 ) ),
	RecvPropInt( RECVINFO( m_EffectState ) ),
	RecvPropEHandle( RECVINFO( m_hPrimaryPortal ) ),
	RecvPropEHandle( RECVINFO( m_hSecondaryPortal ) ),
	RecvPropVector( RECVINFO( m_vecBluePortalPos ) ),
	RecvPropVector( RECVINFO( m_vecOrangePortalPos ) ),
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( C_WeaponPortalgun )
	DEFINE_PRED_FIELD( m_bCanFirePortal1, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bCanFirePortal2, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_iLastFiredPortal, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bOpenProngs, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_EffectState,	FIELD_INTEGER,	FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( weapon_portalgun, C_WeaponPortalgun );
PRECACHE_WEAPON_REGISTER(weapon_portalgun);


void C_WeaponPortalgun::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	SetNextThink( gpGlobals->curtime + 0.1 );
}

ConVar portal_viewmodel_use_dlight( "portal_viewmodel_use_dlight", "0" );
ConVar portal_viewmodel_radius( "portal_viewmodel_radius", "24" );
ConVar portal_viewmodel_offset( "portal_viewmodel_offset", "-12" );


#define EFFECT_PORTALGUN_FIRSTPERSON "portalgun_top_light_firstperson"
#define EFFECT_PORTALGUN_THIRDPERSON "portalgun_top_light_thirdperson"
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_WeaponPortalgun::StartEffects( void )
{
	CBaseEntity *pModelView = ( ( GetOwner() ) ? ( ToBasePlayer( GetOwner() )->GetViewModel() ) : ( 0 ) );
	CBaseEntity *pModelWorld = this;

	if ( !m_hPortalGunEffectFP && pModelView )
	{
		m_hPortalGunEffectFP = pModelView->ParticleProp()->Create( EFFECT_PORTALGUN_FIRSTPERSON, PATTACH_POINT_FOLLOW, "Body_light" ) ;
		if ( !m_hPortalGunEffectFP )
		{
			// Warning("Could not create portal gun effects! (first person)\n");
			return;
		}
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectFP, 2, GetOwner(), PATTACH_CUSTOMORIGIN );
		m_hPortalGunEffectFP->SetControlPointEntity( 2, GetOwner() );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectFP, 3, pModelView, PATTACH_POINT_FOLLOW, "Beam_point1" );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectFP, 4, pModelView, PATTACH_POINT_FOLLOW, "Beam_point5" );
	}

	if ( !m_hPortalGunEffectTP && pModelWorld )
	{
		RANDOM_CEG_TEST_SECRET()

		m_hPortalGunEffectTP = pModelWorld->ParticleProp()->Create( EFFECT_PORTALGUN_THIRDPERSON, PATTACH_POINT_FOLLOW, "Body_light" );
		if ( !m_hPortalGunEffectTP )
		{
			// Warning("Could not create portal gun effects! (third person)\n");
			return;
		}
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectTP, 2, GetOwner(), PATTACH_CUSTOMORIGIN );
		m_hPortalGunEffectTP->SetControlPointEntity( 2, GetOwner() );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectTP, 3, pModelWorld, PATTACH_POINT_FOLLOW, "Beam_point1" );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectTP, 4, pModelWorld, PATTACH_POINT_FOLLOW, "Beam_point5" );
	}

	Vector vColorPortal = GetEffectColor( m_iLastFiredPortal );
	if ( m_hPortalGunEffectFP )
	{
		m_hPortalGunEffectFP->SetControlPoint( 1, vColorPortal );
		m_hPortalGunEffectFP->SetControlPointEntity( 2, GetOwner() );
	}
	if ( m_hPortalGunEffectTP )
	{
		m_hPortalGunEffectTP->SetControlPoint( 1, vColorPortal );
		m_hPortalGunEffectTP->SetControlPointEntity( 2, GetOwner() );
	}
}

void C_WeaponPortalgun::DestroyEffects( void )
{
	// Stop everything
	StopEffects();
}

//-----------------------------------------------------------------------------
// Purpose: Ready effects
//-----------------------------------------------------------------------------
void C_WeaponPortalgun::DoEffectReady( void )
{
	CPortal_Player* pPlayer = (CPortal_Player*)GetOwner();
	if ( pPlayer )
	{
		RumbleEffect( pPlayer->GetUserID(), RUMBLE_PHYSCANNON_OPEN, 0, RUMBLE_FLAG_STOP );
	}
}


//-----------------------------------------------------------------------------
// Holding effects
//-----------------------------------------------------------------------------
void C_WeaponPortalgun::DoEffectHolding( void )
{
	CBaseEntity *pModelView = ( ( GetOwner() ) ? ( ToBasePlayer( GetOwner() )->GetViewModel() ) : ( 0 ) );
	CBaseEntity *pModelWorld = this;

	if ( !m_hPortalGunEffectHoldingFP && pModelView )
	{
		m_hPortalGunEffectHoldingFP = pModelView->ParticleProp()->Create( "portalgun_beam_holding_FP", PATTACH_POINT_FOLLOW, "muzzle" );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingFP, 1, pModelView, PATTACH_POINT_FOLLOW, "Arm1_attach3" );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingFP, 2, pModelView, PATTACH_POINT_FOLLOW, "Arm2_attach3" );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingFP, 3, pModelView, PATTACH_POINT_FOLLOW, "Arm3_attach3" );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingFP, 4, GetOwner(), PATTACH_CUSTOMORIGIN );
		m_hPortalGunEffectHoldingFP->SetControlPointEntity( 4, GetOwner() );
		pModelView->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingFP, 5, GetPlayerHeldEntity( ToBasePlayer( GetOwner() ) ), PATTACH_ABSORIGIN_FOLLOW );
	}
	
	if ( !m_hPortalGunEffectHoldingTP && pModelWorld )
	{
		m_hPortalGunEffectHoldingTP = pModelWorld->ParticleProp()->Create( "portalgun_beam_holding_TP", PATTACH_POINT_FOLLOW, "muzzle" );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingTP, 1, pModelWorld, PATTACH_POINT_FOLLOW, "Arm1_attach3" );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingTP, 2, pModelWorld, PATTACH_POINT_FOLLOW, "Arm2_attach3" );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingTP, 3, pModelWorld, PATTACH_POINT_FOLLOW, "Arm3_attach3" );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingTP, 4, GetOwner(), PATTACH_CUSTOMORIGIN );
		m_hPortalGunEffectHoldingTP->SetControlPointEntity( 4, GetOwner() );
		pModelWorld->ParticleProp()->AddControlPoint( m_hPortalGunEffectHoldingTP, 5, GetPlayerHeldEntity( ToBasePlayer( GetOwner() ) ), PATTACH_ABSORIGIN_FOLLOW );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Shutdown for the weapon when it's holstered
//-----------------------------------------------------------------------------
void C_WeaponPortalgun::DoEffectNone( void )
{
	if ( m_hPortalGunEffectFP && m_hPortalGunEffectTP )
	{
		m_hPortalGunEffectFP->StopEmission();
		m_hPortalGunEffectFP = NULL;
		m_hPortalGunEffectTP->StopEmission();
		m_hPortalGunEffectTP = NULL;
	}
	if ( m_hPortalGunEffectHoldingFP )
	{
		m_hPortalGunEffectHoldingFP->StopEmission();
		m_hPortalGunEffectHoldingFP = NULL;
	}
	if ( m_hPortalGunEffectHoldingTP )
	{
		m_hPortalGunEffectHoldingTP->StopEmission();
		m_hPortalGunEffectHoldingTP = NULL;
	}
}

void C_WeaponPortalgun::OnPreDataChanged( DataUpdateType_t updateType )
{
	//PreDataChanged.m_matrixThisToLinked = m_matrixThisToLinked;
	m_bOldCanFirePortal1 = m_bCanFirePortal1;
	m_bOldCanFirePortal2 = m_bCanFirePortal2;

	BaseClass::OnPreDataChanged( updateType );
}

void C_WeaponPortalgun::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		// Start thinking (Baseclass stops it)
		SetNextClientThink( CLIENT_THINK_ALWAYS );

		{
			C_BaseAnimating::AutoAllowBoneAccess boneaccess( true, true );
			StartEffects();
		}

		DoEffect( m_EffectState );
	}

	// Update effect state when out of parity with the server
	else if ( m_nOldEffectState != m_EffectState || m_bOldCanFirePortal1 != m_bCanFirePortal1 || m_bOldCanFirePortal2 != m_bCanFirePortal2 )
	{
		DoEffect( m_EffectState );
		m_nOldEffectState = m_EffectState;

		m_bOldCanFirePortal1 = m_bCanFirePortal1;
		m_bOldCanFirePortal2 = m_bCanFirePortal2;
	}

	if ( GameRules()->IsMultiplayer() )
	{
		CPortal_Player *pPlayer = ToPortalPlayer( GetOwner() );
		if ( pPlayer )
		{
			int nTeam = pPlayer->GetTeamNumber();
			if ( nTeam == 2 )
			{
				SetSkin( 2 );
				if ( pPlayer->GetViewModel() )
					pPlayer->GetViewModel()->SetSkin( 2 );
			}
			else
			{
				SetSkin( 1 );
				if ( pPlayer->GetViewModel() )
					pPlayer->GetViewModel()->SetSkin( 1 );
			}
		}
	}
}

void C_WeaponPortalgun::DoCleanseEffect( bool bPortal1Active, bool bPortal2Active )
{
	// Format for first-person
	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pLocalPlayer && pLocalPlayer == GetOwner() )
	{
		if ( pLocalPlayer->GetViewModel() )
		{
			if ( bPortal1Active )
			{
				CUtlReference<CNewParticleEffect> pEffect1 = pLocalPlayer->GetViewModel()->ParticleProp()->Create( "portal_weapon_cleanser", PATTACH_POINT_FOLLOW, "muzzle" );
				if ( pEffect1 )
				{
					Color color1 = UTIL_Portal_Color( 1, GetTeamNumber() );
					Vector vColor1;
					vColor1.x = color1.r();
					vColor1.y = color1.g();
					vColor1.z = color1.b();
					// Color
					pEffect1->SetControlPoint( 2, vColor1 );
				}
			}

			if ( bPortal2Active )
			{
				CUtlReference<CNewParticleEffect> pEffect2 = pLocalPlayer->GetViewModel()->ParticleProp()->Create( "portal_weapon_cleanser", PATTACH_POINT_FOLLOW, "muzzle" );
				if ( pEffect2 )
				{
					Color color2 = UTIL_Portal_Color( 2, GetTeamNumber() );
					Vector vColor2;
					vColor2.x = color2.r();
					vColor2.y = color2.g();
					vColor2.z = color2.b();
					// Color
					pEffect2->SetControlPoint( 2, vColor2 );
				}
			}
		}
	}
	else
	{
		ParticleProp()->Create( "portal_weapon_cleanser", PATTACH_POINT_FOLLOW, "muzzle" );
	}
}

void C_WeaponPortalgun::ClientThink( void )
{
	CPortal_Player *pPlayer = ToPortalPlayer( GetOwner() );

	if ( pPlayer && dynamic_cast<C_WeaponPortalgun*>( pPlayer->GetActiveWeapon() ) )
	{
		if ( m_EffectState != EFFECT_HOLDING )
		{
			if ( m_hPortalGunEffectHoldingFP )
			{
				m_hPortalGunEffectHoldingFP->StopEmission();
				m_hPortalGunEffectHoldingFP = NULL;
			}
			if ( m_hPortalGunEffectHoldingTP )
			{
				m_hPortalGunEffectHoldingTP->StopEmission();
				m_hPortalGunEffectHoldingTP = NULL;
			}
		}
	}

	// Update our effects
	DoEffectIdle();

	NetworkStateChanged();
}

Vector C_WeaponPortalgun::GetEffectColor( int iPalletIndex )
{
	Color color;

	if ( m_iLastFiredPortal == 1 )
	{
		color = UTIL_Portal_Color_Particles( 1, GetTeamNumber() );
	}
	else if ( m_iLastFiredPortal == 2 )
	{
		color = UTIL_Portal_Color_Particles( 2, GetTeamNumber() );
	}
	else
	{
		color = Color( 0, 0, 0, 255 );
	}

	Vector vColor;
	vColor.x = color.r();
	vColor.y = color.g();
	vColor.z = color.b();

	return vColor;
}

extern void FormatViewModelAttachment( C_BasePlayer *pPlayer, Vector &vOrigin, bool bInverse );

void UpdatePoseParameter( C_BaseAnimating *pBaseAnimating, int iPose, float fValue )
{
	pBaseAnimating->SetPoseParameter( iPose, fValue );
}

void InterpToward( float *pfCurrent, float fGoal, float fRate )
{
	if ( *pfCurrent < fGoal )
	{
		*pfCurrent += fRate;

		if ( *pfCurrent > fGoal )
		{
			*pfCurrent = fGoal;
		}
	}
	else if ( *pfCurrent > fGoal )
	{
		*pfCurrent -= fRate;

		if ( *pfCurrent < fGoal )
		{
			*pfCurrent = fGoal;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Idle effect (pulsing)
//-----------------------------------------------------------------------------
void C_WeaponPortalgun::DoEffectIdle( void )
{
	StartEffects();

	if ( m_bPulseUp )
	{
		m_fPulse += gpGlobals->frametime;
		if ( m_fPulse > 1.0f )
		{
			m_fPulse = 1.0f;
			m_bPulseUp = !m_bPulseUp;
		}
	}
	else
	{
		m_fPulse -= gpGlobals->frametime;
		if ( m_fPulse < 0.0f )
		{
			m_fPulse = 0.0f;
			m_bPulseUp = !m_bPulseUp;
		}
	}
}


void C_WeaponPortalgun::GetToolRecordingEffectState( KeyValues *msg, bool b3rdPerson )
{
	BaseEntityRecordingState_t *pState = ( BaseEntityRecordingState_t* )msg->GetPtr( "baseentity" );
	Assert( pState );
	if ( !pState )
		return;

	C_BaseAnimating *pAttachmentEntity = this;
	if ( !b3rdPerson )
	{
		CBasePlayer *pOwner = ToBasePlayer( GetOwner() );

		if ( pOwner )
		{
			pAttachmentEntity = pOwner->GetViewModel();
		}
	}
}

void C_WeaponPortalgun::GetToolViewModelState( KeyValues *msg )
{
	Assert( m_iState == WEAPON_IS_ACTIVE );
	if ( m_iState != WEAPON_IS_ACTIVE )
		return;

	GetToolRecordingEffectState( msg, false );
}

void C_WeaponPortalgun::GetToolRecordingState( KeyValues *msg )
{
	if ( !ToolsEnabled() )
		return;

	BaseClass::GetToolRecordingState( msg );

	GetToolRecordingEffectState( msg, true );
}


void C_WeaponPortalgun::GetPrimaryPortalPosition( Vector &vOutPos, QAngle &vOutAng )
{
	if( m_hPrimaryPortal.Get() )
	{
		vOutPos = m_hPrimaryPortal->GetAbsOrigin();

		RANDOM_CEG_TEST_SECRET();

		vOutAng = m_hPrimaryPortal->GetAbsAngles();
	}
}

void C_WeaponPortalgun::GetSecondaryPortalPosition( Vector &vOutPos, QAngle &vOutAng )
{
	if( m_hSecondaryPortal.Get() )
	{
		vOutPos = m_hSecondaryPortal->GetAbsOrigin();
		vOutAng = m_hSecondaryPortal->GetAbsAngles();
	}
}


void C_WeaponPortalgun::InitPredictable( C_BasePlayer *pOwner )
{
	BaseClass::InitPredictable( pOwner );

	if( m_hPrimaryPortal.Get() )
		m_hPrimaryPortal->CheckInitPredictable( "C_WeaponPortalgun::InitPredictable" );

	if( m_hSecondaryPortal.Get() )
		m_hSecondaryPortal->CheckInitPredictable( "C_WeaponPortalgun::InitPredictable" );
}

