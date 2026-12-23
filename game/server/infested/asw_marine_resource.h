#ifndef _INCLUDED_ASW_MARINE_RESOURCE_H
#define _INCLUDED_ASW_MARINE_RESOURCE_H
#ifdef _WIN32
#pragma once
#endif

#include "baseentity.h"
#include "asw_shareddefs.h"
#include "asw_marine_resource_shared.h"
#include "asw_body_snatch_state.h"
#include "asw_marine_profile.h"

class CASW_Marine_Profile;
class CASW_Marine;
class CASW_Player;
class CASW_Weapon;
class CASW_Door;

// This class holds information about a particular ingame marine
// most of the data is set on the server and sent to the clients

class CASW_Marine_Profile;

class CASW_Marine_Resource : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Marine_Resource, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();	

	CASW_Marine_Resource();
	virtual ~CASW_Marine_Resource();
	virtual void Spawn();

	//CNetworkVar( int,  m_MarineProfileIndex );	
	CNetworkVarEmbedded( CASW_Marine_Profile, m_Profile );

	CNetworkHandle (CASW_Marine, m_MarineEntity); 	// the actual marine
	CNetworkHandle (CASW_Player, m_Commander);		// the player in charge of this marine
	CNetworkVar( int, m_iCommanderIndex );

	CNetworkVar( bool, m_bInfested );
	CNetworkVar( bool, m_bInhabited );
	CNetworkVar( bool, m_bTakenWoundDamage );
	CNetworkVar( bool, m_bHealthHalved );		
	CNetworkVar( bool, m_bActiveCombatArena );
	
	CNetworkVar( int, m_iServerFiring );

	// stats
	CNetworkVar( int, m_iShotsFired );	
	int m_iShotsMissed;
	int m_iPlayerShotsFired;	// NOTE: player shots are not increased if you hit a junk item (so accuracy is only based on alien hits and misses)
	int m_iPlayerShotsMissed;
	//CNetworkVar( float, m_fDamageTaken );
	float m_fDamageTaken;
	CNetworkVar( int, m_iAliensKilled );

	CNetworkVarEmbedded( CTimeline, m_TimelineDamageTaken );
	CNetworkVarEmbedded( CTimeline, m_TimelineFriendlyFire );
	CNetworkVarEmbedded( CTimeline, m_TimelineKills );
	CNetworkVarEmbedded( CTimeline, m_TimelineKillsTotal );
	CNetworkVarEmbedded( CTimeline, m_TimelineMoneyTotal );
	CNetworkVarEmbedded( CTimeline, m_TimelineXPTotal );
	CNetworkVarEmbedded( CTimeline, m_TimelineHealth );

	int m_iAliensKilledByBouncingBullets;
	Vector m_vecOutOfAmmoSpot;
	int m_iHealCount;	// how many times this marine received a heal

	// skills
	CNetworkArray( int, m_index, ASW_SCANNER_MAX_BLIPS );

	virtual int				ShouldTransmit( const CCheckTransmitInfo *pInfo );
	void SetCommander(CASW_Player* commander);
	CASW_Player* GetCommander();
	void SetMarineEntity(CASW_Marine* marine);
	CASW_Marine* GetMarineEntity();
	CASW_Marine_Profile* GetProfile();
	bool IsInfested() { return m_bInfested; }
	void SetInfested(bool b) { m_bInfested = b; }
	bool IsInhabited();
	void SetInhabited(bool bInhabited);
	float GetHealthPercent();
	inline bool IsAlive(void) { return GetHealthPercent() > 0; }
	bool IsFiring();
	void SetFiring(int iFiring) { m_iServerFiring = iFiring; }
	bool IsReloading();
	void SetActiveCombatArena( bool bActive ) { m_bActiveCombatArena = bActive; }
	bool IsActiveCombatArena() { return m_bActiveCombatArena; }
	
#if !defined(NO_STEAM)
	// for stats-tracking:
	const CSteamID &GetCommanderSteamID(); // caches the commander's steam ID locally (in case the commander disconnects)
#endif

	// leadership effects
	bool OnLeadershipEffect();	// called whenever some game event happens that would be affected by leadership
								// if we're inside a leadership radius, then we increase our leadership counter,
								// and return true if leadership should adjust the damage on this event
	int m_iLeadershipCount;
	Vector m_vecDeathPosition;	// position of the marine when he died
	float m_fDeathTime;

	// body-snatching state
	CASW_Body_Snatch_State m_BodySnatching;
	

	// medal stats collection
	void DebugMedalStats();
	void DebugMedalStatsOnScreen();
	float m_fFriendlyFireDamageDealt;	 // how much FF damage this marine dealt out
	int m_iSingleGrenadeKills;	// our max number of aliens killed with a single grenade this mission
	int m_iKickedGrenadeKills;	// how many aliens were killed by a kicked grenade
	int m_iShieldbugsKilled;
	int m_iParasitesKilled;
	int m_iSavedLife;	// has this marine killed an alien that was munching on a teammate?
	bool m_bHurt;	// has this marine been hurt at all?
	int m_iMadFiring;
	int m_iMadFiringAutogun;
	//int m_iLastStandKills;	// alien kills made while the NCO marine is bleeding to death
	int m_iMedicHealing;	// how much healing this medic has done (minus healing of FF damage)
	int m_iCuredInfestation;	// how many marines have survived infestation after a cure from us (not a heal)

	CNetworkArray( EHANDLE,	m_hScavengedLoot, MAX_WEAPONS );
	int m_iOnlyWeaponEquipIndex;	// equip index of the only weapon we've used (-1 means not used a weapon yet, -2 means we've used multiple weapons)
	bool m_bOnlyWeaponExtra;		// was the only weapon we've used an extra item?
	void UsedWeapon(CASW_Weapon *pWeapon, int iShots);
	void UsedWeapon(int iWeaponEquipIndex, bool bWeaponExtra, int iShots);
	int m_iMineKills;
	int m_iSentryKills;
	int m_iEggKills;
	int m_iGrubKills;
	int m_iBarrelKills;
	int m_iFiresPutOut;
	int m_iAliensKicked;
	int m_iFastDoorHacks;
	int m_iFastComputerHacks;
	CNetworkHandle(CASW_Door, m_hWeldingDoor);	// networks down which door this marine tried to cut/seal last, so all players can see its progress on the HUD

	// medals awarded during the debrief
	CNetworkString( m_MedalsAwarded, 255 );

	// char array of medals awarded (used for stats upload)
	CUtlVector<unsigned char> m_CharMedals;

	CNetworkVar(bool, m_bUsingEngineeringAura);

private:
#if !defined(NO_STEAM)
	CSteamID m_CachedCommanderSteamID; /// this actually lives on the commander, but we cache it locally in case a player disconnects
#endif
};

#endif /* _INCLUDED_ASW_MARINE_RESOURCE_H */
