#ifndef _INCLUDED_ASW_NPC_DATA_H
#define _INCLUDED_ASW_NPC_DATA_H

#include "utlmap.h"
#ifdef GAME_DLL
	#include "ai_hull.h"
#endif

#ifdef GAME_DLL
	#include "..\..\server\vscript_server.h"
#endif // #ifdef GAME_DLL

class CASW_NPC_Tier
{
public:

	CASW_NPC_Tier();
	~CASW_NPC_Tier();

	void LoadFromKeyValues( KeyValues *pKeys );

	int m_iTier;
	int m_iLevel;	///< nominal level of an alien at this tier
	Collision_Group_t m_CollisionGroup;
	const char *m_pszModelName;
	float m_flScale;
	int m_iBodygroup;
	int m_iBodypart;
	int m_iSkin;
	Color m_Color;
	int m_iBloodColor;
	int m_iHealth; ///< initial health for an alien at this tier
	float m_flWalkSpeed;
	float m_flRunSpeed;
	int m_iXP;
	int m_iSpawnPoints;
	TargetSlot_t m_nTargetSlotType;
#ifdef GAME_DLL
	int m_iCapabilities;
	Hull_t m_Hull;
#endif

#ifdef GAME_DLL
	ScriptVariant_t	m_ScriptTable;
#endif	// #ifdef GAME_DLL

	// script - sounds
	const char *m_pszPainSound;
	const char *m_pszPainSoundCrit;
	const char *m_pszDeathSound;
	const char *m_pszDeathSoundCrit;

	KeyValues *m_pRawKeys;
};

class CASW_NPC_Tier_Table
{
public:
	CASW_NPC_Tier_Table();
	~CASW_NPC_Tier_Table();
	
	int GetNumTiers() { return m_Tiers.Count(); }
	CASW_NPC_Tier *GetTier( int i );
	CASW_NPC_Tier* GetTierForDifficulty( int iMissionDifficulty );
	const char* GetAlienClass() { return m_szAlienClass; }
	void LoadFromKeyValues( KeyValues *pKeys );

private:
	float GetLevelPercent( float flMin, float flMax, float flLevel );

	CUtlVector<CASW_NPC_Tier*> m_Tiers;
	const char *m_szAlienClass;
};

class CASW_NPC_Data
{
public:
	CASW_NPC_Data();
	~CASW_NPC_Data();

	CASW_NPC_Tier_Table* GetTierTable( const char *szNPCClass );	

	void AddEnums();
	void LoadTierTables();

	int GetEnumValue( const char *szEnumName );

private:
	void RegisterEnum( const char *szEnumName, int iValue );
	
	CUtlMap< CUtlString, CASW_NPC_Tier_Table* > m_TierTables;
	CUtlMap< CUtlString, int >	m_Enums;

	KeyValues *m_pTierTableKeys;
};

CASW_NPC_Data* ASWNPCData();

#endif // _INCLUDED_ASW_NPC_DATA_H