#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_marine_skills.h"
#include "asw_marine_speech.h"
#include "asw_marine_resource.h"
#include "world.h"
#include "asw_util_shared.h"
#include "particle_parse.h"
#include "ai_senses.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_BASE_MODEL "models/swarm/SentryGun/sentrygunbase.mdl"

extern int	g_sModelIndexFireball;			// (in combatweapon.cpp) holds the index for the smoke cloud

extern ConVar asw_sentry_gun_autobuild;

ConVar asw_sentry_gun_type( "asw_sentry_gun_type", "-1", FCVAR_CHEAT, "Force the type of sentry guns built to this. -1, the default, reads from the marine attributes.");
ConVar asw_senty_build_time( "asw_senty_build_time", "0.5", FCVAR_CHEAT, "Base time taken to build a sentry gun" );

LINK_ENTITY_TO_CLASS( asw_sentry_base, CASW_Sentry_Base );
PRECACHE_REGISTER( asw_sentry_base );

IMPLEMENT_SERVERCLASS_ST( CASW_Sentry_Base, DT_ASW_Sentry_Base )
	SendPropBool(SENDINFO(m_bAssembled)),
	SendPropBool(SENDINFO(m_bIsInUse)),
	SendPropFloat(SENDINFO(m_fAssembleProgress)),
	SendPropInt(SENDINFO(m_iAmmo)),	
	SendPropInt(SENDINFO(m_iMaxAmmo)),	
	SendPropBool(SENDINFO(m_bSkillMarineHelping)),
	SendPropInt		(SENDINFO(m_iHealth), 10 ),
	SendPropInt( SENDINFO(m_iMaxHealth), 10 ),	
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Sentry_Base )
	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_FIELD( m_hSentryTop, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bAssembled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsInUse, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fAssembleProgress, FIELD_FLOAT ),
	DEFINE_FIELD( m_hDeployer, FIELD_EHANDLE ),
END_DATADESC()


CASW_Sentry_Base::CASW_Sentry_Base()
{
	m_bAssembled = false;
	m_bIsInUse = false;
	m_fAssembleProgress = 0;
	m_iAmmo = -1;
	m_fSkillMarineHelping = 0;
	m_bSkillMarineHelping = false;
	m_fDamageScale = 1.0f;
	m_nGunType = kAUTOGUN;
	m_lifeState		= LIFE_ALIVE;
}


CASW_Sentry_Base::~CASW_Sentry_Base()
{

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Sentry_Base::Spawn( void )
{
	SetMoveType( MOVETYPE_NONE );

	SetSolid( SOLID_BBOX );
	SetCollisionGroup( ASW_COLLISION_GROUP_BLOCK_ALIENS );

	Precache();
	SetModel(SENTRY_BASE_MODEL);

	BaseClass::Spawn();

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );	
	AddFlag( FL_OBJECT );

	SetModelScale( ASW_SENTRY_MODEL_SCALE );
	SetCollisionBounds( Vector(-26,-26,0) * ASW_SENTRY_MODEL_SCALE, Vector(26,26,60) * ASW_SENTRY_MODEL_SCALE );
	
	m_takedamage = DAMAGE_YES;

	SetThink( &CASW_Sentry_Base::AnimThink );	
	SetNextThink( gpGlobals->curtime + 0.1f );

	// check for attaching to elevators
	trace_t	tr;
	UTIL_TraceLine( GetAbsOrigin() + Vector(0, 0, 2),
					GetAbsOrigin() - Vector(0, 0, 32), MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.fraction < 1.0f && tr.m_pEnt && !tr.m_pEnt->IsWorld() && !tr.m_pEnt->IsNPC() )
	{
		SetParent( tr.m_pEnt );
	}

	if ( GetSkillDetails() )
	{
		m_iAmmo = GetSkillDetails()->GetValue( CASW_Skill_Details::Ammo, GetSkillPoints() );
		int iHealth = GetSkillDetails()->GetValue( CASW_Skill_Details::Health, GetSkillPoints() );
		SetMaxHealth( iHealth );
		SetHealth( iHealth );
	}
	else
	{
		m_iAmmo = GetBaseAmmoForGunType( GetGunType() );
		SetMaxHealth( 300 );
		SetHealth( 300 );
	}
	g_AI_SensedObjectsManager.AddEntity( this );
}

void CASW_Sentry_Base::PlayDeploySound()
{
	EmitSound("ASW_Sentry.Deploy");
}

void CASW_Sentry_Base::Precache()
{
	PrecacheModel(SENTRY_BASE_MODEL);
	BaseClass::Precache();
}


int CASW_Sentry_Base::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Sentry_Base::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

void CASW_Sentry_Base::AnimThink( void )
{		
	if (!m_bAssembled)
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	
		StudioFrameAdvance();

		m_bSkillMarineHelping = (m_fSkillMarineHelping >= gpGlobals->curtime - 0.2f);

		if ( asw_sentry_gun_autobuild.GetBool() )
		{
			IncreaseBuild( 0.1f );
		}
	}
	else
	{
		m_bSkillMarineHelping = false;
	}
}

// player has used this item
void CASW_Sentry_Base::ActivateUseIcon(CASW_Player* pPlayer)
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	if ( asw_sentry_gun_autobuild.GetBool() )
		return;

	if (!m_bIsInUse && !m_bAssembled)
	{		
		pMarine->StartUsing(this);
		pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
	}
	else if (m_bAssembled && GetSentryTop())
	{
		pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
		// tell the top piece to turn to face the same way as pMarine is facing
		GetSentryTop()->SetDeployYaw(pMarine->ASWEyeAngles().y);
		GetSentryTop()->PlayTurnSound();
	}
}

#define SENTRY_ASSEMBLE_TIME 5.0f
void CASW_Sentry_Base::MarineUsing(CASW_Marine* pMarine, float deltatime)
{
	if ( m_bIsInUse && !m_bAssembled && pMarine )
	{
		IncreaseBuild( deltatime );
	}
}

void CASW_Sentry_Base::IncreaseBuild( float deltatime )
{
	float fSkillScale = 1.0f;

	CASW_Marine *pSkillMarine = m_hDeployer.Get();
	if ( pSkillMarine )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pSkillMarine, fSkillScale, mod_build_speed );
	}

	float fSetupAmount = (deltatime * ( 1.0f / asw_senty_build_time.GetFloat() ) ) * fSkillScale;
	m_fAssembleProgress += fSetupAmount;
	if (m_fAssembleProgress >= 1.0f)
	{
		m_fAssembleProgress = 1.0f;
		m_bAssembled = true;

		// spawn top half and activate it
		CASW_Sentry_Top * RESTRICT  pSentryTop = dynamic_cast<CASW_Sentry_Top*>( CreateEntityByName( GetEntityNameForGunType( GetGunType() ) ) );	
		m_hSentryTop = pSentryTop;
		if ( pSentryTop )
		{
			pSentryTop->SetSentryBase( this );
			const QAngle &angles = GetAbsAngles();
			pSentryTop->SetDeployYaw(  angles.y );
			pSentryTop->SetCurrentYaw( angles.y );
			pSentryTop->SetAbsAngles(  angles );
			DispatchSpawn( GetSentryTop() );
		}

		if ( pSkillMarine )
		{
			pSkillMarine->StopUsing();
			pSkillMarine->GetMarineSpeech()->Chatter(CHATTER_SENTRY);
		}
	}
}

void CASW_Sentry_Base::MarineStartedUsing(CASW_Marine* pMarine)
{
	m_bIsInUse = true;
}

void CASW_Sentry_Base::MarineStoppedUsing(CASW_Marine* pMarine)
{
	m_bIsInUse = false;
}

CASW_Sentry_Top* CASW_Sentry_Base::GetSentryTop()
{	
	return dynamic_cast<CASW_Sentry_Top*>(m_hSentryTop.Get());
}

bool CASW_Sentry_Base::IsUsable(CBaseEntity *pUser)
{
	if ( asw_sentry_gun_autobuild.GetBool() )
		return false;
	return (pUser && pUser->GetAbsOrigin().DistTo(GetAbsOrigin()) < ASW_MARINE_USE_RADIUS);	// near enough?
}

void CASW_Sentry_Base::OnFiredShot()
{
	m_iAmmo--;

	if ( m_iAmmo <= 0 )
	{
		Suicide();
	}
}

void CASW_Sentry_Base::Suicide()
{
	CTakeDamageInfo info( this, this, 9999, DMG_SLASH );
	TakeDamage( info );
}

int CASW_Sentry_Base::OnTakeDamage( const CTakeDamageInfo &info )
{
	// don't take damage from marines
	if ( info.GetAttacker() && info.GetAttacker()->Classify() == CLASS_ASW_MARINE )
		return 0;

	int r = BaseClass::OnTakeDamage(info);	

	return r;
}

// explode if we die
void CASW_Sentry_Base::Event_Killed( const CTakeDamageInfo &info )
{
	m_takedamage = DAMAGE_NO;

	// explosion effect
	Vector vecPos = GetAbsOrigin() + Vector(0, 0, 10);

	DispatchParticleEffect( "explosion_grenade", vecPos, QAngle( 0, 0, 0 ) );
	EmitSound( "ASWGrenade.Explode" );

	Vector vecForward = Vector(0, 0, -1);				
	trace_t		tr;
	UTIL_TraceLine ( vecPos, vecPos - Vector(0,0, 60), MASK_SHOT, 
		this, COLLISION_GROUP_NONE, &tr);

	if ((tr.m_pEnt != GetWorldEntity()) || (tr.hitbox != 0))
	{
		// non-world needs smaller decals
		if( tr.m_pEnt && !tr.m_pEnt->IsNPC() )
		{
			UTIL_DecalTrace( &tr, "SmallScorch" );
		}
	}
	else
	{
		UTIL_DecalTrace( &tr, "Scorch" );
	}

	// only do a big damaging explosion if we were killed by aliens
	if ( info.GetAttacker() != this )
	{
		UTIL_ASW_ScreenShake( vecPos, 15.0, 150.0, 1.0, 650, SHAKE_START );
		RadiusDamage ( CTakeDamageInfo( this, info.GetAttacker(), 80.0f, DMG_BLAST ), vecPos, 300.0f, CLASS_NONE, NULL );
	}

	if (GetSentryTop())
	{
		UTIL_Remove(GetSentryTop());
	}

	BaseClass::Event_Killed(info);

	UTIL_Remove( this );
}



const char *CASW_Sentry_Base::GetEntityNameForGunType( GunType_t guntype )
{
	AssertMsg1( static_cast<int>(guntype) >= 0, "Faulty guntype %d passed to CASW_Sentry_Base::GetEntityNameForGunType()\n", guntype );
	if ( guntype < kGUNTYPE_MAX )
	{
		return sm_gunTypeToInfo[guntype].m_entityName;
	}
	else
	{
		Warning( "GetEntityNameForGunType called with unsupported GunType_t %d .. defaulting to machine gun.\n", guntype );
		return sm_gunTypeToInfo[kAUTOGUN].m_entityName;
	}
}

int CASW_Sentry_Base::GetBaseAmmoForGunType( GunType_t guntype )
{
	AssertMsg1( static_cast<int>(guntype) >= 0, "Faulty guntype %d passed to CASW_Sentry_Base::GetEntityNameForGunType()\n", guntype );
	if ( guntype < kGUNTYPE_MAX )
	{
		return sm_gunTypeToInfo[guntype].m_nBaseAmmo;
	}
	else
	{
		Warning( "GetEntityNameForGunType called with unsupported GunType_t %d .. defaulting to machine gun.\n", guntype );
		return sm_gunTypeToInfo[kAUTOGUN].m_nBaseAmmo;
	}
}

CASW_Sentry_Base::GunType_t CASW_Sentry_Base::GetGunType( void ) const
{
	// read the cvar
	int nCvarGunType = asw_sentry_gun_type.GetInt();
	if ( nCvarGunType >= 0 )
	{
		return static_cast<CASW_Sentry_Base::GunType_t>(nCvarGunType);
	}
	else
	{
		return m_nGunType;
	}
}


/// This must exactly match the enum CASW_Sentry_Base::GunType_t
const CASW_Sentry_Base::SentryGunTypeInfo_t CASW_Sentry_Base::sm_gunTypeToInfo[] =
{
	SentryGunTypeInfo_t("asw_sentry_top_machinegun", 450), // kAUTOGUN
	SentryGunTypeInfo_t("asw_sentry_top_cannon",	  15), // kCANNON
	SentryGunTypeInfo_t("asw_sentry_top_rocket",	  50), // kROCKET
	SentryGunTypeInfo_t("asw_sentry_top_flamer",   10000), // kFLAME (ammo is stored as milliseconds of fire)
	SentryGunTypeInfo_t("asw_sentry_top_icer",     10000), // kICE
	SentryGunTypeInfo_t("asw_sentry_top_machinegun", 450), // kELECTRO
	SentryGunTypeInfo_t("asw_sentry_top_shotgun",	  40), // kSHOTGUN
};