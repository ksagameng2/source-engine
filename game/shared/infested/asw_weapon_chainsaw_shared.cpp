#include "cbase.h"
#include "npcevent.h"
#include "Sprite.h"
#include "beam_shared.h"
#include "takedamageinfo.h"
#include "gamerules.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_baseplayer.h"
#include "c_asw_player.h"
#include "c_asw_marine.h"
#include "c_te_effect_dispatch.h"
#include "fx.h"
#include "c_asw_alien.h"
#include "soundenvelope.h"
#include "ivieweffects.h"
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
#include "asw_alien.h"
#include "particle_parse.h"
#include "asw_persistent_items.h"
#endif

#include "debugoverlay_shared.h"

#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "IEffects.h"

#include "shake.h"
#include "asw_util_shared.h"
#include "asw_fx_shared.h"
#include "asw_weapon_chainsaw_shared.h"


#define ASW_CHAINSAW_CHARGE_UP_TIME  1.0
#define ASW_CHAINSAW_PULSE_INTERVAL			0.1
#define ASW_CHAINSAW_DISCHARGE_INTERVAL		0.1

static const float CHAINSAW_BLADE_LENGTH = 28.0f; // used for attack traces

extern int	g_sModelIndexSmoke;			// (in combatweapon.cpp) holds the index for the smoke cloud
extern ConVar asw_melee_debug;



IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Chainsaw, DT_ASW_Weapon_Chainsaw );

BEGIN_NETWORK_TABLE( CASW_Weapon_Chainsaw, DT_ASW_Weapon_Chainsaw )
END_NETWORK_TABLE()    

#if defined( CLIENT_DLL )
BEGIN_PREDICTION_DATA( CASW_Weapon_Chainsaw )
END_PREDICTION_DATA()
#endif


LINK_ENTITY_TO_CLASS( asw_weapon_chainsaw, CASW_Weapon_Chainsaw );
PRECACHE_WEAPON_REGISTER( asw_weapon_chainsaw );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CASW_Weapon_Chainsaw::CASW_Weapon_Chainsaw( void )
{
	m_bReloadsSingly	= false;
	m_bFiresUnderwater	= true;
	m_bPlayedIdleSound = false;
	m_flAttackStartAnimDuration = 0.0f;
	m_flAttackLoopAnimDuration = 0.0f;
	m_flAttackEndAnimDuration = 0.0f;
#ifdef GAME_DLL
	m_fLastForcedFireTime = 0;	// last time we forced an AI marine to push its fire button
#endif

#ifdef CLIENT_DLL
	// play charge FX
	m_bCanCharge = true;
	m_pChainsawAttackSound = NULL;
#endif
}

CASW_Weapon_Chainsaw::~CASW_Weapon_Chainsaw()
{
	if ( m_bIsFiring )
	{
		EndAttack();
	}

	if (m_bPlayedIdleSound)
	{
		if ( CBaseEntity::IsAbsQueriesValid() )
		{
			EmitSound( "ASW_Chainsaw.Stop" );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Weapon_Chainsaw::Precache( void )
{
	PrecacheScriptSound( "ASW_Chainsaw.Start" );
	PrecacheScriptSound( "ASW_Chainsaw.attackOn" );
	PrecacheScriptSound( "ASW_Chainsaw.attackOff" );
	PrecacheScriptSound( "ASW_Chainsaw.Stop" );
	PrecacheEffect( "melee_release" );
	PrecacheEffect( "melee_charging" );
	PrecacheEffect( "melee_charged" );

	BaseClass::Precache();
}

bool CASW_Weapon_Chainsaw::Deploy( void )
{
	m_bPlayedIdleSound = true;
	EmitSound( "ASW_Chainsaw.Start" );
	SetWeaponIdleTime( gpGlobals->curtime + 0.7f );

	return BaseClass::Deploy();
}

void CASW_Weapon_Chainsaw::OnMeleeAttackBegin( CASW_Melee_Attack *pAttack, CASW_Melee_Attack *pPrevAttack )
{
	Assert( pAttack );

	m_bIsFiring = true;
	//EmitSound( "ASW_Chainsaw.attackOn" );
#ifdef CLIENT_DLL
	StartChainsawSound();
#endif
}

void CASW_Weapon_Chainsaw::OnMeleeAttackEnd( CASW_Melee_Attack *pAttack )
{
	EmitSound( "ASW_Chainsaw.attackOff" );
#ifdef CLIENT_DLL
	StopChainsawSound();
#endif

	CASW_Marine *pMarine = GetMarine();
	if ( pMarine )
	{
		pMarine->SetAttachedEntity( NULL );
	}

	EndAttack();
	m_bIsFiring = false;
}


void CASW_Weapon_Chainsaw::ChargeReleaseAttack()
{

}

void CASW_Weapon_Chainsaw::ImpactEffect( const Vector &startPoint, const Vector &endPoint )
{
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
}

void CASW_Weapon_Chainsaw::EndAttack( void )
{
	if ( GetMarine() )
	{	
		GetMarine()->SetAttachedEntity( NULL );
	}


	SetWeaponIdleTime( gpGlobals->curtime + m_flAttackEndAnimDuration );
	m_flNextPrimaryAttack = gpGlobals->curtime + m_flAttackEndAnimDuration;
	m_flNextSecondaryAttack = gpGlobals->curtime + m_flAttackEndAnimDuration;

	ClearIsFiring();
}

void CASW_Weapon_Chainsaw::Drop( const Vector &vecVelocity )
{
	if ( m_bIsFiring )
	{
		EndAttack();
	}

#ifdef CLIENT_DLL
	EmitSound( "ASW_Chainsaw.Stop" );
#endif

	BaseClass::Drop( vecVelocity );
}

bool CASW_Weapon_Chainsaw::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	if ( m_bIsFiring )
	{
		EndAttack();
	}

#ifdef CLIENT_DLL
	EmitSound( "ASW_Chainsaw.Stop" );
#endif

	return BaseClass::Holster( pSwitchingTo );
}

void CASW_Weapon_Chainsaw::WeaponIdle( void )
{
	if ( !HasWeaponIdleTimeElapsed() )
		return;
	
	float flIdleTime;
	if ( m_bIsFiring )
	{
		EndAttack();
		flIdleTime = gpGlobals->curtime + 1.4f;
	}
	else
	{
		flIdleTime = gpGlobals->curtime + 1.7f;
	}

	SetWeaponIdleTime( flIdleTime );
}

bool CASW_Weapon_Chainsaw::ShouldMarineMoveSlow()
{
	CASW_Marine *pMarine = GetMarine();
	CASW_Melee_Attack *pAttack = pMarine ? pMarine->GetCurrentMeleeAttack() : NULL;
	if ( pMarine && pAttack )
	{
		return pMarine->GetActiveASWWeapon() == this; //!Q_stricmp( pAttack->m_szActiveWeapon, GetClassname() );
	}
	return false;
}


void CASW_Weapon_Chainsaw::GetButtons(bool& bAttack1, bool& bOldAttack1, bool& bAttack2, bool& bOldAttack2, bool& bReload, bool& bOldReload )
{
#ifdef GAME_DLL
	CASW_Marine *pMarine = GetMarine();

	// make AI fire this weapon whenever they have an enemy within a certain range
	if (pMarine && !pMarine->IsInhabited())
	{
		bool bHasEnemy = (pMarine->GetEnemy() && pMarine->GetEnemy()->GetAbsOrigin().DistTo(pMarine->GetAbsOrigin()) < 250.0f);

		if (bHasEnemy)
			m_fLastForcedFireTime = gpGlobals->curtime;

		bAttack1 = (bHasEnemy || gpGlobals->curtime < m_fLastForcedFireTime + 1.0f);	// fire for 2 seconds after killing our enemy
		bOldAttack1 = false;
		bOldAttack2 = false;
		bAttack2 = false;
		bReload = false;
		bOldReload = false;


		return;
	}
#endif
	BaseClass::GetButtons(bAttack1, bOldAttack1, bAttack2, bOldAttack2, bReload, bOldReload);

	// undone: separate firing and melee for now
	//// chainsaw automatically fires when you do melee attacks
	//if ( pMarine && pMarine->GetCurrentMeleeAttack() )
	//{
	//	bAttack1 = true;
	//}
}

#ifdef GAME_DLL
// chainsaw always makes aliens flinch
bool CASW_Weapon_Chainsaw::ShouldAlienFlinch( CBaseEntity *pAlien, const CTakeDamageInfo &info )
{
	CASW_Alien* pAlienReally = dynamic_cast<CASW_Alien*>(pAlien); // TODO: just change the function signature
	if ( pAlienReally && pAlienReally->GetAlienQuality() <= NPC_QUALITY_NORMAL )
	{
		return true;
	}
	else
	{
		return false;
	}
}
#endif

void CASW_Weapon_Chainsaw::OnMeleeDamageTraceHit( CTakeDamageInfo &info, Vector &vecDir, trace_t* tr, CASW_Melee_Attack *pAttack )
{
#ifdef GAME_DLL
	UTIL_ASW_ChainsawBleed( tr->endpos, vecDir, 4 );
 
	CEffectData	data;

	data.m_vOrigin = tr->endpos;
	data.m_vNormal = -vecDir;
	data.m_flScale = 1;

	DispatchEffect( "GrubGib", data );
#else
	m_flLastHitTime = gpGlobals->curtime;
	m_flTargetChainsawPitch = 0.0f;
#endif
}

#ifdef CLIENT_DLL
ConVar asw_melee_chainsaw_shake_amplitude( "asw_melee_chainsaw_shake_amplitude", "12.5", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_shake_frequency( "asw_melee_chainsaw_shake_frequency", "100.0", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_shake_duration( "asw_melee_chainsaw_shake_duration", "1.0", FCVAR_CHEAT );
#endif

void CASW_Weapon_Chainsaw::ItemPostFrame()
{
#ifdef CLIENT_DLL
	AdjustChainsawPitch();
#endif
}

#ifdef CLIENT_DLL
static const float PITCH_DOWN_DURATION = 0.1f;
static const float PITCH_UP_TIME = 0.5f;
static const float PITCH_UP_DURATION = 0.25f;

ConVar asw_melee_chainsaw_pitch_down_duration( "asw_melee_chainsaw_pitch_down_duration", "0.1", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_pitch_up_duration( "asw_melee_chainsaw_pitch_up_duration", "0.25", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_pitch_up_time( "asw_melee_chainsaw_pitch_up_time", "0.5", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_pitch_down_target( "asw_melee_chainsaw_pitch_down_target", "85.0", FCVAR_CHEAT );
ConVar asw_melee_chainsaw_pitch_down_range( "asw_melee_chainsaw_pitch_down_range", "10.0", FCVAR_CHEAT );

void CASW_Weapon_Chainsaw::AdjustChainsawPitch()
{
	if ( !m_pChainsawAttackSound )
	{
		return;
	}

	// Translated into the pitch values as represented in the soundscripts that would mean roughly that you
	// change the pitch value to randomly land between 85 and 90. (Pitch value 100 equals no change. Pitch value 50 is one octave lower.)
	// The pitch down should happen over 100 milliseconds. 400 ms later (half as second after the impact triggered the pitch down) 
	// reset to the original pitch value over 250 ms. 
	
	float flPitchTransitionTime = 0.0f;
	if ( m_flTargetChainsawPitch == 0.0f )
	{
		float flPitchMin = asw_melee_chainsaw_pitch_down_target.GetFloat() - asw_melee_chainsaw_pitch_down_range.GetFloat();
		float flPitchMax = asw_melee_chainsaw_pitch_down_target.GetFloat() + asw_melee_chainsaw_pitch_down_range.GetFloat();
		m_flTargetChainsawPitch = RandomFloat( flPitchMin, flPitchMax );
		//flPitchTransitionTime = PITCH_DOWN_DURATION;
		flPitchTransitionTime = asw_melee_chainsaw_pitch_down_duration.GetFloat();

		// move this somewhere else....
		ScreenShake_t shake;
		shake.command = SHAKE_STOP;
		shake.amplitude = 0;

		HACK_GETLOCALPLAYER_GUARD( "ASW_AdjustChainsawPitch" );
		GetViewEffects()->Shake( shake );

		shake.command	= SHAKE_START;
		shake.amplitude = asw_melee_chainsaw_shake_amplitude.GetFloat();
		shake.frequency = asw_melee_chainsaw_shake_frequency.GetFloat();
		shake.duration	= asw_melee_chainsaw_shake_duration.GetFloat();

		GetViewEffects()->Shake( shake );
	}
	else if ( m_flTargetChainsawPitch < 100.0f && (gpGlobals->curtime - m_flLastHitTime) > asw_melee_chainsaw_pitch_up_time.GetFloat() )
	{
		m_flTargetChainsawPitch = 100.0f;	
		//flPitchTransitionTime = PITCH_UP_DURATION;
		flPitchTransitionTime = asw_melee_chainsaw_pitch_up_duration.GetFloat();
	}
	else
	{
		return;
	}

	CSoundEnvelopeController::GetController().SoundChangePitch( m_pChainsawAttackSound, m_flTargetChainsawPitch, flPitchTransitionTime );
}

void CASW_Weapon_Chainsaw::StartChainsawSound()
{
	if ( !m_pChainsawAttackSound )
	{
		CPASAttenuationFilter filter( this );
		m_pChainsawAttackSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "ASW_Chainsaw.attackOn" );
		CSoundEnvelopeController::GetController().Play( m_pChainsawAttackSound, 1.0, 100 );
	}
}

void CASW_Weapon_Chainsaw::StopChainsawSound()
{
	if ( m_pChainsawAttackSound )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pChainsawAttackSound );
		m_pChainsawAttackSound = NULL;
	}
}
#endif