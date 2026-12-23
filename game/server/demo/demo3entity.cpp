//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Demo entity, demonstrating simple concepts for entities
//
//===========================================================================//

#include "cbase.h"
#include "baseentity.h"
#include "networkstringtable_gamedll.h"
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Demo 3: Demo of client-side entities
//-----------------------------------------------------------------------------
class CDemo3Entity : public CBaseEntity 
{
	DECLARE_DATADESC();
	DECLARE_CLASS( CDemo3Entity, CBaseEntity );

	// Demo 3 : When networking an entity to the client, you must add this
	DECLARE_SERVERCLASS();

	// Overridden methods of CBaseEntity
public:
	virtual void Precache();
	virtual void Spawn();

private:
	void ShakeThink();
	float m_flAmplitude;
	string_t m_iszEffectName;

	// Demo 3 : All networked variables must be wrapped in a CNetworkVar class
	// We will network down the radius + a particle system precache index
	CNetworkVar( float, m_flRadius );
	CNetworkVar( int, m_nEffectIndex );
};


//-----------------------------------------------------------------------------
// Demo 3 : Networking
// Here is where we describe how to network the member variables of the entity.
// The macros let us control the number of bits per field, range of valid values, etc.
//
// NOTE: When networking a precache index, there are poorly named #defines
// indicating the max range of the resource index. In the case of particle systems,
// MAX_PARTICLESYSTEMS_STRING_BITS reflects the max # of unique particle systems
// which can be precached simultaneously
//-----------------------------------------------------------------------------
IMPLEMENT_SERVERCLASS_ST( CDemo3Entity, DT_Demo3Entity )
	SendPropFloat( SENDINFO(m_flRadius), 9, SPROP_ROUNDDOWN, 0.0f, 512.0f ),
	SendPropInt( SENDINFO(m_nEffectIndex), MAX_PARTICLESYSTEMS_STRING_BITS, SPROP_UNSIGNED ),
END_SEND_TABLE()


//-----------------------------------------------------------------------------
// Save/load
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( demo3_entity, CDemo3Entity );
BEGIN_DATADESC( CDemo3Entity )
	// Same as Demo 1
	DEFINE_KEYFIELD( m_flAmplitude, FIELD_FLOAT, "amplitude" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_iszEffectName, FIELD_STRING, "effect_name" ),
//	DEFINE_FIELD( m_nEffectIndex, FIELD_INTEGER ),
	DEFINE_THINKFUNC( ShakeThink ),
END_DATADESC()

	   
//-----------------------------------------------------------------------------
// Precache. Similar to demo 2
//-----------------------------------------------------------------------------
void CDemo3Entity::Precache()
{
	BaseClass::Precache();
	const char *pParticleSystemName = STRING( m_iszEffectName );
	m_nEffectIndex = PrecacheParticleSystem( pParticleSystemName );
}


//-----------------------------------------------------------------------------
// Spawn function:
//-----------------------------------------------------------------------------
void CDemo3Entity::Spawn()
{
	// Chain to base class
	BaseClass::Spawn();

	Precache();

	// Entities that have no model (bsp, mdl, sprite) automatically don't
	// transmit to the client. Adding this flag causes them to transmit.
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );

	// Same as demo 1
	SetThink( &CDemo3Entity::ShakeThink );
	SetNextThink( gpGlobals->curtime + 0.01f );
}


//-----------------------------------------------------------------------------
// Same shake think function as Demo 1
//-----------------------------------------------------------------------------
void CDemo3Entity::ShakeThink()
{
	CBaseEntity *pEntities[255];
	int nEntityCount = UTIL_EntitiesInSphere( pEntities, 255, GetAbsOrigin(), m_flRadius, 0 );
	for ( int i = 0; i < nEntityCount; i++ )
	{
		CBaseEntity *pEntity = pEntities[i];
		if ( !pEntity->IsPlayer() && pEntity != this )
		{
			pEntity->ApplyAbsVelocityImpulse( Vector( 0, 0, m_flAmplitude ) );
		}
	}
	SetNextThink( gpGlobals->curtime + random->RandomFloat( 0.1f, 0.3f ) ); 
}



