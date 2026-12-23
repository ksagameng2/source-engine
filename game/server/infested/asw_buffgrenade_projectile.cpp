#include "cbase.h"

#include "asw_buffgrenade_projectile.h"
#include "asw_marine.h"
#include "asw_shareddefs.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define BUFFGREN_MODEL "models/weapons/buffgrenade/buffgrenade.mdl"


LINK_ENTITY_TO_CLASS( asw_buffgrenade_projectile, CASW_BuffGrenade_Projectile );

BEGIN_DATADESC( CASW_BuffGrenade_Projectile )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CASW_BuffGrenade_Projectile, DT_ASW_BuffGrenade_Projectile )
END_SEND_TABLE()


ConVar asw_buffgrenade_gravity( "asw_buffgrenade_gravity", "1000", FCVAR_CHEAT, "Gravity of buffgrenades" );


CASW_BuffGrenade_Projectile::CASW_BuffGrenade_Projectile()
{
	SetModelName( MAKE_STRING( BUFFGREN_MODEL ) );
	m_pszBuffName = NULL;
	m_pSkill = NULL;
	m_iSkillPoints = 1;
}

void CASW_BuffGrenade_Projectile::Precache( void )
{
	PrecacheScriptSound( "ASW_BuffGrenade.IgniteBuffGrenade" );
	PrecacheScriptSound( "ASW_BuffGrenade.BuffGrenadeLoop" );
	PrecacheScriptSound( "ASW_BuffGrenade.Touch" );
	
	PrecacheModel( "swarm/sprites/whiteglow1.vmt" );
	PrecacheModel( "swarm/sprites/greylaser1.vmt" );

	BaseClass::Precache();
}

float CASW_BuffGrenade_Projectile::GetGrenadeGravity( void )
{
	return asw_buffgrenade_gravity.GetFloat();
}

bool CASW_BuffGrenade_Projectile::ShouldTouchEntity( CBaseEntity *pEntity )
{
	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( pMarine )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Add the buff to this marine
//-----------------------------------------------------------------------------
void CASW_BuffGrenade_Projectile::StartAOE( CBaseEntity *pEntity )
{
	BaseClass::StartAOE( pEntity );

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( !pMarine || !m_pszBuffName )
	{
		return;
	}

	CASW_Buff *pBuff = pMarine->BuffManager()->AddBuff( m_pszBuffName, m_flTimeBurnOut - gpGlobals->curtime, this );
	if ( pBuff && m_pSkill )
	{
		// Adjust value of buffs based on skill points
		int iAttribs = pBuff->GetNumAttributes();
		for ( int i = 0; i < iAttribs; i++ )
		{
			CScriptCreatedAttribute *pAttrib = pBuff->GetAttribute( i );
			if ( !pAttrib )
				continue;

			attribute_scriptfile_data *pAttribData = pAttrib->GetStaticData();
			if ( !pAttribData )
				continue;

			float flNewValue = m_pSkill->GetValue( pAttribData->m_pszDefinitionName, m_iSkillPoints );
			pAttrib->SetValue( flNewValue );
		}
	}
	//NDebugOverlay::Box( pMarine->GetAbsOrigin(), Vector( -16, -16, -16 ), Vector( 16, 16, 16 ), 0, 0, 255, 200, 0.5 );
}

//-----------------------------------------------------------------------------
// Purpose: Stop healing this target
//-----------------------------------------------------------------------------
bool CASW_BuffGrenade_Projectile::StopAOE( CBaseEntity *pEntity )
{
	bool bFound = BaseClass::StopAOE( pEntity );

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pEntity );
	if ( !pMarine )
	{
		return bFound;
	}

	if ( bFound )
	{
		if ( pMarine->BuffManager() )
		{
			pMarine->BuffManager()->RemoveBuff( m_pszBuffName );
		}
		else
		{
			AssertMsg1( false, "Marine %s has no BuffManager!\n", GetDebugName()  );
		}
	}

	return bFound;
}


CASW_BuffGrenade_Projectile* CASW_BuffGrenade_Projectile::Grenade_Projectile_Create( const Vector &position, const QAngle &angles, const Vector &velocity,
																				   const AngularImpulse &angVelocity, CBaseEntity *pOwner,
																				   const char *szBuffName, float flRadius, float flDuration )
{
	CASW_BuffGrenade_Projectile *pGrenade = (CASW_BuffGrenade_Projectile *)CreateEntityByName( "asw_buffgrenade_projectile" );
	pGrenade->m_pszBuffName = szBuffName;
	pGrenade->m_flRadius = flRadius;
	pGrenade->m_flDuration = flDuration;
	pGrenade->SetAbsAngles( angles );
	pGrenade->Spawn();
	pGrenade->SetOwnerEntity( pOwner );
	//Msg("making pBuffGrenade with velocity %f,%f,%f\n", velocity.x, velocity.y, velocity.z);
	UTIL_SetOrigin( pGrenade, position );
	pGrenade->SetAbsVelocity( velocity );

	return pGrenade;
}
