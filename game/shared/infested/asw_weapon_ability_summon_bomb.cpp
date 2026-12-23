#include "cbase.h"
#include "asw_weapon_ability_summon_bomb.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
#include "c_asw_player.h"
#include "c_asw_weapon.h"
#include "c_asw_marine.h"
#include "prediction.h"
#else
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_weapon.h"
#include "asw_alien.h"
#include "npcevent.h"
#include "shot_manipulator.h"
#include "asw_grenade_cluster.h"
#include "asw_marine_speech.h"
#include "asw_gamerules.h"
#include "asw_barrel_explosive.h"
#include "utlhandletable.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "asw_buff_manager.h"
#endif
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


/// Q&D bomb class.

// the bomb "inflates" after being thrown.
#define BIOBOMB_MINIMUM_SIZE 0.55f
#define BIOBOMB_EXPAND_TIME 0.66f

#define ASW_EXPLOSIVE_JAR_MODEL_NAME "models/items/bioCanister/bioCanister.mdl"
#ifdef GAME_DLL
class CASW_Exploding_Jar : public CASW_Barrel_Explosive
{
public:
	DECLARE_CLASS( CASW_Exploding_Jar, CASW_Barrel_Explosive );
	DECLARE_DATADESC();

	// override base class
	virtual void Spawn( void );

	// special behaviors for this exploding barrel (freeze, etc)
	enum BoomResult_t
	{
		kNORMAL = 0, ///< blows up real good
		kFIRE,	 ///< incendiary
		kFREEZE, ///< freezes nearby aliens
		kSTUN,   ///< stuns nearby aliens

		kBOOMTYPE_MAX,
	};

	inline BoomResult_t GetBoomResult() const { return m_nBoomResult; }

	void Init( BoomResult_t val,
				CASW_Marine *pTosser,
				CASW_Skill_Details *pSkill,
				int nSkillPts);
	
	inline float GetBoomRadius() const ;
	inline float GetBoomResultDuration() const; //< duration of ensuing stun, flame, etc
protected:

	// from parent
	virtual void DoExplosionFXDamage(  const CTakeDamageInfo *pInfo = NULL );

	void GrowThink( void );

	CHandle<CASW_Marine> m_hTosser;
	CASW_Skill_Details *m_pSkill; ///< the skil used to make this jar, if any
	int m_nSkillPoints; 
	float m_flSpawnTime;
	BoomResult_t m_nBoomResult;
	
};

LINK_ENTITY_TO_CLASS( asw_exploding_jar, CASW_Exploding_Jar );
// PRECACHE_REGISTER( asw_exploding_jar );

BEGIN_DATADESC( CASW_Exploding_Jar )	
	DEFINE_THINKFUNC( GrowThink ),
END_DATADESC()

void CASW_Exploding_Jar::Spawn()
{
	DisableAutoFade();
	SetModelName( AllocPooledString( ASW_EXPLOSIVE_JAR_MODEL_NAME ) );
	AddSpawnFlags( SF_PHYSPROP_AIMTARGET );
	// skip immediate baseclass (yes this is a hack)
	SetModelScale( BIOBOMB_MINIMUM_SIZE );
	BaseClass::BaseClass::Spawn();
	m_flSpawnTime = gpGlobals->curtime;
	m_takedamage = DAMAGE_YES;

	InitHealth();
	SetThink( &CASW_Exploding_Jar::GrowThink );
	SetNextThink(gpGlobals->curtime);
}

void CASW_Exploding_Jar::GrowThink()
{
	if ( gpGlobals->curtime > m_flSpawnTime + BIOBOMB_EXPAND_TIME )
	{
		SetModelScale(1);
		SetThink(NULL);
		return;
	}
	else
	{
		// point along grow curve
		float flGrowPct = (gpGlobals->curtime - m_flSpawnTime) / BIOBOMB_EXPAND_TIME;
		SetModelScale( Lerp( SimpleSpline(flGrowPct), BIOBOMB_MINIMUM_SIZE, 1.0f ) );
		SetNextThink(gpGlobals->curtime);
	}
}

extern void MakeCircularZaps( const Vector &origin, const Vector &normal, float fRadius = 80 );
void CASW_Exploding_Jar::DoExplosionFXDamage(  const CTakeDamageInfo *pInfo )
{
	CBaseEntity *pAttacker = pInfo ? pInfo->GetAttacker() : this;

	switch ( m_nBoomResult )
	{
	case kFREEZE:
	{
		// Spawn a freeze explosion effect
		DispatchParticleEffect( "freeze_grenade_explosion", GetAbsOrigin(), Vector( GetBoomRadius(), 0, 0 ), QAngle( 0, 0, 0 ) );
		EmitSound( "ASW_Freeze_Grenade.Explode" );
		ASWGameRules()->RadiusDamage( CTakeDamageInfo( this, pAttacker, m_iExplosionDamage >> 1, DMG_BLAST ), 
			GetAbsOrigin(), GetBoomRadius(), CLASS_NONE, NULL, true );

		// Add freeze to all creatures in the radius
		ASWGameRules()->FreezeAliensInRadius( m_hTosser, 1.0f, GetAbsOrigin(), GetBoomRadius() );
		break;
	}

	case kSTUN:
	{
		// knock the aliens back and dizzy them
		// knock back nearby aliens and create an impressive particle effect
		// from jump jet code:
		CEffectData data;
		const float flRadius = GetBoomRadius();
		const float flDuration = GetBoomResultDuration();

		data.m_nHitBox = GetParticleSystemIndex( "jumpjet_impact" );
		data.m_vOrigin = this->GetAbsOrigin();
		data.m_vStart = Vector( flRadius, 0, 0 );
		data.m_vAngles = this->GetAbsAngles();
		data.m_nEntIndex = 0;


		CBroadcastRecipientFilter filter;
		DispatchEffect( filter, 0.0f, "ParticleEffect", data );
		this->EmitSound( filter, this->entindex(), "ASW_JumpJet.Impact" );

		// ASWGameRules()->RadiusDamage( CTakeDamageInfo( this, this, iBaseDamage, DMG_CLUB ), this->GetAbsOrigin(), flRadius * 0.5f, CLASS_NONE, NULL, true );

		CBaseEntity *pEntity = NULL;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius ); (pEntity = sphere.GetCurrentEntity()) != NULL; sphere.NextEntity() )
		{
			// don't stumble marines
			if ( !IsAlienClass( pEntity->Classify()) )
			{
				continue;
			}

			CASW_Alien *pAlien = assert_cast< CASW_Alien* >( pEntity );
			static int iBuffID = BuffData()->FindBuffID( "Combat Stun" );
			pAlien->BuffManager()->AddBuff( iBuffID, flDuration, m_hTosser.Get(), m_pSkill, m_nSkillPoints );
		}

		// ASWGameRules()->StumbleAliensInRadius( m_hTosser, GetAbsOrigin(), flRadius );
		// make zaps in a circle around me to accompany the knockback and make it look
		// like a Frankenstein-style resurrection
		MakeCircularZaps( GetAbsOrigin(), Vector(0,0,1), flRadius );

		break;
	}

	case kNORMAL:
	default:
		BaseClass::DoExplosionFXDamage( pInfo );
	}
}

void CASW_Exploding_Jar::Init(BoomResult_t val,
							  CASW_Marine *pTosser,
							  CASW_Skill_Details *pSkill,
							  int nSkillPts)
{
	Assert( val >= 0 && val < kBOOMTYPE_MAX );
	m_nBoomResult = val;
	m_hTosser = pTosser;
	m_pSkill = pSkill;
	m_nSkillPoints = nSkillPts;
}

inline float CASW_Exploding_Jar::GetBoomRadius() const
{
	return m_pSkill ? m_pSkill->GetValue( CASW_Skill_Details::Radius, m_nSkillPoints ) : 160 ;
}
inline float CASW_Exploding_Jar::GetBoomResultDuration() const
{
	return m_pSkill ? m_pSkill->GetValue( CASW_Skill_Details::Duration, m_nSkillPoints ) : 1 ;
}


#endif


IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Ability_Summon_Bomb, DT_ASW_Weapon_Ability_Summon_Bomb )

BEGIN_NETWORK_TABLE( CASW_Weapon_Ability_Summon_Bomb, DT_ASW_Weapon_Ability_Summon_Bomb )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Ability_Summon_Bomb )
	
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_ability_summon_bomb, CASW_Weapon_Ability_Summon_Bomb );
PRECACHE_WEAPON_REGISTER( asw_weapon_ability_summon_bomb );

#ifdef GAME_DLL
extern ConVar asw_debug_marine_damage;
//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Ability_Summon_Bomb )
END_DATADESC()

#endif /* not client */

CASW_Weapon_Ability_Summon_Bomb::CASW_Weapon_Ability_Summon_Bomb()
{
}


CASW_Weapon_Ability_Summon_Bomb::~CASW_Weapon_Ability_Summon_Bomb()
{

}

/// get a parabola that goes from source to destination in specified time
static Vector LaunchVector( const Vector &src, const Vector &dest, float gravity, float flightTime )
{
	Assert( gravity > 0 );
	Assert( !AlmostEqual(src,dest) );
	// delta high from start to end
	float H = dest.z - src.z ; 
	// azimuth vector
	Vector azimuth = dest-src;
	azimuth.z = 0;
	// get horizontal distance start to end
	float D = azimuth.Length2D();
	// normalize azimuth
	azimuth /= D;

	float Vy = ( H / flightTime + 0.5 * gravity * flightTime );
	float Vx = ( D / flightTime );
	Vector ret = azimuth * Vx;
	ret.z = Vy;
	return ret;
}

extern ConVar sv_gravity;
void CASW_Weapon_Ability_Summon_Bomb::PrimaryAttack( void )
{
	CASW_Player *pPlayer = GetCommander();

	if ( !pPlayer )
		return;

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

#ifdef GAME_DLL
	Vector vecDestPos = pPlayer->GetCrosshairTracePos();

	/*
	Vector vecForward = vecDestPos - pMarine->GetAbsOrigin();
	vecForward.NormalizeInPlace();
	*/

	CASW_Skill_Details* pSkill = GetSkillDetails();
	if ( !pSkill )
		return;

	if ( pSkill->m_szActivateSound )
	{
		ActivateAbilitySound();
	}
	else
	{
		pMarine->GetMarineSpeech()->Chatter(CHATTER_GRENADE);
	}

	CASW_Exploding_Jar *pBoom = (CASW_Exploding_Jar *)CreateEntityByName("asw_exploding_jar");
	if (pBoom)
	{
		Assert( GetSkillDetails() );
		pBoom->Init( (CASW_Exploding_Jar::BoomResult_t)(m_nBombType), pMarine,
			GetSkillDetails(),	GetSkillPoints() );
		// UTIL_SetOrigin( pBoom, vecPos );
		/*
		BoomResult_t val,
		CASW_Marine *pTosser,
		const CASW_Skill_Details *pSkill,
		int nSkillPts
		*/
		Vector launchPos = pMarine->GetAbsOrigin();
		launchPos.z += pMarine->CollisionProp()->OBBMaxs().z;
		float fFlightTime = MAX( 0.8f, sqrt( ( (vecDestPos - launchPos).Length2D() * 1.5f ) / sv_gravity.GetFloat() ) );
		Vector vLaunchVel = LaunchVector(launchPos, vecDestPos, sv_gravity.GetFloat(), fFlightTime );

		UTIL_SetOrigin( pBoom, launchPos );
		pBoom->Spawn();
		pBoom->VPhysicsGetObject()->SetVelocity( &vLaunchVel, NULL );
		GetMarine()->RemoveSuitPower( GetAbilityCost() );
	}
	else
	{
		AssertMsg( false, "Failed to instance an asw_exploding_jar" );
		Warning( "Failed to instance an asw_exploding_jar\n" );
	}
	GetMarine()->EndCastSelectedSuitAbility();
#endif

	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

void CASW_Weapon_Ability_Summon_Bomb::Precache()
{
	PrecacheModel( ASW_EXPLOSIVE_JAR_MODEL_NAME );
}

#ifdef GAME_DLL
void CASW_Weapon_Ability_Summon_Bomb::InitAbilityData()
{
	BaseClass::InitAbilityData();
	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails )
	{
		const char *pszBombType = pDetails->m_pKV->GetString( "BombType", "" );
		if ( V_stricmp( pszBombType, "freeze" ) == 0 )
		{
			m_nBombType = CASW_Exploding_Jar::kFREEZE;
		}
		else if ( V_stricmp( pszBombType, "stun" ) == 0 )
		{
			m_nBombType = CASW_Exploding_Jar::kSTUN;
		}
		else
		{
			m_nBombType = CASW_Exploding_Jar::kNORMAL;
		}
	}
}
#endif