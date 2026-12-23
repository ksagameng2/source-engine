//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Demo entity, demonstrating simple concepts for entities
//
//===========================================================================//

#include "cbase.h"
#include "baseentity.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Demo 1: Shakes stuff near the entity
// All entities inherit from CBaseEntity or some derived class of CBaseEntity.
//-----------------------------------------------------------------------------
class CDemo1Entity : public CBaseEntity 
{
	// Most entities contain DECLARE_DATADESC() which indicates that the entity
	// can be loaded from a VMF file or saved/loaded during the game
	DECLARE_DATADESC();

	// DECLARE_CLASS is always used to define common defines for the entity,
	// specifically, BaseClass, so all classes can chain calls to BaseClass::Foo.
	// Chaining function calls to base classes is an incredibly common pattern.
	DECLARE_CLASS( CDemo1Entity, CBaseEntity );

	// Overridden methods of CBaseEntity
public:
	virtual void Spawn();

private:
	void ShakeThink();

	float m_flAmplitude;
	float m_flRadius;
};


//-----------------------------------------------------------------------------
// This is a 'think function'. All entities have a notion of a current think
// function which they should call at specified times.
//-----------------------------------------------------------------------------
void CDemo1Entity::ShakeThink()
{
	// UTIL_EntitiesInSphere is a utility to find entities in a sphere, see util.h
	// Entities have a notion of their origin in worldspace, 
	//     retrieved using GetAbsOrigin()
	// Entities have a method to apply impulse forces to them 
	//     in CBaseEntity::ApplyAbsVelocityImpulse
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

	// Think functions must set the next time at which the entity think
	// framework should call it. If this is not done, then the think
	// function will not be called again.
	
	// gpGlobals->curtime represents the simulation time for the current frame

	// NOTE: Calling SetThink here can be used to change the next think
	// function to call. This feature can be used to create a simplistic
	// state machine. Each think function is a state. Calling SetThink
	// transitions to a new state.
	SetNextThink( gpGlobals->curtime + random->RandomFloat( 0.1f, 0.3f ) ); 
}


//-----------------------------------------------------------------------------
// Spawn. Called when the entity is created
//-----------------------------------------------------------------------------
void CDemo1Entity::Spawn()
{
	// Spawn must be chained to the base class.
	BaseClass::Spawn();

	// Here's where we set up the initial think function for the entity
	// along with the initial time to call that think function
	SetThink( &CDemo1Entity::ShakeThink );
	SetNextThink( gpGlobals->curtime + 0.01f );
}


//-----------------------------------------------------------------------------
// We now have to start thinking about how to author this entity in Hammer
// and get the data read in by the game. See ep2.fgd
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// LINK_ENTITY_TO_CLASS is necessary to hook the entity type 
// 'demo1_entity' described in an fgd file to the entity.
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( demo1_entity, CDemo1Entity );


//-----------------------------------------------------------------------------
// The 'BEGIN_DATADESC' block is what describes how to load a file
// from VMF data and how to save/load the entity.
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CDemo1Entity )

	// DEFINE_KEYFIELD describes the data to be loaded on map load
	// from the VMF file. Every field here needs to have a corresponding
	// field in the fgd. 

	// DEFINE_KEYFIELD also is used by the save game system to figure out
	// which fields of the class are needed to be saved

	// NOTE: When specifying the type, be aware of special types
	// FIELD_TIME, FIELD_POSITION_VECTOR, FIELD_VMATRIX_WORLDSPACE, and
	// FIELD_MATRIX3X4_WORLDSPACE. Anything that stores time or position 
	// needs to be marked specially for level transitions to work.
	DEFINE_KEYFIELD( m_flAmplitude, FIELD_FLOAT, "amplitude" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),

	// All think functions must be declared in the datadesc. This
	// is necessary for the save/load system to know what the entity
	// was in the middle of doing when a save occurs.
	DEFINE_THINKFUNC( ShakeThink ),

END_DATADESC()


