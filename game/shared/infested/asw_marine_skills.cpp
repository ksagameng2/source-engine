#include "cbase.h"

#ifdef CLIENT_DLL
	#include "c_asw_marine.h"
	#include "c_asw_marine_resource.h"
	#include "c_asw_game_resource.h"
	#include "vgui/ILocalize.h"
	#include "ability_description_panel.h"
#else
	#include "asw_marine.h"
	#include "asw_marine_resource.h"
	#include "asw_game_resource.h"
	#include "item_creation.h"
	#include "asw_weapon_ability_shared.h"
#endif
#include "asw_marine_skills.h"
#include "asw_marine_profile.h"
#include "asw_util_shared.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar asw_debug_marine_skills( "asw_debug_marine_skills", "0", FCVAR_CHEAT | FCVAR_REPLICATED, "Display skill value info" );

CUtlSymbolTable g_SkillValueNameTable( 0, 16, true );

CUtlSymbol CASW_Skill_Details::PowerCost;
CUtlSymbol CASW_Skill_Details::Duration;
CUtlSymbol CASW_Skill_Details::Radius;
CUtlSymbol CASW_Skill_Details::Cooldown;
CUtlSymbol CASW_Skill_Details::Delay;
CUtlSymbol CASW_Skill_Details::Interval;
CUtlSymbol CASW_Skill_Details::Amount;
CUtlSymbol CASW_Skill_Details::Damage;
CUtlSymbol CASW_Skill_Details::Health;
CUtlSymbol CASW_Skill_Details::Length;
CUtlSymbol CASW_Skill_Details::Ammo;

CASW_Marine_Skills *g_pMarineSkills = NULL;
CASW_Marine_Skills* MarineSkills()
{
	if ( !g_pMarineSkills )
	{
		g_pMarineSkills = new CASW_Marine_Skills();
	}
	return g_pMarineSkills;
}

#ifndef CLIENT_DLL
ConVar asw_skill_hacking_speed_nontech_scale( "asw_skill_hacking_speed_nontech_scale", "0.75", FCVAR_REPLICATED, "The speed at which non-Tech marines can hack. 1.0 is as fast as an unupgraded tech." ); 
float GetMarineHackingSpeedScale( CASW_Marine * RESTRICT pMarine )
{
	float flSpeedScale = 1.0f;

	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pMarine, flSpeedScale, mod_hack_speed );

	return flSpeedScale;
}
#endif

bool SkillValueNameLessFunc( const CUtlSymbol &lhs, const CUtlSymbol &rhs )	
{ 
	return lhs < rhs; 
}

// =============================================================================================================

CASW_Skill_Details::CASW_Skill_Details()
{
	m_szName = NULL;
	m_szDescription = NULL;
	m_szDescriptionData = NULL;
	m_szAbilityItemName = NULL;
	m_szActivateSound = NULL;
	m_bActiveSkill = false;

	m_iTargetType = 0;
	m_iTargetDistance = 0;
	m_iDefaultSkillPoints = 0;
	m_bHidden = false;
}

CASW_Skill_Details::~CASW_Skill_Details()
{
	/*
	delete m_szName;
	delete m_szDescription;
	delete m_szAbilityItemName;
	delete m_szTextureName;
	delete m_szTexturePreviewName;
	delete m_szSkillParam;
	for ( int i = 0; i < m_PreReqSkills.Count(); i++ )
	{
		delete m_PreReqSkills[i].m_szSkillName;
	}
	*/
}

// finds the keyvalue block containing stats for a particular skill level
// if it fails to find a particular level, it falls back to the level below
KeyValues* CASW_Skill_Details::GetLevelKey( KeyValues *pKeys, int iSkillPoints )
{
	if ( !pKeys )
		return NULL;

	KeyValues *pLevel = NULL;
	char buffer[128];

	while ( !pLevel && iSkillPoints > 0 )
	{
		Q_snprintf( buffer, sizeof( buffer ), "LVL_%d", iSkillPoints );
		pLevel = pKeys->FindKey( buffer );
		iSkillPoints--;
	}
	return pLevel;
}

void CASW_Skill_Details::InitFromKeyValues( KeyValues *pKeys )
{
	m_pKV = pKeys;

	m_szName = pKeys->GetString( "Name" );
	m_szDisplayName = pKeys->GetString( "DisplayName" );
	m_szDescription = pKeys->GetString( "Description" );
	m_szDescriptionData = pKeys->GetString( "DescriptionData" );  // the string that just lists the line-by-line data for the values in the skill that are variable
	if ( pKeys->FindKey( "ability_item" ) )
	{
		m_bActiveSkill  = true;
		m_szAbilityItemName = pKeys->GetString( "ability_item" );
	}
	m_szActivateSound = pKeys->GetString( "ActivateSound", NULL );
	
	m_szTextureName = pKeys->GetString( "Texture" );
	m_szTexturePreviewName = pKeys->GetString( "TexturePreview" );
	
	m_iXPos = pKeys->GetInt( "X" );
	m_iYPos = pKeys->GetInt( "Y" );
	m_iMaxPoints = pKeys->GetInt( "MaxPoints", 20 );
	m_iPreReqOverallPoints = pKeys->GetInt( "PreReqOverallPoints" );
	m_iDefaultSkillPoints = pKeys->GetInt( "DefaultSkillPoints" );
	m_bHidden = pKeys->GetBool( "Hidden" );

	// TARGETING
	/*
	const char *szTargetType = pKey->GetString( "TargetType" );
	if ( !Q_stricmp( szTargetType, "FRIENDLY" ) )
		m_iTargetType = ASW_SKILLTARGET_FRIENDLY;
	else if ( !Q_stricmp( szTargetType, "ENEMY" ) )
		m_iTargetType = ASW_SKILLTARGET_ENEMY;
	else if ( !Q_stricmp( szTargetType, "THROW" ) )
		m_iTargetType = ASW_SKILLTARGET_THROW;
	else
		m_iTargetType = ASW_SKILLTARGET_NONE;

	m_iTargetDistance = pKeys->GetInt( "TargetDistance", 0 );
*/
	m_PreReqSkills.Purge();
	for ( KeyValues *pKey = pKeys->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		if ( !Q_stricmp( pKey->GetName(), "PREREQ" ) )
		{
			int index = m_PreReqSkills.AddToTail();
			m_PreReqSkills[ index ].m_iPointsNeeded = pKey->GetInt( "PreReqPoints" );
			m_PreReqSkills[ index ].m_szSkillName = pKey->GetString( "PreReqSkill" );
			m_PreReqSkills[ index ].m_pSkill = NULL;
		}
	}

	for ( int i = 0; i < MAX_SKILL_LEVEL; i++ )
	{
		m_SkillValues[ i ].SetLessFunc( SkillValueNameLessFunc );
		KeyValues *pLevel = GetLevelKey( pKeys, i + 1 );
		if ( !pLevel )
			continue;

		for ( KeyValues *pKey = pLevel->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
		{
			const char *szKeyName = pKey->GetName();
			const char *szValue = pKey->GetString();
			float flValue = 0;
			if ( szValue && szValue[0] == '^' && szValue[1] == '+' )
			{
				flValue = atof( szValue + 2 );
				flValue += GetValue( szKeyName, i );	// add to previous skill value
			}
			else if ( szValue && szValue[0] == '^' && szValue[1] == '-' )
			{
				flValue = -atof( szValue + 2 );
				flValue += GetValue( szKeyName, i );	// add to previous skill value
			}
			else
			{
				flValue = pKey->GetFloat();
			}
			
			CUtlSymbol sym = g_SkillValueNameTable.Find( szKeyName );
			if ( !sym.IsValid() )
			{
				sym = g_SkillValueNameTable.AddString( szKeyName );
			}
			m_SkillValues[ i ].Insert( sym, flValue );
			if ( asw_debug_marine_skills.GetBool() )
			{
				Msg( "Set skill %d:%s %s to %f (%s) prev value %f\n", i, m_szName, szKeyName, flValue, szValue, GetValue( szKeyName, i - 1 ) );
			}
		}
	}
}

float CASW_Skill_Details::GetValue( CUtlSymbol ValueName, int iSkillPoints )
{
	if ( iSkillPoints <= 0 || iSkillPoints >= MAX_SKILL_LEVEL )
		return 0.0f;

	for ( int i = iSkillPoints - 1; i >= 0; i-- )		// find the highest level entry for this value
	{
		unsigned int index = m_SkillValues[ i ].Find( ValueName );
		if ( index != m_SkillValues[ i ].InvalidIndex() )
		{
			return m_SkillValues[ i ][ index ];
		}
	}
	return 0.0f;
}

float CASW_Skill_Details::GetValue( const char *pszValueName, int iSkillPoints )
{
	CUtlSymbol sym = g_SkillValueNameTable.Find( pszValueName );
	if ( !sym.IsValid() )
		return 0.0f;

	return GetValue( sym, iSkillPoints );
}

CUtlMap< CUtlSymbol, float, unsigned int >* CASW_Skill_Details::GetValueMap( int iSkillPoints )
{
	return &m_SkillValues[ iSkillPoints ];
}

#ifdef CLIENT_DLL

void ConstructValueString( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, float flValue, bool bIsPercentage, bool bIsInvertedPercentage )
{
	int unicodeBufferSize = unicodeBufferSizeInBytes / sizeof(wchar_t);

	int iValue = flValue;
	bool bInteger = ( iValue == flValue );

	// print the string to our output buffer
	if ( bInteger )
	{
		swprintf_s( unicodeOutput, unicodeBufferSize, L"%d", iValue );
	}
	else
	{
		wchar_t wzValue[ 16 ];
		if ( bIsInvertedPercentage )
		{
			if ( flValue > 1.0 )
			{
				_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f%%", ((flValue*100)-100.0) );
			}
			else if ( flValue < 1.0 )
			{
				_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f%%", ((1.0-flValue)*100) );
			}
		}
		else if ( bIsPercentage )
		{
			_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.0f%%", (flValue*100) );
		}
		else
		{
			_snwprintf( wzValue, ARRAYSIZE( wzValue ), L"%.2f", flValue );
		}

		swprintf_s( unicodeOutput, unicodeBufferSize, L"%s", wzValue );
	}
}

#define VALUE_DESCRIPTION_BUFFER_SIZE 128
#define VALUE_NAME_BUFFER_SIZE 32
#define FORMAT_STRING_BUFFER_SIZE 512

void CASW_Skill_Details::ConstructSkillDescription( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const char *formatStringToken, int iSkillPoints, 
													vgui::Panel *pParent, CUtlVectorAutoPurge< CAbilityDetailLabel* > *pDetailLines )
{
	wchar_t formatString[ FORMAT_STRING_BUFFER_SIZE ];
	Q_wcsncpy( formatString, g_pVGuiLocalize->FindSafe( formatStringToken ), sizeof( formatString ) );
	
	ConstructSkillDescription( unicodeOutput, unicodeBufferSizeInBytes, formatString, iSkillPoints, pParent, pDetailLines );
}

// processes a skill description string, replacing {ValueName} with actual skill values
void CASW_Skill_Details::ConstructSkillDescription( wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const wchar_t *formatString, int iSkillPoints, 
												    vgui::Panel *pParent, CUtlVectorAutoPurge< CAbilityDetailLabel* > *pDetailLines )
{
	if ( pDetailLines )
	{
		// Clear out old detail bars
		pDetailLines->PurgeAndDeleteElements();
	}

	int unicodeBufferSize = unicodeBufferSizeInBytes / sizeof(wchar_t);
	const wchar_t *searchPos = formatString;
	wchar_t *outputPos = unicodeOutput;

	wchar_t wszPrevDescription[ VALUE_DESCRIPTION_BUFFER_SIZE ];
	wchar_t *pwchPrevDescriptionPos = wszPrevDescription;

	bool bIsPercentage = false;
	bool bIsInvertedPercentage = false;

	while ( searchPos[0] != '\0' && unicodeBufferSize > 0 )
	{
		if ( searchPos[0] == '{' )		// start of a skill value name
		{
			searchPos++;

			*pwchPrevDescriptionPos = L'\0';

			wchar_t wszValueName[ VALUE_NAME_BUFFER_SIZE ];		// temp buffer to store the value name we're copying out
			wchar_t wszValue[ VALUE_NAME_BUFFER_SIZE ];			// temp buffer to store the value we're copying out

			for ( int i = 0; i < VALUE_NAME_BUFFER_SIZE; i++ )	// search ahead until we find the end of the name
			{
				if ( searchPos[ 0 ] == '\0' )
				{
					Msg( "Didn't find closing '}'\n" );
				}

				if ( searchPos[ 0 ] == '}' )		// found the end of the skill value name
				{
					wszValueName[ i ] = '\0';
					searchPos++;
					break;
				}
				wszValueName[ i ] = searchPos[ 0 ];						// copy this character
				searchPos++;
			}

			int valueNameLength = wcslen( wszValueName );
			if ( wszValueName[ valueNameLength-1 ] == '%' )
			{
				bIsPercentage = true;
				wszValueName[ valueNameLength-1 ] = '\0';
			}
			
			valueNameLength = wcslen( wszValueName );
			if ( wszValueName[ valueNameLength-1 ] == '^' )
			{
				bIsInvertedPercentage = true;
				wszValueName[ valueNameLength-1 ] = '\0';
			}

			// convert the value name to regular char
			char szValueName[ VALUE_NAME_BUFFER_SIZE ];
			g_pVGuiLocalize->ConvertUnicodeToANSI( wszValueName, szValueName, VALUE_NAME_BUFFER_SIZE );

			// look up the value
			float flValue = GetValue( szValueName, iSkillPoints );
			ConstructValueString( wszValue, VALUE_NAME_BUFFER_SIZE * sizeof( *wszValue ), flValue, bIsPercentage, bIsInvertedPercentage );
			swprintf_s( outputPos, unicodeBufferSize, L"%s", wszValue );

			float flNextValue = GetValue( szValueName, MIN( m_iMaxPoints, iSkillPoints + 1 ) );

			if ( pParent && pDetailLines )
			{
				float flMinValue = GetValue( szValueName, 1 );
				float flMaxValue = GetValue( szValueName, m_iMaxPoints );

				int nNewDetailLine = pDetailLines->AddToTail( new CAbilityDetailLabel( pParent, "StatDetailLabel" ) );
				CAbilityDetailLabel *pDetailLabel = (*pDetailLines)[ nNewDetailLine ];
				pDetailLabel->SetDetials( wszPrevDescription, flMinValue, flMaxValue, flValue, flNextValue );

				ConstructValueString( wszValue, VALUE_NAME_BUFFER_SIZE * sizeof( *wszValue ), flMinValue, bIsPercentage, bIsInvertedPercentage );
				pDetailLabel->SetMinText( wszValue );

				ConstructValueString( wszValue, VALUE_NAME_BUFFER_SIZE * sizeof( *wszValue ), flMaxValue, bIsPercentage, bIsInvertedPercentage );
				pDetailLabel->SetMaxText( wszValue );

				ConstructValueString( wszValue, VALUE_NAME_BUFFER_SIZE * sizeof( *wszValue ), flValue, bIsPercentage, bIsInvertedPercentage );
				pDetailLabel->SetCurrentText( wszValue );

				ConstructValueString( wszValue, VALUE_NAME_BUFFER_SIZE * sizeof( *wszValue ), flNextValue, bIsPercentage, bIsInvertedPercentage );
				pDetailLabel->SetNextText( wszValue );
			}

			pwchPrevDescriptionPos = wszPrevDescription;

			int valueLength = wcslen( outputPos );
			outputPos += valueLength;
			unicodeBufferSize -= valueLength;
			continue;
		}

		// just copy over regular character
		*outputPos = *searchPos;

		if ( *searchPos != L'\n' )
		{
			*pwchPrevDescriptionPos = *searchPos;
			pwchPrevDescriptionPos++;
		}

		searchPos++;
		outputPos++;
		unicodeBufferSize--;
	}

	*outputPos = '\0';
}
#endif

// =============================================================================================================

CASW_Marine_Skills::CASW_Marine_Skills()
{
	InitSkillSymbols();
	LoadMarineSkills();
}

CASW_Marine_Skills::~CASW_Marine_Skills()
{
	for ( int i = 0; i < m_SkillKeys.Count(); i++ )
	{
		m_SkillKeys[i]->deleteThis();
	}
	m_SkillKeys.Purge();
}

void CASW_Marine_Skills::Reset()
{
	for ( int m = 0; m < NUM_MARINE_CLASSES; m++ )
	{
		m_iNumSkills[ m ] = 0;
		for ( int t = 0; t < ASW_SKILL_TREES_PER_CLASS; t++ )
		{
			m_iNumSkillsPerTree[ m ][ t ] = 0;
			m_szTreeName[ m ][ t ] = NULL;
		}
		for ( int k = 0; k < ASW_MAX_MARINE_SKILLS; k++ )
		{
			m_pSkillDetails[ m ][ k ] = NULL;
		}
	}
}

void CASW_Marine_Skills::InitSkillSymbols()
{
	CASW_Skill_Details::PowerCost = g_SkillValueNameTable.AddString( "PowerCost" );
	CASW_Skill_Details::Duration = g_SkillValueNameTable.AddString( "Duration" );
	CASW_Skill_Details::Radius = g_SkillValueNameTable.AddString( "Radius" );
	CASW_Skill_Details::Cooldown = g_SkillValueNameTable.AddString( "Cooldown" );
	CASW_Skill_Details::Delay = g_SkillValueNameTable.AddString( "Delay" );
	CASW_Skill_Details::Interval = g_SkillValueNameTable.AddString( "Interval" );
	CASW_Skill_Details::Amount = g_SkillValueNameTable.AddString( "Amount" );
	CASW_Skill_Details::Damage = g_SkillValueNameTable.AddString( "Damage" );
	CASW_Skill_Details::Health = g_SkillValueNameTable.AddString( "Health" );
	CASW_Skill_Details::Length = g_SkillValueNameTable.AddString( "Length" );
	CASW_Skill_Details::Ammo = g_SkillValueNameTable.AddString( "Ammo" );
}

void CASW_Marine_Skills::LoadMarineSkills()
{
	Reset();
	LoadSkillsForClass( MARINE_CLASS_NCO, "resource/swarm/skills_officer.txt" );
	LoadSkillsForClass( MARINE_CLASS_SPECIAL_WEAPONS, "resource/swarm/skills_special_weapons.txt" );
	LoadSkillsForClass( MARINE_CLASS_MEDIC, "resource/swarm/skills_medic.txt" );
	LoadSkillsForClass( MARINE_CLASS_TECH, "resource/swarm/skills_tech.txt" );
	LinkPreReqs();
}

void CASW_Marine_Skills::LinkPreReqs()
{
	for ( int m = 0; m < NUM_MARINE_CLASSES; m++ )
	{
		for ( int k = 0; k < ASW_MAX_MARINE_SKILLS; k++ )
		{
			CASW_Skill_Details *pDetails = m_pSkillDetails[ m ][ k ];
			if ( !pDetails )
				continue;

			for ( int r = 0; r < pDetails->m_PreReqSkills.Count(); r++ )
			{
				pDetails->m_PreReqSkills[r].m_pSkill = GetSkillDetails( (ASW_Marine_Class) m, pDetails->m_PreReqSkills[r].m_szSkillName );
			}
		}
	}
}

void CASW_Marine_Skills::LoadSkillsForClass( int iMarineClass, const char *szSkillFile )
{
	KeyValues *pKeys = new KeyValues( "Skills" );
	if ( !pKeys->LoadFromFile( g_pFullFileSystem, szSkillFile, "GAME" ) )
	{
		pKeys->deleteThis();
		return;
	}

	int iTree = 0;
	for ( KeyValues *pTree = pKeys->GetFirstSubKey(); pTree; pTree = pTree->GetNextKey() )
	{
		if ( !Q_stricmp( pTree->GetName(), "TREE" ) )
		{
			m_szTreeName[ iMarineClass ][ iTree ] = ASW_AllocString( pTree->GetString( "DisplayName" ) );
			for ( KeyValues *pSkill = pTree->GetFirstSubKey(); pSkill; pSkill = pSkill->GetNextKey() )
			{
				if ( !Q_stricmp( pSkill->GetName(), "SKILL" ) && !pSkill->GetBool( "Disabled", false ) )
				{
					CASW_Skill_Details *pDetails = new CASW_Skill_Details();
					pDetails->InitFromKeyValues( pSkill );
					
					int iSkillIndex = iTree * ASW_MAX_SKILLS_PER_TREE + m_iNumSkillsPerTree[ iMarineClass ][ iTree ];
					m_pSkillDetails[ iMarineClass ][ iSkillIndex ] = pDetails;
					m_iNumSkillsPerTree[ iMarineClass ][ iTree ]++;
					m_iNumSkills[ iMarineClass ]++;
					pDetails->m_iSkillIndex = iSkillIndex;
					pDetails->m_MarineClass = (ASW_Marine_Class) iMarineClass;
				}
			}
			iTree++;
		}
	}

	m_SkillKeys.AddToTail( pKeys );
}

int CASW_Marine_Skills::FindSkillIndex( ASW_Marine_Class marineClass, const char *szSkillName )
{
	if ( !szSkillName )
		return INVALID_SKILL_INDEX;

	if ( marineClass <= MARINE_CLASS_UNDEFINED || marineClass >= NUM_MARINE_CLASSES )
		return INVALID_SKILL_INDEX;

	for ( int i = 0; i < ASW_MAX_MARINE_SKILLS; i++ )
	{
		CASW_Skill_Details *pDetails = m_pSkillDetails[ marineClass ][ i ];
		if ( !pDetails )
			continue;

		if ( !Q_stricmp( pDetails->m_szName, szSkillName ) )
		{
			return i;
		}
	}
	return INVALID_SKILL_INDEX;
}

CASW_Skill_Details* CASW_Marine_Skills::GetSkillDetails( ASW_Marine_Class marineClass, const char *szSkillName )
{
	int iSkillIndex = FindSkillIndex( marineClass, szSkillName );
	if ( iSkillIndex < 0 || iSkillIndex >= ASW_MAX_MARINE_SKILLS )
		return NULL;

	if ( marineClass <= MARINE_CLASS_UNDEFINED || marineClass >= NUM_MARINE_CLASSES )
		return NULL;

	return m_pSkillDetails[ marineClass ][ iSkillIndex ];
}

CASW_Skill_Details* CASW_Marine_Skills::GetSkillDetails( ASW_Marine_Class marineClass, int iSkillIndex )
{
	if ( iSkillIndex < 0 || iSkillIndex >= ASW_MAX_MARINE_SKILLS )
		return NULL;

	if ( marineClass <= MARINE_CLASS_UNDEFINED || marineClass >= NUM_MARINE_CLASSES )
		return NULL;

	return m_pSkillDetails[ marineClass ][ iSkillIndex ];
}

const char * CASW_Marine_Skills::GetTreeName( ASW_Marine_Class marineClass, int iTree )
{
	if ( marineClass <= MARINE_CLASS_UNDEFINED || marineClass >= NUM_MARINE_CLASSES || iTree < 0 || iTree >= ASW_SKILL_TREES_PER_CLASS )
		return "Invalid";

	return m_szTreeName[ marineClass ][ iTree ];
}

#ifdef GAME_DLL
void CASW_Marine_Skills::GiveAbilities( CASW_Marine *pMarine )
{
	CASW_Marine_Profile *pProfile = pMarine->GetMarineProfile();
	if ( !pProfile )
		return;

	int iSlot = GetStartAbilitySlot();
	ASW_Marine_Class marineClass = pProfile->GetMarineClass();
	bool bSetDefault = false;
	//bool bSelected = false;

	// go through each selected skill for this marine
	for ( int i = 0; i < pProfile->GetNumSkillSlots(); i++ )
	{
		int iSkillID = pProfile->GetSelectedSkill( i );
		if ( iSkillID == INVALID_SKILL_INDEX )
			continue;

		CASW_Skill_Details *pDetails = m_pSkillDetails[ marineClass ][ iSkillID ];
		if ( !pDetails || !pDetails->m_bActiveSkill )
			continue;

		if ( iSlot  + i > GetEndAbilitySlot() )
			continue;

		if ( pProfile->GetMarineSkill( iSkillID ) > 0 )
		{
			// give marine this ability
			randomitemcriteria_t pCriteria;
			pCriteria.iItemLevel = 1;
			pCriteria.pszItemName = pDetails->m_szAbilityItemName;
			pCriteria.iItemQuality = AE_RARITY1;
			CASW_Weapon_Ability *pAbility = dynamic_cast<CASW_Weapon_Ability*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
			if ( pAbility )
			{
				pAbility->SetIdentified( true );
				pAbility->SetSkill( marineClass, iSkillID );
				pMarine->Weapon_Equip_In_Index( pAbility, iSlot + i );
				pAbility->InitWeaponVisibility();

				if ( !bSetDefault )
				{
					pMarine->SelectSuitAbility( i );
					bSetDefault = true;
				}

				//if ( !bSelected )
				//{
					//pMarine->SetSuitAbility( pAbility );
					//bSelected = true;
				//}
			}
		}		
	}
}
#endif