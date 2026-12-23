#ifndef DOTA_CHARACTER_HERO_H
#define DOTA_CHARACTER_HERO_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_npc_base.h"

class CDotaDict;

class CDOTAHeroList : public CAutoGameSystemPerFrame
{
public:

	virtual char const *Name() { return "HeroList"; }

	CDOTAHeroList()
	{
		m_hHeroList.RemoveAll();
	}

	virtual void LevelInitPostEntity()
	{
		m_hHeroList.RemoveAll();
	}

	virtual void LevelShutdownPostEntity()
	{
		m_hHeroList.RemoveAll();
	}

	void AddHeroToList( CDOTA_BaseNPC *pHero )
	{
		if ( m_hHeroList.Find( pHero ) == m_hHeroList.InvalidIndex() )
		{
			m_hHeroList.AddToTail( pHero );
		}
	}

	int GetHeroCount( void ) { return m_hHeroList.Count(); }
	CDOTA_BaseNPC **AccessHero();

	void DistributeRewardsForKill( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller, bool bHandOfMidas = false );

private:

	CUtlVector < CDOTA_BaseNPC * > m_hHeroList;
};

class CDOTA_BaseNPC_Hero : public CDOTA_BaseNPC
{
	DECLARE_CLASS( CDOTA_BaseNPC_Hero, CDOTA_BaseNPC );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();
	DECLARE_ENT_SCRIPTDESC();
public:

	CDOTA_BaseNPC_Hero();

	virtual void Spawn( void );
	virtual bool IsHero( void ) { return true; }
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	Precache( void );
	void CalculateStatBonus( void );
	virtual void InitialSpawn( void );

	virtual void DeathComplete( void );
		
	void	HeroLevelUp( void );

	void	AddExperience( float flXP );

	int		GetLevel( void ) { return m_iCurrentLevel; }
	int		GetAbilityPoints( void ) { return m_iAbilityPoints; }

	virtual int		GetXPBounty( void );
	
	void	RespawnHero( void );

	virtual int GetBaseDamageMin( void );
	virtual int GetBaseDamageMax( void );

	// Heroes' armor is also affected by agility
	virtual float GetPhysicalArmorValue( void );

	virtual float GetStatsBasedManaRegen( void ) { return GetIntellect() * DOTA_DEFAULT_REGEN_PER_INTELLECT; }

	// Heroes attack speed is also affected by agility
	virtual float GetAttackSpeedModifier( void );

	//This upgrades an ability if the hero has enough ability points
	void	UpgradeAbility( CDOTABaseAbility *pAbility );

	float	GetStrength( void );
	float	GetAgility( void );
	float	GetIntellect( void );


	void	ModifyStrength ( float flNewStrength );
	void	ModifyAgility ( float flNewAgility );
	void	ModifyIntellect ( float flNewIntellect );

	float GetRespawnTime( void );

	virtual int OnTakeDamage_Alive( const CTakeDamageInfo &info );

	// Kills/Deaths/Assists
	void IncrementKills()	{ m_iKills++; }
	void IncrementDeaths()	{ m_iDeaths++; }
	void IncrementAssists() { m_iAssists++; }

	int GetKills() const   { return m_iKills; }
	int GetDeaths() const  { return m_iDeaths; }
	int GetAssists() const { return m_iAssists; }

	// Streaking - woo we're going streaking!
	void  IncrementStreak()		{ m_iStreak++;  }
	void  ClearStreak()			{ m_iStreak = 0; }
	int   GetStreak() const		{ return m_iStreak; }

	virtual float GetHealthRegen( void );

	// Modify my owner's money
	void	ModifyGoldPurse( int iGold );

	// Your damage is just equal to how much of your primary stats you have
	int		GetBonusDamageFromPrimaryStat( void );

	void OnUnitDiedNearby( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller );

	virtual int	GetGoldBounty( bool bHandOfMidas = false );

	virtual int	DrawDebugTextOverlays(void);

	virtual void GainedModifier( CDOTA_Buff *pBuff );
	virtual void LostModifier( CDOTA_Buff *pBuff );

	// An attacker is somone who can be credited with an assist on a kill
	int  GetNumAttackers();
	CDOTA_BaseNPC_Hero *GetAttacker( int iHero );

	float GetMostRecentDamageTime() const { return m_fMostRecentDamageTime; }

	float GetTimeUntilRespawn() const { return m_flTimeUntilRespawn; }

	virtual void Think( void );

protected:

	// Loading NPC data.
	virtual void LoadNPCData( int nVersion, KeyValues *pKV, CDotaDict *pDict = NULL );

private:

	// Loading NPC(Heroes) data.
	bool LoadHeroesFile();

private:

	float m_flStrength;
	float m_flAgility;
	float m_flIntellect;

	CNetworkVar( float, m_flStrengthTotal );
	CNetworkVar( float, m_flAgilityTotal );
	CNetworkVar( float, m_flIntellectTotal );

	float m_flStrengthGain;
	float m_flAgilityGain;
	float m_flIntellectGain;

	int m_iPrimaryAttribute;
	
	Vector m_vRespawnPosition;

	int m_iKills;
	int m_iDeaths;
	int m_iAssists;
	int m_iStreak;

	struct sHeroDamageInfo
	{
		EHANDLE hOtherHero;
		float   fTime;
	};
	CUtlVector< sHeroDamageInfo > m_HeroDamageInfoArray;

	float m_fMostRecentDamageTime;

	CNetworkVar ( int, m_iAbilityPoints ); 

	CNetworkVar( float, m_flCurrentXP );
	CNetworkVar( float, m_flNeededXPToLevel );
	CNetworkVar( int,  m_iCurrentLevel );
	
	CNetworkVar( float, m_flRespawnTime );
	float m_flTimeUntilRespawn;

};

extern CDOTAHeroList g_HeroList;

inline CDOTA_BaseNPC_Hero *ToDOTABaseNPCHero( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return NULL;

#ifdef _DEBUG
	Assert( dynamic_cast<CDOTA_BaseNPC_Hero*>( pEntity ) != 0 );
#endif
	return static_cast< CDOTA_BaseNPC_Hero* >( pEntity );
}

#endif //DOTA_CHARACTER_HERO_H
