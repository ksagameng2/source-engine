//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"

#include "weapon_item_base_shared.h"



IMPLEMENT_NETWORKCLASS_ALIASED( WeaponItemBase, DT_WeaponItemBase )

#ifndef CLIENT_DLL

BEGIN_NETWORK_TABLE( CWeaponItemBase, DT_WeaponItemBase )
END_NETWORK_TABLE()

BEGIN_DATADESC( CWeaponItemBase )
	DEFINE_THINKFUNC( ThinkIdle ),
END_DATADESC()

#else

BEGIN_NETWORK_TABLE( C_WeaponItemBase, DT_WeaponItemBase )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( C_WeaponItemBase )
END_PREDICTION_DATA()

#endif


CWeaponItemBase::CWeaponItemBase( void )
{
}

void CWeaponItemBase::Spawn( void )
{
	Precache();

	BaseClass::Spawn();

	AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
	AddEffects( EF_SHADOWDEPTH_NOCACHE );

#ifndef CLIENT_DLL
	SetThink( &CWeaponItemBase::ThinkIdle );
	SetNextThink( gpGlobals->curtime + 0.1 );

	m_flPlaybackRate = 1.0f;
#endif
}

#ifndef CLIENT_DLL

void CWeaponItemBase::ThinkIdle( void )
{
	//Animate
	StudioFrameAdvance();
	SetNextThink( gpGlobals->curtime + 0.1 );
}

#else

void CWeaponItemBase::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		// Start thinking (Baseclass stops it)
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void CWeaponItemBase::ClientThink( void )
{
	NetworkStateChanged();

	//Animate
	StudioFrameAdvance();
}

#endif