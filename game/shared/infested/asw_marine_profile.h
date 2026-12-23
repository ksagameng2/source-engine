#ifndef ASW_MARINEPROFILE_H
#define ASW_MARINEPROFILE_H
#pragma once

#include "asw_marine_skills.h"
#include "asw_inventory_manager.h"
#include "asw_marine_inventory.h"
#include "asw_marine_chatter.h"

#define ASW_NUM_DYNAMIC_PROFILES 6
#define ASW_MAX_SELECTED_SKILLS 10

class CASW_Persistent_Marines;


struct swarmopedia_entry_t
{
	enum EntryType { ENEMY, WEAPON, ARMOR, ITEM, MISSION, MARINE, ABILITY };

	EntryType nType;
	int nClass;		// CLASSIFY type
	int nLevel;
	int nQuality;
	int nCount;
	bool bNew;
};

struct swarmopedia_data_t
{
	swarmopedia_entry_t entry;
	char *szImage;
	char *szName;
	char *szDescription;
	char *szTip;
};


const swarmopedia_data_t *GetSwarmopediaDataForEntry( const swarmopedia_entry_t *pEntry );


#ifdef CLIENT_DLL
class CASW_Marine_Profile
#else
class CASW_Marine_Profile : public IInventoryUpdateListener
#endif
{
public:
	DECLARE_CLASS_NOBASE( CASW_Marine_Profile );
	DECLARE_EMBEDDED_NETWORKVAR();

					CASW_Marine_Profile();
	virtual			~CASW_Marine_Profile();

	void ApplyKeyValues( KeyValues *pKeys );
	KeyValues* GetKeyValuesCopy();						// returns a KeyValues representation of this marine profile

	// Accessors
	inline bool CanHack( void );						///< Can this character type hack computers? (In general -- the marine may be unable to do it at this moment due to combat, distance, etc)
	inline bool CanScanner( void );						///< Does this character type have a scanner?
	inline bool CanUseTechWeapons( void );				///< Can use tech-specific weapons
	inline bool HasHackSkill( void );					///< Can hack faster than a normal marine and you can do GetSkillBasedValueByMarine to find out the skill score
	inline bool HasTechIcon( void );

	void SetMarineClass( ASW_Marine_Class marineClass );
	ASW_Marine_Class GetMarineClass();
		
	// personal data
	const char *GetShortName() { return m_ShortName.Get(); }
	void SetShortName( const char *szName );
	bool IsFemale() { return m_bFemale.Get(); }
	void SetFemale( bool bFemale ) { m_bFemale = bFemale; }
	char	m_RankName[24];
	char	m_FirstName[24];
	char	m_LastName[24];
	char	m_NickName[24];	
	char	m_PrefixName[24];
	char	m_SuffixName[24];
	bool	m_bNickname;		// is the nickname in quotes between 1st and last?
	bool	m_bMiddleInitial;	// is the nickname a middle initial?
	char	m_Bio[512];
	int		m_Age;	
	bool	m_bFreshRecruit;	// was this marine just recently recruited?

	// model
	const char *GetModelName() { return m_ModelName.Get(); }
	void SetModelName( const char *szName );
	int GetSkinNum() { return m_SkinNum.Get(); }
	void SetSkinNum( int iSkin ) { m_SkinNum = iSkin; }
	
	virtual const char* GetHeadModel();
	static void PrecacheHeads( CBaseEntity *pEnt );
	int m_nClassTextureID;			// class icon

	// chatter stuff
	ASW_Voice_Type GetVoiceType();
	void SetVoiceType( ASW_Voice_Type vt );
	
	char m_Chatter[NUM_CHATTER_LINES][CHATTER_STRING_SIZE];
	void InitChatterNames(const char *szMarineName);
	int m_iChatterCount[NUM_CHATTER_LINES];	// how many speech lines this marine has for each chatter type
#ifndef CLIENT_DLL
	void PrecacheSpeech(CBaseEntity* pEnt);
	float m_fChatterChance[NUM_CHATTER_LINES];	
	float m_fChatterDuration[NUM_CHATTER_LINES][NUM_SUB_CHATTERS];	// how long each sub chatter line is
	void SaveSpeechDurations(CBaseEntity *pEnt);

	bool UploadingPersistentMarine( CASW_Player *pPlayer, const CCommand &args );	
#else
	virtual void OnDataChanged( DataUpdateType_t updateType );

	int		m_iPersistentMarineVersion;				// version number, see ASW_PERSISTENT_MARINES_VERSION
#endif

	int GetPersistentMarineID() { return m_iPersistentMarineID.Get(); }
	void SetPersistentMarineID( int iPersistentID );

#ifdef CLIENT_DLL
	float GetPrevXP() { return m_flPrevXP; }
#endif

	float GetXP() { return m_flXP.Get(); }
	void SetXP( float flXP )
	{
#ifdef CLIENT_DLL
		m_flPrevXP = m_flXP;
#endif
		m_flXP = flXP;
	}
	float GetPrevXPLevel();
	float GetNextXPLevel();
	int GetMoney() { return m_iMoney.Get(); }
	void SetMoney( int iNewMoney ) { m_iMoney = iNewMoney; }

	int GetLevel() { return m_iLevel.Get(); }
	void SetLevel( int iLevel ) { m_iLevel = iLevel; }

	int GetTotalSkillPoints();
	int GetSkillPointsSpentInTree( int iTree );
	int GetMarineSkill( int iSkill );
	void SetMarineSkill( int iSkill, int iPoints );
	int GetSpareSkillPoints() { return m_iSpareSkillPoints.Get(); }
	void SetSpareSkillPoints( int iPoints ) { m_iSpareSkillPoints = iPoints; }

	int GetMaxHealth();

	// skill loadout
	int GetSelectedSkill( int iSkillSlot );
	void SetSelectedSkill( int iSkillSlot, int iSkillID );
	int GetNumSkillSlots() { return m_iSkillSlots.Get(); }
	void SetNumSkillSlots( int i ) { m_iSkillSlots = i; }		// TODO: Move this to asw persistent marines and have it save when it changes

	void LoadTextures();	// loads the portrait textures

	CUtlVector<int> m_CompletedMissionIDs;		// only valid for profiles in the client's persistent storage

	void UpdateSwarmopediaEntry( swarmopedia_entry_t::EntryType nType, int nClass, int nLevel, int nQuality );
	CUtlVector<swarmopedia_entry_t> m_SwarmopediaEntries;			// only valid for profiles in the client's persistent storage

	// XP scaling
	static float GetRequiredXPForLevel( int iLevel );
	static float GetXPScaleForAlien( int iCreatureLevel );

private:
	static void LoadXPLevels();
	static float s_flXPForLevel[ ASW_MAX_MARINE_LEVEL ];
	static float s_flAlienXPScale[ ASW_MAX_CREATURE_LEVEL ];
	static bool s_bLoadedXPLevels;

	friend class CASW_Persistent_Marines;

#ifdef GAME_DLL
	// Steam Inventory management
public:
	// Inventory access
	CASW_MarineInventory*	Inventory( void ) { return &m_Inventory; }
	virtual void InventoryUpdated( CPlayerInventory *pInventory, EItemRequestResult eResult );
	void UpdateInventory( CSteamID &commanderSteamID );

private:
	CASW_MarineInventory			m_Inventory;
	bool m_bSteamRequestPending;
#endif

private:
	CNetworkString( m_ShortName, 32 );
	CNetworkString( m_ModelName, 64 );
	CNetworkVar( int, m_SkinNum );

	CNetworkVar( int, m_VoiceType );
	CNetworkArray( int, m_iSkills, ASW_MAX_MARINE_SKILLS );
	CNetworkArray( int, m_iSelectedSkill, ASW_MAX_SELECTED_SKILLS );
	CNetworkVar( int, m_iSkillSlots );
	CNetworkVar( int, m_iSpareSkillPoints );
	CNetworkVar( int, m_iMarineClass );
	CNetworkVar( bool, m_bFemale );
	CNetworkVar( int, m_iLevel );

#ifdef CLIENT_DLL
	float m_flPrevXP;
	ASW_Voice_Type m_LastVoiceType;
#endif

	CNetworkVar( float, m_flXP );
	CNetworkVar( int, m_iMoney );

	CNetworkVar( int, m_iPersistentMarineID );			// unique ID for each persistent marine (currently just locally unique)
};

#ifdef GAME_DLL
EXTERN_SEND_TABLE( DT_ASW_Marine_Profile );
#else
EXTERN_RECV_TABLE( DT_ASW_Marine_Profile );
#endif

inline bool CASW_Marine_Profile::CanHack( void )
{
	return true;
}

// TODO: make this function go away and just do the work in CASW_Marine_Skills::GetSkillBasedValue
// (eg, non-techs could return some low value). Right now though there's no case for that in the 
// switch there. Every appearance of this function is a TODO.
inline bool CASW_Marine_Profile::HasHackSkill( void )
{
	return GetMarineClass() == MARINE_CLASS_TECH;
}

inline bool CASW_Marine_Profile::CanScanner( void )
{
	return GetMarineClass() == MARINE_CLASS_SPECIAL_WEAPONS;
}

inline bool CASW_Marine_Profile::CanUseTechWeapons( void )
{
	return GetMarineClass() == MARINE_CLASS_TECH;
}

inline bool CASW_Marine_Profile::HasTechIcon( void ) 
{
	return GetMarineClass() == MARINE_CLASS_TECH;
}


#endif /* ASW_MARINEPROFILE_H */