//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//

#include "cbase.h"
#include "shareddefs.h"
#include "npcevent.h"
#include "ai_basenpc.h"
#include "ai_hull.h"
#include "ai_baseactor.h"
#include "tier1/strtools.h"
#include "vstdlib/random.h"
#include "engine/ienginesound.h"
#include "physics_bone_follower.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=========================================================
// NPC's Anim Events Go Here
//=========================================================

class CNPC_Wheatley_Boss : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CNPC_Wheatley_Boss, CAI_BaseActor );
	DECLARE_SERVERCLASS();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	UpdateOnRemove( void );
	virtual float	MaxYawSpeed( void ) { return 0.0f; }
	virtual Class_T Classify ( void ) { return CLASS_NONE; }
	virtual int		GetSoundInterests ( void ) { return NULL; }
	virtual void	NPCThink(); 
private:
	void			CreateBoneFollowers( void );
	CBoneFollowerManager	m_BoneFollowerManager;

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( npc_wheatley_boss, CNPC_Wheatley_Boss );

BEGIN_DATADESC( CNPC_Wheatley_Boss )
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Wheatley_Boss, DT_NPC_Wheatley_Boss )
END_SEND_TABLE()

//=========================================================
// Spawn
//=========================================================
void CNPC_Wheatley_Boss::Spawn()
{
	Precache();

	SetModel( STRING( GetModelName() ) );

	UTIL_SetSize( this, VEC_HULL_MIN, VEC_HULL_MAX );
	SetSolid( SOLID_NONE );

	SetMoveType( MOVETYPE_NONE );
	SetBloodColor( DONT_BLEED );
	m_iHealth			= 8000;
	m_flFieldOfView		= 0.5;// indicates the width of this NPC's forward view cone ( as a dotproduct result )
	m_NPCState			= NPC_STATE_NONE;
	m_takedamage		= DAMAGE_NO;

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE );

	SetHullType( HULL_HUMAN );
	SetHullSizeNormal();

	AddSpawnFlags( SF_NPC_FALL_TO_GROUND );

	NPCInit();

	// After the NPC setup which makes assumptions about our solidity
	// create wheatley's physics hull and bone followers
	CreateVPhysics();
	CreateBoneFollowers();
}

//=========================================================
// Precache - precaches all resources this NPC needs
//=========================================================
void CNPC_Wheatley_Boss::Precache()
{
	PrecacheModel( STRING( GetModelName() ) );
}	

void CNPC_Wheatley_Boss::CreateBoneFollowers( void )
{
	// already created bone followers?  Don't do so again.
	if ( m_BoneFollowerManager.GetNumBoneFollowers() )
		return;

	KeyValues *modelKeyValues = new KeyValues("");
	if ( modelKeyValues->LoadFromBuffer( modelinfo->GetModelName( GetModel() ), modelinfo->GetModelKeyValueText( GetModel() ) ) )
	{
		// Do we have a bone follower section?
		KeyValues *pkvBoneFollowers = modelKeyValues->FindKey("bone_followers");
		if ( pkvBoneFollowers )
		{
			// Loop through the list and create the bone followers
			KeyValues *pBone = pkvBoneFollowers->GetFirstSubKey();
			while ( pBone )
			{
				// Add it to the list
				const char *pBoneName = pBone->GetString();
				m_BoneFollowerManager.AddBoneFollower( this, pBoneName );

				pBone = pBone->GetNextKey();
			}
		}

		modelKeyValues->deleteThis();
	}

	// if we got here, we don't have a bone follower section, but if we have a ragdoll
	// go ahead and create default bone followers for it
	if ( m_BoneFollowerManager.GetNumBoneFollowers() == 0 )
	{
		vcollide_t *pCollide = modelinfo->GetVCollide( GetModelIndex() );
		if ( pCollide && pCollide->solidCount > 1 )
		{
			CreateBoneFollowersFromRagdoll( this, &m_BoneFollowerManager, pCollide );
		}
	}
}

void CNPC_Wheatley_Boss::NPCThink( void ) 
{
	BaseClass::NPCThink();
	m_BoneFollowerManager.UpdateBoneFollowers( this );
}

void CNPC_Wheatley_Boss::UpdateOnRemove( void )
{
	m_BoneFollowerManager.DestroyBoneFollowers();
	BaseClass::UpdateOnRemove();
}