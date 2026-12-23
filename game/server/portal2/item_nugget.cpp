//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Implements aperture incentivizing nuggets.
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "gamerules.h"
#include "player.h"
#include "items.h"
#include "engine/ienginesound.h"
#include "team.h"
#include "tier1/utlsortvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"	

enum Nugget_Values_t
{
	NUGGET_VALUE_1 = 1,
	NUGGET_VALUE_5,
	NUGGET_VALUE_10,
	NUGGET_VALUE_25,
};

//-----------------------------------------------------------------------------
// Small health kit. Heals the player when picked up.
//-----------------------------------------------------------------------------
class CItem_Nugget : public CBaseAnimating
{
public:
	DECLARE_CLASS( CItem_Nugget, CBaseAnimating );
	DECLARE_DATADESC();

	void Spawn( void );
	void Precache( void );
	virtual void StartTouch( CBaseEntity *pOther );
	virtual CBaseEntity *Respawn( void );
	virtual void UpdateOnRemove( void );
	void MaterializeThink( void );

	float m_fRespawnTime; //how long in seconds between when the nugget is collected and when it respawns
	int m_nValue; //this nugget's point value
	string_t m_iGroupName; //The name of a group this nugget belongs to. To facilitate strings of nuggets being treated as a group
};

BEGIN_DATADESC( CItem_Nugget )
	DEFINE_KEYFIELD( m_iGroupName, FIELD_STRING, "GroupName" ),
	DEFINE_KEYFIELD( m_fRespawnTime, FIELD_FLOAT, "RespawnTime" ),
	DEFINE_KEYFIELD( m_nValue, FIELD_INTEGER, "PointValue" ),
	DEFINE_THINKFUNC( MaterializeThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( item_nugget, CItem_Nugget );
//PRECACHE_REGISTER(item_nugget);


//The nugget director, controls nugget spawns to add an element of randomness
class CNuggetDirector : public CAutoGameSystem
{
public:
	//CNuggetDirector( void );

	void RegisterNugget( CItem_Nugget *pNugget );
	void UnregisterNugget( CItem_Nugget *pNugget );
	void RandomizeAvailableNuggets( float fUngroupedAvailabilityChance = 0.5f, float fGroupAvailabilityChance = 0.5f );
	virtual void LevelInitPostEntity( void );

	class CNuggetGroupSort
	{
	public:
		bool Less( const CItem_Nugget *pLeft, const CItem_Nugget *pRight, void *pContext )
		{
			return pLeft->m_iGroupName < pRight->m_iGroupName;
		}
	};

	CUtlVector<CItem_Nugget *> m_UngroupedNuggets; //registered nuggets not in a group
	CUtlSortVector<CItem_Nugget *, CNuggetGroupSort> m_GroupedNuggets; //registered nuggets in a group, nuggets for each group are simply clumped together to make group iteration easy without being overly complicated	
};
static CNuggetDirector g_NuggetDirector;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItem_Nugget::Spawn( void )
{
	Precache();
	SetModel( "models/effects/cappoint_hologram.mdl" );

	float fScale = 0.5f; //the model we're using right now is too big, base scale is half of that model's size

	//clamp point value to known value
	if( m_nValue < 5 )
	{
		m_nValue = 1;
		m_nSkin = NUGGET_VALUE_1;
	}
	else if( m_nValue < 10 )
	{
		m_nValue = 5;
		m_nSkin = NUGGET_VALUE_5;
		fScale *= 1.2f;
	}
	else if( m_nValue < 25 )
	{
		m_nValue = 10;
		m_nSkin = NUGGET_VALUE_10;
		fScale *= 1.6f;
	}
	else
	{
		m_nValue = 25;
		m_nSkin = NUGGET_VALUE_25;
		fScale *= 2.0f;
	}

	SetMoveType( MOVETYPE_NOCLIP );
	SetSolid( SOLID_BBOX );
	SetSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
	SetCollisionGroup( COLLISION_GROUP_PLAYER );

	
	SetModelScale( fScale );
	ApplyLocalAngularVelocityImpulse( AngularImpulse( 0.0f, 0.0f, 180.0f ) );

	//compensate for the fact that we're using one model for hammer, and a different one for the game, neither of which are the final model
	//Hammer model is centered origin and roughly the right size
	//Game model is bottom origin and too big
	float fScaledExtent = 24.0f * fScale;
	const Vector vModelOffset( 0.0f, 0.0f, -fScaledExtent ); 
	SetAbsOrigin( GetAbsOrigin() + vModelOffset );
	SetSize( Vector( -fScaledExtent, -fScaledExtent, -fScaledExtent ) - vModelOffset, Vector( fScaledExtent, fScaledExtent, fScaledExtent ) - vModelOffset );

	BaseClass::Spawn(); //skip over CItem::Spawn()

	g_NuggetDirector.RegisterNugget( this );
}

void CItem_Nugget::UpdateOnRemove( void )
{
	g_NuggetDirector.UnregisterNugget( this );

	BaseClass::UpdateOnRemove();
}

#define NUGGET_SOUND_PICKUP	"Nugget.Touch"
#define NUGGET_SOUND_SPAWN	"Nugget.Spawn"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItem_Nugget::Precache( void )
{
	PrecacheModel("models/effects/cappoint_hologram.mdl");

	PrecacheScriptSound( NUGGET_SOUND_PICKUP );
	PrecacheScriptSound( NUGGET_SOUND_SPAWN );
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pPlayer - 
// Output : 
//-----------------------------------------------------------------------------
void CItem_Nugget::StartTouch( CBaseEntity *pOther )
{
	if( IsEffectActive( EF_NODRAW ) ) //we don't exist when not drawn
		return;

	if( !pOther->IsPlayer() )
		return;	

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;

	CSingleUserRecipientFilter user( pPlayer );
	user.MakeReliable();

	UserMessageBegin( user, "ItemPickup" );
		WRITE_STRING( GetClassname() );
	MessageEnd();

	CPASAttenuationFilter filter( pPlayer, NUGGET_SOUND_PICKUP );
	EmitSound( filter, pPlayer->entindex(), NUGGET_SOUND_PICKUP );

	pPlayer->IncrementFragCount( m_nValue );
	if( pPlayer->GetTeam() )
	{
		pPlayer->GetTeam()->AddScore( m_nValue );
	}

	if ( m_fRespawnTime > 0.0f )
	{
		Respawn();
	}
	else
	{
		UTIL_Remove(this);	
	}
}

CBaseEntity* CItem_Nugget::Respawn( void )
{
	AddEffects( EF_NODRAW );

	SetThink ( &CItem_Nugget::MaterializeThink );
	SetNextThink( gpGlobals->curtime + m_fRespawnTime );
	return this;
}


void CItem_Nugget::MaterializeThink( void )
{
	if ( IsEffectActive( EF_NODRAW ) )
	{
		// changing from invisible state to visible.
		EmitSound( NUGGET_SOUND_SPAWN );
		RemoveEffects( EF_NODRAW );
	}
}







void CNuggetDirector::RegisterNugget( CItem_Nugget *pNugget )
{
	if( (pNugget->m_iGroupName == NULL_STRING) || FStrEq( pNugget->m_iGroupName.ToCStr(), "" ) )
	{
		m_UngroupedNuggets.AddToTail( pNugget );
	}
	else
	{
		m_GroupedNuggets.Insert( pNugget );
	}
}

void CNuggetDirector::UnregisterNugget( CItem_Nugget *pNugget )
{
	if( (pNugget->m_iGroupName == NULL_STRING) || FStrEq( pNugget->m_iGroupName.ToCStr(), "" ) )
	{
		m_UngroupedNuggets.FindAndFastRemove( pNugget );
	}
	else
	{
		m_GroupedNuggets.Remove( pNugget );
	}
}

void CNuggetDirector::RandomizeAvailableNuggets( float fUngroupedAvailabilityChance, float fGroupAvailabilityChance )
{
	int iCount = m_UngroupedNuggets.Count();
	for( int i = 0; i != iCount; ++i )
	{
		if( RandomFloat() <= fUngroupedAvailabilityChance )
		{
			m_UngroupedNuggets[i]->RemoveEffects( EF_NODRAW ); //if we can see a nugget, we can interact with it
		}
		else
		{
			m_UngroupedNuggets[i]->AddEffects( EF_NODRAW ); //an invisible nugget can't be seen or collected. Essentially doesn't exist
		}
	}

	iCount = m_GroupedNuggets.Count();
	string_t iLastGroup = NULL_STRING;
	bool bExists = false;
	for( int i = 0; i != iCount; ++i )
	{
		if( m_GroupedNuggets[i]->m_iGroupName != iLastGroup ) //make the decision to allow/hide nuggets once per group
		{
			iLastGroup = m_GroupedNuggets[i]->m_iGroupName;
			bExists = (RandomFloat() <= fGroupAvailabilityChance);
		}

		if( bExists )
		{
			m_GroupedNuggets[i]->RemoveEffects( EF_NODRAW ); //if we can see a nugget, we can interact with it			
		}
		else
		{
			m_GroupedNuggets[i]->AddEffects( EF_NODRAW ); //an invisible nugget can't be seen or collected. Essentially doesn't exist
		}
	}
}

ConVar sv_randomize_nugget_availability( "sv_randomize_nugget_availability", "0", 0, "[PORTALMP] Randomize which nuggets are available on map start" );
ConVar sv_randomize_nugget_availability_ungroupedavailability( "sv_randomize_nugget_availability_ungroupedavailability", "0.5", 0, "[PORTALMP] 0.0 to 1.0 chances that an individual ungrouped nugget exists after randomization" );
ConVar sv_randomize_nugget_availability_groupavailability( "sv_randomize_nugget_availability_groupavailability", "0.5", 0, "[PORTALMP] 0.0 to 1.0 chances that a group of nuggets exists after randomization" );
void CNuggetDirector::LevelInitPostEntity( void )
{
	if( sv_randomize_nugget_availability.GetBool() )
	{
		RandomizeAvailableNuggets( sv_randomize_nugget_availability_ungroupedavailability.GetFloat(), sv_randomize_nugget_availability_groupavailability.GetFloat() );
	}
}