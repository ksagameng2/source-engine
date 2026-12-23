//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Demo entity, demonstrating simple concepts for entities
//
//===========================================================================//

#include "cbase.h"
#include "baseentity.h"
#include "particle_parse.h"
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Demo 2: Demo of multiple simultaneous think functions and precaching.
//-----------------------------------------------------------------------------
class CDemo2Entity : public CBaseEntity 
{
	DECLARE_DATADESC();
	DECLARE_CLASS( CDemo2Entity, CBaseEntity );

	// Overridden methods of CBaseEntity
public:
	virtual void Precache();
	virtual void Spawn();

private:
	void ShakeThink();
	void EmitThink();

	float m_flAmplitude;
	float m_flRadius;

	// Demo 2 : Strings read in from VMFs are specified using string_t
	string_t m_iszEffectName;
	string_t m_iszEffect2Name;

	// Used for 2nd style of resource precache. This is internal data
	// not specified directly in hammer
	int m_nEffect2Index;
};


//-----------------------------------------------------------------------------
// Save/load
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( demo2_entity, CDemo2Entity );
BEGIN_DATADESC( CDemo2Entity )

	// Same as Demo 1
	DEFINE_KEYFIELD( m_flAmplitude, FIELD_FLOAT, "amplitude" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),
	DEFINE_THINKFUNC( ShakeThink ),

	// Demo 2 : New field for particle effect, new think function
	DEFINE_KEYFIELD( m_iszEffectName, FIELD_STRING, "effect_name" ),
	DEFINE_KEYFIELD( m_iszEffect2Name, FIELD_STRING, "effect2_name" ),

	// NOTE: For fields which are internal data, use the DEFINE_FIELD structure
	// to save the field out. In this case, we explicitly don't want to save
	// this field because we recompute it each time. Nevertheless, we leave
	// the DEFINE_FIELD line here, but commented out, to indicate to future
	// users of this code that we know we're not saving it out (as opposed to
	// having forgot to add this line in the first place)
//	DEFINE_FIELD( m_nEffect2Index, FIELD_INTEGER ),

	DEFINE_FUNCTION( EmitThink ),
END_DATADESC()


//-----------------------------------------------------------------------------
// Precache. Called when the entity is created for it to indicate which
// resources it is going to use.
//-----------------------------------------------------------------------------
void CDemo2Entity::Precache()
{
	// As with Spawn, this must be chained to the base class. If in doubt,
	// always chain methods to the base class when writing entity code.
	// It's usually the right thing to do.
	BaseClass::Precache();

	// Here, we call a function to precache the particle system, telling
	// the system that we are going to use that resource some time later.
	// There are also methods for precaching materials, models, sounds, sprites, etc.
	const char *pParticleSystemName = STRING( m_iszEffectName );
	PrecacheParticleSystem( pParticleSystemName );
	
	// In version #2, we'll hold onto the precache index associated with this
	// particle system, which allows us to avoid a string-based search later.
	const char *pParticleSystemName2 = STRING( m_iszEffect2Name );
	m_nEffect2Index = PrecacheParticleSystem( pParticleSystemName2 );
}


//-----------------------------------------------------------------------------
// Spawn. Called when the entity is created
//-----------------------------------------------------------------------------
void CDemo2Entity::Spawn()
{
	// Chain to base class
	BaseClass::Spawn();

	// DEMO2: You'll note that we have to explicitly call Precache()
	// in the Spawn method of our entity. Why? Because the underlying
	// system for precaching sucks. Somebody please fix this.
	// (strangely, the underlying system *does* call Precache when
	// loading a save game)
	Precache();

	// This will set a think function associated with a named 'think context'
	// An entity can have as many think contexts as it wants as long as
	// they have unique names.
	SetContextThink( &CDemo2Entity::EmitThink, gpGlobals->curtime + 0.01f, "EmitContext" );

	// Same as Demo 1
	SetThink( &CDemo2Entity::ShakeThink );
	SetNextThink( gpGlobals->curtime + 0.01f );
}


//-----------------------------------------------------------------------------
// A think function which is associated with the "EmitContext" think context
//-----------------------------------------------------------------------------
void CDemo2Entity::EmitThink()
{
	// Starts up a particle effect at this entity's origin + orientation
	const char *pParticleSystemName = STRING( m_iszEffectName );
	DispatchParticleEffect( pParticleSystemName, GetAbsOrigin(), GetAbsAngles() );

	CBaseEntity *pEntities[255];
	int nEntityCount = UTIL_EntitiesInSphere( pEntities, 255, GetAbsOrigin(), m_flRadius, 0 );
	for ( int i = 0; i < nEntityCount; i++ )
	{
		CBaseEntity *pEntity = pEntities[i];
		if ( !pEntity->IsPlayer() && pEntity != this )
		{
			DispatchParticleEffect( m_nEffect2Index, pEntity->GetAbsOrigin(), 
				pEntity->GetAbsOrigin(), pEntity->GetAbsAngles() );
		}
	}

	// Similar to SetNextThink, SetContextThink must be called at the
	// end of the think function to make this function be called again.
	SetContextThink( &CDemo2Entity::EmitThink, 
		gpGlobals->curtime + random->RandomFloat( 1.0f, 3.0f ), 
		"EmitContext" );
}


//-----------------------------------------------------------------------------
// Same shake think function as Demo 1
//-----------------------------------------------------------------------------
void CDemo2Entity::ShakeThink()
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



