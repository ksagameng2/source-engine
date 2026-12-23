#include "cbase.h"
#include "asw_weapon_sentry_shared.h"
#include "in_buttons.h"

#ifdef CLIENT_DLL
	#include "c_asw_player.h"
	#include "c_asw_weapon.h"
	#include "c_asw_marine.h"
#else
	#include "asw_marine.h"
	#include "asw_player.h"
	#include "asw_weapon.h"
	#include "npcevent.h"
	#include "asw_sentry_base.h"
	#include "func_movelinear.h"
	#include "ndebugoverlay.h"
#endif

#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Weapon_Sentry, DT_ASW_Weapon_Sentry )

BEGIN_NETWORK_TABLE( CASW_Weapon_Sentry, DT_ASW_Weapon_Sentry )
#ifdef CLIENT_DLL
// recvprops
RecvPropBool(RECVINFO(m_bIsActiveAbility)),
RecvPropBool(RECVINFO(m_bDisplayValid)),
#else
// sendprops
SendPropBool(SENDINFO(m_bIsActiveAbility)),
SendPropBool(SENDINFO(m_bDisplayValid)),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Weapon_Sentry )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_weapon_sentry, CASW_Weapon_Sentry );
PRECACHE_WEAPON_REGISTER(asw_weapon_sentry);

ConVar asw_sentry_deploy_debug( "asw_sentry_deploy_debug", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Shows debug lines for deploying sentries" );

#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Weapon_Sentry )
	
END_DATADESC()
#endif /* not client */

CASW_Weapon_Sentry::CASW_Weapon_Sentry()
{
#ifndef CLIENT_DLL
	m_flNextDeployCheckThink = 0;
#else
	m_bDisplayActive = false;
#endif

	m_bIsActiveAbility = false;
	m_bDisplayValid = true;
}


CASW_Weapon_Sentry::~CASW_Weapon_Sentry()
{

}

void CASW_Weapon_Sentry::PrimaryAttack( void )
{
	DeploySentry();
}

bool CASW_Weapon_Sentry::Deploy( void )
{
#ifdef GAME_DLL
	m_bIsActiveAbility = true;	
#endif
	return BaseClass::Deploy();
}

bool CASW_Weapon_Sentry::Holster( CBaseCombatWeapon *pSwitchingTo )
{
#ifdef GAME_DLL
	m_bIsActiveAbility = false;
#endif
	return BaseClass::Holster( pSwitchingTo );
}

#ifdef CLIENT_DLL
void CASW_Weapon_Sentry::OnDataChanged( DataUpdateType_t type )
{	
	BaseClass::OnDataChanged( type );

	CASW_Marine *pMarine = GetMarine();
	if ( pMarine )
	{
		if ( m_bIsActiveAbility == true && m_bDisplayActive == false )
		{
			pMarine->CreateSentryBuildDisplay();
			m_bDisplayActive = true;
		}
		else if ( m_bIsActiveAbility == false && m_bDisplayActive == true )
		{	
			pMarine->DestroySentryBuildDisplay();
			m_bDisplayActive = false;
		}

		// if the server tells us that it's an invalid spot to place the sentry, change the effect to red to show that
		if ( m_bIsActiveAbility )
			pMarine->SetSentryBuildDisplayEnabled( m_bDisplayValid );
	}	
}
#endif //CLIENT_DLL

#ifdef GAME_DLL
void CASW_Weapon_Sentry::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();

	if ( m_flNextDeployCheckThink < gpGlobals->curtime )
	{
		CASW_Marine *pMarine = GetMarine();
		if (pMarine && pMarine->GetSelectedSuitAbility() == this && pMarine->IsCastingSuitAbility() )
		{
			if ( pMarine->m_hUsingEntity.Get() )
			{
				m_bIsActiveAbility = false;
			}
			else
			{
				m_bIsActiveAbility = true;
				m_bDisplayValid = FindValidSentrySpot();
			}
		}
		else
		{
			m_bIsActiveAbility = false;
		}

		m_flNextDeployCheckThink = gpGlobals->curtime + 0.2;
	}
}
#endif //GAME_DLL

bool CASW_Weapon_Sentry::FindValidSentrySpot()
{
	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return false;

	QAngle ang = pMarine->ASWEyeAngles();
	ang.x = 0;
	matrix3x4_t matrix;
	AngleMatrix( ang, matrix );
	Vector vecSpawnPos;
	VectorTransform(Vector(40, 0, 0), matrix, vecSpawnPos);

	// check we have room for the sentry
	vecSpawnPos += pMarine->GetAbsOrigin();

	Vector vecSentryMins = Vector(-26,-26,0);
	Vector vecSentryMaxs = Vector(26,26,60);

	trace_t tr;
	UTIL_TraceHull( vecSpawnPos + Vector(0, 0, 50),
		vecSpawnPos - Vector( 0, 0, 50 ),
		vecSentryMins,
		vecSentryMaxs,
		MASK_SOLID,
		pMarine,
		COLLISION_GROUP_NONE,
		&tr );

#ifdef GAME_DLL
	CFuncMoveLinear *pElevator = NULL;
#endif

	// so we don't put the sentry on something that might move/disappear
	if ( tr.DidHitNonWorldEntity() )
	{
#ifdef GAME_DLL		// todo: allow clients to predict spawning on top of elevator too?
		pElevator = dynamic_cast<CFuncMoveLinear*>(tr.m_pEnt);
		if ( !pElevator )
#endif
			return false;
	}

	if ( tr.startsolid || tr.allsolid || ( tr.DidHit() && tr.fraction <= 0 ) || tr.fraction >= 1.0f ) // if there's something in the way, or no floor, don't deploy
		return false;

	vecSpawnPos = tr.endpos;

	// check the feet have ground to stand on
	trace_t trace;
	Vector vecTest = vecSpawnPos + Vector(0,9,5);
	Vector vecTestMins = Vector(-3, -3, -3);
	Vector vecTestMaxs = Vector(3, 3, 3);
	UTIL_TraceHull( vecTest, vecTest - Vector(0,0,20), vecTestMins, vecTestMaxs, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &trace );
	if (trace.fraction == 1.0)
		return false;

	vecTest = vecSpawnPos + Vector(0,-9,6);
	UTIL_TraceHull( vecTest, vecTest - Vector(0,0,20), vecTestMins, vecTestMaxs, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &trace );
	if (trace.fraction == 1.0)
		return false;

	vecTest = vecSpawnPos + Vector(9,0,6);
	UTIL_TraceHull( vecTest, vecTest - Vector(0,0,20), vecTestMins, vecTestMaxs, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &trace );
	if (trace.fraction == 1.0)
		return false;

	vecTest = vecSpawnPos + Vector(-9,0,6);
	UTIL_TraceHull( vecTest, vecTest - Vector(0,0,20), vecTestMins, vecTestMaxs, MASK_SOLID, pMarine, COLLISION_GROUP_NONE, &trace );
	if (trace.fraction == 1.0)
		return false;

#ifdef GAME_DLL
	m_vecValidSentrySpot = vecSpawnPos;
	m_angValidSentryFacing = ang;
	m_hValidSentryParent = pElevator;
#endif

	return true;
}

void CASW_Weapon_Sentry::DeploySentry()
{
	if ( asw_sentry_deploy_debug.GetBool() )
	{
		Msg( "%s tr.DeploySentry()\n", IsServerDll() ? "S" : "C" );
	}

	CASW_Marine *pMarine = GetMarine();
	if ( !pMarine )
		return;

	if ( !FindValidSentrySpot() )
		return;

	// MUST call sound before removing a round from the clip of a CMachineGun
	WeaponSound(SINGLE);

	// sets the animation on the marine holding this weapon
	//bool bSentryActive = (pMarine->GetActiveASWWeapon() == this);

#ifndef CLIENT_DLL
	// only allow one type of sentry to be active at any given time
	if ( m_hCurrentActiveSentry.Get() )
	{
		CASW_Sentry_Base *pCurrentBase = dynamic_cast<CASW_Sentry_Base*>( m_hCurrentActiveSentry.Get() );
		if ( pCurrentBase )
		{
			pCurrentBase->Suicide();
			m_hCurrentActiveSentry = NULL;
		}
	}

	CASW_Sentry_Base* pBase = (CASW_Sentry_Base *)CreateEntityByName( "asw_sentry_base" );	
	
	m_hCurrentActiveSentry = pBase;

	pBase->SetAbsAngles( m_angValidSentryFacing );
	pBase->m_hDeployer = pMarine;
	pBase->SetGunType( m_iSentryMunitionType );

	UTIL_SetOrigin( pBase, m_vecValidSentrySpot );
	pBase->SetAbsVelocity( vec3_origin );
	if ( GetSkillDetails() )
	{
		pBase->SetSkill( GetSkillDetails(), GetSkillPoints() );
	}
	pBase->Spawn();
	if ( asw_sentry_deploy_debug.GetBool() )
	{
		Msg( "Deployed sentry at %f %f %f\n",VectorExpand( m_vecValidSentrySpot ) );
		NDebugOverlay::Line( pMarine->GetAbsOrigin(), m_vecValidSentrySpot, 0, 0, 255, true, 20 );
	}
	pBase->PlayDeploySound();
	
	float flAmmo = pBase->GetAmmo();
	//CALL_ATTRIB_HOOK_FLOAT( flAmmo, mod_extra_ammo );
	pBase->SetAmmo( flAmmo );
	pBase->SetMaxAmmo( flAmmo );

	float flDamageScale = pBase->m_fDamageScale;
	CALL_ATTRIB_HOOK_FLOAT( flDamageScale , mod_damage );
	pBase->m_fDamageScale = flDamageScale;

	if ( m_hValidSentryParent.Get() )
	{
		pBase->SetParent( m_hValidSentryParent );
	}

	// when the tech places the sentry, have them start building it automatically now instead of having to press +use on it
	pMarine->StartUsing( pBase );
#endif				
	pMarine->RemoveSuitPower( GetAbilityCost() );
	pMarine->EndCastSelectedSuitAbility();
	m_flNextPrimaryAttack = gpGlobals->curtime + GetFireRate();
}

void CASW_Weapon_Sentry::Precache()
{
	BaseClass::Precache();
}


void CASW_Weapon_Sentry::InitAbilityData()
{
	BaseClass::InitAbilityData();

	CASW_Skill_Details* pDetails = GetSkillDetails();
	if ( pDetails )
	{	
		m_iSentryMunitionType = pDetails->m_pKV->GetInt( "MunitionType" );
#ifndef CLIENT_DLL
		AssertMsg1( m_iSentryMunitionType >= 0 && m_iSentryMunitionType < CASW_Sentry_Base::kGUNTYPE_MAX, 
			"Sentry munition type %d is not valid\n",
			m_iSentryMunitionType );
#endif
	}
}
