//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose:		Player for SDK Game
//
// $NoKeywords: $
//=============================================================================//

#ifndef DOTA_PLAYER_H
#define DOTA_PLAYER_H

#ifdef _WIN32
#pragma once
#endif

#include "basemultiplayerplayer.h"
#include "server_class.h"
#include "dota_shareddefs.h"
#include "dota_npc_hero.h"

class CDOTA_BaseNPC;
class CDOTA_BaseNPC_Hero;
class CDOTA_Bot;

//=============================================================================
// 
//=============================================================================
class CDOTAPlayer : public CBaseMultiplayerPlayer
{
public:
	DECLARE_CLASS( CDOTAPlayer, CBaseMultiplayerPlayer );
	DECLARE_SERVERCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_ENT_SCRIPTDESC();

	CDOTAPlayer();
	~CDOTAPlayer();

	static CDOTAPlayer *CreatePlayer( const char *className, edict_t *ed );
	static CDOTAPlayer* Instance( int iEnt );

	virtual void PhysicsSimulate();
	virtual void PreThink();
	virtual void PostThink();
	virtual void Spawn();
	virtual void InitialSpawn();
	virtual void Precache();
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual bool ClientCommand( const CCommand &args );
	virtual void NoClipStateChanged( void );
	
	virtual void	CreateViewModel( int viewmodelindex = 0 );

	virtual void	CheatImpulseCommands( int iImpulse );

	const Vector& GetCrosshairTracePos() { return m_vecCrosshairTracePos; }
	void SetCrosshairTracePos( const Vector &vecPos ) { m_vecCrosshairTracePos = vecPos; }

	const int GetCrosshairEntity() { return m_iCrosshairEntity; }
	void SetCrosshairEntity( int iEnt ) { m_iCrosshairEntity = iEnt; }
	
	void	SetAssignedHero( CBaseEntity *pCharacter ) { m_hAssignedHero = pCharacter; }
	CDOTA_BaseNPC_Hero *GetAssignedHero( void ) { return ToDOTABaseNPCHero( m_hAssignedHero ); }

	void    UpdateBotExistence();

	// virtual bool CanBeSeenBy( CAI_BaseNPC *pNPC ) { return false; } 

	virtual CBaseEntity* FindPickerEntity();
	virtual CBaseEntity *EntSelectSpawnPoint( void );

	void	UpdatePlayerSound ( void ) { }

	void	HandleTeamSelection( const CCommand &args );
	void	HandleHeroSelection( const CCommand &args );

	void	ModifyGoldInPurse( int iGold );
	void	SetGold( int iGold ) { m_iGoldPurse = iGold; }

	int		GetGoldInPurse( void ) { return m_iGoldPurse; }


	void	ExecuteOrder( CUnitOrders &orders );
	void	RumbleEffect( unsigned char index, unsigned char rumbleData, unsigned char rumbleFlags ){ }
	void	CheckTrainUpdate( void ){ }

	virtual void ChangeTeam( int iTeamNum );

	void	ScriptAddUnitToSelection( HSCRIPT hUnit );

	void	AddUnitToSelection( CBaseEntity *pEntity );

// In shared code.
public:

	//This is the starting camera position.
	CNetworkVar( Vector, m_vecStartingPosition );

	int	m_iMinimapMove;
	 
private:
	
	Vector m_vecCrosshairTracePos;			// the world location directly beneath the player's crosshair
	int		m_iCrosshairEntity;
	
	CNetworkVar( int, 	m_iGoldPurse );

	CNetworkHandle( CBaseEntity, m_hAssignedHero );

	CDOTA_Bot *m_pBot;

	int m_nLastOrderSequenceNumber;
};


inline CDOTAPlayer *ToDOTAPlayer( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsPlayer() )
		return NULL;

#ifdef _DEBUG
	Assert( dynamic_cast<CDOTAPlayer*>( pEntity ) != 0 );
#endif
	return static_cast< CDOTAPlayer* >( pEntity );
}

CDOTA_BaseNPC *DOTA_Hero_Spawn( const char *pszScriptName, CDOTAPlayer *pPlayer );

#endif	// DOTA_PLAYER_H
