//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: A volume which bumps portal placement. Keeps a global list loaded in from the map
//			and provides an interface with which prop_portal can get this list and avoid successfully
//			creating portals partially inside the volume.
//
// $NoKeywords: $
//======================================================================================//

#include "triggers.h"
#include "fizzler_multiorigin_sound_player.h"

#define FIZZLER_VORTEX_COUNT_MAX 2

struct FizzlerVortexObjectInfo_t
{
	float m_flDistanceSq;
	EHANDLE m_hEnt;
};

DECLARE_AUTO_LIST( ITriggerPortalCleanserAutoList );

//-----------------------------------------------------------------------------
// Purpose: Removes anything that touches it. If the trigger has a targetname,
//			firing it will toggle state.
//-----------------------------------------------------------------------------
class CTriggerPortalCleanser : public CBaseTrigger, public ITriggerPortalCleanserAutoList
{
public:
	DECLARE_CLASS( CTriggerPortalCleanser, CBaseTrigger );
	DECLARE_SERVERCLASS();

	CTriggerPortalCleanser( void );

	// ITriggerPortalCleanserAutoList
	IMPLEMENT_AUTO_LIST_GET();

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void Activate( void );
	virtual void Touch( CBaseEntity *pOther );
	virtual void UpdateOnRemove( void );
	virtual int UpdateTransmitState( void )	{ return SetTransmitState( FL_EDICT_PVSCHECK );	}

	virtual void Enable( void );
	virtual void Disable( void );
	bool IsEnabled( void ) { return !m_bDisabled; }

	static void FizzleBaseAnimating( CTriggerPortalCleanser* pFizzler, CBaseAnimating* pBaseAnimating );

	void SearchThink( void );

	void SetPortalShot( void );

	void			PlayerPassesTriggerFiltersThink( void );
	static const char *s_szPlayerPassesTriggerFiltersThinkContext;

	DECLARE_DATADESC();

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_bDisabled );

private:

	bool IsCloserThanExistingObjects( const FizzlerVortexObjectInfo_t &info, int &iIndex );
	void ClearVortexObjects( void );

	void StartAmbientSounds( void );
	void StopAmbientSounds( void );

	void FizzleTouchingPortals( void );
	void InputFizzleTouchingPortals( inputdata_t &data )
	{
		FizzleTouchingPortals();
	}

	// Outputs
	COutputEvent m_OnDissolve;
	COutputEvent m_OnFizzle;
	COutputEvent m_OnDissolveBox;

	Vector m_vecSearchBoxMins;
	Vector m_vecSearchBoxMaxs;

	FizzlerVortexObjectInfo_t m_VortexObjects[FIZZLER_VORTEX_COUNT_MAX];

	CNetworkVar( bool, m_bVisible );
	CNetworkVar( float, m_flPortalShotTime );
	CNetworkVar( bool, m_bObject1InRange );
	CNetworkVar( bool, m_bObject2InRange );
	CNetworkVar( bool, m_bUseScanline );
	CNetworkVar( bool, m_bPlayersPassTriggerFilters );
	CNetworkHandle( CBaseEntity, m_hObject1 );
	CNetworkHandle( CBaseEntity, m_hObject2 );

	static CHandle< FizzlerMultiOriginSoundPlayer > s_FizzlerAmbientSoundPlayer;
};
