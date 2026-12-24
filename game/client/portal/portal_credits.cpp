//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//


#include "cbase.h"
#include "hudelement.h"
#include "hud_numericdisplay.h"
#include <vgui_controls/panel.h>
#include "hud.h"
#include "hud_suitpower.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include <vgui_controls/animationcontroller.h>
#include <vgui/isurface.h>
#include <vgui/ilocalize.h>
#include "keyvalues.h"
#include "filesystem.h"
#include "vgui_hudvideo.h"
#include "vgui_controls/imagepanel.h"
#include "hud_subtitles.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define MAX_LINE 256 
#define CREDITS_FILE_PORTAL "scripts/credits.txt"

struct portalcreditname_t
{
	char szCreditName[MAX_LINE];
	char szFontName[MAX_LINE];
	wchar_t szLyricLine[MAX_LINE];
	float flYPos;
	float flXPos;
	bool bActive;
	float flTime;
	float flTimeAdd;
	float flTimeStart;
	float flTimeEnd;
	float flTimeInit;
	bool bReset;
	int iXOffset;
	int iSlot;
	vgui::HFont hCachedFont;
};

class CHudPortalCredits : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudPortalCredits, vgui::Panel );

public:
	CHudPortalCredits( const char *pElementName );
	virtual void Init( void );
	virtual void LevelShutdown( void );

	int GetStringPixelWidth ( wchar_t *pString, vgui::HFont hFont );
	int GetPixelWidth( char *pString, vgui::HFont hFont );

	void MsgFunc_CreditsPortalMsg( bf_read &msg );

	virtual bool ShouldDraw( void ) 
	{ 
		return IsActive(); 
	}

protected:
	virtual void Paint();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

private:
	void	Clear();

	void PrepareCredits( const char *pKeyName );
	void ReadNames( KeyValues *pKeyValue );
	void ReadLyrics( KeyValues *pKeyValue );
	void ReadParams( KeyValues *pKeyValue );
	void PreparePortalOutroCredits( void );
	void PlayVideo( const char *pFileName, const char *pExitCommand, float flFadeInTime, bool bLoop, bool bPreloadVideo );

	void DrawCreditsWithLyrics( void );

	CUtlVector<portalcreditname_t> m_CreditsList;
	CUtlVector<portalcreditname_t> m_LyricsList;

	float m_flScrollTime;
	float m_flSeparation;
	float m_flCursorBlinkTime;
	bool  m_bLastOneInPlace;
	bool  m_bStartBackgroundVideo;

	int   m_iCurrentLowY;
	int   m_iYOffset;
	int   m_iYOffsetNames;
	int   m_iYDrawOffset;
	int   m_iXOffset;
	int   m_iXOffsetNames;
	
	float m_flLastBlinkTime;
	float m_flScrollCreditsStart;
	float m_flSongStartTime;
	
	Panel *m_pSubtitlesOldParent;

	int m_iPixelMarginX;
	int m_iPixelMarginY;

	bool m_bStartSong;
	float m_flLyricsStartTime;
	int m_iCreditTopPadding;

	Color m_cColorLyrics;
	Color m_cColorCredits;

	HUDVideoPanel *m_pVideoPanel;
};	

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CHudPortalCredits::CHudPortalCredits( const char *pElementName ) : CHudElement( pElementName ), BaseClass( NULL, "HudCredits" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );
	SetScheme( "basemodui_scheme" );
	SetProportional( true );
	m_pSubtitlesOldParent = NULL;
	m_pVideoPanel = NULL;
}

void CHudPortalCredits::PrepareCredits( const char *pKeyName )
{
	Clear();

	KeyValues *pKV= new KeyValues( "CreditsFile" );

	if ( !pKV->LoadFromFile( filesystem, CREDITS_FILE_PORTAL, "MOD" ) )
	{
		pKV->deleteThis();

		Assert( !"env_portal_credits couldn't be initialized!" );
		return;
	}

	KeyValues *pKVSubkey = pKV->FindKey( pKeyName );

	ReadNames( pKVSubkey );

	pKVSubkey = pKV->FindKey( "CreditsParams" );

	ReadParams( pKVSubkey );

	pKVSubkey = pKV->FindKey( "OutroSongLyrics" );

	ReadLyrics( pKVSubkey );

	pKV->deleteThis();
}


DECLARE_HUDELEMENT( CHudPortalCredits );
DECLARE_HUD_MESSAGE( CHudPortalCredits, CreditsPortalMsg );


void CHudPortalCredits::LevelShutdown()
{
	Clear();
}

void CHudPortalCredits::Clear( void )
{
	SetActive( false );
	m_CreditsList.RemoveAll();
	m_LyricsList.RemoveAll();
	m_bLastOneInPlace = false;
	m_bStartBackgroundVideo = false;
	
	// If we messed with the subtitle's parent, put it back
	CHudSubtitles *pHudSubtitles = GET_FULLSCREEN_HUDELEMENT( CHudSubtitles );
	if ( pHudSubtitles && m_pSubtitlesOldParent )
	{
		pHudSubtitles->SetParent( m_pSubtitlesOldParent );
		m_pSubtitlesOldParent = NULL;
	}

	if ( m_pVideoPanel )
	{
		m_pVideoPanel->StopPlayback();
		m_pVideoPanel = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudPortalCredits::Init()
{
	HOOK_HUD_MESSAGE( CHudPortalCredits, CreditsPortalMsg );
	SetActive( false );
}

void CHudPortalCredits::ReadNames( KeyValues *pKeyValue )
{
	if ( pKeyValue == NULL )
	{
		Assert( !"CHudPortalCredits couldn't be initialized!" );
		return;
	}

	KeyValues *pKVNames = pKeyValue->GetFirstSubKey();
	
	char *cTmp;

	vgui::HScheme scheme = GetScheme();
	
	while ( pKVNames )
	{
		portalcreditname_t Credits;
		Q_strcpy( Credits.szCreditName, pKVNames->GetName());
		Q_strcpy( Credits.szFontName, pKeyValue->GetString( Credits.szCreditName, "Default" ) );
		Credits.hCachedFont = vgui::scheme()->GetIScheme(scheme)->GetFont( Credits.szFontName, true );

		Credits.flTimeInit = 0.00;

		cTmp=Q_strstr(Credits.szCreditName,"[");
		if (!(cTmp == NULL)) {
			Credits.flTimeInit = Q_atof(cTmp+1);
		} 

		cTmp=Q_strstr(Credits.szCreditName,"]");
		if (!(cTmp == NULL)) {
			Q_strcpy(Credits.szCreditName,cTmp+1);
		}

		m_CreditsList.AddToTail( Credits );
		pKVNames = pKVNames->GetNextKey();
	}
}

void CHudPortalCredits::ReadLyrics( KeyValues *pKeyValue )
{
	if ( pKeyValue == NULL )
	{
		Assert( !"CHudPortalCredits couldn't be initialized!" );
		return;
	}

	KeyValues *pKVNames = pKeyValue->GetFirstSubKey();

	char *cTmp;

	int iHeight = 0;
	int iXOffsetTemp = 0;
	bool bNextOnSameLine = false;
	bool bNoY = false;

	char tmpstr[255] = "";

	float flTotalTime = 0.00;
	
	// I have no idea why this is hard-coded here but I'm just perf optimizing;
	// whoever wrote this code presumably has it doing what they want for a reason.
	vgui::HScheme scheme = GetScheme();
	vgui::HFont hCreditsOutroText = vgui::scheme()->GetIScheme(scheme)->GetFont( "CreditsOutroText", true );

	while ( pKVNames )
	{
		bNoY = false;
		portalcreditname_t Credits;
		
		Q_strcpy( Credits.szCreditName, pKVNames->GetName());
		Q_strcpy( Credits.szFontName, pKeyValue->GetString( Credits.szCreditName, "Default" ) );
		Credits.hCachedFont = vgui::scheme()->GetIScheme(scheme)->GetFont( Credits.szFontName, true );

		Credits.flTimeInit = 0.00;

		cTmp=Q_strstr(Credits.szCreditName,"[");
		if (!(cTmp == NULL)) {
			Credits.flTimeInit = Q_atof(cTmp+1);
		} 

		cTmp=Q_strstr(Credits.szCreditName,"]");
		if (!(cTmp == NULL)) {
			Q_strcpy(Credits.szCreditName,cTmp+1);
		}

		cTmp=Q_strstr(Credits.szCreditName,">>>");
		if (!(cTmp == NULL)) {
			Q_strcpy(Credits.szCreditName,cTmp+3);
		}

		if (Q_strcmp("&",Credits.szCreditName)==0) //clear screen code
		{
			iHeight = 0;
			Credits.bReset = true;
			Q_strcpy(Credits.szCreditName," ");
		}
		else Credits.bReset = false;

		Credits.flYPos = iHeight;
		Credits.bActive = false;

		if (bNextOnSameLine)
		{
			Credits.iXOffset=iXOffsetTemp;
			//GetPixelWidth( tmpstr, hCreditsOutroText )
			bNextOnSameLine = false;
		}
		else 
		{
			iXOffsetTemp=0;
			Credits.iXOffset = 0;
			Q_strcpy(tmpstr,"");
		}

		if (Credits.szCreditName[0] == '*')
		{
			bNextOnSameLine = true;
			Q_strcpy(Credits.szCreditName,&Credits.szCreditName[1]);
			//Q_snprintf(tmpstr, MAX_LINE, "%s%s",tmpstr,Credits.szCreditName);
			bNoY = true;
		}

		if ((!(Q_strcmp(" ",Credits.szCreditName)==0)) && !bNoY) 
		{
			iHeight += surface()->GetFontTall ( hCreditsOutroText ) + m_flSeparation;
			if (Q_strcmp("^",Credits.szCreditName)==0) 
			{
				Q_strcpy(Credits.szCreditName," ");
			}
		}
		
		if ( Credits.szCreditName[0] == '#' )
		{
			g_pVGuiLocalize->ConstructString( Credits.szLyricLine, sizeof(Credits.szLyricLine), g_pVGuiLocalize->Find(Credits.szCreditName), 0 );
			if (bNextOnSameLine)
			{
				iXOffsetTemp+=GetStringPixelWidth( Credits.szLyricLine, hCreditsOutroText );
			}
		}
		else
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( Credits.szCreditName, Credits.szLyricLine, sizeof( Credits.szLyricLine ) );
			if (bNextOnSameLine)
			{
				iXOffsetTemp+=GetStringPixelWidth( Credits.szLyricLine, hCreditsOutroText );
			}
		}

		Credits.flTimeStart = flTotalTime;
		flTotalTime+=Credits.flTimeInit;
		Credits.flTimeEnd = flTotalTime;


		m_LyricsList.AddToTail( Credits );
		pKVNames = pKVNames->GetNextKey();
	}
}

void CHudPortalCredits::ReadParams( KeyValues *pKeyValue )
{
	if ( pKeyValue == NULL )
	{
		Assert( !"CHudPortalCredits couldn't be initialized!" );
		return;
	}

	m_flScrollTime = pKeyValue->GetFloat( "scrolltime", 57 );
	m_flSeparation = pKeyValue->GetFloat( "separation", 5 );
	m_flCursorBlinkTime = pKeyValue->GetFloat( "cursorblinktime", 0.3 );
	m_flScrollCreditsStart = pKeyValue->GetFloat( "scrollcreditsstart", 6 );
	m_flSongStartTime = pKeyValue->GetFloat( "songstarttime", 6.85 );

	m_cColorLyrics = pKeyValue->GetColor( "color_lyrics" );
	m_cColorCredits = pKeyValue->GetColor( "color_credits" );
}

int CHudPortalCredits::GetStringPixelWidth( wchar_t *pString, vgui::HFont hFont )
{
	int iLength = 0;

	for ( wchar_t *wch = pString; *wch != 0; wch++ )
	{
		iLength += surface()->GetCharacterWidth( hFont, *wch );
	}

	return iLength;
}

int CHudPortalCredits::GetPixelWidth( char *pString, vgui::HFont hFont )
{
	int iLength = 0;
	int iStrLen = Q_strlen(pString);

	for ( int i=0; i<iStrLen; i++ )
	{
		iLength += surface()->GetCharacterWidth( hFont, pString[i] );
	}

	return iLength;
}


void CHudPortalCredits::PlayVideo( const char *pFileName, const char *pExitCommand, float flFadeInTime, bool bLoop, bool bPreloadVideo )
{
	// Terminate the old movie immediately so they dont overlap in memory
	if ( m_pVideoPanel )
		m_pVideoPanel->StopPlayback( true );

	int iWide, iTall;
	GetSize( iWide, iTall );

	m_pVideoPanel = HUDVideoPanel_Create( GetClientMode()->GetViewport(), iWide, iTall, pFileName, pExitCommand, flFadeInTime, bLoop, bPreloadVideo );
	if ( m_pVideoPanel == NULL )
		return;

	// Make sure the credits are on top of the video
	MoveToFront();
}

void CHudPortalCredits::DrawCreditsWithLyrics( void )
{
	static bool bCursor = false;
	static int iLastNameY = 0;

	// This bool means we're playing the final exit movie, no need to draw anymore
	if ( m_bLastOneInPlace )
		return;
	
	if (m_flLyricsStartTime == -1) m_flLyricsStartTime = gpGlobals->curtime;

	//get the screen stats
	int iWidth, iTall;
	GetHudSize(iWidth, iTall);

	if (gpGlobals->curtime - m_flLastBlinkTime > m_flCursorBlinkTime)
	{
		bCursor = !bCursor;
		m_flLastBlinkTime = gpGlobals->curtime;
	}

	float flCurTime = gpGlobals->curtime - m_flLyricsStartTime;

	//Draw Lyrics
	for ( int i = 0; i < m_LyricsList.Count(); i++ )
	{
		portalcreditname_t *pCredit = &m_LyricsList[i];

		if ( pCredit == NULL )
			 continue;


		if (pCredit->flTimeStart > flCurTime) 
			break;

		if (pCredit->bReset ) 
		{
			m_iCurrentLowY = i;
			pCredit->bReset = false; // only reset the screen once per reset tag
		}

		if (pCredit->flTimeStart <= flCurTime && pCredit->flTimeEnd > flCurTime)
		{
			m_iYOffset = i;
			m_iXOffset = (int) (((flCurTime-pCredit->flTimeStart) / pCredit->flTimeInit)*Q_wcslen(pCredit->szLyricLine))+1;
			if ( m_iXOffset<1 ) 
				m_iXOffset = 1;
			else if ( m_iXOffset>Q_wcslen(pCredit->szLyricLine) )
				m_iXOffset = Q_wcslen(pCredit->szLyricLine);
		}

		int iFontTall = surface()->GetFontTall ( pCredit->hCachedFont ) + m_flSeparation;

		if ( pCredit->flYPos < -iFontTall ||  pCredit->flYPos > iTall+m_iPixelMarginY || i<m_iCurrentLowY)
		{
			pCredit->bActive = false;
		}
		else
		{
			if (i <= m_iYOffset)
				pCredit->bActive = true;
		}

		if ( pCredit->bActive == false )
			 continue;
		
		wchar_t tmpstr[MAX_LINE];
		memset( tmpstr, 0, sizeof( tmpstr ) );
		if (m_iYOffset == i)
		{
			Assert ( m_iXOffset < MAX_LINE );
			Q_wcsncpy( tmpstr, pCredit->szLyricLine, m_iXOffset * sizeof( wchar_t ) );
			if (bCursor && m_iXOffset > 0 )
				tmpstr[m_iXOffset - 1] = '_';
			
		}
		else
		{
			Q_wcsncpy( tmpstr, pCredit->szLyricLine, (Q_wcslen( pCredit->szLyricLine ) + 1) * sizeof( wchar_t ));
		}

		//HACK: for 720p or greater, move the lyrics down 
		int iLyricYOffset = (iTall >= 720)?(45):(0);

		surface()->DrawSetTextFont( pCredit->hCachedFont );
		surface()->DrawSetTextColor( m_cColorLyrics[0], m_cColorLyrics[1], m_cColorLyrics[2], m_cColorLyrics[3] );
		surface()->DrawSetTextPos( m_iPixelMarginX+pCredit->iXOffset, iLyricYOffset+pCredit->flYPos+m_iPixelMarginY );
		surface()->DrawUnicodeString( tmpstr );
	}
	
	//Draw Credits
	int iCreditsListCount = m_CreditsList.Count();
	for ( int i = iCreditsListCount-1; i >=0; i-- )
	{
		portalcreditname_t *pCredit = &m_CreditsList[i];

		if (pCredit->flYPos < 0) break;

		int iFontTall = surface()->GetFontTall ( pCredit->hCachedFont );

		if (pCredit->flTimeStart <= flCurTime && pCredit->flTimeEnd > flCurTime)
		{
			if (iLastNameY!=i)
			{
				int iYDelta = iFontTall + (int) m_flSeparation;	
				for (int j = 0; j <i; j++)
				{
					m_CreditsList[j].flYPos -= (float) iYDelta;
				}
				m_CreditsList[i].flYPos = (iTall-m_iPixelMarginY) - iYDelta;
				iLastNameY=i;
			}
			m_iYOffsetNames = i;
			m_iXOffsetNames = (int) (((flCurTime-pCredit->flTimeStart) / pCredit->flTimeInit)*Q_strlen(pCredit->szCreditName))+1;
			if (m_iXOffsetNames<1) m_iXOffsetNames = 1;
			else if (m_iXOffsetNames>Q_strlen(pCredit->szCreditName) ) m_iXOffsetNames = Q_strlen(pCredit->szCreditName);
		}

		// Turn off and start the movie
		if ( i == m_CreditsList.Count()-1 && flCurTime > pCredit->flTimeEnd + 4.0f && m_bLastOneInPlace == false )
		{
			m_bLastOneInPlace = true;
			PlayVideo( "media/sp_ending_callback.bik", "disconnect", 0.f, false, false );
			SetActive( false );
		}


		// larger top margin for credits to accommodate the screen bkg
		if ( pCredit->flYPos < m_iCreditTopPadding ||  pCredit->flYPos > (iTall-m_iPixelMarginY))
		{
			pCredit->bActive = false;
		}
		else
		{
			if (i <= m_iYOffsetNames)
				pCredit->bActive = true;
		}

		if ( pCredit->bActive == false )
			 continue;
			
		
		wchar_t unicode[MAX_LINE];

		char tmpstr[MAX_LINE];
		if (m_iYOffsetNames == i)
		{
			Q_strncpy( tmpstr, pCredit->szCreditName, m_iXOffsetNames );

			// For right-alignment, pad out the rest of the string with spaces so
			// the cursor types left-to-right like we'd expect.
			int iLen = Q_strlen( pCredit->szCreditName );
			int iSpacesToAdd = iLen - m_iXOffsetNames;
			if ( iSpacesToAdd > 0 && iLen > 0 )
			{
				int idx = V_strlen( tmpstr );
				V_memset( &tmpstr[idx], 0x20, iSpacesToAdd*sizeof(char) );
				V_memset( &tmpstr[iLen-1], 0, sizeof( char ) );

				// To do the blinking cursor, replace the last character with cursor or space
				if ( idx > 0 )
				{
					tmpstr[idx-1] = bCursor ? '_' : ' ';
				}

				//HACK: So szCreditName is NOT a char array... ok, well it is but not of ascii characters
				// a few people have unicode characters in their names for the credits and the above stuff goes
				// byte for byte. There is definitely a better way to check for this, but this fixes the two instances
				// in our current credits from showing up as unicode garbage
				for ( int i = idx-2; i >= 0; --i )
				{
					char &val = tmpstr[i];	
					if ( val >= 32 && val <= 127 )
						break;

					val = ' '; 
				}
			}
		}
		else
		{
			Q_strncpy( tmpstr, pCredit->szCreditName, Q_strlen( pCredit->szCreditName )+1 );
		}


		if ( tmpstr[0] == '#' )
		{
			g_pVGuiLocalize->ConstructString( unicode, sizeof(unicode), g_pVGuiLocalize->Find(tmpstr), 0 );
		}
		else
		{			
			g_pVGuiLocalize->ConvertANSIToUnicode( tmpstr, unicode, sizeof( unicode ) );
		}


		int iTextWidth, iTextHeight;
		surface()->GetTextSize( pCredit->hCachedFont, unicode, iTextWidth, iTextHeight );
		surface()->DrawSetTextFont( pCredit->hCachedFont );
		surface()->DrawSetTextColor( m_cColorCredits[0], m_cColorCredits[1], m_cColorCredits[2], m_cColorCredits[3]  );
		surface()->DrawSetTextPos( iWidth - iTextWidth - m_iPixelMarginX, pCredit->flYPos );
		surface()->DrawUnicodeString( unicode );
	}

	if ( m_bStartBackgroundVideo )
	{
		PlayVideo( "media/sp_credits_bg.bik", NULL, 1.f, true, true );
		engine->ClientCmd( "hud_subtitles resource/cheaptitles/credits_song_captions.txt" );
		m_bStartBackgroundVideo = false;
	}
}

void CHudPortalCredits::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetVisible( ShouldDraw() );
}

void CHudPortalCredits::Paint()
{
	DrawCreditsWithLyrics();
}

void CHudPortalCredits::PreparePortalOutroCredits( void )
{
	m_iCurrentLowY = 0;
	m_bStartSong = true;
	m_flLyricsStartTime = -1;

	// fill the screen
	int iWidth, iTall;
	GetHudSize(iWidth, iTall);
	SetSize( iWidth, iTall );

	PrepareCredits( "OutroCreditsNames" );
	
	Assert( m_CreditsList.Count() != 0 );
	if ( m_CreditsList.Count() == 0 )
	{
		Warning( "Credits failed to parse OutroCreditNames in %s\n", CREDITS_FILE_PORTAL );
		return;
	}

	// 7.5% text margins
	m_iPixelMarginX = (int)( ((float)iWidth) * 0.075f );
	m_iPixelMarginY = (int)( ((float)iTall) * 0.075f );
	
	// Adjust for letterboxing... bkg movies are always 16 by 9 aspect ratio
	// and will always letterbox top and bottom. Calculate how much blank space we'll
	// have and compensate for it with the text margins.
	const AspectRatioInfo_t &aspectRatioInfo = materials->GetAspectRatioInfo();
	float flPhysicalFrameRatio = aspectRatioInfo.m_flFrameBuffertoPhysicalScalar * ( ( float ) iWidth / ( float ) iTall );
	float flVideoRatio = 16.0f / 9.0f;
	
	
	int iLetterBoxMarginY = 0; // need this in scope for credit top padding calculation
	if ( flVideoRatio > flPhysicalFrameRatio )
	{
		int iPlaybackHeight = ( (float)iWidth / aspectRatioInfo.m_flPhysicalToFrameBufferScalar ) / flVideoRatio;
		iLetterBoxMarginY = (iTall - iPlaybackHeight);

		m_iPixelMarginY += iLetterBoxMarginY/2;
	}
	else if ( flVideoRatio < flPhysicalFrameRatio )
	{
		int iPlaybackWidth = (float)iTall * aspectRatioInfo.m_flPhysicalToFrameBufferScalar * flVideoRatio;
		m_iPixelMarginX += ( iWidth - iPlaybackWidth ) / 2;
	}

	// For the credits, stop right before the extra effects on the background movie.
	// they take up about 1/5th the movie's height.. 
	m_iCreditTopPadding	= (int)((float)(iTall - iLetterBoxMarginY) / 5.f);
	m_iCreditTopPadding += iLetterBoxMarginY/2; // the above is 1/5 the movie height... add in whatever we're letterboxing from the top of the screen

	// Some spew to diagnose problems on certain TVs
	Msg( "Credits starting: PixelMarginX: %d PixelMarginY: %d Hud width: %d Hud height: %d Credit top padding %d\n", 
		m_iPixelMarginX, 
		m_iPixelMarginY, 
		iWidth,
		iTall,
		m_iCreditTopPadding );

	m_iYOffset = 0;
	m_iXOffset = 1;
	m_iYOffsetNames = 0;
	m_iXOffsetNames = 1;

	int iHeight = -1;
	int iTotalNameLen = 0;

	//Prepare Credit Names
	for ( int i = 0; i < m_CreditsList.Count(); i++ )
	{
		portalcreditname_t *pCredit = &m_CreditsList[i];

		if (iHeight == -1) iHeight = iTall - m_iPixelMarginY - (surface()->GetFontTall ( pCredit->hCachedFont ) + m_flSeparation);
		else iHeight += surface()->GetFontTall ( pCredit->hCachedFont ) + m_flSeparation;

		pCredit->flYPos = iHeight;
		pCredit->bActive = false;

		iTotalNameLen += Q_strlen(pCredit->szCreditName);
	}

	float flNameCharTime = m_flScrollTime / iTotalNameLen;

	float flStart = m_flScrollCreditsStart;
	for ( int i = 0; i < m_CreditsList.Count(); i++ )
	{
		m_CreditsList[i].flTimeStart=flStart;
		m_CreditsList[i].flTimeInit = Q_strlen(m_CreditsList[i].szCreditName)*flNameCharTime;
		flStart += m_CreditsList[i].flTimeInit;
		m_CreditsList[i].flTimeEnd=flStart;
	}
	
	SetActive( true );

	// HACK: We need the subtitles to draw on top of us. Save the old parent
	// and take over while the lyrics are playing.
	CHudSubtitles *pHudSubtitles = GET_FULLSCREEN_HUDELEMENT( CHudSubtitles );
	if ( pHudSubtitles )
	{
		m_pSubtitlesOldParent = pHudSubtitles->GetParent();
		Assert( m_pSubtitlesOldParent ); // this parent swapping assumes hudsubtitles has a parent... 
		pHudSubtitles->SetParent( this );
	}

	m_flLastBlinkTime = gpGlobals->curtime;
	m_bStartBackgroundVideo = true;
}

void CHudPortalCredits::MsgFunc_CreditsPortalMsg( bf_read &msg )
{
	PreparePortalOutroCredits();
}