//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "surveypanel.h"
#include "baseviewport.h"
#include <filesystem.h>
#include "iclientmode.h"
#include "clientmode_shared.h"
#include <time.h>
#include <vgui_controls/radiobutton.h>
#include "vgui_controls/panellistpanel.h"
#include "vgui_controls/textentry.h"
#include "c_portal_player.h"
#include "c_portal_gamestats.h"

#define SURVEY_INVALID_ID -1

static char* g_szUnansweredQuestion = "unanswered";

extern IViewPort *GetViewPortInterface();

static void GetLocalTime( struct tm *pTime )
{
	time_t currentTime = time( NULL );
	struct tm *pLocalTime = localtime( &currentTime );
	if ( pLocalTime )
		*pTime = *pLocalTime;
	else
		memset( pTime, 0, sizeof( *pTime ) );
}

ConVar cl_disable_survey_panel( "cl_disable_survey_panel", IsGameConsole() ? "1" : "0", FCVAR_ARCHIVE | FCVAR_REPLICATED );
ConVar cl_survey_panel_dont_submit_answers( "cl_survey_panel_dont_submit_answers", "0" );

class CTimeInMapHelper : public CAutoGameSystem
{
	virtual char const *Name() { return "TimeInMapHelper"; }

	virtual bool Init()
	{
		m_szCurMapName[0] = '\0';
		return true;
	}

	virtual void LevelInitPreEntity() 
	{ 
		// If mapname has changed, reset time in map and store the new name
		if ( V_strncmp( engine->GetLevelName(), m_szCurMapName, sizeof( m_szCurMapName ) ) != 0 )
		{
			m_flTimeMapStart = Plat_FloatTime(); 
			V_strncpy( m_szCurMapName, engine->GetLevelName(), sizeof( m_szCurMapName ) );
		}

	}
public:
	float TimeSpentInCurrentMap() { return Plat_FloatTime() - m_flTimeMapStart; }

protected:
	float m_flTimeMapStart;
	char m_szCurMapName[MAX_PATH];
};
static CTimeInMapHelper g_TimeInMapHelper;

void CSurveyQuestion::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetBgColor( Color( 50, 50, 50, 255 ) );
}

class CEssayQuestion : public CSurveyQuestion
{
	static const int ESSAY_QUESTION_MAX_CHARS = 1024 * 8;
	DECLARE_CLASS_SIMPLE( CEssayQuestion, CSurveyQuestion )
public:
	CEssayQuestion( vgui::Panel *parent, const char *pName ) : BaseClass ( parent, "essayquestion" ) 
	{
		m_pQuestionText = new vgui::Label( this, "EssayQuestionText", "Essay Question Text" );
		m_pAnswer = new vgui::TextEntry( this, "Answer" );
		m_pAnswer->SetWrap( true );
		m_pAnswer->SetMultiline( true );
		m_pAnswer->SetCatchEnterKey( true );
		m_pAnswer->SetMaximumCharCount( ESSAY_QUESTION_MAX_CHARS );
		m_questiontype = SVQ_ESSAY;
		LoadControlSettings( "resource/UI/essayquestion.res" );
	}

	~CEssayQuestion()
	{
		delete m_pQuestionText;
		delete m_pAnswer;
	}

	void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		m_pAnswer->SetFgColor( pScheme->GetColor( "DullWhite", Color( 255, 255, 255, 255 ) ) );
		m_pAnswer->SetBgColor( pScheme->GetColor( "Black", Color( 0, 0, 0, 255 ) ) );
		
		BaseClass::ApplySchemeSettings( pScheme );
	}

	bool SetData( KeyValues *pKeys );

	virtual void GetQuestionText( char* pBuffOut, int iBuffLen ); 
	virtual void GetAnswerText( char* pBuffOut, int iBuffLen ); 

protected:
	vgui::Label *m_pQuestionText;
	vgui::TextEntry *m_pAnswer;

};

bool CEssayQuestion::SetData( KeyValues *pKeys )
{
	KeyValues *pQuestionData = NULL;
	for ( pQuestionData = pKeys->GetFirstSubKey(); pQuestionData; pQuestionData = pQuestionData->GetNextKey() )
	{
		if ( stricmp( "text", pQuestionData->GetName() ) == 0 )
		{
			m_pQuestionText->SetText( pQuestionData->GetString() );
		}
	}

	return true;
}

void CEssayQuestion::GetQuestionText( char *pBuffOut, int iBuffLen )
{
	m_pQuestionText->GetText( pBuffOut, iBuffLen );
}
void CEssayQuestion::GetAnswerText( char *pBuffOut, int iBuffLen )
{
	m_pAnswer->GetText( pBuffOut, iBuffLen );
}

class CRadioChoicesQuestion : public CSurveyQuestion
{
	static const int MAX_RADIO_BUTTONS = 10;
	static const int RADIO_BUTTON_CHOICE_HEIGHT = 24;
	DECLARE_CLASS_SIMPLE( CRadioChoicesQuestion, CSurveyQuestion )
public:
	CRadioChoicesQuestion( vgui::Panel *parent, const char *pName ) : BaseClass ( parent, "essayquestion" ) 
	{
		m_pQuestionText = new vgui::Label( this, "RadioChoicesQuestionText", "Radio Choices Question Text" );
		SetSize( parent->GetWide(), 64 );
		LoadControlSettings( "resource/UI/radiochoicesquestion.res" );
		m_questiontype = SVQ_RADIOCHOICES;
		m_iNumRadioButtons = 0;
		memset( &m_pRadioButtons, 0, sizeof( m_pRadioButtons ) ); 
	}
	~CRadioChoicesQuestion()
	{
		delete m_pQuestionText;
		for ( int i = 0; i < MAX_RADIO_BUTTONS; ++i )
		{
			if ( m_pRadioButtons[i] )
			{
				delete m_pRadioButtons[i];
			}
		}
	}

	bool SetData( KeyValues *pKeys );

	virtual void GetQuestionText( char* pBuffOut, int iBuffLen ); 
	virtual void GetAnswerText( char* pBuffOut, int iBuffLen ); 
protected:
	vgui::Label *m_pQuestionText;
	vgui::RadioButton*m_pRadioButtons[MAX_RADIO_BUTTONS];
	int m_iNumRadioButtons;
};

bool CRadioChoicesQuestion::SetData( KeyValues *pKeys )
{
	KeyValues *pQuestionData = NULL;
	for ( pQuestionData = pKeys->GetFirstSubKey(); pQuestionData; pQuestionData = pQuestionData->GetNextKey() )
	{
		if ( stricmp( "text", pQuestionData->GetName() ) == 0 )
		{
			m_pQuestionText->SetText( pQuestionData->GetString() );
		}
		else if ( stricmp( "choice", pQuestionData->GetName() ) == 0 )
		{
			if ( m_iNumRadioButtons < MAX_RADIO_BUTTONS )
			{
				int iDummy, iLeftPadding = 16;
				m_pQuestionText->GetPos( iLeftPadding, iDummy );
				m_pRadioButtons[ m_iNumRadioButtons ] = new vgui::RadioButton( this, "radiobutton", pQuestionData->GetString() );
				m_pRadioButtons[ m_iNumRadioButtons ]->SetPos( iLeftPadding, RADIO_BUTTON_CHOICE_HEIGHT + m_iNumRadioButtons*RADIO_BUTTON_CHOICE_HEIGHT );
				m_pRadioButtons[ m_iNumRadioButtons ]->SetSize( GetParent()->GetWide(), RADIO_BUTTON_CHOICE_HEIGHT );
				m_iNumRadioButtons++;
			}
		}
	}
	
	SetTall( (m_iNumRadioButtons+2)*RADIO_BUTTON_CHOICE_HEIGHT );

	InvalidateLayout( true, true );

	return true;
}
void CRadioChoicesQuestion::GetQuestionText( char *pBuffOut, int iBuffLen )
{
	m_pQuestionText->GetText( pBuffOut, iBuffLen );
}

void CRadioChoicesQuestion::GetAnswerText( char *pBuffOut, int iBuffLen )
{
	bool bFound = false;
	for ( int i = 0; i < m_iNumRadioButtons; ++i )
	{
		if ( m_pRadioButtons[i] && m_pRadioButtons[i]->IsSelected() )
		{
			m_pRadioButtons[i]->GetText( pBuffOut, iBuffLen );
			bFound = true;
			break;
		}
	}
	
	if ( !bFound )
	{
		V_strncpy( pBuffOut, g_szUnansweredQuestion, iBuffLen );
	}
}
class COneToTenQuestion : public CSurveyQuestion
{
	static const int MAX_RADIO_BUTTONS = 10;
	static const int RADIO_BUTTON_TALL = 32;
	DECLARE_CLASS_SIMPLE( COneToTenQuestion, CSurveyQuestion );
public:
	COneToTenQuestion( vgui::Panel *parent, const char *pName ) : BaseClass ( parent, "onetotenquestion" ) 
	{
		m_pQuestionText = new vgui::Label( this, "OneToTenQuestionText", "Question Text" );
		m_pLabelAtOne = new vgui::Label( this, "LabelAtOne", "least label" );
		m_pLabelAtTen = new vgui::Label( this, "LabelAtTen", "most label" );
		m_questiontype = SVQ_ONE_TO_TEN;
		LoadControlSettings( "resource/UI/onetotenquestion.res" );

		int iRadioButtonSpacing = parent->GetWide() / MAX_RADIO_BUTTONS;
		int curX = 0;
		for ( int i = 0; i < MAX_RADIO_BUTTONS; ++i, curX+=iRadioButtonSpacing )
		{
			char pszNumber[3];
			Q_snprintf( pszNumber, sizeof( pszNumber ), "%d", i+1 );
			m_pRadioButtons[i] = new vgui::RadioButton( this, "radiobutton", pszNumber );
			//m_pRadioButtons[i]->SetSize( 16, RADIO_BUTTON_TALL );
			m_pRadioButtons[i]->SetPos( curX, GetTall() - 16 - RADIO_BUTTON_TALL );
		}
	}

	~COneToTenQuestion()
	{
		delete m_pQuestionText;
		delete m_pLabelAtOne;
		delete m_pLabelAtTen;
		for ( int i = 0; i < MAX_RADIO_BUTTONS; ++i )
		{
			delete m_pRadioButtons[i];
		}
	}

	bool SetData( KeyValues *pKeys );

	virtual void GetQuestionText( char* pBuffOut, int iBuffLen ); 
	virtual void GetAnswerText( char* pBuffOut, int iBuffLen ); 

protected:
	vgui::RadioButton *m_pRadioButtons[ MAX_RADIO_BUTTONS ];
	vgui::Label *m_pQuestionText;
	vgui::Label *m_pLabelAtOne;
	vgui::Label *m_pLabelAtTen;
};

bool COneToTenQuestion::SetData( KeyValues *pKeys )
{
	KeyValues *pQuestionData = NULL;
	for ( pQuestionData = pKeys->GetFirstSubKey(); pQuestionData; pQuestionData = pQuestionData->GetNextKey() )
	{
		if ( stricmp( "text", pQuestionData->GetName() ) == 0 )
		{
			m_pQuestionText->SetText( pQuestionData->GetString() );
		}
		else if ( stricmp( "labelatone", pQuestionData->GetName() ) == 0 )
		{
			m_pLabelAtOne->SetText( pQuestionData->GetString() );
		}
		else if ( stricmp( "labelatten", pQuestionData->GetName() ) == 0 )
		{
			m_pLabelAtTen->SetText( pQuestionData->GetString() );
		}
	}

	return true;
}

void COneToTenQuestion::GetQuestionText( char *pBuffOut, int iBuffLen )
{
	m_pQuestionText->GetText( pBuffOut, iBuffLen );
}

void COneToTenQuestion::GetAnswerText( char *pBuffOut, int iBuffLen )
{
	bool bFound = false;
	for ( int i = 0; i < MAX_RADIO_BUTTONS; ++i )
	{
		if ( m_pRadioButtons[i] && m_pRadioButtons[i]->IsSelected() )
		{
			m_pRadioButtons[i]->GetText( pBuffOut, iBuffLen );
			bFound = true;
			break;
		}
	}
	
	if ( !bFound )
	{
		V_strncpy( pBuffOut, g_szUnansweredQuestion, iBuffLen );
	}
}

CSurveyPanel::CSurveyPanel( IViewPort *pViewport ) : BaseClass( NULL, PANEL_SURVEY ),
id( SURVEY_INVALID_ID ),
version( SURVEY_INVALID_ID )
{
	m_pViewPort = pViewport;

	m_pSubmitButton = new vgui::Button( this, "submit", "" );
	m_pQuestionsList = new vgui::PanelListPanel( this, "questionlist" );
	// We pass a NULL label to the panellistpanel, so make it's column 0 width
	m_pQuestionsList->SetFirstColumnWidth( 0 );
	// this is silly, but putting focus on the question list prevents accidental
	// submissions by hitting the space bar.
	m_pQuestionsList->RequestFocus();

	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetProportional( true );
	LoadControlSettings("resource/UI/surveypanel.res");
}

CSurveyPanel::~CSurveyPanel()
{
	m_pQuestionsList->DeleteAllItems();
	delete m_pSubmitButton;
}


void CSurveyPanel::SetData( KeyValues *data )
{
	// Use this to name the output file
	V_strncpy( m_szSurveyName, data->GetName(), MAX_PATH );

	id = data->GetInt( "id", SURVEY_INVALID_ID );
	version = data->GetInt( "version", SURVEY_INVALID_ID );

	// create sub panels from each entry in the kv data
	KeyValues *pQuestionEntry = NULL;
	for ( pQuestionEntry = data->GetFirstTrueSubKey(); pQuestionEntry; pQuestionEntry = pQuestionEntry->GetNextTrueSubKey() )
	{
		if ( stricmp( "onetoten", pQuestionEntry->GetName() ) == 0 )
		{
			COneToTenQuestion *pOneToTen = new COneToTenQuestion( m_pQuestionsList, "onetotenquestion");
			pOneToTen->SetData( pQuestionEntry );
			m_pQuestionsList->AddItem( NULL, pOneToTen );	
		}
		else if ( stricmp( "essay", pQuestionEntry->GetName() ) == 0 )
		{
			CEssayQuestion *pEssayQuestion = new CEssayQuestion( m_pQuestionsList, "essayquestion");
			pEssayQuestion->SetData( pQuestionEntry );
			m_pQuestionsList->AddItem( NULL, pEssayQuestion );	
		}
		else if ( stricmp( "radiochoices", pQuestionEntry->GetName() ) == 0 )
		{
			CRadioChoicesQuestion *pRadioChoices = new CRadioChoicesQuestion( m_pQuestionsList, "radiochoices");
			pRadioChoices->SetData( pQuestionEntry );
			m_pQuestionsList->AddItem( NULL, pRadioChoices );	
		}
	}


	InvalidateLayout(true, true);
}

void CSurveyPanel::Reset( void )
{
	m_pQuestionsList->DeleteAllItems();
}

void CSurveyPanel::Update( void )
{
}

bool CSurveyPanel::NeedsUpdate( void )
{
	return false;
}

void CSurveyPanel::ShowPanel( bool bShow )
{
	if ( BaseClass::IsVisible() == bShow )
		return;

	if ( bShow )
	{
		Update();
		SetVisible( true );
		MoveToFront();
		SetMouseInputEnabled( true );
		SetKeyBoardInputEnabled( true );
	}
	else
	{
		BaseClass::SetVisible( false );
		Reset();
		SendSurveyDoneCmd();
	}

	m_pSubmitButton->SetVisible( bShow );
	m_pQuestionsList->SetVisible( bShow );
}

// This is a hack to allow us to fire outputs on survey completion
void CSurveyPanel::SendSurveyDoneCmd()
{
	CUtlString strCmd;
	int nEntityIndex = ( m_hPointSurveyEntity ) ? m_hPointSurveyEntity->entindex() : -1;
	strCmd.Format( "survey_done %i", nEntityIndex );
	engine->ClientCmd( strCmd );
}

// Each survey is has it's results stored in a csv file table
bool CSurveyPanel::WriteSurveyDataToFile( const char *file )
{
	if ( file == NULL )
		return false ;

	// append this survey result as a row in the existing table
	FileHandle_t handle = g_pFullFileSystem->Open( file, "a" );
	if ( g_pFullFileSystem->IsOk( handle ) == false )
	{
		Warning( "Failed to write to survey file '%s'\n", file );
		return false;
	}

	struct tm t;
	GetLocalTime( &t );
	char pszMap[64];
	Q_FileBase( engine->GetLevelName(), pszMap, sizeof( pszMap ) );

	if ( id == SURVEY_INVALID_ID || version == SURVEY_INVALID_ID )
	{
		Warning( "No survey id or version information specified for survey '%s'. Not submitting data.\n", m_szSurveyName );
		Assert( 0 );
		return false;
	}

	// Start with survey id and version 
	g_pFullFileSystem->FPrintf( handle, "%i,%i,", id, version );

	C_Portal_Player *pPlayer = C_Portal_Player::GetLocalPortalPlayer();

	// playername, mapname, date, time of submission, time played that bsp 
	g_pFullFileSystem->FPrintf( handle, "\"%s\",\"%s\",%i-%02i-%02i,%02i:%02i:%02i,%f", pPlayer->GetPlayerName(), pszMap, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, g_TimeInMapHelper.TimeSpentInCurrentMap() );

	// record survey results
	for ( int i = m_pQuestionsList->FirstItem(); i != m_pQuestionsList->InvalidItemID(); i = m_pQuestionsList->NextItem( i ) )
	{
		CSurveyQuestion *pQuestion = (CSurveyQuestion*)m_pQuestionsList->GetItemPanel( i );

		char szAnswerBuff[MAX_PATH];
		pQuestion->GetAnswerText( szAnswerBuff, MAX_PATH );

		char szOutputBuff[8192];
		Q_snprintf( szOutputBuff, sizeof( szOutputBuff), ",\"%s\"", szAnswerBuff );
		Msg( szOutputBuff );
		g_pFullFileSystem->FPrintf( handle, szOutputBuff );
	}

	g_pFullFileSystem->FPrintf( handle, "\n" );
	g_pFullFileSystem->Close( handle );
	return true;
}

void CSurveyPanel::OnCommand( const char *command )
{
	if (!stricmp(command, "submit") )
	{
		if (  cl_survey_panel_dont_submit_answers.GetBool() == false )
		{
			if ( m_pQuestionsList->GetItemCount() >= 3  )
			{
				char szDifficulty[MAX_PATH] = {0};
				char szEnjoyment[MAX_PATH] = {0};
				char szEssay[MAX_PATH] = {0};
				((CSurveyQuestion*)m_pQuestionsList->GetItemPanel( 0 ))->GetAnswerText( szDifficulty, MAX_PATH );
				((CSurveyQuestion*)m_pQuestionsList->GetItemPanel( 1 ))->GetAnswerText( szEnjoyment, MAX_PATH );
				((CSurveyQuestion*)m_pQuestionsList->GetItemPanel( 2 ))->GetAnswerText( szEssay, MAX_PATH );
			}

			// We want to write to a network path and multiple people could be locking the file
			// so we're mangling the name for each survey submission (table row) so we can combine it into a table later.
			// This is pretty sloppy, but should all go away when the new gamestats server is up.
			char pszFileName[ 256 ];
			char pszMap[ 64 ];
			struct tm t;
			GetLocalTime( &t );
			Q_FileBase( engine->GetLevelName(), pszMap, sizeof( pszMap ) );
			Q_snprintf( pszFileName, sizeof( pszFileName ), "%s_%s_%s_%i_%02i_%02i_%02i_%02i_%02i.csv", m_szSurveyName, pszMap, C_BasePlayer::GetLocalPlayer()->GetPlayerName(), t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec );

			char pszFilePath[ 512 ];
			Q_snprintf( pszFilePath, sizeof( pszFilePath ), "\\\\fileserver\\user\\portal2\\surveys\\%s\\", m_szSurveyName );
			g_pFullFileSystem->CreateDirHierarchy( pszFilePath, NULL );
			Q_strncat( pszFilePath, pszFileName, sizeof( pszFilePath ) );

			// Write to fileserver 
			// We're writing lots of one-line csv files because multiple people
			// could be trying to write to the survey's table at once... we'll slam them all
			// together manually to get a real table.
			WriteSurveyDataToFile( pszFilePath );

			Q_snprintf( pszFileName, sizeof( pszFileName ), "%s.csv", m_szSurveyName );
			Q_snprintf( pszFilePath, sizeof( pszFilePath ), "scripts\\surveys\\" );
			g_pFullFileSystem->CreateDirHierarchy( pszFilePath, NULL );
			Q_strncat( pszFilePath, pszFileName, sizeof( pszFilePath ) );

			// Write to local machine. We're appending here because it's safe to assume it's going to open 
			WriteSurveyDataToFile( pszFilePath );
		}

		GetViewPortInterface()->ShowPanel( PANEL_SURVEY, false );
	}
	else if ( !stricmp( command, "close") )
	{
		GetViewPortInterface()->ShowPanel( PANEL_SURVEY, false );
	}
}

#if 0
CON_COMMAND( cl_show_portal_puzzle_survey, "Shows the survey panel.\nUsage: cl_show_portal_puzzle_survey <filename>\nNote that filename must be located in the 'scripts\\surveys' folder and the .txt extention is added automatically\n" )
{
	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: cl_show_portal_puzzle_survey <filename>\nNote that filename must be located in the 'scripts\\surveys' folder and the .txt extention is added automatically\n" );
		return;
	}

	const char *pszSurveyName = args[ 1 ];

	ShowSurveyPanel( pszSurveyName );
}
#endif

bool ShowSurveyPanel( const char *pszSurveyName )
{
	if ( !GetViewPortInterface() )
		return false;

	if ( cl_disable_survey_panel.GetBool() )
		return false;

	// Add ourselves to the viewport (if we haven't been added already)
	CBaseViewport *pViewport = dynamic_cast<CBaseViewport *>( GetClientModeNormal()->GetViewport() );
	IViewPortPanel *pSurveyPanel = NULL;
	if ( pViewport )
	{
		pSurveyPanel = pViewport->FindPanelByName( PANEL_SURVEY );
		if ( !pSurveyPanel )
		{
			pSurveyPanel = pViewport->CreatePanelByName( PANEL_SURVEY );
			pViewport->AddNewPanel( pSurveyPanel, "PANEL_SURVEY" );
		}
	}

	if ( pSurveyPanel == NULL )
	{
		Assert( 0 );
		Warning( "cl_show_portal_puzzle_survey: Failed to create CSurveyPanel!\n" );
		return false;
	}

	// Parse the parameter kv file
	char pszFilePath[ MAX_PATH ];
	Q_snprintf( pszFilePath, sizeof( pszFilePath ), "scripts/surveys/%s.txt", pszSurveyName );

	KeyValues* pKV = new KeyValues( pszSurveyName );

	if ( !pKV->LoadFromFile( g_pFullFileSystem, pszFilePath, "GAME" ) )
	{
		Warning( "cl_show_portal_puzzle_survey: Error loading '%s.txt' from GAME\\scripts\\surveys directory\n", pszSurveyName );
		return false;
	}

	// Clear panel and send the filename to parse and populate
	// with question sub panels
	pSurveyPanel->Reset();
	pSurveyPanel->SetData( pKV );

	// clean up kvs
	pKV->deleteThis();

	// Display the panel
	GetViewPortInterface()->ShowPanel( PANEL_SURVEY, true );

	return true;
}
