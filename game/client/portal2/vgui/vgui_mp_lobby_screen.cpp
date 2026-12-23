//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include "c_vguiscreen.h"
#include "vgui_controls/label.h"
#include "vgui_bitmappanel.h"
#include "vgui/ilocalize.h"
#include <vgui/ivgui.h>
#include <vgui/isurface.h>
#include "c_mp_lobby_screen.h"
#include "ienginevgui.h"
#include "fmtstr.h"
#include "vgui_controls/imagepanel.h"
#include <vgui_controls/animationcontroller.h>
#include "c_portal_player.h"
#include "portal_mp_gamerules.h"
#include "filesystem.h"
#include <keyvalues.h>
#include "c_portal_mp_stats.h"
#include "c_team.h"
#include <ctype.h>

using namespace vgui;

#define MAX_LEVEL_ICON_PANELS 16

//-----------------------------------------------------------------------------
// Base class for all vgui screens on objects: 
//-----------------------------------------------------------------------------
class CObjectControlPanel : public CVGuiScreenPanel
{
	DECLARE_CLASS( CObjectControlPanel, CVGuiScreenPanel );

public:
	CObjectControlPanel( vgui::Panel *parent, const char *panelName );

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnCommand( const char *command );
	virtual void OnTick();

protected:
	// Method to add controls to particular panels
	vgui::Panel *GetActivePanel() { return m_pActivePanel; }

	// Override these to deal with various controls in various modes
	virtual void OnTickActive( C_BaseEntity *pObj, C_Portal_Player *pLocalPlayer );

	C_BaseEntity *GetOwningObject() const;

	// This should update the current panel and return that panel.
	virtual vgui::Panel* TickCurrentPanel();

	// Send a message to the owner.
	void SendToServerObject( const char *pMsg );

private:

	vgui::EditablePanel	*m_pActivePanel;

	vgui::Panel *m_pCurrentPanel;
};


// This is used for child panels. It forwards the messages to the parent panel.
class CCommandChainingPanel : public vgui::EditablePanel
{
	typedef vgui::EditablePanel BaseClass;

public:
	CCommandChainingPanel( vgui::Panel *parent, const char *panelName ) :
	  BaseClass( parent, panelName ) 
	  {
		  SetPaintBackgroundEnabled( false );
	  }

	  void OnCommand( const char *command )
	  {
		  BaseClass::OnCommand( command );
		  if (GetParent())
		  {
			  GetParent()->OnCommand(command);
		  }
	  }
};

//-----------------------------------------------------------------------------
// Standard VGUI panel for objects 
//-----------------------------------------------------------------------------
DECLARE_VGUI_SCREEN_FACTORY( CObjectControlPanel, "object_control_panel" );


//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CObjectControlPanel::CObjectControlPanel( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, panelName, NULL ) 
{
	SetKeyBoardInputEnabled( false );
	SetMouseInputEnabled( true );

	// Make some high-level panels to group stuff we want to activate/deactivate
	m_pActivePanel = new CCommandChainingPanel( this, "ActivePanel" );

	SetCursor( vgui::dc_arrow ); // don't draw a VGUI cursor for this panel, and for its children

	// Make sure these are behind everything
	m_pActivePanel->SetZPos( -1 );
}


//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CObjectControlPanel::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if (!BaseClass::Init(pKeyValues, pInitData))
		return false;

	SetCursor( vgui::dc_arrow ); // don't draw a VGUI cursor for this panel, and for its children

	// Make the bounds of the sub-panels match
	int x, y, w, h;
	GetBounds( x, y, w, h );
	m_pActivePanel->SetBounds( x, y, w, h );

	// Make em all invisible
	m_pActivePanel->SetVisible( false );
	m_pCurrentPanel = m_pActivePanel;

	return true;
}


//-----------------------------------------------------------------------------
// Returns the object it's attached to 
//-----------------------------------------------------------------------------
C_BaseEntity *CObjectControlPanel::GetOwningObject() const
{
	C_BaseEntity *pScreenEnt = GetEntity();
	if (!pScreenEnt)
		return NULL;

	C_BaseEntity *pObj = pScreenEnt->GetOwnerEntity();
	if (!pObj)
		return NULL;

	return pObj;
}


//-----------------------------------------------------------------------------
// Ticks the panel when its in its various states
//-----------------------------------------------------------------------------
void CObjectControlPanel::OnTickActive( C_BaseEntity *pObj, C_Portal_Player *pLocalPlayer )
{
	//ShowDismantleButton( !(pObj->GetFlags() & OF_CANNOT_BE_DISMANTLED) && pObj->GetOwner() == pLocalPlayer );
}

vgui::Panel* CObjectControlPanel::TickCurrentPanel()
{
	HACK_GETLOCALPLAYER_GUARD( "CObjectControlPanel::TickCurrentPanel" );
	C_Portal_Player *pLocalPlayer = C_Portal_Player::GetLocalPortalPlayer();
	C_BaseEntity *pObj = GetOwningObject();

	m_pCurrentPanel = GetActivePanel();
	m_pCurrentPanel->SetCursor( dc_arrow );
	OnTickActive(pObj, pLocalPlayer);

	return m_pCurrentPanel;
}

//-----------------------------------------------------------------------------
// Sends a command down the wire to the server
//-----------------------------------------------------------------------------
void CObjectControlPanel::SendToServerObject( const char *pMsg )
{
	C_BaseEntity *pObj = GetOwningObject();
	if ( pObj != NULL )
	{
		int nSlot = GET_ACTIVE_SPLITSCREEN_SLOT();
		ACTIVE_SPLITSCREEN_PLAYER_GUARD( nSlot );

		engine->ServerCmd( pMsg );
	}
}

//-----------------------------------------------------------------------------
// Frame-based update
//-----------------------------------------------------------------------------
void CObjectControlPanel::OnTick()
{
	BaseClass::OnTick();

	C_BaseEntity *pObj = GetOwningObject();
	if (!pObj)
		return;

	// Update the current subpanel
	m_pCurrentPanel->SetVisible( false );

	m_pCurrentPanel = TickCurrentPanel();

	m_pCurrentPanel->SetVisible( true );
}

//-----------------------------------------------------------------------------
// Button click handlers
//-----------------------------------------------------------------------------
void CObjectControlPanel::OnCommand( const char *command )
{
	BaseClass::OnCommand(command);
}

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen : public CObjectControlPanel
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen, CObjectControlPanel );

public:
	CVGUI_MP_LobbyScreen( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();

private:
	virtual void UpdateData();

	Label		*m_pStepsB;
	Label		*m_pStepsO;

	bool		bIsAlreadyVisible;

	int			m_nStepsB;
	int			m_nStepsO;

	bool		m_bAppliedSchemeSettings;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen, "mp_lobby_screen1" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen::CVGUI_MP_LobbyScreen( vgui::Panel *parent, const char *panelName )
	: BaseClass( parent, "CVGUI_MP_LobbyScreen" ) 
{
	SetScheme("basemodui_scheme");
	m_nStepsB = 0;
	m_nStepsO = 0;
	m_bAppliedSchemeSettings = false;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen::UpdateData( void )
{
	if( !g_pGameRules->IsMultiplayer() )
	{
		return;
	}

	if ( GetPortalMPStats() )
	{
		C_Team *pRed = g_Teams[TEAM_RED];
		C_Team *pBlue = g_Teams[TEAM_BLUE];

		if ( pBlue )
		{
			for ( int i = 0; i < pBlue->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pBlue->GetPlayer( i );
				if ( pPlayer )
				{
					m_nStepsB = GetPortalMPStats()->GetPlayerSteps( pPlayer );
					break;
				}
			}
		}

		if ( pRed )
		{
			for ( int i = 0; i < pRed->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pRed->GetPlayer( i );
				if ( pPlayer )
				{
					m_nStepsO = GetPortalMPStats()->GetPlayerSteps( pPlayer );
					break;
				}
			}
		}
	}

	if ( m_nStepsB > 99999999 )
		m_nStepsB = 99999999;

	if ( m_nStepsO > 99999999 )
		m_nStepsO = 99999999;

	if ( m_pStepsB )
	{
		m_pStepsB->SetText( VarArgs( "%d", m_nStepsB ) );
	}

	if ( m_pStepsO )
	{
		m_pStepsO->SetText( VarArgs( "%d", m_nStepsO ) );
	}
}

void CVGUI_MP_LobbyScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pStepsB = (Label *) FindChildByName( "StepsB" );
	m_pStepsO = (Label *) FindChildByName( "StepsO" );

	m_bAppliedSchemeSettings = true;
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CVGUI_MP_LobbyScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( BaseClass::Init( pKeyValues, pInitData ) == false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen::OnTick()
{
	BaseClass::OnTick();

	if ( !bIsAlreadyVisible )
	{
		SetVisible( true );
		bIsAlreadyVisible = true;
	}

	if ( m_bAppliedSchemeSettings )
		UpdateData();
}


//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen2 : public CVGUI_MP_LobbyScreen
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen2, CVGUI_MP_LobbyScreen );

public:
	CVGUI_MP_LobbyScreen2( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

protected:
	virtual void UpdateData();

private:
	Label		*m_pNumPortals;

	int			m_nPortals;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen2, "mp_lobby_screen2" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen2::CVGUI_MP_LobbyScreen2( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LobbyScreen2" ) 
{
	m_nPortals = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen2::UpdateData( void )
{
	int nBlue = 0; 
	int nOrange = 0;

	if( !g_pGameRules->IsMultiplayer() )
	{
		return;
	}

	if ( GetPortalMPStats() )
	{
		C_Team *pRed = g_Teams[TEAM_RED];
		C_Team *pBlue = g_Teams[TEAM_BLUE];

		if ( pBlue )
		{
			for ( int i = 0; i < pBlue->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pBlue->GetPlayer( i );
				if ( pPlayer )
				{
					nBlue = GetPortalMPStats()->GetPlayerPortalsPlaced( pPlayer );
					break;
				}
			}
		}

		if ( pRed )
		{
			for ( int i = 0; i < pRed->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pRed->GetPlayer( i );
				if ( pPlayer )
				{
					nOrange = GetPortalMPStats()->GetPlayerPortalsPlaced( pPlayer );
					break;
				}
			}
		}

		m_nPortals = nBlue + nOrange;
	}

	if ( m_nPortals > 9999 )
		m_nPortals = 9999;

	if ( m_pNumPortals )
	{
		m_pNumPortals->SetText( VarArgs( "%d", m_nPortals ) );
	}
}

void CVGUI_MP_LobbyScreen2::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pNumPortals = (Label *) FindChildByName( "NumPortals" );
}


//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen3 : public CVGUI_MP_LobbyScreen
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen3, CVGUI_MP_LobbyScreen );

public:
	CVGUI_MP_LobbyScreen3( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

protected:
	virtual void UpdateData();

private:
	Label		*m_pNumPortals;

	int			m_nPortals;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen3, "mp_lobby_screen3" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen3::CVGUI_MP_LobbyScreen3( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LobbyScreen3" ) 
{
	m_nPortals = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen3::UpdateData( void )
{
	int nBlue = 0; 
	int nOrange = 0;

	if( !g_pGameRules->IsMultiplayer() )
	{
		return;
	}

	if ( GetPortalMPStats() )
	{
		C_Team *pRed = g_Teams[TEAM_RED];
		C_Team *pBlue = g_Teams[TEAM_BLUE];

		if ( pBlue )
		{
			for ( int i = 0; i < pBlue->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pBlue->GetPlayer( i );
				if ( pPlayer )
				{
					nBlue = GetPortalMPStats()->GetPlayerPortalsTraveled( pPlayer );
					break;
				}
			}
		}

		if ( pRed )
		{
			for ( int i = 0; i < pRed->GetNumPlayers(); i++ )
			{
				CBasePlayer *pPlayer = pRed->GetPlayer( i );
				if ( pPlayer )
				{
					nOrange = GetPortalMPStats()->GetPlayerPortalsTraveled( pPlayer );
					break;
				}
			}
		}

		m_nPortals = nBlue + nOrange;
	}

	if ( m_nPortals > 9999 )
		m_nPortals = 9999;

	if ( m_pNumPortals )
	{
		m_pNumPortals->SetText( VarArgs( "%d", m_nPortals ) );
	}
}

void CVGUI_MP_LobbyScreen3::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pNumPortals = (Label *) FindChildByName( "NumPortals" );
}

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen4 : public CVGUI_MP_LobbyScreen
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen4, CVGUI_MP_LobbyScreen );

public:
	CVGUI_MP_LobbyScreen4( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

protected:
	virtual void UpdateData();

private:
	Label		*m_pNumHugs;

	int			m_nHugs;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen4, "mp_lobby_screen4" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen4::CVGUI_MP_LobbyScreen4( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LobbyScreen4" ) 
{
	m_nHugs = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen4::UpdateData( void )
{
	if ( GetPortalMPStats() )
	{
		m_nHugs = GetPortalMPStats()->GetTeamTaunts_TeamHug();
	}

	if ( m_nHugs > 999 )
		m_nHugs = 999;

	if ( m_pNumHugs )
	{
		m_pNumHugs->SetText( VarArgs( "%d", m_nHugs ) );
	}
}

void CVGUI_MP_LobbyScreen4::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pNumHugs = (Label *) FindChildByName( "NumHugs" );
}


//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen5 : public CVGUI_MP_LobbyScreen
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen5, CVGUI_MP_LobbyScreen );

public:
	CVGUI_MP_LobbyScreen5( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

protected:
	virtual void UpdateData();

private:
	Label		*m_pDisasters;

	int			m_nDisasters;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen5, "mp_lobby_screen5" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen5::CVGUI_MP_LobbyScreen5( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LobbyScreen5" ) 
{
	m_nDisasters = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen5::UpdateData( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() )
		return;

	if ( m_nDisasters == 0 )
	{
		int nDay = PortalMPGameRules()->GetActiveBranches();
		if ( nDay <= 0 )
			return;

		int nThisDay = nDay-1;
		int nTotalLevels = PortalMPGameRules()->GetBranchTotalLevelCount( clamp( nThisDay, 0, 4 ) );

		int nComplete = 0;
		for (int i=0; i < nTotalLevels; i++)
		{
			bool bBlueComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 0, nThisDay, i );
			bool bOrangeComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 1, nThisDay, i );
			if ( bBlueComplete || bOrangeComplete )
				nComplete++;
		}

		m_nDisasters = (nThisDay * 1.25f) + nComplete + 8; 
	}

	if ( m_nDisasters > 9999 )
		m_nDisasters = 9999;

	if ( m_pDisasters )
	{
		m_pDisasters->SetText( VarArgs( "%d", m_nDisasters ) );
	}
}

void CVGUI_MP_LobbyScreen5::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pDisasters = (Label *) FindChildByName( "Disasters" );
}

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LobbyScreen6 : public CVGUI_MP_LobbyScreen
{
	DECLARE_CLASS( CVGUI_MP_LobbyScreen6, CVGUI_MP_LobbyScreen );

public:
	CVGUI_MP_LobbyScreen6( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );

protected:
	virtual void UpdateData();

private:
	Label		*m_pSCPs;

	int			m_nSCPs;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LobbyScreen6, "mp_lobby_screen6" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LobbyScreen6::CVGUI_MP_LobbyScreen6( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LobbyScreen6" ) 
{
	m_nSCPs = 0;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LobbyScreen6::UpdateData( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() )
		return;

	if ( m_nSCPs == 0 )
	{
		int nDay = PortalMPGameRules()->GetActiveBranches();
		if ( nDay <= 0 )
			return;

		m_nSCPs = (nDay * 32) + RandomInt( -1000, 2000 );
	}

	if ( m_nSCPs > 99999 )
		m_nSCPs = 99999;

	if ( m_pSCPs )
	{
		m_pSCPs->SetText( VarArgs( "%d", m_nSCPs ) );
	}
}

void CVGUI_MP_LobbyScreen6::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pSCPs = (Label *) FindChildByName( "SCPs" );
}


//-----------------------------------------------------------------------------
// Control screen Mask section
// TODO: collapse this to the main screen if we like the current design
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreenBoxes : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CVGUI_MP_LevelSelectScreenBoxes, vgui::Panel );

public:
	CVGUI_MP_LevelSelectScreenBoxes( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

	virtual void SetDay( int nBranch, int nLevel, int nTotalLevels );

private:
	int			m_nBackgroundTextureID;
	int			m_nNumberTextureID;

	int			m_nCurrentLevel;
};

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreenBoxes::CVGUI_MP_LevelSelectScreenBoxes( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreenBoxes" ) 
{
	SetScheme("basemodui_scheme");
	m_nCurrentLevel = 0;
}

void CVGUI_MP_LevelSelectScreenBoxes::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_nNumberTextureID = vgui::surface()->DrawGetTextureId( "vgui/screens/vgui_coop_progress_board_numbers" );
	if ( m_nNumberTextureID == -1 )
	{
		m_nNumberTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nNumberTextureID, "vgui/screens/vgui_coop_progress_board_numbers", true, false );
	}

	SetPaintBackgroundEnabled( false );
}


void CVGUI_MP_LevelSelectScreenBoxes::PerformLayout()
{
	BaseClass::PerformLayout();

}

void CVGUI_MP_LevelSelectScreenBoxes::Paint()
{
	int w, h;
	GetSize( w, h );

	// now render the 2 large digits
	int nNumHeight = h * 0.49f;
	int nNumWidth = nNumHeight/3;

	int nIndentNumX = w - (nNumWidth*2) - 38;
	int nIndentNumY = 100;

	int nNumPerLine = 6;
	float flNumWidthFrac = 1.0f/(float)nNumPerLine;;

	vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
	vgui::surface()->DrawSetTexture( m_nNumberTextureID );
	// we only support up to 99!
	int nWholeNumber = m_nCurrentLevel;
	int nDig2 = nWholeNumber % 10;
	int nDig1 = (nWholeNumber - nDig2) / 10;

	// first digit
	float flNumX1 = 0;
	float flNumY1 = 0;
	int nMod1 = 0;
	if ( nDig1 > 5  )
	{
		nMod1 = nNumPerLine;
		flNumY1 += 0.5;
	}
	flNumX1= (nDig1-nMod1)*flNumWidthFrac;
	vgui::surface()->DrawTexturedSubRect( nIndentNumX, nIndentNumY, nIndentNumX+nNumWidth, nIndentNumY+nNumHeight, flNumX1, flNumY1, flNumX1+flNumWidthFrac, flNumY1+0.5f );

	// second digit
	float flNumX2 = 0;
	float flNumY2 = 0;
	int nMod2 = 0;
	if ( nDig2 > 5  )
	{
		nMod2 = nNumPerLine;
		flNumY2 += 0.5;
	}
	flNumX2 = (nDig2-nMod2)*flNumWidthFrac;
	vgui::surface()->DrawSetColor( 255, 255, 255, 255 );
	vgui::surface()->DrawSetTexture( m_nNumberTextureID );
	vgui::surface()->DrawTexturedSubRect( nIndentNumX+nNumWidth, nIndentNumY, nIndentNumX+(nNumWidth*2), nIndentNumY+nNumHeight, flNumX2, flNumY2, flNumX2+flNumWidthFrac, flNumY2+0.5f );

	BaseClass::Paint();
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LevelSelectScreenBoxes::SetDay( int nBranch, int nLevel, int nTotalLevels )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() )
		return;

	m_nCurrentLevel = nLevel;

	int nParentW, nParentH;
	GetSize( nParentW, nParentH );
}

//-----------------------------------------------------------------------------
// Control screen 
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen, CVGuiScreenPanel );

public:
	CVGUI_MP_LevelSelectScreen( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();
	virtual void SetDay( int nDay ) { m_nDay = nDay; m_bNeedsRefresh = true; }
	
protected:
	virtual void UpdateLevelLabel( void );

	// Day selection
	int			m_nDay;
private:
	ImagePanel	*m_pLevelIconPanelsB[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLevelIconPanelsBLock[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLevelIconPanelsO[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLevelIconPanelsOLock[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLevelIconPanelSelectionT;
	ImagePanel	*m_pLevelIconPanelSelection;
	Label		*m_pBranchTitleLabel;
	Label		*m_pSelectLevelLabel;
	Label		*m_pCourseNumberTitle;
	Label		*m_pPercentCompletedTitle;
	ImagePanel	*m_pLockIcon;

	CVGUI_MP_LevelSelectScreenBoxes		*m_pBoxesPanel;
	bool		bIsAlreadyVisible;
	bool		m_bInitializedLevelLabel;
	int			m_nBackgroundTextureID;
	int			m_nNumberTextureID;
	bool		m_bNeedsRefresh;

	int			m_nCurrentLevel;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen, "mp_select_screen_branch_1" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen::CVGUI_MP_LevelSelectScreen( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen" ) 
{
	SetScheme("basemodui_scheme");
	m_nDay = 1;
	m_nCurrentLevel = 0;
	m_bInitializedLevelLabel = false;
	m_bNeedsRefresh = false;

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i] = new ImagePanel( this, VarArgs( "LevelIconB%d", i ) );
		m_pLevelIconPanelsBLock[i] = new ImagePanel( this, VarArgs( "LevelIconBLock%d", i ) );
		m_pLevelIconPanelsO[i] = new ImagePanel( this, VarArgs( "LevelIconO%d", i ) );
		m_pLevelIconPanelsOLock[i] = new ImagePanel( this, VarArgs( "LevelIconOLock%d", i ) );
	}
	m_pLevelIconPanelSelectionT = new ImagePanel( this, "IconPanelSelectionT" );
	m_pLevelIconPanelSelection = new ImagePanel( this, "IconPanelSelection" );

	m_pBoxesPanel = new CVGUI_MP_LevelSelectScreenBoxes( this, "LevelSelectScreenBoxes" );
}

void CVGUI_MP_LevelSelectScreen::Paint()
{
	int w, h;
	GetSize( w, h );

	// render the background here
	vgui::surface()->DrawSetColor( Color( 200, 200, 200, 255 ) );
	vgui::surface()->DrawSetTexture( m_nBackgroundTextureID );
	vgui::surface()->DrawTexturedRect( 0, 0, w, h );

	BaseClass::Paint();
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LevelSelectScreen::UpdateLevelLabel( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() || !m_bInitializedLevelLabel )
		return;

	Color cBlue( 30, 115, 150, 255 );
	Color cOrange( 150, 100, 20, 255 );

	int nThisDay = m_nDay-1;
	int nTotalLevels = PortalMPGameRules()->GetBranchTotalLevelCount( nThisDay );

	int nLevel = PortalMPGameRules()->GetCoopBranchLevel( nThisDay );

	if ( !m_bNeedsRefresh && m_nCurrentLevel == nLevel )
		return;

	m_bNeedsRefresh = false;

	m_nCurrentLevel = nLevel;

	char szBranchNumber[128];
	V_snprintf( szBranchNumber, sizeof( szBranchNumber ), "#P2COOP_TrackName_%d", m_nDay );
	if ( m_pBranchTitleLabel && m_bInitializedLevelLabel )
		m_pBranchTitleLabel->SetText( szBranchNumber );

	if ( m_pSelectLevelLabel && m_bInitializedLevelLabel )
	{
		// if the first level is complete, then the player has an option
		if ( PortalMPGameRules()->IsLevelInBranchComplete( nThisDay, 0 ) )
			m_pSelectLevelLabel->SetText( "#P2COOP_SelectScreen_Select" );
		else
			m_pSelectLevelLabel->SetText( "#P2COOP_SelectScreen_SelectNoOption" );
	}

	//char szLevelNumber[128];
	//V_snprintf( szLevelNumber, sizeof(szLevelNumber), "Level %d", m_nCurrentLevel );
	//char szLevelName[128];
	//V_snprintf( szLevelName, sizeof(szLevelName), "(%s)", PortalMPGameRules()->GetBranchLevelName( nThisDay, m_nCurrentLevel-1 ) );

	wchar_t wcCourse[64];
	wchar_t szNumTotal[16]=L"";
	_snwprintf( szNumTotal, ARRAYSIZE( szNumTotal ), L"%i", m_nDay );
	g_pVGuiLocalize->ConstructString( wcCourse, sizeof( wcCourse ), g_pVGuiLocalize->Find("#P2COOP_SelectScreen_CourseNum"), 1, szNumTotal );

	if ( m_pCourseNumberTitle && m_bInitializedLevelLabel )
		m_pCourseNumberTitle->SetText( wcCourse );

	int w, h;
	GetSize( w, h );

	int nNumLevelsCompleted = 0;
	int nNumLevelsCompletedB = 0;
	int nNumLevelsCompletedO = 0;
	int nIndent = 36;
	int nBlockSection = ((w - (nIndent*2)) / nTotalLevels);
	int nBlockSpace = nIndent/6;
	int nBlockWidth = nBlockSection - nBlockSpace;
	int nBlockHeight = nIndent * 1.2;

	for (int i=0; i < nTotalLevels; i++)
	{
		bool bBlueComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 0, m_nDay-1, i );
		bool bOrangeComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 1, m_nDay-1, i );
		m_pLevelIconPanelsB[i]->SetImage( "white" );
		m_pLevelIconPanelsO[i]->SetImage( "white" );
		if ( bBlueComplete || bOrangeComplete )
		{
			nNumLevelsCompleted++;

			m_pLevelIconPanelsB[i]->SetDrawColor( Color( 130, 132, 135, 255 ) );
			m_pLevelIconPanelsO[i]->SetDrawColor( Color( 130, 132, 135, 255 ) );

			if ( bBlueComplete )
			{
				nNumLevelsCompletedB++;
				m_pLevelIconPanelsB[i]->SetDrawColor( cBlue );
			}

			if ( bOrangeComplete )
			{
				nNumLevelsCompletedO++;
				m_pLevelIconPanelsO[i]->SetDrawColor( cOrange );
			}

			m_pLevelIconPanelsBLock[i]->SetVisible( false );
			m_pLevelIconPanelsOLock[i]->SetVisible( false );
		}
		else
		{
			if ( PortalMPGameRules()->IsLevelInBranchComplete( m_nDay-1, i-1 ) )
			{
				m_pLevelIconPanelsB[i]->SetDrawColor( Color( 130, 132, 135, 255 ) );
				m_pLevelIconPanelsO[i]->SetDrawColor( Color( 130, 132, 135, 255 ) );

				m_pLevelIconPanelsBLock[i]->SetVisible( false );
				m_pLevelIconPanelsOLock[i]->SetVisible( false );
			}
			else
			{
				m_pLevelIconPanelsB[i]->SetDrawColor( Color( 64, 66, 68, 255 ) );
				m_pLevelIconPanelsO[i]->SetDrawColor( Color( 64, 66, 68, 255 ) );

				m_pLevelIconPanelsBLock[i]->SetVisible( true );
				m_pLevelIconPanelsOLock[i]->SetVisible( true );
			}
		}

		bool bSelected = ( i == nLevel-1 );

		int nYPos = 380;
		int nYPos2 = nYPos + nBlockHeight + nBlockSpace;
		int nYPos3 = nYPos2 + nBlockHeight + nBlockSpace;
		int new_x = nIndent + (i * (nBlockWidth + nBlockSpace));

		if ( bSelected )
		{
			m_pLevelIconPanelSelectionT->SetSize( nBlockWidth, nBlockSpace );
			GetAnimationController()->RunAnimationCommand( m_pLevelIconPanelSelectionT, "xpos", new_x, 0.0, 0.25, AnimationController::INTERPOLATOR_DEACCEL );
			GetAnimationController()->RunAnimationCommand( m_pLevelIconPanelSelectionT, "ypos", nYPos-(nBlockSpace*2)/*-(nBlockHeight/3)*/, 0.0, 0.25, AnimationController::INTERPOLATOR_DEACCEL );

			m_pLevelIconPanelSelection->SetSize( nBlockWidth, nBlockHeight*2 );
			GetAnimationController()->RunAnimationCommand( m_pLevelIconPanelSelection, "xpos", new_x, 0.0, 0.25, AnimationController::INTERPOLATOR_DEACCEL );
			GetAnimationController()->RunAnimationCommand( m_pLevelIconPanelSelection, "ypos", nYPos3, 0.0, 0.25, AnimationController::INTERPOLATOR_DEACCEL );
		}

		m_pLevelIconPanelsB[i]->SetBounds( new_x, nYPos, nBlockWidth, nBlockHeight );
		m_pLevelIconPanelsB[i]->SetVisible( true );
		m_pLevelIconPanelsO[i]->SetBounds( new_x, nYPos2, nBlockWidth, nBlockHeight );
		m_pLevelIconPanelsO[i]->SetVisible( true );

		m_pLevelIconPanelsBLock[i]->SetBounds( new_x + ((nBlockWidth/2)-(nBlockHeight/2)), nYPos, nBlockHeight, nBlockHeight );
		m_pLevelIconPanelsOLock[i]->SetBounds( new_x + ((nBlockWidth/2)-(nBlockHeight/2)), nYPos2, nBlockHeight, nBlockHeight );
	}

	for (int i=nTotalLevels; i < MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i]->SetVisible( false );
		m_pLevelIconPanelsO[i]->SetVisible( false );
		m_pLevelIconPanelsBLock[i]->SetVisible( false );
		m_pLevelIconPanelsOLock[i]->SetVisible( false );
	}


	int nPercentComplete = ((float)nNumLevelsCompleted / (float)nTotalLevels) * 100;

	wchar_t wcPercentText[64];
	wchar_t szPercentNum[16]=L"";
	_snwprintf( szPercentNum, ARRAYSIZE( szPercentNum ), L"%i", nPercentComplete );
	g_pVGuiLocalize->ConstructString( wcPercentText, sizeof( wcPercentText ), g_pVGuiLocalize->Find("#P2COOP_SelectScreen_PercentComplete"), 1, szPercentNum );

	if ( m_pPercentCompletedTitle && m_bInitializedLevelLabel )
		m_pPercentCompletedTitle->SetText( wcPercentText );

	//if ( m_pOutOfTotalTitle && m_bInitializedLevelLabel )
	//	m_pOutOfTotalTitle->SetText( VarArgs( "/%02i", nTotalLevels ) );

	m_pBoxesPanel->SetDay( m_nDay, m_nCurrentLevel, nTotalLevels );
	
	if ( nPercentComplete >= 100 && m_pPercentCompletedTitle )
	{
		m_pPercentCompletedTitle->SetAlpha( 255 );
		//GetAnimationController()->RunAnimationCommand( m_pPercentCompletedTitle, "alpha", 255, 0, 0.5, AnimationController::INTERPOLATOR_DEACCEL);
	}

	if ( m_pLockIcon )
	{
		bool bDoneB = nNumLevelsCompletedB >= nTotalLevels;
		bool bDoneO = nNumLevelsCompletedO >= nTotalLevels;

		if ( bDoneB || bDoneO )
		{
			m_pLockIcon->SetVisible( true );
		}
		else
		{
			m_pLockIcon->SetVisible( false );
		}

		if ( bDoneB && bDoneO )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_both" );
		}
		else if ( bDoneB )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_blue_only" );
		}
		else if ( bDoneO )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_orange_only" );
		}
	}
}

void CVGUI_MP_LevelSelectScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i]->SetDrawColor( Color( 255, 255, 255, 255 ) );
		m_pLevelIconPanelsB[i]->SetVisible( false );
		m_pLevelIconPanelsO[i]->SetDrawColor( Color( 255, 255, 255, 255 ) );
		m_pLevelIconPanelsO[i]->SetVisible( false );

		m_pLevelIconPanelsBLock[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );
		m_pLevelIconPanelsBLock[i]->SetVisible( false );
		m_pLevelIconPanelsBLock[i]->SetImage( "screens/vgui_levelselect_icon_lock" );
		m_pLevelIconPanelsOLock[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );
		m_pLevelIconPanelsOLock[i]->SetVisible( false );
		m_pLevelIconPanelsOLock[i]->SetImage( "screens/vgui_levelselect_icon_lock" );
	}
	m_pLevelIconPanelSelectionT->SetImage( "white" );
	m_pLevelIconPanelSelectionT->SetDrawColor( Color( 0, 0, 0, 255 ) );
	m_pLevelIconPanelSelection->SetImage( "white" );
	m_pLevelIconPanelSelection->SetDrawColor( Color( 0, 0, 0, 255 ) );

	m_pBranchTitleLabel = (Label *) FindChildByName( "BranchTitle" );
	m_pSelectLevelLabel = (Label *) FindChildByName( "SelectLevelTitle" );
	m_pCourseNumberTitle = (Label *) FindChildByName( "CourseNumberTitle" );
	m_pPercentCompletedTitle = (Label *) FindChildByName( "PercentCompletedTitle" );
	m_pLockIcon = (ImagePanel *) FindChildByName( "LockIcon" );

	if ( m_pBranchTitleLabel )
		m_pBranchTitleLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pSelectLevelLabel )
		m_pSelectLevelLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pCourseNumberTitle )
		m_pCourseNumberTitle->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pPercentCompletedTitle )
		m_pPercentCompletedTitle->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pLockIcon )
		m_pLockIcon->SetFgColor( Color( 140, 140, 140, 255 ) );

	m_bInitializedLevelLabel = true;
}


void CVGUI_MP_LevelSelectScreen::PerformLayout()
{
	BaseClass::PerformLayout();

	int w, h;
	GetSize( w, h );

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i]->SetShouldScaleImage( true );
		m_pLevelIconPanelsBLock[i]->SetShouldScaleImage( true );
		m_pLevelIconPanelsO[i]->SetShouldScaleImage( true );
		m_pLevelIconPanelsOLock[i]->SetShouldScaleImage( true );
	}
	m_pLevelIconPanelSelectionT->SetShouldScaleImage( true );
	m_pLevelIconPanelSelection->SetShouldScaleImage( true );

	m_pBoxesPanel->SetBounds( 0, 0, w, h ); //w/3+22
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CVGUI_MP_LevelSelectScreen::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Background texture
	m_nBackgroundTextureID = vgui::surface()->DrawGetTextureId( "vgui/screens/vgui_coop_level_select_bg" );
	if ( m_nBackgroundTextureID == -1 )
	{
		m_nBackgroundTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nBackgroundTextureID, "vgui/screens/vgui_coop_level_select_bg", true, false );
	}

	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( BaseClass::Init( pKeyValues, pInitData ) == false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CVGUI_MP_LevelSelectScreen::OnTick()
{
	BaseClass::OnTick();

	if ( !bIsAlreadyVisible )
	{
		SetVisible( true );
		bIsAlreadyVisible = true;
	}

	UpdateLevelLabel();
}

//-----------------------------------------------------------------------------
// CVGUI_MP_LevelSelectScreen2
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen2 : public CVGUI_MP_LevelSelectScreen
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen2, CVGUI_MP_LevelSelectScreen );
public:
	CVGUI_MP_LevelSelectScreen2( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen2, "mp_select_screen_branch_2" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen2::CVGUI_MP_LevelSelectScreen2( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen2" ) 
{
	m_nDay = 2;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_LevelSelectScreen3
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen3 : public CVGUI_MP_LevelSelectScreen
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen3, CVGUI_MP_LevelSelectScreen );
public:
	CVGUI_MP_LevelSelectScreen3( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen3, "mp_select_screen_branch_3" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen3::CVGUI_MP_LevelSelectScreen3( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen3" ) 
{
	m_nDay = 3;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_LevelSelectScreen4
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen4 : public CVGUI_MP_LevelSelectScreen
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen4, CVGUI_MP_LevelSelectScreen );
public:
	CVGUI_MP_LevelSelectScreen4( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen4, "mp_select_screen_branch_4" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen4::CVGUI_MP_LevelSelectScreen4( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen4" ) 
{
	m_nDay = 4;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_LevelSelectScreen5
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen5 : public CVGUI_MP_LevelSelectScreen
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen5, CVGUI_MP_LevelSelectScreen );
public:
	CVGUI_MP_LevelSelectScreen5( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen5, "mp_select_screen_branch_5" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen5::CVGUI_MP_LevelSelectScreen5( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen5" ) 
{
	m_nDay = 5;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_LevelSelectScreen6
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreen6 : public CVGUI_MP_LevelSelectScreen
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreen6, CVGUI_MP_LevelSelectScreen );
public:
	CVGUI_MP_LevelSelectScreen6( vgui::Panel *parent, const char *panelName );
	~CVGUI_MP_LevelSelectScreen6( void );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreen6, "mp_select_screen_branch_6" );

CVGUI_MP_LevelSelectScreen6 *g_pSelectScreen6 = NULL;

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreen6::CVGUI_MP_LevelSelectScreen6( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_LevelSelectScreen6" ) 
{
	m_nDay = 6;
	g_pSelectScreen6 = this;
}

CVGUI_MP_LevelSelectScreen6::~CVGUI_MP_LevelSelectScreen6( void )
{
	g_pSelectScreen6 = NULL;
}


struct ExtraCourseEntry_t
{
	int nDay;
	char szMap[128];

	ExtraCourseEntry_t( void )
	{
		nDay = 0;
		szMap[ 0 ] = '\0';
	}

	ExtraCourseEntry_t( const ExtraCourseEntry_t &extraCourseEntry )
	{
		nDay = extraCourseEntry.nDay;
		V_strncpy( szMap, extraCourseEntry.szMap, sizeof( szMap ) );
	}

	ExtraCourseEntry_t( int day, const char *pchMap )
	{
		nDay = day;
		V_strncpy( szMap, pchMap, sizeof( szMap ) );
	}
};

//-----------------------------------------------------------------------------
// DLC Selection Screen
//-----------------------------------------------------------------------------
class CVGUI_MP_LevelSelectScreenDLC : public CVGuiScreenPanel
{
	DECLARE_CLASS( CVGUI_MP_LevelSelectScreenDLC, CVGuiScreenPanel );

public:
	CVGUI_MP_LevelSelectScreenDLC( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();

	virtual bool Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData );
	virtual void OnTick();

protected:
	virtual void UpdateLevelLabel( void );

private:
	Label		*m_pBranchTitleLabel;
	Label		*m_pSelectLevelLabel;
	Label		*m_pCourseNumberTitle;

	bool		bIsAlreadyVisible;
	bool		m_bInitializedLevelLabel;
	int			m_nBackgroundTextureID;
	int			m_nNumberTextureID;

	int			m_nCurrentCourse;
	bool		m_bSelectedCoursed;

	CUtlVector< ExtraCourseEntry_t >	m_ExtraCourses;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_LevelSelectScreenDLC, "mp_select_screen_branch_dlc" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_LevelSelectScreenDLC::CVGUI_MP_LevelSelectScreenDLC( vgui::Panel *parent, const char *panelName )
	: BaseClass( parent, "CVGUI_MP_LevelSelectScreenDLC" ) 
{
	SetScheme("basemodui_scheme");

	m_ExtraCourses.AddToTail( ExtraCourseEntry_t( 0, "" ) );
	m_ExtraCourses.AddToTail( ExtraCourseEntry_t( 6, "" ) );

	m_nCurrentCourse = -1;
	m_bSelectedCoursed = false;
	m_bInitializedLevelLabel = false;
}

void CVGUI_MP_LevelSelectScreenDLC::Paint()
{
	int w, h;
	GetSize( w, h );

	// render the background here
	vgui::surface()->DrawSetColor( Color( 200, 200, 200, 255 ) );
	vgui::surface()->DrawSetTexture( m_nBackgroundTextureID );
	vgui::surface()->DrawTexturedRect( 0, 0, w, h );

	BaseClass::Paint();
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_LevelSelectScreenDLC::UpdateLevelLabel( void )
{
	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules()->IsCoOp() || !m_bInitializedLevelLabel )
		return;

	Color cBlue( 30, 115, 150, 255 );
	Color cOrange( 150, 100, 20, 255 );

	if ( m_nCurrentCourse == PortalMPGameRules()->GetSelectedDLCCourse() )
		return;

	m_nCurrentCourse = PortalMPGameRules()->GetSelectedDLCCourse();

	int nCurrentCourse = m_nCurrentCourse;

	if ( nCurrentCourse < 0 )
	{
		nCurrentCourse *= -1;
		nCurrentCourse = nCurrentCourse % m_ExtraCourses.Count();

		if ( nCurrentCourse == 0 )
		{
			nCurrentCourse = m_ExtraCourses.Count();
		}

		nCurrentCourse = m_ExtraCourses.Count() - nCurrentCourse;
	}
	else
	{
		nCurrentCourse %= m_ExtraCourses.Count();
	}

	if ( nCurrentCourse != 0 )
	{
		m_bSelectedCoursed = true;
	}

	if ( m_bSelectedCoursed && nCurrentCourse == 0 )
	{
		// Don't let them go back to no selection
		nCurrentCourse = 1;
	}

	if ( g_pSelectScreen6 && m_ExtraCourses[ nCurrentCourse ].nDay != 0 )
	{
		g_pSelectScreen6->SetDay( m_ExtraCourses[ nCurrentCourse ].nDay );
	}

	char szBranchNumber[128];

	if ( m_ExtraCourses[ nCurrentCourse ].szMap[ 0 ] )
	{
		char *pchMapName = m_ExtraCourses[ nCurrentCourse ].szMap;
		if ( StringHasPrefix( pchMapName, "mp_coop_" ) )
		{
			pchMapName += V_strlen( "mp_coop_" );
		}

		V_strncpy( szBranchNumber, pchMapName, sizeof( szBranchNumber ) );

		pchMapName = szBranchNumber;
		while ( *pchMapName )
		{
			if ( *pchMapName == '_' )
			{
				*pchMapName = ' ';
			}
			else
			{
				*pchMapName = toupper( *pchMapName );
			}

			pchMapName++;
		}
	}
	else
	{
		V_snprintf( szBranchNumber, sizeof( szBranchNumber ), "#P2COOP_TrackName_%i", m_ExtraCourses[ nCurrentCourse ].nDay );
	}

	if ( m_pBranchTitleLabel && m_bInitializedLevelLabel )
		m_pBranchTitleLabel->SetText( szBranchNumber );

	if ( m_pSelectLevelLabel && m_bInitializedLevelLabel )
	{
		if ( nCurrentCourse == 0 || m_ExtraCourses.Count() > 2 )
		{
			m_pSelectLevelLabel->SetText( "#P2COOP_SelectScreen_SelectCourse" );
		}
		else
		{
			// There's only 1 possible DLC to select
			m_pSelectLevelLabel->SetText( "#P2COOP_SelectScreen_SelectCourse_OnlyOne" );
		}
	}

	wchar_t wcCourse[64];

	if ( nCurrentCourse == 0 )
	{
		wcCourse[ 0 ] = L'\0';
	}
	else if ( m_ExtraCourses[ nCurrentCourse ].szMap[ 0 ] )
	{
		V_wcsncpy( wcCourse, g_pVGuiLocalize->Find( "#P2COOP_SelectScreen_CourseCustom" ), sizeof( wcCourse ) );
	}
	else
	{
		wchar_t szNumTotal[16]=L"";
		_snwprintf( szNumTotal, ARRAYSIZE( szNumTotal ), L"%i", m_ExtraCourses[ nCurrentCourse ].nDay );
		g_pVGuiLocalize->ConstructString( wcCourse, sizeof( wcCourse ), g_pVGuiLocalize->Find("#P2COOP_SelectScreen_CourseNum"), 1, szNumTotal );
	}

	if ( m_pCourseNumberTitle && m_bInitializedLevelLabel )
		m_pCourseNumberTitle->SetText( wcCourse );
}

void CVGUI_MP_LevelSelectScreenDLC::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pBranchTitleLabel = (Label *) FindChildByName( "BranchTitle" );
	m_pSelectLevelLabel = (Label *) FindChildByName( "SelectLevelTitle" );
	m_pCourseNumberTitle = (Label *) FindChildByName( "CourseNumberTitle" );

	if ( m_pBranchTitleLabel )
		m_pBranchTitleLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pSelectLevelLabel )
		m_pSelectLevelLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	if ( m_pCourseNumberTitle )
		m_pCourseNumberTitle->SetFgColor( Color( 0, 0, 0, 255 ) );

	m_bInitializedLevelLabel = true;
}


void CVGUI_MP_LevelSelectScreenDLC::PerformLayout()
{
	BaseClass::PerformLayout();

	int w, h;
	GetSize( w, h );
}

//-----------------------------------------------------------------------------
// Initialization 
//-----------------------------------------------------------------------------
bool CVGUI_MP_LevelSelectScreenDLC::Init( KeyValues* pKeyValues, VGuiScreenInitData_t* pInitData )
{
	// Background texture
	m_nBackgroundTextureID = vgui::surface()->DrawGetTextureId( "vgui/screens/vgui_coop_level_select_bg" );
	if ( m_nBackgroundTextureID == -1 )
	{
		m_nBackgroundTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( m_nBackgroundTextureID, "vgui/screens/vgui_coop_level_select_bg", true, false );
	}

	// Make sure we get ticked...
	vgui::ivgui()->AddTickSignal( GetVPanel() );

	if ( BaseClass::Init( pKeyValues, pInitData ) == false )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Update the display string
//-----------------------------------------------------------------------------
void CVGUI_MP_LevelSelectScreenDLC::OnTick()
{
	BaseClass::OnTick();

	if ( !bIsAlreadyVisible )
	{
		SetVisible( true );
		bIsAlreadyVisible = true;
	}

	UpdateLevelLabel();
}


//-----------------------------------------------------------------------------
// Hub Display Screen
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen : public CVGuiScreenPanel
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen, CVGuiScreenPanel );

public:
	CVGUI_MP_HubBranchScreen( vgui::Panel *parent, const char *panelName );

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PerformLayout();
	virtual void Paint();
	virtual void PaintBackground( void ) {}

protected:
	virtual void UpdateLevelLabel( void );

	// Day selection
	int			m_nDay;
private:
	ImagePanel	*m_pLevelIconPanelsB[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLevelIconPanelsO[MAX_LEVEL_ICON_PANELS];
	ImagePanel	*m_pLockIcon;
	Label		*m_pBranchTitleLabel;
	Label		*m_pCourseNumberTitle;

	bool		bIsAlreadyVisible;
	bool		m_bPaintedOnce;
	bool		m_bSetupData;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen, "mp_hub_screen_branch_1" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen::CVGUI_MP_HubBranchScreen( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen" ) 
{
	SetScheme("basemodui_scheme");
	m_nDay = 1;

	m_bPaintedOnce = false;
	m_bSetupData = false;

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i] = new ImagePanel( this, VarArgs( "LevelIcon%d", i ) );
		m_pLevelIconPanelsO[i] = new ImagePanel( this, VarArgs( "LevelIcon%d", i ) );
	}
}

void CVGUI_MP_HubBranchScreen::Paint()
{
	if ( m_bSetupData && m_bPaintedOnce )
		return;

	BaseClass::Paint();
	
	UpdateLevelLabel();

	m_bPaintedOnce = true;
}

//-----------------------------------------------------------------------------
// Construct the day's label
//-----------------------------------------------------------------------------
void CVGUI_MP_HubBranchScreen::UpdateLevelLabel( void )
{
	if ( m_bSetupData && m_bPaintedOnce )
		return;

	bool bIsMP = true;

	if ( !g_pGameRules->IsMultiplayer() || !PortalMPGameRules() || !PortalMPGameRules()->IsCoOp() )
	{
		// for commentary mode, we aren't in MP, but we need to set the text
		bIsMP = false;
	}

	int nThisDay = m_nDay-1;
	int nTotalLevels = bIsMP ? PortalMPGameRules()->GetBranchTotalLevelCount( nThisDay ) : 6;

	char szBranchNumber[128];
	V_snprintf( szBranchNumber, sizeof( szBranchNumber ), "#P2COOP_TrackName_%d", m_nDay );
	if ( m_pBranchTitleLabel )
		m_pBranchTitleLabel->SetText( szBranchNumber );

	if ( m_pCourseNumberTitle )
		m_pCourseNumberTitle->SetText( VarArgs( "%02i", m_nDay ) );

	int w, h;
	GetSize( w, h );

	Color cBlue( 30, 115, 150, 255 );
	Color cOrange( 150, 100, 20, 255 );

	int nNumLevelsCompletedB = 0;
	int nNumLevelsCompletedO = 0;
	int nIndentStart = w * 0.2f;
	int nIndent = h*0.05f;
	int nBlockSection = (w - (nIndentStart+(nIndent*2))) / nTotalLevels;
	int nBlockSpace = nIndent/3;
	int nBlockWidth = nBlockSection - nBlockSpace;
	int nBlockHeight = ((h/2)-(nIndent*2+nBlockSpace))/2;

	for (int i=0; i < nTotalLevels; i++)
	{
		bool bBlueComplete = false;
		bool bOrangeComplete = false;
		if ( bIsMP )
		{
			bBlueComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 0, m_nDay-1, i );
			bOrangeComplete = PortalMPGameRules()->IsPlayerLevelInBranchComplete( 1, m_nDay-1, i );
		}
		m_pLevelIconPanelsB[i]->SetImage( "white" );
		m_pLevelIconPanelsO[i]->SetImage( "white" );
		if ( bBlueComplete || bOrangeComplete )
		{
			m_pLevelIconPanelsB[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );
			m_pLevelIconPanelsO[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );

			if ( bBlueComplete )
			{
				nNumLevelsCompletedB++;
				m_pLevelIconPanelsB[i]->SetDrawColor( cBlue );
			}

			if ( bOrangeComplete )
			{
				nNumLevelsCompletedO++;
				m_pLevelIconPanelsO[i]->SetDrawColor( cOrange );
			}
		}
		else
		{
			m_pLevelIconPanelsB[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );
			m_pLevelIconPanelsO[i]->SetDrawColor( Color( 128, 128, 128, 255 ) );
		}

		int nYPos = nIndent;
		int nYPos2 = nYPos + nBlockHeight + nBlockSpace;
		int new_x = nIndentStart + nIndent + nBlockSpace + (i * (nBlockWidth + nBlockSpace));

		m_pLevelIconPanelsB[i]->SetBounds( new_x, nYPos, nBlockWidth, nBlockHeight );
		m_pLevelIconPanelsB[i]->SetVisible( true );
		m_pLevelIconPanelsO[i]->SetBounds( new_x, nYPos2, nBlockWidth, nBlockHeight );
		m_pLevelIconPanelsO[i]->SetVisible( true );
	}

	bool bActiveBranch = true;
	if ( bIsMP )
	{	
		bActiveBranch = (m_nDay == 1) ? true : PortalMPGameRules()->GetActiveBranches() >= m_nDay;
	}

	if ( m_pLockIcon )
	{
		bool bDoneB = nNumLevelsCompletedB >= nTotalLevels;
		bool bDoneO = nNumLevelsCompletedO >= nTotalLevels;

		if ( bDoneB && bDoneO )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_both" );
		}
		else if ( bDoneB )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_blue_only" );
		}
		else if ( bDoneO )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_orange_only" );
		}
		else if ( bActiveBranch )
		{
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_unlock" );
		}

		// hack for the commentary mode
		if ( !bIsMP && nThisDay == 2 )
			m_pLockIcon->SetImage( "screens/vgui_levelselect_icon_lock" );

	}

	m_bSetupData = true;
}

void CVGUI_MP_HubBranchScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	SetPaintBackgroundEnabled( false );

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i]->SetDrawColor( Color( 255, 255, 255, 255 ) );
		m_pLevelIconPanelsB[i]->SetVisible( false );
		m_pLevelIconPanelsO[i]->SetDrawColor( Color( 255, 255, 255, 255 ) );
		m_pLevelIconPanelsO[i]->SetVisible( false );
	}

	m_pLockIcon = (ImagePanel *) FindChildByName( "LockIcon" );
	m_pBranchTitleLabel = (Label *) FindChildByName( "BranchTitle" );
	m_pCourseNumberTitle = (Label *) FindChildByName( "CourseNumberTitle" );

	if ( m_pLockIcon )
		m_pLockIcon->SetFgColor( Color( 255, 255, 255, 255 ) );
	if ( m_pBranchTitleLabel )
		m_pBranchTitleLabel->SetFgColor( Color( 180, 180, 180, 255 ) );
	if ( m_pCourseNumberTitle )
		m_pCourseNumberTitle->SetFgColor( Color( 0, 0, 0, 255 ) );

	m_bPaintedOnce = false;
}


void CVGUI_MP_HubBranchScreen::PerformLayout()
{
	BaseClass::PerformLayout();

	int w, h;
	GetSize( w, h );

	for (int i=0; i<MAX_LEVEL_ICON_PANELS; i++)
	{
		m_pLevelIconPanelsB[i]->SetShouldScaleImage( true );
		m_pLevelIconPanelsO[i]->SetShouldScaleImage( true );
	}

	m_bPaintedOnce = false;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_HubBranchScreen2
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen2 : public CVGUI_MP_HubBranchScreen
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen2, CVGUI_MP_HubBranchScreen );
public:
	CVGUI_MP_HubBranchScreen2( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen2, "mp_hub_screen_branch_2" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen2::CVGUI_MP_HubBranchScreen2( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen2" ) 
{
	m_nDay = 2;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_HubBranchScreen3
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen3 : public CVGUI_MP_HubBranchScreen
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen3, CVGUI_MP_HubBranchScreen );
public:
	CVGUI_MP_HubBranchScreen3( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen3, "mp_hub_screen_branch_3" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen3::CVGUI_MP_HubBranchScreen3( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen3" ) 
{
	m_nDay = 3;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_HubBranchScreen4
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen4 : public CVGUI_MP_HubBranchScreen
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen4, CVGUI_MP_HubBranchScreen );
public:
	CVGUI_MP_HubBranchScreen4( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen4, "mp_hub_screen_branch_4" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen4::CVGUI_MP_HubBranchScreen4( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen4" ) 
{
	m_nDay = 4;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_HubBranchScreen5
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen5 : public CVGUI_MP_HubBranchScreen
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen5, CVGUI_MP_HubBranchScreen );
public:
	CVGUI_MP_HubBranchScreen5( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen5, "mp_hub_screen_branch_5" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen5::CVGUI_MP_HubBranchScreen5( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen5" ) 
{
	m_nDay = 5;
}

//-----------------------------------------------------------------------------
// CVGUI_MP_HubBranchScreen6
//-----------------------------------------------------------------------------
class CVGUI_MP_HubBranchScreen6 : public CVGUI_MP_HubBranchScreen
{
	DECLARE_CLASS( CVGUI_MP_HubBranchScreen6, CVGUI_MP_HubBranchScreen );
public:
	CVGUI_MP_HubBranchScreen6( vgui::Panel *parent, const char *panelName );
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_MP_HubBranchScreen6, "mp_hub_screen_branch_6" );

//-----------------------------------------------------------------------------
// Constructor: 
//-----------------------------------------------------------------------------
CVGUI_MP_HubBranchScreen6::CVGUI_MP_HubBranchScreen6( vgui::Panel *parent, const char *panelName )
: BaseClass( parent, "CVGUI_MP_HubBranchScreen6" ) 
{
	m_nDay = 6;
}
