#include "cbase.h"

#include "asw_weapon_healstation_shared.h"
#include "asw_marine_skills.h"
#include "asw_util_shared.h"
#include "particle_parse.h"
#ifdef CLIENT_DLL
	#include <vgui/isurface.h>
	#include "prediction.h"
	#include "c_asw_marine.h"
#else
	#include "asw_player.h"
	#include "asw_marine.h"
	#include "asw_marine_speech.h"
	#include "asw_gamerules.h"
	#include "asw_triggers.h"
	#include "soundenvelope.h"
	#include "ai_senses.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//////////////////////////
// HEAL GRENADE PROJECTILE
//////////////////////////
#define HEALTSTTATION_USE_AREA_RANGE 80.0f
//#define ASW_HEALTHSTATION_USE_DIST 160

#ifdef CLIENT_DLL

//Precahce the effects
PRECACHE_REGISTER_BEGIN( GLOBAL, ASWPrecacheEffectHealStations )

PRECACHE_REGISTER_END()

IMPLEMENT_CLIENTCLASS_DT( C_ASW_HealStation_Object, DT_ASW_HealStation_Object, CASW_HealStation_Object )
	//RecvPropFloat(RECVINFO(m_fHealProgress)),	
	RecvPropBool(RECVINFO(m_bAssembled)),
	RecvPropFloat(RECVINFO(m_fAssembleProgress)),	
END_RECV_TABLE()

bool C_ASW_HealStation_Object::s_bLoadedHealthStationIcons = false;
int  C_ASW_HealStation_Object::s_nHealthStationIconTextureID = -1;

C_ASW_HealStation_Object::C_ASW_HealStation_Object()
{
	m_bAssembled = false;
	m_fAssembleProgress = 0;
}

int C_ASW_HealStation_Object::GetHealthStationIconTextureID()
{
	if (!s_bLoadedHealthStationIcons)
	{
		// load the portrait textures
		s_nHealthStationIconTextureID = vgui::surface()->CreateNewTextureID();		
		vgui::surface()->DrawSetTextureFile( s_nHealthStationIconTextureID, "vgui/swarm/UseIcons/UseIconTakeMedkit", true, false);
		s_bLoadedHealthStationIcons = true;
	}

	return s_nHealthStationIconTextureID;
}

bool C_ASW_HealStation_Object::IsUsable( C_BaseEntity *pUser )
{
	C_ASW_Marine *pMarine = dynamic_cast<C_ASW_Marine *>(pUser);
	if ( !pMarine || !m_bAssembled )
		return false;

	return ( GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() ) < HEALTSTTATION_USE_AREA_RANGE ); 
}

bool C_ASW_HealStation_Object::GetUseAction(ASWUseAction &action, C_ASW_Marine *pUser)
{
	C_ASW_Marine *pMarine = dynamic_cast<C_ASW_Marine *>(pUser);
	if ( !pMarine || !m_bAssembled )
		return false;

	action.bShowUseKey = true;
	action.iUseIconTexture = GetHealthStationIconTextureID();
	TryLocalize( "#asw_use_health_station", action.wszText, sizeof( action.wszText ) );

	if ( pMarine->GetHealth() >= pMarine->GetMaxHealth() )
	{
		TryLocalize( "#asw_use_health_station_deny", action.wszText, sizeof( action.wszText ) );
		action.bShowUseKey = false;
		action.UseIconRed = 255;
		action.UseIconGreen = 0;
		action.UseIconBlue = 0;
	}
	else
	{
		action.UseIconRed = 255;
		action.UseIconGreen = 255;
		action.UseIconBlue = 255;
	}

	action.UseTarget = this;
	action.fProgress = -1;
	if ( pMarine->m_hUsingEntity.Get() == this )
	{
		TryLocalize( "#asw_use_health_station_connecting", action.wszText, sizeof( action.wszText ) );
		float flProgress = 1.0f - (((pMarine->GetHealthStationUseStart() + 5.0f) - gpGlobals->curtime) / 5.0f);
		action.fProgress = flProgress;
		action.bShowUseKey = false;
	}

	action.iInventorySlot = -1;
	return true;
}

#else

#define HEALTHSTATION_MODEL "models/items/healthbeacon/healthbeacon.mdl"


LINK_ENTITY_TO_CLASS( asw_healstation_object, CASW_HealStation_Object );

BEGIN_DATADESC( CASW_HealStation_Object )
	//DEFINE_FIELD(m_fHealProgress, FIELD_FLOAT),
	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_SOUNDPATCH( m_pHealingInUseSound ),
	DEFINE_FIELD( m_bAssembled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fAssembleProgress, FIELD_FLOAT ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_HealStation_Object, DT_ASW_HealStation_Object )
	//SendPropFloat		(SENDINFO(m_fHealProgress)),
	SendPropBool(SENDINFO(m_bAssembled)),
	SendPropFloat(SENDINFO(m_fAssembleProgress)),
END_SEND_TABLE()


ConVar asw_healstation_gravity( "asw_healstation_gravity", "2000", FCVAR_CHEAT, "Gravity of healstations" );


CASW_HealStation_Object::CASW_HealStation_Object()
{
	//m_fHealProgress = 0;
	m_pHealingInUseSound = NULL;
	m_flHealPerSecond = 5.0f;
	m_bAssembled = false;
	m_fAssembleProgress = 0;
}

void CASW_HealStation_Object::Spawn( void )
{
	Precache( );

	SetModel( HEALTHSTATION_MODEL );
	UTIL_SetSize( this, Vector( -24, -24, -1 ), Vector( 24, 24, 80 ) );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );

	SetBloodColor( DONT_BLEED );
	SetHealth( 10 );

	m_takedamage = DAMAGE_YES;

	SetFriction( 0.9f );
	SetGravity( UTIL_ScaleForGravity( 1000 ) );

	//CapabilitiesClear();
	//CapabilitiesAdd( bits_CAP_MOVE_GROUND );

	AddEffects( EF_NOSHADOW|EF_NORECEIVESHADOW );
	AddFlag( FL_OBJECT );
	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );

	SetCollisionGroup( COLLISION_GROUP_PLAYER );

	/*
	// Tumble in air
	QAngle vecAngVelocity( 0, random->RandomFloat ( -100, -500 ), 0 );
	SetLocalAngularVelocity( vecAngVelocity );
*/

	ResetSequence( LookupSequence( "deploy" ) );
	SetThink( &CASW_HealStation_Object::AnimThink );	
	SetNextThink( gpGlobals->curtime + 0.5f );

	// join the flares team so that aliens will hate us
	ChangeFaction( FACTION_FLARES );
	g_AI_SensedObjectsManager.AddEntity( this );
}

void CASW_HealStation_Object::Precache( void )
{
	PrecacheScriptSound( "ASW_HealthStation.Use_Loop" );
	PrecacheScriptSound( "ASW_HealthStation.BeginUse" );
	PrecacheScriptSound( "ASW_HealthStation.Deploy" );
	PrecacheScriptSound( "ASW_HealthStation.Activated" );
	PrecacheScriptSound( "ASW_HealthStation.Explode" );

	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );
	PrecacheModel( HEALTHSTATION_MODEL );

	BaseClass::Precache();
}

int CASW_HealStation_Object::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_HealStation_Object::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

void CASW_HealStation_Object::AnimThink( void )
{		
	if (!m_bAssembled)
	{
		//int iNumFrames = 144;
		//float flBuildTime = 10.0f;

		if ( m_fAssembleProgress >= 1.0f )
		{
			m_bAssembled = true;
			ResetSequence( LookupSequence( "active" ) );
			SetNextThink( gpGlobals->curtime + 0.25f );
			StudioFrameAdvance();
			EmitSound( "ASW_HealthStation.Activated" );
		}

		float flIncrement = 0.25;

		SetNextThink( gpGlobals->curtime + flIncrement );
		StudioFrameAdvance();

		m_fAssembleProgress = GetCycle();

		//Msg( "Build time: %f, Progress: %f\n", gpGlobals->curtime, m_fAssembleProgress );
	}
}

float CASW_HealStation_Object::GetObjectGravity( void )
{
	return asw_healstation_gravity.GetFloat();
}

/*
bool CASW_HealStation_Object::ShouldTouchEntity( CBaseEntity *pEntity )
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( pMarine )
	{
		return true;
	}

	return false;
}
*/

bool CASW_HealStation_Object::IsUsable(CBaseEntity *pUser)
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine *>(pUser);
	if ( !pMarine || !m_bAssembled )
		return false;

	// an in-range marine is permitted to use this object if he is in 
	// range and either: it is flagged usable (meaning not full), or
	// he is already using it.
	bool bInRange = ( GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() ) < HEALTSTTATION_USE_AREA_RANGE );

	return bInRange && !pMarine->IsIncap() && !pMarine->IsInfested();
}


void CASW_HealStation_Object::ActivateUseIcon( CASW_Player* pPlayer )
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if ( !pMarine || !pMarine->GetMarineProfile() || !m_bAssembled )//m_bIsLocked
		return;

	Msg( "%f: ActivateUseIcon %s\n", gpGlobals->curtime, pPlayer->GetPlayerName() );
	if ( pMarine->m_hUsingEntity.Get() == this )
	{
		Msg( "  already using so StopUsing\n" );
		pMarine->StopUsing();
		return;
	}

	if ( pMarine->GetHealth() >= pMarine->GetMaxHealth() )
	{
		CSingleUserRecipientFilter localfilter( pPlayer );
		localfilter.MakeReliable();		
		EmitSound( localfilter, entindex(), "ASWComputer.AccessDenied" );

		Msg( "  full on health so not using\n" );
		return;
	}
	else if ( pMarine->StartUsing( this ) )
	{
		pMarine->SetHealthStationUseStart( gpGlobals->curtime );
		pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
		Msg( "  started using\n" );
		//StartDownloadingSound();
	}
}

void CASW_HealStation_Object::MarineUsing( CASW_Marine* pMarine, float deltatime )
{
	// Check for out of range.
	float flDistSq = GetAbsOrigin().DistTo( pMarine->GetAbsOrigin() ); 
	if ( flDistSq > HEALTSTTATION_USE_AREA_RANGE )
	{
		pMarine->StopUsing();
		return;
	}

	if ( pMarine->GetHealthStationUseStart() + 5.0f <= gpGlobals->curtime )
	{
		pMarine->StopUsing();
		pMarine->SetHealth( pMarine->GetMaxHealth() );
		pMarine->GetMarineSpeech()->Chatter(CHATTER_HEALING);

		CPASFilter filter( pMarine->GetAbsOrigin() );
		UserMessageBegin( filter, "ASWHealthRecharged" );
		WRITE_SHORT( pMarine->entindex() ); 
		MessageEnd();

		//StopDownloadingSound();	
	}
}

void CASW_HealStation_Object::MarineStartedUsing(CASW_Marine* pMarine)
{
	CSingleUserRecipientFilter localfilter( pMarine->GetCommander() );
	localfilter.MakeReliable();		
	EmitSound( localfilter, entindex(), "ASW_HealthStation.BeginUse" );

	const char *pszSound = "ASW_HealthStation.Use_Loop";
	CPASAttenuationFilter filter( this );
	m_pHealingInUseSound = CSoundEnvelopeController::GetController().SoundCreate( localfilter, entindex(), CHAN_STATIC, pszSound, ATTN_IDLE );

	CSoundEnvelopeController::GetController().Play( m_pHealingInUseSound, 1.0, 80 );
	if (m_pHealingInUseSound)
	{
		CSoundEnvelopeController::GetController().SoundChangePitch( m_pHealingInUseSound, 255, 5.0f );
	}
}

void CASW_HealStation_Object::MarineStoppedUsing(CASW_Marine* pMarine)
{
	Msg("CASW_HealStation_Object::marine stopped using!\n");

	if (m_pHealingInUseSound)
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pHealingInUseSound );
		m_pHealingInUseSound = NULL;
	}
}

int CASW_HealStation_Object::OnTakeDamage( const CTakeDamageInfo &info )
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
	if ( pMarine )
		return 0;

	if ( info.GetAttacker()->IsNPC() )
		return BaseClass::OnTakeDamage( info );

	return 0;
}

void CASW_HealStation_Object::Event_Killed( const CTakeDamageInfo &info )
{
	m_takedamage = DAMAGE_NO;

	// explosion effect
	Vector vecPos = GetAbsOrigin() + Vector(0, 0, 10);

	DispatchParticleEffect( "explosion_grenade", vecPos, QAngle( 0, 0, 0 ) );
	EmitSound( "ASW_HealthStation.Explode" );

	// only do a big damaging explosion if we were killed by aliens
	if ( info.GetAttacker() != this )
	{
		UTIL_ASW_ScreenShake( vecPos, 5.0, 150.0, 1.0, 450, SHAKE_START );
		//RadiusDamage ( CTakeDamageInfo( this, info.GetAttacker(), 80.0f, DMG_BLAST ), vecPos, 300.0f, CLASS_NONE, NULL );
	}

	BaseClass::Event_Killed(info);

	//UTIL_Remove( this );
	SetThink( &CASW_HealStation_Object::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.5 );
}

void CASW_HealStation_Object::Suicide()
{
	CTakeDamageInfo info( this, this, 9999, DMG_SLASH );
	TakeDamage( info );
}

#endif


//////////////////////
// HEAL GRENADE WEAPON
//////////////////////

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_HealStation, DT_ASW_Weapon_HealStation )

BEGIN_NETWORK_TABLE( CASW_Weapon_HealStation, DT_ASW_Weapon_HealStation )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_HealStation )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_healstation, CASW_Weapon_HealStation );
PRECACHE_WEAPON_REGISTER( asw_weapon_healstation );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_HealStation )
	//DEFINE_FIELD( m_flSoonestPrimaryAttack, FIELD_TIME ),
END_DATADESC()

ConVar asw_healstation_throw_speed( "asw_healstation_throw_speed", "50.0f", FCVAR_CHEAT, "Velocity of thrown healstation" );

#endif /* not client */

ConVar asw_healstation_refire_time( "asw_healstation_refire_time", "1.0f", FCVAR_REPLICATED, "Time between starting a new healstation throw" );


void CASW_Weapon_HealStation::Precache()
{
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();	

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "asw_healstation_object" );
#endif
}


#ifndef CLIENT_DLL
void CASW_Weapon_HealStation::PrimaryAttack( void )
{	
	DropStation();
	ActivateAbilitySound();
}

void CASW_Weapon_HealStation::DropStation( void )
{
	m_bShotDelayed = false;

	CASW_Player *pPlayer = GetCommander();

	if (!pPlayer)
		return;

	CASW_Marine *pMarine = GetMarine();
	if (pMarine)		// firing from a marine
	{
		// sets the animation on the marine holding this weapon
		//pMarine->SetAnimation( PLAYER_ATTACK1 );
#ifndef CLIENT_DLL
		Vector vecSrc = pMarine->GetAbsOrigin() + Vector( 0, 0, 16 );
		QAngle angAiming = pPlayer->EyeAnglesWithCursorRoll();
		//float dist = tan(DEG2RAD(90 - angAiming.z)) * GetThrowSpeed();
		float dist = 200;
		Vector vecAiming = pPlayer->GetAutoaimVectorForMarine(pMarine, GetAutoAimAmount(), GetVerticalAdjustOnlyAutoAimAmount());	// 45 degrees = 0.707106781187


		AngularImpulse rotSpeed(0,0,720);
		//Msg("dist = %f\n", dist);
		Vector newVel = vecAiming * dist;
		newVel.z = 8;

		if ( pMarine->GetWaterLevel() != 3 )
		{
			// check the suitability_aoe fits where we want to spawn it
			Ray_t ray;
			trace_t pm;
			ray.Init( pMarine->WorldSpaceCenter(), vecSrc, -Vector(4,4,4), Vector(4,4,4) );
			UTIL_TraceRay( ray, MASK_SOLID, pMarine, ASW_COLLISION_GROUP_GRENADES, &pm );
			if (pm.fraction < 1.0f)
				vecSrc = pm.endpos;

			// only allow one type of sentry to be active at any given time
			if ( m_hCurrentActiveHealStation.Get() )
			{
				CASW_HealStation_Object *pStation = dynamic_cast<CASW_HealStation_Object*>( m_hCurrentActiveHealStation.Get() );
				if ( pStation )
				{
					pStation->Suicide();
					m_hCurrentActiveHealStation = NULL;
				}
			}

			CASW_HealStation_Object *pNewStation = CreateProjectile( vecSrc, QAngle(0,0,0), newVel, rotSpeed, pMarine );
			m_hCurrentActiveHealStation = pNewStation;
		}

#endif

		// decrement ammo
		pMarine->RemoveSuitPower( GetAbilityCost() );
		pMarine->EndCastSelectedSuitAbility();
	}

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

CASW_HealStation_Object* CASW_Weapon_HealStation::CreateProjectile( const Vector &vecSrc, const QAngle &angles, const Vector &vecVel, 
																		const AngularImpulse &rotSpeed, CBaseEntity *pOwner )
{
	//return CASW_HealStation_Object::HealStation_Create( vecSrc, angles, vecVel, rotSpeed, pOwner );

	CASW_HealStation_Object *pObject = (CASW_HealStation_Object *)CreateEntityByName( "asw_healstation_object" );
	pObject->SetAbsAngles( angles );
	pObject->Spawn();
	pObject->SetOwnerEntity( pOwner );
	//Msg("making pBuffGrenade with velocity %f,%f,%f\n", velocity.x, velocity.y, velocity.z);
	UTIL_SetOrigin( pObject, vecSrc );
	pObject->SetAbsVelocity( vecVel );

	return pObject;
}

float CASW_Weapon_HealStation::GetThrowSpeed( void )
{
	return asw_healstation_throw_speed.GetFloat();
}
#endif
