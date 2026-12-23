//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#ifdef CLIENT_DLL
	#include "dota\c_dota_base_ability.h"
	#define CDOTABaseAbility C_DOTABaseAbility
	#define CDOTA_BaseNPC C_DOTA_BaseNPC
	#define CDOTA_BaseNPC_Hero C_DOTA_BaseNPC_Hero
#else
	#include "dota_base_ability.h"
#endif

//-----------------------------------------------------------------------------
// Magic Immune Modifier
//-----------------------------------------------------------------------------
class CDOTA_Modifier_MagicImmune : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_MagicImmune, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
};

LINK_MODIFIER_TO_CLASS( modifier_magic_immune, CDOTA_Modifier_MagicImmune );

int CDOTA_Modifier_MagicImmune::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_MAGIC_IMMUNE )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

//-----------------------------------------------------------------------------
// Destroy Modifier
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Kill : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Kill, CDOTA_Buff );

	virtual void OnDestroy( void );
};

LINK_MODIFIER_TO_CLASS( modifier_kill, CDOTA_Modifier_Kill );

void CDOTA_Modifier_Kill::OnDestroy( void )
{
#ifdef GAME_DLL
	GetParent()->ForceKill();
#endif
}

//-----------------------------------------------------------------------------
// Phased Modifier
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Phased : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Phased, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
};

LINK_MODIFIER_TO_CLASS( modifier_phased, CDOTA_Modifier_Phased );

int CDOTA_Modifier_Phased::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_NO_UNIT_COLLISION )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}


//-----------------------------------------------------------------------------
// True Sight
//-----------------------------------------------------------------------------
class CDOTA_Modifier_TrueSight : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_TrueSight, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
	virtual int GetPriority( void );
};

LINK_MODIFIER_TO_CLASS( modifier_truesight, CDOTA_Modifier_TrueSight );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Modifier_TrueSight::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_INVISIBLE )
		return MODIFIER_STATE_VALUE_DISABLED;

	return BaseClass::CheckState( state );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_Modifier_TrueSight::GetPriority( void )
{
	return MODIFIER_PRIORITY_HIGH;
}

//-----------------------------------------------------------------------------
// Stunned Modifier
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Stunned : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Stunned, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
};

LINK_MODIFIER_TO_CLASS( modifier_stunned, CDOTA_Modifier_Stunned );

int CDOTA_Modifier_Stunned::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_STUNNED )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}

//-----------------------------------------------------------------------------
// Invisible Modifier
//-----------------------------------------------------------------------------
class CDOTA_Modifier_Invisible : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Modifier_Invisible, CDOTA_Buff );

	virtual int CheckState( modifierstate state );
};

LINK_MODIFIER_TO_CLASS( modifier_invisible, CDOTA_Modifier_Invisible );

int CDOTA_Modifier_Invisible::CheckState( modifierstate state )
{
	if ( state == MODIFIER_STATE_INVISIBLE )
		return MODIFIER_STATE_VALUE_ENABLED;

	return BaseClass::CheckState( state );
}


