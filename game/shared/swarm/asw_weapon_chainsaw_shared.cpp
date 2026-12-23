#include "cbase.h"
#include "npcevent.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "takedamageinfo.h"
#include "gamerules.h"
#include "in_buttons.h"
#include "soundenvelope.h"

#ifdef CLIENT_DLL
#include "c_baseplayer.h"
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "ivieweffects.h"
#include "c_te_effect_dispatch.h"
#include "fx.h"
#define CASW_Player C_ASW_Player
#define CASW_Marine C_ASW_Marine
#else
#include "asw_lag_compensation.h"
#include "player.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "soundent.h"
#include "game.h"
#include "te_effect_dispatch.h"
#include "asw_marine_speech.h"
#include "asw_weapon_ammo_bag_shared.h"
#endif

#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "IEffects.h"

#include "shake.h"
#include "asw_util_shared.h"
#include "asw_weapon_chainsaw_shared.h"
#include "asw_weapon_parse.h"

#define ASW_CHAINSAW_CHARGE_UP_TIME  1.0
#define ASW_CHAINSAW_PULSE_INTERVAL			0.1
#define ASW_CHAINSAW_DISCHARGE_INTERVAL		0.1
#define ASW_CHAINSAW_RANGE 30

#define ASW_CHAINSAW_BEAM_SPRITE		"swarm/sprites/mlaserbeam.vmt"
#define ASW_CHAINSAW_FLARE_SPRITE		"swarm/sprites/mlaserspark.vmt"

extern ConVar sk_plr_dmg_asw_cs;
extern int	g_sModelIndexSmoke;			// (in combatweapon.cpp) holds the index for the smoke cloud

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Chainsaw, DT_ASW_Weapon_Chainsaw );

BEGIN_NETWORK_TABLE( CASW_Weapon_Chainsaw, DT_ASW_Weapon_Chainsaw )
END_NETWORK_TABLE()    

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CASW_Weapon_Chainsaw )
	DEFINE_FIELD( m_fireState, FIELD_INTEGER ),
	DEFINE_FIELD( m_flAmmoUseTime, FIELD_TIME ),
	DEFINE_FIELD( m_flShakeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flStartFireTime, FIELD_TIME ),
	DEFINE_FIELD( m_flDmgTime, FIELD_TIME ),
	DEFINE_FIELD( m_flFireAnimTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastHitTime, FIELD_TIME ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( asw_weapon_chainsaw, CASW_Weapon_Chainsaw );
PRECACHE_WEAPON_REGISTER( asw_weapon_chainsaw );

#ifndef CLIENT_DLL
BEGIN_DATADESC( CASW_Weapon_Chainsaw )
	DEFINE_FIELD( m_fireState, FIELD_INTEGER ),
	DEFINE_FIELD( m_flAmmoUseTime, FIELD_TIME ),
	DEFINE_FIELD( m_flShakeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flStartFireTime, FIELD_TIME ),
	DEFINE_FIELD( m_flDmgTime, FIELD_TIME ),
	DEFINE_FIELD( m_flFireAnimTime, FIELD_TIME ),
	DEFINE_FIELD( m_hSprite, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hNoise, FIELD_EHANDLE ),
END_DATADESC()
#endif

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CASW_Weapon_Chainsaw::CASW_Weapon_Chainsaw( void )
{
	m_flFireAnimTime = 0.0f;
	m_flTargetChainsawPitch = 0.0f;
	m_flDmgTime = 0.0f;
	m_bReloadsSingly	= false;
	m_bFiresUnderwater	= true;
	m_bPlayedIdleSound = false;
	m_pChainsawAttackSound = NULL;
	m_pChainsawAttackOffSound = NULL;
#ifdef GAME_DLL
	m_fLastForcedFireTime = 0;	// last time we forced an AI marine to push its fire button
#endif
}

CASW_Weapon_Chainsaw::~CASW_Weapon_Chainsaw()
{
	if (m_fireState != FIRE_OFF)
	{
		EndAttack();
	}
	else
	{
		if (m_bPlayedIdleSound)
		{
			StopSound( "ASW_Chainsaw.Start" );
			if ( CBaseEntity::IsAbsQueriesValid() )
				EmitSound( "ASW_Chainsaw.Stop" );
		}
	}
	StopChainsawSound();
	StopAttackOffSound();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Weapon_Chainsaw::Precache( void )
{
    PrecacheScriptSound( "ASW_Chainsaw.Start" );
	//PrecacheScriptSound( "ASW_Chainsaw.IdleLoop" );
	PrecacheScriptSound( "ASW_Chainsaw.Stop" );
	PrecacheScriptSound( "ASW_Chainsaw.attackOn" );
	//PrecacheScriptSound( "ASW_Chainsaw.AttackLoop" );
	PrecacheScriptSound( "ASW_Chainsaw.attackOff" );

	PrecacheModel( ASW_CHAINSAW_BEAM_SPRITE );
	PrecacheModel( ASW_CHAINSAW_FLARE_SPRITE );

	BaseClass::Precache();
}

bool CASW_Weapon_Chainsaw::HasAmmo()
{
	return true;
	//return m_iClip1 > 0;
}

bool CASW_Weapon_Chainsaw::Deploy( void )
{
	SetFiringState(FIRE_OFF);

	m_bPlayedIdleSound = true;
	EmitSound( "ASW_Chainsaw.Start" );
	SetWeaponIdleTime( gpGlobals->curtime + 0.7f );

	return BaseClass::Deploy();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CASW_Weapon_Chainsaw::PrimaryAttack( void )
{
	// If my clip is empty (and I use clips) start reload
	//if ( UsesClipsForAmmo1() && !m_iClip1 ) 
	//{
		//Reload();
		//return;
	//}

	CASW_Player *pPlayer = GetCommander();
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine || !pMarine->IsAlive())
	{
		EndAttack();
		return;
	}

	// don't fire underwater
	if ( pMarine->GetWaterLevel() == 3 )
	{
		if ( m_fireState != FIRE_OFF || m_hBeam )
		{
			EndAttack();
		}
		else
		{
			WeaponSound( EMPTY );
		}

		m_flNextPrimaryAttack = gpGlobals->curtime + GetWeaponInfo()->m_flFireRate;
		m_flNextSecondaryAttack = gpGlobals->curtime + GetWeaponInfo()->m_flFireRate;
		return;
	}

#ifdef GAME_DLL	// check for turning on lag compensation
	if (pPlayer && pMarine->IsInhabited())
	{
		CASW_Lag_Compensation::RequestLagCompensation( pPlayer, pPlayer->GetCurrentUserCommand() );
	}
#endif

	Vector vecSrc		= pMarine->Weapon_ShootPosition( );
	Vector	vecAiming = vec3_origin;
	if ( pPlayer && pMarine->IsInhabited() )
	{
		vecAiming = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187
	}
	else
	{
#ifndef CLIENT_DLL
		vecAiming = pMarine->GetActualShootTrajectory( vecSrc );
#endif
	}

	// make vecaiming go down at 45 degrees
	vecAiming.z = 0;
	VectorNormalize(vecAiming);
	vecAiming.z = -1.0f;
	VectorNormalize(vecAiming);

	switch( m_fireState )
	{
		case FIRE_OFF:
		{
			//if ( !HasAmmo() )
			//{
				//m_flNextPrimaryAttack = gpGlobals->curtime + 0.25;
				//m_flNextSecondaryAttack = gpGlobals->curtime + 0.25;
				//WeaponSound( EMPTY );
				//return;
			//}

			m_flAmmoUseTime = gpGlobals->curtime;// start using ammo ASAP.

            StopAttackOffSound();
			StartChainsawSound();

			SendWeaponAnim( ACT_VM_PRIMARYATTACK );
						
			m_flShakeTime = 0;
			m_flStartFireTime = gpGlobals->curtime;

			SetWeaponIdleTime( gpGlobals->curtime + 0.1 );

			m_flDmgTime = gpGlobals->curtime + ASW_CHAINSAW_PULSE_INTERVAL;			
			SetFiringState(FIRE_STARTUP);
		}
		break;

		case FIRE_STARTUP:
		{
			Fire( vecSrc, vecAiming );
		
			if ( gpGlobals->curtime >= ( m_flStartFireTime + ASW_CHAINSAW_CHARGE_UP_TIME ) )
			{
                //EmitSound( "ASW_Chainsaw.AttackLoop" );
				
				SetFiringState(FIRE_CHARGE);
			}

			if ( !HasAmmo() )
			{
				EndAttack();
				m_flNextPrimaryAttack = gpGlobals->curtime + 1.0;
				m_flNextSecondaryAttack = gpGlobals->curtime + 1.0;
			}
		}
		break;

		case FIRE_CHARGE:
		{
			Fire( vecSrc, vecAiming );
		
			if ( !HasAmmo() )
			{
				EndAttack();
				m_flNextPrimaryAttack = gpGlobals->curtime + 1.0;
				m_flNextSecondaryAttack = gpGlobals->curtime + 1.0;
			}
		}
		break;
	}
}

void CASW_Weapon_Chainsaw::Fire( const Vector &vecOrigSrc, const Vector &vecDir )
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
	{
		return;
	}

	//CSoundEnt::InsertSound( SOUND_COMBAT, GetAbsOrigin(), 450, 0.1 );
    //WeaponSound( SINGLE );

	Vector vecDest	= vecOrigSrc + (vecDir * ASW_CHAINSAW_RANGE);

	trace_t	tr;
	//UTIL_TraceLine( vecOrigSrc, vecDest, MASK_SHOT, pMarine, COLLISION_GROUP_NONE, &tr );
	UTIL_TraceHull( vecOrigSrc, vecDest, Vector( -5, -5, -5 ), Vector( 5, 5, 5 ), MASK_SHOT, pMarine, COLLISION_GROUP_NONE, &tr);

	//if ( tr.allsolid )
		//return;

	if ( m_flFireAnimTime < gpGlobals->curtime )
	{
		pMarine->DoAnimationEvent( PLAYERANIMEVENT_FIRE_GUN_PRIMARY );

		m_flFireAnimTime = gpGlobals->curtime + 0.1f;
	}

	CBaseEntity *pEntity = tr.m_pEnt;
	if ( pEntity == NULL )
		return;

	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( m_hSprite )
		{
			if ( pEntity->m_takedamage != DAMAGE_NO )
			{
				//m_hSprite->TurnOn();	// temp comment
			}
			else
			{
				m_hSprite->TurnOff();
			}
		}
	}

	if ( m_flDmgTime < gpGlobals->curtime )
	{
		m_bIsFiring = true;

		m_flLastHitTime = gpGlobals->curtime;
		m_flTargetChainsawPitch = 0.0f;

		// wide mode does damage to the ent, and radius damage
		if ( pEntity->m_takedamage != DAMAGE_NO )
		{
			ClearMultiDamage();
			CTakeDamageInfo info( this, pMarine, GetWeaponInfo()->m_flBaseDamage * g_pGameRules->GetDamageMultiplier(), DMG_SLASH );
			CalculateMeleeDamageForce( &info, vecDir, tr.endpos );
			pEntity->DispatchTraceAttack( info, vecDir, &tr );
			ApplyMultiDamage();
		}

		// radius damage a little more potent in multiplayer.
#ifndef CLIENT_DLL
		//RadiusDamage( CTakeDamageInfo( this, pMarine, sk_plr_dmg_asw_ml.GetFloat() * g_pGameRules->GetDamageMultiplier() / 4, DMG_ENERGYBEAM | DMG_BLAST | DMG_ALWAYSGIB ), tr.endpos, 128, CLASS_NONE, NULL );
#endif		

		if ( !pMarine->IsAlive() )
			return;

		// uses 5 ammo/second
		if ( gpGlobals->curtime >= m_flAmmoUseTime )
		{
			// chainsaw no longer uses ammo

			m_flAmmoUseTime = gpGlobals->curtime + 0.2;

			/*
			// decrement ammo
			//m_iClip1 -= 1;	
			
#ifdef GAME_DLL
			CASW_Marine *pMarine = GetMarine();
			if (pMarine && m_iClip1 <= 0 && pMarine->GetAmmoCount(m_iPrimaryAmmoType) <= 0 )
			{
				// check he doesn't have ammo in an ammo bay
				CASW_Weapon_Ammo_Bag* pAmmoBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetASWWeapon(0));
				if (!pAmmoBag)
					pAmmoBag = dynamic_cast<CASW_Weapon_Ammo_Bag*>(pMarine->GetASWWeapon(1));
				if (!pAmmoBag || !pAmmoBag->CanGiveAmmoToWeapon(this))
					pMarine->GetMarineSpeech()->Chatter(CHATTER_NO_AMMO);
			}
#endif
			*/
		}
		

		m_flDmgTime = gpGlobals->curtime + ASW_CHAINSAW_DISCHARGE_INTERVAL;
		if ( m_flShakeTime < gpGlobals->curtime )
		{
			CASW_Player *pPlayer = pMarine->GetCommander();
			if (pPlayer && pMarine->IsInhabited())
			{
// #ifndef CLIENT_DLL
// 				if (gpGlobals->maxClients == 1)	// only shake the screen from the server in singleplayer (in multi it'll be predicted)
// 				{
// 					ASW_TransmitShakeEvent( pPlayer, 5.0f, 100.0f, 1.75f, SHAKE_START );
// 				}				
// #else
// 				ASW_TransmitShakeEvent( pPlayer, 5.0f, 100.0f, 1.75f, SHAKE_START );
// #endif
			}
						
			m_flShakeTime = gpGlobals->curtime + 0.5;
		}
	}

	Vector vecUp, vecRight;
	QAngle angDir;

	VectorAngles( vecDir, angDir );
	AngleVectors( angDir, NULL, &vecRight, &vecUp );

	Vector tmpSrc = vecOrigSrc + (vecUp * -8) + (vecRight * 3);
	//UTIL_ImpactTrace( &tr, DMG_SLASH );
	UpdateEffect( tmpSrc, tr.endpos );
}

void CASW_Weapon_Chainsaw::UpdateEffect( const Vector &startPoint, const Vector &endPoint )
{
	//if ( !m_hBeam )
	//{
		//CreateEffect();
	//}

	//if ( m_hBeam )
	//{
		//m_hBeam->SetStartPos( endPoint );
	//}

	CASW_Marine* pOwner = GetMarine();
	
	if (!pOwner)
		return;

	// make sparks come out at end point
	Vector vecNormal = startPoint - endPoint;
	vecNormal.NormalizeInPlace();
#ifndef CLIENT_DLL
	CEffectData data;
	data.m_vOrigin = endPoint;	
	data.m_vNormal = vecNormal;
	CPASFilter filter( data.m_vOrigin );
	filter.SetIgnorePredictionCull(true);
	
	if (gpGlobals->maxClients > 1 && pOwner->IsInhabited() && pOwner->GetCommander())
	{
		// multiplayer game, where this marine is currently being controlled by a client, who will spawn his own effect
		// so just make the beam effect for all other clients		
		filter.RemoveRecipient(pOwner->GetCommander());
	}
	
	DispatchEffect( filter, 0.0, "ASWWelderSparks", data );
#else
	FX_Sparks( endPoint, 1, 2, vecNormal, 5, 32, 160 );
#endif

	// temp comment:
/*
	if ( m_hSprite )
	{
		m_hSprite->SetAbsOrigin( endPoint );

		m_hSprite->m_flFrame += 8 * gpGlobals->frametime;
		if ( m_hSprite->m_flFrame > m_hSprite->Frames() )
			m_hSprite->m_flFrame = 0;
	}
*/
	if ( m_hNoise )
	{
		m_hNoise->SetStartPos( endPoint );
	}
}

void CASW_Weapon_Chainsaw::CreateEffect( void )
{
#ifndef CLIENT_DLL    
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
	{
		return;
	}

	DestroyEffect();

	m_hBeam = CBeam::BeamCreate( ASW_CHAINSAW_BEAM_SPRITE, 1.75 );
	m_hBeam->PointEntInit( GetAbsOrigin(), this );
	m_hBeam->SetBeamFlags( FBEAM_SINENOISE );
	m_hBeam->SetEndAttachment( 1 );
	m_hBeam->AddSpawnFlags( SF_BEAM_TEMPORARY );	// Flag these to be destroyed on save/restore or level transition
	m_hBeam->SetOwnerEntity( pMarine );
	m_hBeam->SetScrollRate( 10 );
	m_hBeam->SetBrightness( 200 );
	m_hBeam->SetColor( 255, 255, 255 );
	m_hBeam->SetNoise( 0.025 );

	m_hNoise = CBeam::BeamCreate( ASW_CHAINSAW_BEAM_SPRITE, 2.5 );
	m_hNoise->PointEntInit( GetAbsOrigin(), this );
	m_hNoise->SetEndAttachment( 1 );
	m_hNoise->AddSpawnFlags( SF_BEAM_TEMPORARY );
	m_hNoise->SetOwnerEntity( pMarine );
	m_hNoise->SetScrollRate( 25 );
	m_hNoise->SetBrightness( 200 );
	m_hNoise->SetColor( 255, 255, 255 );
	m_hNoise->SetNoise( 0.8 );

	// temp comment
	//m_hSprite = CSprite::SpriteCreate( ASW_CHAINSAW_FLARE_SPRITE, GetAbsOrigin(), false );
	//m_hSprite->SetScale( 1.0 );
	//m_hSprite->SetTransparency( kRenderGlow, 255, 255, 255, 255, kRenderFxNoDissipation );
	//m_hSprite->AddSpawnFlags( SF_SPRITE_TEMPORARY );
	//m_hSprite->SetOwnerEntity( pMarine );
#endif    
}


void CASW_Weapon_Chainsaw::DestroyEffect( void )
{
#ifndef CLIENT_DLL    
	if ( m_hBeam )
	{
		UTIL_Remove( m_hBeam );
		m_hBeam = NULL;
	}
	if ( m_hNoise )
	{
		UTIL_Remove( m_hNoise );
		m_hNoise = NULL;
	}
	// temp comment:
	//if ( m_hSprite )
	//{
		//m_hSprite->Expand( 10, 500 );
		//m_hSprite = NULL;
	//}
#endif
}

void CASW_Weapon_Chainsaw::EndAttack( void )
{
	
	
	if ( m_fireState != FIRE_OFF )
	{
		StartAttackOffSound();

		Vector vecEjectPos, vecEjectPos2;
		QAngle angEject, angEject2;
		int iAttachment = LookupAttachment( "eject1" );
		GetAttachment( iAttachment, vecEjectPos, angEject );

		unsigned char color[3];
		color[0] = 50;
		color[1] = 128;
		color[2] = 50;		

		iAttachment = LookupAttachment( "eject2" );
		GetAttachment( iAttachment, vecEjectPos2, angEject2 );


#ifdef CLIENT_DLL
		//FX_Smoke( vecEjectPos, angEject, 0.5, 5, &color[0], 192 );
		//FX_Smoke( vecEjectPos2, angEject2, 0.5, 5, &color[0], 192 );
#else
		//CPVSFilter filter( vecEjectPos );
		//te->Smoke( filter, 0.0, &vecEjectPos, g_sModelIndexSmoke, 0.5f, 10 );
		//te->Smoke( filter, 0.0, &vecEjectPos2, g_sModelIndexSmoke, 0.5f, 10 );
#endif
	}

	StopChainsawSound();
	
	SetWeaponIdleTime( gpGlobals->curtime + 2.0 );
	m_flNextPrimaryAttack = gpGlobals->curtime + GetWeaponInfo()->m_flFireRate;
	m_flNextSecondaryAttack = gpGlobals->curtime + GetWeaponInfo()->m_flFireRate;

	SetFiringState(FIRE_OFF);

	ClearIsFiring();

	DestroyEffect();
}

void CASW_Weapon_Chainsaw::Drop( const Vector &vecVelocity )
{
	if (m_fireState != FIRE_OFF)
	{
		EndAttack();
	}
	else
	{
		StopChainsawSound();
		StopAttackOffSound();
		StopSound( "ASW_Chainsaw.Start" );
		EmitSound( "ASW_Chainsaw.Stop" );
	}

	BaseClass::Drop( vecVelocity );
}

bool CASW_Weapon_Chainsaw::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	if (m_fireState != FIRE_OFF)
	{
		EndAttack();
	}
	else
	{
		StopChainsawSound();
		StopAttackOffSound();
		StopSound( "ASW_Chainsaw.Start" );
		EmitSound( "ASW_Chainsaw.Stop" );
	}

	return BaseClass::Holster( pSwitchingTo );
}

void CASW_Weapon_Chainsaw::WeaponIdle( void )
{
	if ( !HasWeaponIdleTimeElapsed() )
		return;
	
	//Msg("%f CASW_Weapon_Chainsaw::WeaponIdle\n", gpGlobals->curtime);

	float flIdleTime;
	if ( m_fireState != FIRE_OFF )
	{
		//Msg("  ending attack\n", gpGlobals->curtime);
		EndAttack();
		flIdleTime = gpGlobals->curtime + 1.4f;
	}
	else
	{
		//Msg("  idle looping\n", gpGlobals->curtime);
		//EmitSound( "ASW_Chainsaw.IdleLoop" );
		flIdleTime = gpGlobals->curtime + 1.7f;
	}
	
	//int iAnim;

	//float flRand = random->RandomFloat( 0,1 );
	
	//if ( flRand <= 0.5 )
	//{
		//iAnim = ACT_VM_IDLE;
		//flIdleTime = gpGlobals->curtime + 1.4f;
	//}
	//else 
	//{
		//iAnim = ACT_VM_FIDGET;
		//flIdleTime = gpGlobals->curtime + 3.0;
	//}

	//SendWeaponAnim( iAnim );

	SetWeaponIdleTime( flIdleTime );
}

void CASW_Weapon_Chainsaw::SetFiringState(CHAINSAW_FIRE_STATE state)
{
#ifdef CLIENT_DLL
	//Msg("[C] SetFiringState %d\n", state);
#else
	//Msg("[C] SetFiringState %d\n", state);
#endif
	m_fireState = state;
}

bool CASW_Weapon_Chainsaw::ShouldMarineMoveSlow()
{
	return m_fireState != FIRE_OFF;
}

#ifdef GAME_DLL
void CASW_Weapon_Chainsaw::GetButtons(bool& bAttack1, bool& bAttack2, bool& bReload, bool& bOldReload, bool& bOldAttack1 )
{
	CASW_Marine *pMarine = GetMarine();

	// make AI fire this weapon whenever they have an enemy within a certain range
	if (pMarine && !pMarine->IsInhabited())
	{
		bool bHasEnemy = (pMarine->GetEnemy() && pMarine->GetEnemy()->GetAbsOrigin().DistTo(pMarine->GetAbsOrigin()) < 250.0f);

		if (bHasEnemy)
			m_fLastForcedFireTime = gpGlobals->curtime;

		bAttack1 = (bHasEnemy || gpGlobals->curtime < m_fLastForcedFireTime + 1.0f);	// fire for 2 seconds after killing our enemy
		bAttack2 = false;
		bReload = false;
		bOldReload = false;


		return;
	}

	BaseClass::GetButtons( bAttack1, bAttack2, bReload, bOldReload, bOldAttack1 );
}
#endif

void CASW_Weapon_Chainsaw::ItemPostFrame()
{
	BaseClass::ItemPostFrame();

	AdjustChainsawPitch();
}

ConVar asw_chainsaw_pitch_bite_rate( "asw_chainsaw_pitch_bite_rate", "50.0", FCVAR_CHEAT | FCVAR_REPLICATED, "How quickly the chainsaw pitch changes when attack hits somethings" );
ConVar asw_chainsaw_pitch_return_rate( "asw_chainsaw_pitch_return_rate", "50.0", FCVAR_CHEAT | FCVAR_REPLICATED, "How quickly the pitch returns to normal when attacking chainsaw doesn't hit anything" );
ConVar asw_chainsaw_pitch_return_delay( "asw_chainsaw_pitch_return_delay", "0.5", FCVAR_CHEAT | FCVAR_REPLICATED, "How long after attacking something before the chainsaw pitch returns to normal" );
ConVar asw_chainsaw_pitch_target( "asw_chainsaw_pitch_target", "85.0", FCVAR_CHEAT | FCVAR_REPLICATED, "Target pitch when chainsaw starts to attack something" );
ConVar asw_chainsaw_pitch_range( "asw_chainsaw_pitch_range", "10.0", FCVAR_CHEAT | FCVAR_REPLICATED, "Random variation applied above and below target pitch" );
ConVar asw_chainsaw_attack_fade_time( "asw_chainsaw_attack_fade_time", "0.25", FCVAR_CHEAT | FCVAR_REPLICATED, "Time for chainsaw attack sound to fade out" );

ConVar asw_chainsaw_shake_amplitude( "asw_chainsaw_shake_amplitude", "12.5", FCVAR_CHEAT | FCVAR_REPLICATED );
ConVar asw_chainsaw_shake_frequency( "asw_chainsaw_shake_frequency", "100.0", FCVAR_CHEAT | FCVAR_REPLICATED );
ConVar asw_chainsaw_debug( "asw_chainsaw_debug", "0", FCVAR_CHEAT | FCVAR_REPLICATED );

#ifdef CLIENT_DLL
ConVar asw_chainsaw_shake_duration( "asw_chainsaw_shake_duration", "1.0", FCVAR_CHEAT );
#endif

void CASW_Weapon_Chainsaw::AdjustChainsawPitch()
{
	if ( !m_pChainsawAttackSound )
	{
		if ( asw_chainsaw_debug.GetBool() )
		{
			Msg( "No chainsaw attack sound, aborting\n" );
		}
		return;
	}

	// Translated into the pitch values as represented in the soundscripts that would mean roughly that you
	// change the pitch value to randomly land between 85 and 90. (Pitch value 100 equals no change. Pitch value 50 is one octave lower.)
	// The pitch down should happen over 100 milliseconds. 400 ms later (half as second after the impact triggered the pitch down) 
	// reset to the original pitch value over 250 ms. 
	
	float flTransitionRate = 50.0f;

	// check for returning to normal pitch
	if ( ( gpGlobals->curtime - m_flLastHitTime ) > asw_chainsaw_pitch_return_delay.GetFloat() )
	{
		m_flTargetChainsawPitch = 100.0f;	
		flTransitionRate = asw_chainsaw_pitch_return_rate.GetFloat();
	}
	else if ( m_flTargetChainsawPitch == 0.0f )	// just started attacking something
	{
		float flPitchMin = asw_chainsaw_pitch_target.GetFloat() - asw_chainsaw_pitch_range.GetFloat();
		float flPitchMax = asw_chainsaw_pitch_target.GetFloat() + asw_chainsaw_pitch_range.GetFloat();
		if ( asw_chainsaw_debug.GetBool() )
		{
			Msg( "pitch min/max( %f %f )\n", flPitchMin, flPitchMax );
		}
		m_flTargetChainsawPitch = RandomFloat( flPitchMin, flPitchMax );
		flTransitionRate = asw_chainsaw_pitch_bite_rate.GetFloat();

#ifdef CLIENT_DLL
		// move this somewhere else....
		ScreenShake_t shake;
		shake.command = SHAKE_STOP;
		shake.amplitude = 0;

		HACK_GETLOCALPLAYER_GUARD( "ASW_AdjustChainsawPitch" );
		GetViewEffects()->Shake( shake );

		shake.command	= SHAKE_START;
		shake.amplitude = asw_chainsaw_shake_amplitude.GetFloat();
		shake.frequency = asw_chainsaw_shake_frequency.GetFloat();
		shake.duration	= asw_chainsaw_shake_duration.GetFloat();

		GetViewEffects()->Shake( shake );
#endif
	}

	if ( asw_chainsaw_debug.GetBool() )
	{
		Msg( "Changing chainsaw pitch to %f transition rate %f\n", m_flTargetChainsawPitch, flTransitionRate );
	}

	float flCurPitch = CSoundEnvelopeController::GetController().SoundGetPitch( m_pChainsawAttackSound );
	if ( flCurPitch < m_flTargetChainsawPitch )
	{
		flCurPitch = MIN( flCurPitch + flTransitionRate * gpGlobals->curtime, m_flTargetChainsawPitch );
	}
	else if ( flCurPitch > m_flTargetChainsawPitch )
	{
		flCurPitch = MAX( flCurPitch - flTransitionRate * gpGlobals->curtime, m_flTargetChainsawPitch );
	}
	else
	{
		// already at the right pitch
		return;
	}
	
	CSoundEnvelopeController::GetController().SoundChangePitch( m_pChainsawAttackSound, flCurPitch, 0.0f );
}

void CASW_Weapon_Chainsaw::StartChainsawSound()
{
	if ( !m_pChainsawAttackSound )
	{
		StopSound( "ASW_Chainsaw.Start" );

		CPASAttenuationFilter filter( this );
		m_pChainsawAttackSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "ASW_Chainsaw.attackOn" );
		CSoundEnvelopeController::GetController().Play( m_pChainsawAttackSound, 1.0, 100 );
	}
}

void CASW_Weapon_Chainsaw::StopChainsawSound()
{
	if ( m_pChainsawAttackSound )
	{
		CSoundEnvelopeController::GetController().SoundFadeOut( m_pChainsawAttackSound, asw_chainsaw_attack_fade_time.GetFloat(), true );
		m_pChainsawAttackSound = NULL;
	}
}

void CASW_Weapon_Chainsaw::StartAttackOffSound()
{
	float flCurPitch = 100;
	
	if ( m_pChainsawAttackSound )
	{
		flCurPitch = CSoundEnvelopeController::GetController().SoundGetPitch( m_pChainsawAttackSound );
	}

	if ( !m_pChainsawAttackOffSound )
	{
		CPASAttenuationFilter filter( this );
		m_pChainsawAttackOffSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "ASW_Chainsaw.attackOff" );
		CSoundEnvelopeController::GetController().Play( m_pChainsawAttackOffSound, 0.0, flCurPitch );
	}

	CSoundEnvelopeController::GetController().SoundChangeVolume( m_pChainsawAttackOffSound, 1.0, asw_chainsaw_attack_fade_time.GetFloat() );
	CSoundEnvelopeController::GetController().SoundChangePitch( m_pChainsawAttackOffSound, 100, 1.0f / asw_chainsaw_pitch_return_rate.GetFloat() );
}

void CASW_Weapon_Chainsaw::StopAttackOffSound()
{
	if ( m_pChainsawAttackOffSound )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pChainsawAttackOffSound );
		m_pChainsawAttackOffSound = NULL;
	}
}

#define ASW_CHAINSAW_SYNC_KILL_RANGE 60

bool CASW_Weapon_Chainsaw::CheckSyncKill( byte &forced_action, short &sync_kill_ent )
{
	// If not firing, don't do anything
	if ( !IsFiring() ) //m_fireState <= FIRE_OFF
		return false;

	// check for enemies in front of the player
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return false;

	if ( pMarine->GetCurrentMeleeAttack() )
		return false;

	Vector vecSrc = pMarine->Weapon_ShootPosition();
	Vector vecDir;
	AngleVectors( pMarine->EyeAngles(), &vecDir );
	Vector vecDest	= vecSrc + ( vecDir * ASW_CHAINSAW_SYNC_KILL_RANGE );

	trace_t	tr;
	UTIL_TraceHull( vecSrc, vecDest, Vector( -5, -5, -5 ), Vector( 5, 5, 5 ), MASK_SHOT, pMarine, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f && tr.m_pEnt && tr.m_pEnt->Classify() == CLASS_ASW_DRONE )
	{
		forced_action = FORCED_ACTION_CHAINSAW_SYNC_KILL;
		sync_kill_ent = tr.m_pEnt->entindex();
		return true;
	}

	return false;
}