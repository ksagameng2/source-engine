#ifndef _INCLUDED_ASW_MARINE_SKILLS_H
#define _INCLUDED_ASW_MARINE_SKILLS_H
#ifdef _WIN32
#pragma once
#endif

#define ASW_SKILL_TREES_PER_CLASS 3
#define ASW_MAX_SKILLS_PER_TREE 15
#define ASW_MAX_MARINE_SKILLS 45

#ifdef CLIENT_DLL
class C_ASW_Marine;
class C_ASW_Marine_Resource;
#else
class CASW_Marine;
class CASW_Marine_Resource;
#endif
class CASW_Marine_Profile;

class CASW_Skill_Details;
class CAbilityDetailLabel;

namespace vgui
{
	class Panel;
};

#define INVALID_SKILL_INDEX -1
#define MAX_SKILL_LEVEL 20

// TARGETING
enum
{
	ASW_SKILLTARGET_NONE = 0,
	ASW_SKILLTARGET_FRIENDLY,
	ASW_SKILLTARGET_ENEMY,
	ASW_SKILLTARGET_THROW,

	ASW_SKILLTARGET_LAST			// 
};

struct CASW_Skill_Prereq
{
	const char *m_szSkillName;
	int m_iPointsNeeded;
	CASW_Skill_Details* m_pSkill;
};

class CASW_Skill_Details
{
public:
	CASW_Skill_Details();
	virtual ~CASW_Skill_Details();

	int m_iSkillIndex;
	ASW_Marine_Class m_MarineClass;

	void InitFromKeyValues( KeyValues *pKeys );

	const char *m_szName;
	const char *m_szDisplayName;
	const char *m_szDescription;
	const char *m_szDescriptionData;  // the string that just lists the line-by-line data for the values in the skill that are variable
	const char *m_szAbilityItemName;
	const char *m_szActivateSound;
	bool m_bActiveSkill;
	int m_iXPos;
	int m_iYPos;
	const char *m_szTextureName;
	const char *m_szTexturePreviewName;
	int m_iMaxPoints;
	int m_iPreReqOverallPoints;	
	int m_iDefaultSkillPoints;
	bool m_bHidden;
	CUtlVector<CASW_Skill_Prereq> m_PreReqSkills;

	int m_iTargetType;
	int m_iTargetDistance;

	KeyValues *m_pKV;		// raw keyvalues for this skill

	float GetValue( CUtlSymbol ValueName, int iSkillPoints );
	float GetValue( const char *pszValueName, int iSkillPoints );

#ifdef CLIENT_DLL	
	// processes a skill description string, replacing {ValueName} with actual skill values
	void ConstructSkillDescription( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const wchar_t *formatString, int iSkillPoints, 
									vgui::Panel *pParent = NULL, CUtlVectorAutoPurge< CAbilityDetailLabel* > *pDetailLines = NULL );
	void ConstructSkillDescription( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const char *formatStringToken, int iSkillPoints, 
									vgui::Panel *pParent = NULL, CUtlVectorAutoPurge< CAbilityDetailLabel* > *pDetailLines = NULL );
#endif

	CUtlMap< CUtlSymbol, float, unsigned int >* GetValueMap( int iSkillPoints );

	// cached skill value symbols
	static CUtlSymbol PowerCost;
	static CUtlSymbol Duration;
	static CUtlSymbol Radius;
	static CUtlSymbol Cooldown;
	static CUtlSymbol Delay;
	static CUtlSymbol Interval;
	static CUtlSymbol Amount;
	static CUtlSymbol Damage;
	static CUtlSymbol Health;
	static CUtlSymbol Length;
	static CUtlSymbol Ammo;

private:
	KeyValues* GetLevelKey( KeyValues *pKeys, int iSkillPoints );

	CUtlMap< CUtlSymbol, float, unsigned int > m_SkillValues[ MAX_SKILL_LEVEL ];
};


// this class holds accessor functions for getting at the variables that are affected by skills
class CASW_Marine_Skills
{
public:
	CASW_Marine_Skills();
	virtual ~CASW_Marine_Skills();

	void Reset();
	void LoadMarineSkills();
	void LoadSkillsForClass( int iMarineClass, const char *szSkillFile );

	int FindSkillIndex( ASW_Marine_Class marineClass, const char *szSkillName );
	CASW_Skill_Details* GetSkillDetails( ASW_Marine_Class marineClass, const char *szSkillName );
	CASW_Skill_Details* GetSkillDetails( ASW_Marine_Class marineClass, int iSkillIndex );
	const char * GetTreeName( ASW_Marine_Class marineClass, int iTree );

#ifdef GAME_DLL
	void GiveAbilities( CASW_Marine *pMarine );
#endif

private:
	void InitSkillSymbols();
	void LinkPreReqs();

	const char *m_szTreeName[ NUM_MARINE_CLASSES ][ ASW_SKILL_TREES_PER_CLASS ];
	int m_iNumSkillsPerTree[ NUM_MARINE_CLASSES ][ ASW_SKILL_TREES_PER_CLASS ];				// how many skills are present in each tree for each class
	int m_iNumSkills[ NUM_MARINE_CLASSES ];													// how many skills are present in each tree for each class
	CASW_Skill_Details* m_pSkillDetails[ NUM_MARINE_CLASSES ][ ASW_MAX_MARINE_SKILLS ];		// skill details for every skill in each tree for each class
	
	CUtlVector<KeyValues*> m_SkillKeys;
};

// global accessor
CASW_Marine_Skills* MarineSkills();

#ifndef CLIENT_DLL
// This function returns the hacking speed scale for any marine, regardless of whether
// they are actually a tech or not. 
// It's only here temporarily as part of the "anyone can hack" experiment and should be 
// removed when the GetSkillBasedValueByMarine() function is refactored such that the skill
// enums are all unique rather than 0..2 for each marine -- that is to say, that
// ASW_MARINE_SKILL_HACKING is a different number from ASW_MARINE_SKILL_HEALING. 
// I've wrapped all calls to HACKING inside this function jsut to make it easier to 
// find and delete all of them later.
float GetMarineHackingSpeedScale( CASW_Marine *pMarine );
#endif


#endif // _INCLUDED_ASW_MARINE_SKILLS_H

