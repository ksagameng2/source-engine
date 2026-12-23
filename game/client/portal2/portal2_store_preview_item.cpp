//========= Copyright © 2011, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"
#include "portal2_store_preview_item.h"

#include "econ_item_system.h"
#include "econ_ui.h"
#include "gamestringpool.h"
#include "item_model_panel.h"
#include "store/store_page.h"
#include "portal2_item_inventory.h"
#include "portal2_playermodelpanel.h"
#include "portal_mp_gamerules.h"

#include "vgui/isurface.h"
#include "vgui/iinput.h"
#include "vgui/ilocalize.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

static const char *g_pszTipsClassImages[] =
{
	"", //P2BOT_INVALID = 0,

	"store/thumbnail_Pbody", // P2BOT_PBODY = 1,
	"store/thumbnail_Atlas", // P2BOT_ATLAS,
};

static const char *g_aPlayerClassNames[] =
{
	"", //P2BOT_INVALID = 0,
	"#P2_Team_Red", // P2BOT_PBODY = 1,
	"#P2_Team_Blue", // P2BOT_ATLAS
};

//-----------------------------------------------------------------------------
// Purpose: A player class preview icon in the store's item preview panel
//-----------------------------------------------------------------------------
class CStorePreviewClassIcon : public CBaseStorePreviewIcon
{
	DECLARE_CLASS_SIMPLE( CStorePreviewClassIcon, CBaseStorePreviewIcon );
public:
	CStorePreviewClassIcon( vgui::Panel *parent, const char *name ) : CBaseStorePreviewIcon(parent,name)
	{
		m_pImagePanel = new vgui::ImagePanel( this, "classimage" );
		m_pImagePanel->SetShouldScaleImage( true );
		m_pImagePanel->SetMouseInputEnabled( false );
		m_pImagePanel->SetKeyBoardInputEnabled( false );
		m_iClass = 0;
	}

	virtual void OnCursorEntered()
	{
		BaseClass::OnCursorEntered();
		PostActionSignal(new KeyValues("ShowClassIconMouseover", "class", m_iClass));
	}
	virtual void OnCursorExited()
	{
		BaseClass::OnCursorExited();
		PostActionSignal(new KeyValues("HideClassIconMouseover"));
	}
	virtual void OnMouseReleased(vgui::MouseCode code)
	{
		BaseClass::OnMouseReleased(code);
		PostActionSignal(new KeyValues("ClassIconSelected", "class", m_iClass));
		vgui::surface()->PlaySound( "ui/menu_accept.wav" );
	}

	virtual void SetInternalImageBounds( int iX, int iY, int iWide, int iTall )
	{
		m_pImagePanel->SetBounds( iX, iY, iWide, iTall );
	}

	void SetClass( int iClass )
	{
		if ( iClass >= P2BOT_PBODY && iClass < P2BOT_NUMBOTS )
		{
			m_pImagePanel->SetImage( g_pszTipsClassImages[iClass] );
		}
		m_iClass = iClass;
	}

	int GetClass( void ) { return m_iClass; }

private:
	vgui::ImagePanel	*m_pImagePanel;
	int					m_iClass;
};
DECLARE_BUILD_FACTORY( CStorePreviewClassIcon );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalStorePreviewItemPanel::CPortalStorePreviewItemPanel( vgui::Panel *pParent, const char *pResFile, const char *pPanelName, CStorePage *pOwner ) : CStorePreviewItemPanel( pParent, pResFile, "storepreviewitem", pOwner )
{								   
	ResetHandles();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::ResetHandles( void )
{
	m_pPlayerModelPanel = NULL;
	m_iCurrentClass = P2BOT_ATLAS;
	m_iCurrentHeldItem = 0;
	m_pClassIconMouseoverLabel = NULL;
	m_pRotRightButton = NULL;
	m_pRotLeftButton = NULL;
	m_pNextWeaponButton = NULL;
	m_pNextStyleButton = NULL;
	m_pZoomButton = NULL;
	m_pTeamButton = NULL;
	m_pPaintButton = NULL;
	m_pDataTextRichText = NULL;
	m_iCurrentIconPosition = 0;
	m_iState = PS_ITEM;
	m_iPaint = 0;
	m_pPaintNameLabel = NULL;
	m_pStyleNameLabel = NULL;
	m_pClassIcons.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	ResetHandles();

	BaseClass::ApplySchemeSettings( pScheme );

	m_pPlayerModelPanel = dynamic_cast<CPortalPlayerModelPanel*>( FindChildByName("classmodelpanel") );
	m_pClassIconMouseoverLabel = dynamic_cast<vgui::Label*>( FindChildByName("ClassUsageMouseoverLabel") );
	m_pRotRightButton = dynamic_cast<CExButton*>( FindChildByName("RotRightButton") );
	m_pRotLeftButton = dynamic_cast<CExButton*>( FindChildByName("RotLeftButton") );
	m_pNextWeaponButton = dynamic_cast<CExButton*>( FindChildByName("NextWeaponButton") );
	m_pNextStyleButton = dynamic_cast<CExButton*>( FindChildByName("NextStyleButton") );
	m_pZoomButton = dynamic_cast<CExButton*>( FindChildByName("ZoomButton") );
	m_pTeamButton = dynamic_cast<CExButton*>( FindChildByName("TeamButton") );
	m_pPaintButton = dynamic_cast<CExButton*>( FindChildByName("PaintButton") );
	m_pPaintNameLabel = dynamic_cast<vgui::Label*>( FindChildByName("PaintNameLabel") );
	m_pStyleNameLabel = dynamic_cast<vgui::Label*>( FindChildByName("StyleNameLabel") );

	if ( m_pClassIconMouseoverLabel )
	{
		m_pClassIconMouseoverLabel->SetVisible( false );
	}

	// Find all the class images
	CStorePreviewClassIcon *pClassImage = NULL;
	int iIcon = 1;
	do 
	{
		pClassImage = dynamic_cast<CStorePreviewClassIcon*>( FindChildByName( VarArgs("ClassUsageImage%d",iIcon)) );
		if ( pClassImage )
		{
			m_pClassIcons.AddToTail( pClassImage );
		}
		iIcon++;
	} while ( pClassImage );

	// Update our class icons. Hide them all first. The code below will unhide ones used.
	for ( int i = 0; i < m_pClassIcons.Count(); i++ )
	{
		m_pClassIcons[i]->SetVisible( false );
	}

	SetState( PS_ITEM );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::PerformLayout( void )
{
	BaseClass::PerformLayout();

	// center the icons (we need to redo some of the work of CStorePreviewItemPanel, because we 
	// center the base item icons along with our TF specific class ones)
	int iNumItemIcons = 0;
	FOR_EACH_VEC( m_pItemIcons, i )
	{
		if ( m_pItemIcons[i]->IsVisible() )
		{
			++iNumItemIcons;
		}
	}
	int iNumClassIcons = 0;
	FOR_EACH_VEC( m_pClassIcons, i )
	{
		if ( m_pClassIcons[i]->IsVisible() )
		{
			++iNumClassIcons;
		}
	}
	if ( iNumItemIcons || iNumClassIcons )
	{
		//int iCenterX = GetWide() / 2;
		int interval = XRES(2);
		//int totalWidth = (iNumItemIcons * m_pItemIcons[0]->GetWide()) + (iNumClassIcons * m_pClassIcons[0]->GetWide()) + (interval * (iNumItemIcons + iNumClassIcons - 1));
		int iX = 0;//iCenterX - ( totalWidth / 2 );

		int posX, posY;
		m_pItemIcons[0]->GetPos( posX, posY );

		int iButton = 0;
		for ( int i = 0; i < m_pItemIcons.Count(); i++ )
		{
			if ( m_pItemIcons[i]->IsVisible() )
			{
				m_pItemIcons[i]->SetPos( iX, posY );
				iX += m_pItemIcons[i]->GetWide() + interval;

				iButton++;
			}
		}

		for ( int i = 0; i < m_pClassIcons.Count(); i++ )
		{
			if ( m_pClassIcons[i]->IsVisible() )
			{
				m_pClassIcons[0]->GetPos( posX, posY );
				m_pClassIcons[i]->SetPos( iX, posY );
				iX += m_pClassIcons[i]->GetWide() + interval;

				iButton++;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::OnCommand( const char *command )
{
	if ( !Q_strnicmp( command, "team_toggle", 11 ) )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->SetTeam( m_pPlayerModelPanel->GetTeam() == TEAM_RED ? TEAM_BLUE : TEAM_RED );
		}
	}
	else if ( !Q_strnicmp( command, "zoom_toggle", 11 ) )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->ToggleZoom( m_iCurrentClass );
		}
	}
	else if ( !Q_strnicmp( command, "paint_toggle", 12 ) )
	{
		CyclePaint();
	}
	else if ( !Q_strnicmp( command, "set_red", 7 ) )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->SetSkin( 0 );
		}
		return;
	}
	else if ( !Q_strnicmp( command, "set_blu", 7 ) )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->SetSkin( 1 );
		}
		return;
	}
	else if ( !Q_strnicmp( command, "next_weapon", 11 ) )
	{
		if ( m_pPlayerModelPanel )
		{
			CUtlVector<CEconItemView> &items = m_pPlayerModelPanel->GetCarriedItems();
			int iLastItem = m_iCurrentHeldItem;
			do 
			{
				m_iCurrentHeldItem = ( m_iCurrentHeldItem + 1 ) % items.Count();
			} while ( m_iCurrentHeldItem != iLastItem  && m_pPlayerModelPanel->HoldItem( m_iCurrentHeldItem ) == false );		

			m_pPlayerModelPanel->SetTeam( m_pPlayerModelPanel->GetTeam() );
		}		
		return;
	}
	else if ( !Q_strnicmp( command, "next_style", 10 ) )
	{
		CycleStyle();
		return;
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::OnClassIconSelected( KeyValues *data )
{
	int iClass = data->GetInt( "class", 0 );
	if ( m_pPlayerModelPanel && m_pPlayerModelPanel->IsZoomed() )
	{
		m_pPlayerModelPanel->ToggleZoom( m_iCurrentClass );
	}
	m_iCurrentClass = iClass;
	UpdateModelPanel();

	SetState( PS_PLAYER );

	//C_CTF_GameStats.Event_Store( IE_STORE_ITEM_PREVIEWED, NULL, NULL, m_iCurrentClass );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::SetPlayerModelVisible( bool bVisible )
{
	if( m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->SetVisible( bVisible );
		m_pRotRightButton->SetVisible( bVisible );
		m_pRotLeftButton->SetVisible( bVisible );
		UpdatePlayerModelButtons();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::PreviewItem( int iClass, item_definition_index_t iItemDef, const econ_store_entry_t* pEntry/*=NULL*/ )
{
	BaseClass::PreviewItem( iClass, iItemDef, pEntry );
	if ( m_pPlayerModelPanel && m_pPlayerModelPanel->IsZoomed() )
	{
		m_pPlayerModelPanel->ToggleZoom( m_iCurrentClass );
	}

	// If our current class is not valid for the item, switch to whichever is
	if( !(iClass & 1 << m_iCurrentClass))
	{	
		// If it's 0, just switch to that
		if( iClass == 0 )
		{
			m_iCurrentClass = P2BOT_ATLAS;
		}
		else // Else figure out which bot we need to switch to
		{
			int i=0;
			while( i < P2BOT_NUMBOTS && !(1 << i & iClass) )
			{
				i++;
			}
			m_iCurrentClass = i;
		}
	}

	if ( m_iCurrentClass != 0 )
	{
		SetState( PS_PLAYER );
	}

	UpdateModelPanel();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::SetState( preview_state_t iState )
{
	BaseClass::SetState( iState );
	SetPlayerModelVisible( m_iState == PS_PLAYER );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdateIcons( void )
{
	// Don't bother calling back to the base class UpdateIcons, because 
	// we'd need to redo it all with the class icons factored in.

	bool bAdditionalIcons = false;

	// Do the item icons first
	if ( m_iState == PS_DETAILS )
	{
		// Show as many of the items in the bundle as possible
		CEconItemDefinition *pItemData = ItemSystem()->GetStaticDataForItemByDefIndex( m_iItemDefToPreview );
		if ( pItemData ) 
		{
			bundleinfo_t *pBundleInfo = pItemData->GetBundleInfo();
			if ( pBundleInfo )
			{
				FOR_EACH_VEC( m_pItemIcons, i )
				{
					// If we haven't scrolled, the first item is the bundle itself
					if ( m_iCurrentIconPosition == 0 && i == 0 )
					{
						m_pItemIcons[0]->SetItem( 0, m_iItemDefToPreview );
						continue;
					}

					int iItemPos = (i - 1 + m_iCurrentIconPosition); 
					if ( pBundleInfo->vecItemDefIDs.Count() > iItemPos )	
					{
						m_pItemIcons[i]->SetItem( i, pBundleInfo->vecItemDefIDs[iItemPos] );
						m_pItemIcons[i]->SetVisible( true );
					}
					else
					{
						m_pItemIcons[i]->SetVisible( false );
					}
				}

				bAdditionalIcons = (m_iCurrentIconPosition + m_pItemIcons.Count()) <= pBundleInfo->vecItemDefIDs.Count();
			}
			else
			{
				m_pItemIcons[0]->SetVisible( true );
				m_pItemIcons[0]->SetItem( 0, m_iItemDefToPreview );
				FOR_EACH_VEC( m_pItemIcons, i )
				{
					if ( i != 0 )
					{
						m_pItemIcons[i]->SetVisible( false );
					}
				}
			}
		}

		// Hide all the class icons
		for ( int i = 0; i < m_pClassIcons.Count(); i++ )
		{
			m_pClassIcons[i]->SetVisible( false );
		}
	}
	else
	{
		// Hide all item icons first (but not the first if we haven't scrolled)
		FOR_EACH_VEC( m_pItemIcons, i )
		{
			m_pItemIcons[i]->SetVisible( m_iCurrentIconPosition == 0 && i == 0 );
		}

		// First icon is always the store entry (item/bundle), if we haven't scrolled right
		if ( m_iCurrentIconPosition == 0 && m_pItemIcons.Count() )
		{
			m_pItemIcons[0]->SetItem( 0, m_iItemDefToPreview );
		}

		// Then do the class icons
		CPortal2ItemDefinition *pItemData = ItemSystem()->GetStaticDataForItemByDefIndex( m_iItemDefToPreview );
		if ( pItemData )
		{
			int iButton = 0;
			int iMaxButtons = m_pClassIcons.Count();// - (m_iCurrentIconPosition == 0 ? 1 : 0);
			for ( int iClass = P2BOT_PBODY + m_iCurrentIconPosition; iClass < P2BOT_NUMBOTS; iClass++ )
			{
				if ( !pItemData->CanBeUsedByClass(iClass) )
					continue;

				// Run out of buttons? (we show one less class icon when the item is visible)
				if ( iButton >= iMaxButtons )
				{
					bAdditionalIcons = true;
					break;
				}

				m_pClassIcons[iButton]->SetVisible( true );
				m_pClassIcons[iButton]->SetClass(iClass);
				iButton++;

				if ( !m_iCurrentClass )
				{
					m_iCurrentClass = iClass;
				}
			}
			for ( ; iButton < m_pClassIcons.Count(); ++iButton )
			{
				m_pClassIcons[iButton]->SetVisible( false );
			}
		}
	}

	if( m_pIconsMoveLeftButton )
		m_pIconsMoveLeftButton->SetVisible( (m_iCurrentIconPosition > 0) );
	if( m_pIconsMoveRightButton )
		m_pIconsMoveRightButton->SetVisible( bAdditionalIcons );

	InvalidateLayout();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::OnTick( void )
{
	BaseClass::OnTick();

	if ( !IsVisible() )
	{
		vgui::ivgui()->RemoveTickSignal( GetVPanel() );
		return;
	}

	if ( m_iCurrentRotation && m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->RotateYaw( m_iCurrentRotation );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdateModelPanel( void )
{
	if ( m_pPlayerModelPanel )
	{
		m_iCurrentHeldItem = 0;
		m_pPlayerModelPanel->SetToBot( m_iCurrentClass );
		m_pPlayerModelPanel->ClearCarriedItems();

		if ( m_iItemDefToPreview )
		{
			CEconItemView itemData;
			itemData.Init( m_iItemDefToPreview, AE_UNIQUE, AE_USE_SCRIPT_VALUE, true );

			CPortal2ItemDefinition *pItemDef = itemData.GetStaticData();
			if ( pItemDef->GetBundleInfo() != NULL )
			{
				bundleinfo_t *pBundleInfo = pItemDef->GetBundleInfo();
				FOR_EACH_VEC( pBundleInfo->vecItemDefIDs, i )
				{
					uint16 usDefIndex = pBundleInfo->vecItemDefIDs[i];
					CPortal2ItemDefinition *pBundledItem = ItemSystem()->GetStaticDataForItemByDefIndex( usDefIndex );
					if ( pBundledItem && pBundledItem->CanBeUsedByClass( m_iCurrentClass ) )
					{
						CEconItemView bundleItemData;
						bundleItemData.Init( usDefIndex, AE_UNIQUE, AE_USE_SCRIPT_VALUE, true );
						int iItemIdx = m_pPlayerModelPanel->AddCarriedItem( &bundleItemData );
						// try to hold it
						if ( m_pPlayerModelPanel->HoldItem( iItemIdx ) ) 
						{
							m_iCurrentHeldItem = iItemIdx;
						}
					}
				}
			}
			else
			{
				m_pPlayerModelPanel->AddCarriedItem( &itemData );
				//m_pPlayerModelPanel->HoldFirstValidItem();

				// Now make sure we're holding it if it's a non-wearable
				int iLoadoutSlot = itemData.GetStaticData()->GetLoadoutSlot( m_iCurrentClass );
				m_pPlayerModelPanel->HoldItemInSlot( iLoadoutSlot );
			}
		}

		UpdatePlayerModelButtons();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdatePlayerModelButtons()
{
	UpdateNextStyleButton();
	UpdateZoomButton();
	UpdateTeamButton();
	UpdatePaintButton();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdateZoomButton( void )
{
	if ( !m_pZoomButton || !m_pPlayerModelPanel )
		return;

	m_pZoomButton->SetVisible( m_pPlayerModelPanel->IsVisible() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdateTeamButton( void )
{
	if ( !m_pTeamButton || !m_pPlayerModelPanel )
		return;

	m_pTeamButton->SetVisible( m_pPlayerModelPanel->IsVisible() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdatePaintButton( void )
{
	if ( !m_pPaintButton )
		return;

	if ( m_pPlayerModelPanel && m_pPlayerModelPanel->IsVisible() )
	{
		// Is the selected item paintable?
		CEconItemDefinition *pItemData = ItemSystem()->GetStaticDataForItemByDefIndex( m_iItemDefToPreview );
		if ( !pItemData )
			return;

		m_pPaintButton->SetVisible( pItemData->GetCapabilities() & ITEM_CAP_PAINTABLE );
	}
	else
	{
		m_pPaintButton->SetVisible( false );
	}

	m_pPaintNameLabel->SetVisible( m_pPaintButton->IsVisible() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::UpdateNextStyleButton( void )
{
	if ( !m_pNextWeaponButton || !m_pNextStyleButton || !m_pPlayerModelPanel )
		return;

	if ( !m_pPlayerModelPanel->IsVisible() )
	{
		m_pNextStyleButton->SetVisible( false );
		m_pStyleNameLabel->SetVisible( false );
		return;
	}

	if ( m_pNextWeaponButton->IsVisible() )
	{
		m_pNextStyleButton->SetVisible( false );
		m_pStyleNameLabel->SetVisible( false );
		return;
	}

	CEconItemDefinition *pItemData = ItemSystem()->GetStaticDataForItemByDefIndex( m_iItemDefToPreview );
	if ( !pItemData )
		return;

	CEconItemView *pPreviewItemView = m_pItemFullImage->GetItem();
	if ( !pPreviewItemView )
		return;

	if ( !pItemData->GetNumStyles() )
	{
		m_pNextStyleButton->SetVisible( false );
		m_pStyleNameLabel->SetVisible( false );
		return;
	}

	// If we've made it this far we have styles and want to allow the user to adjust them,
	// so set our buttons to be visible.
	m_pNextStyleButton->SetVisible( true );

	if ( m_pStyleNameLabel )
	{
		m_pStyleNameLabel->SetVisible( true );
	}

	// If we don't have a style set on the preview item, set it to "0" for preview
	// purposes.
	style_index_t unStyle = pPreviewItemView->GetItemStyle();
	const CEconStyleInfo *pStyle = pPreviewItemView->GetStaticData()->GetStyleInfo( unStyle );
	if ( !pStyle )
	{
		unStyle = 0;

		pPreviewItemView->SetItemStyleOverride( unStyle );
		pStyle = pPreviewItemView->GetStaticData()->GetStyleInfo( unStyle );
	}

	m_pStyleNameLabel->SetText( pStyle->GetName() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::OnHideClassIconMouseover( void )
{
	if ( m_pClassIconMouseoverLabel )
	{
		m_pClassIconMouseoverLabel->SetVisible( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::OnShowClassIconMouseover( KeyValues *data )
{
	if ( m_pClassIconMouseoverLabel )
	{
		CEconItemDefinition *pItemData = ItemSystem()->GetStaticDataForItemByDefIndex( m_iItemDefToPreview );
		bool bIsABundle = pItemData ? (pItemData->GetBundleInfo() != NULL) : false;

		// Set the text to the correct string
		int iClass = data->GetInt( "class", 0 );
		if ( iClass >= P2BOT_PBODY && iClass <= P2BOT_ATLAS )
		{
			wchar_t wzLocalized[256];
			const char *pszLocString = bIsABundle ? "#Store_ClassImageMouseoverBundle" : "#Store_ClassImageMouseover";
			g_pVGuiLocalize->ConstructString( wzLocalized, sizeof( wzLocalized ), g_pVGuiLocalize->Find( pszLocString ), 1, g_pVGuiLocalize->Find( g_aPlayerClassNames[iClass] ) );
			m_pClassIconMouseoverLabel->SetText( wzLocalized );
		}
		else
		{
			const char *pszLocString = bIsABundle ? "#Store_ClassImageMouseoverAllBundle" : "#Store_ClassImageMouseoverAll";
			m_pClassIconMouseoverLabel->SetText( pszLocString );
		}

		m_pClassIconMouseoverLabel->SetVisible( true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::CycleStyle( void )
{
	if ( !m_pPlayerModelPanel )
		return;

	// Find and cycle the style based on the first item we're previewing that has
	// styles. If we are previewing multiple items at the same time where more than
	// one of them has styles, we'll only cycle through the names/options of the
	// first one in the list.
	CEconItemView *pPreviewItemView = NULL;

	CUtlVector<CEconItemView> &vecItems = m_pPlayerModelPanel->GetCarriedItems();
	FOR_EACH_VEC( vecItems, i )
	{
		if ( vecItems[i].GetStaticData()->GetNumStyles() &&
			(vecItems[i].GetFlags() & kEconItemFlagClient_Preview) )
		{
			pPreviewItemView = &vecItems[i];
			break;
		}
	}

	if ( !pPreviewItemView )
	{
		m_pNextStyleButton->SetVisible( false );
		m_pStyleNameLabel->SetVisible( false );
		return;
	}

	// Cycle.
	style_index_t unStyleCount = pPreviewItemView->GetStaticData()->GetNumStyles();
	Assert( unStyleCount >= 1 );

	style_index_t unStyle = pPreviewItemView->GetItemStyle();
	unStyle = (unStyle + 1) % unStyleCount;

	const CEconStyleInfo *pStyle = pPreviewItemView->GetStaticData()->GetStyleInfo( unStyle );
	Assert( pStyle);

	pPreviewItemView->SetItemStyleOverride( unStyle );

	m_pNextStyleButton->SetVisible( true );
	m_pStyleNameLabel->SetVisible( true );
	m_pStyleNameLabel->SetText( pStyle->GetName() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalStorePreviewItemPanel::CyclePaint( void )
{
	if ( !m_pPlayerModelPanel )
		return;

	/*
	// Find the next paint color.
	CEconItemSchema *pSchema = ItemSystem()->GetItemSchema();
	const CUtlMap<int, CEconItemDefinition, int> &mapDefs = pSchema->GetItemDefinitionMap();
	const CEconItemDefinition *pData = NULL;

	const CEconItemAttributeDefinition *pPaintAttrib = pSchema->GetAttributeDefinitionByName( "set item tint RGB" );

	int rgbVal = 0;
	int iteratorName = mapDefs.FirstInorder();
	while ( iteratorName != mapDefs.InvalidIndex() )
	{
		// Find the next sub
		int iIndex = mapDefs[iteratorName]->GetDefinitionIndex();
		if ( (rgbVal == 0) && (iIndex > m_iPaint) )
		{
			pData = mapDefs[iteratorName];

			const CUtlVector<static_attrib_t> &vecStaticAttribs = pData->GetStaticAttributes();
			FOR_EACH_VEC( vecStaticAttribs, i )
			{
				const static_attrib_t &attrib = vecStaticAttribs[i];
				CEconItemAttributeDefinition *pAttributeDef = ItemSystem()->GetStaticDataForAttributeByDefIndex( attrib.iDefIndex );
				if ( !pAttributeDef )
					continue;

				if ( pAttributeDef->GetDefinitionIndex() == pPaintAttrib->GetDefinitionIndex() )
				{
					rgbVal = (int) attrib.flForcedValue;
					m_iPaint = pData->GetDefinitionIndex();
					m_pPaintNameLabel->SetText( pData->GetItemBaseName() );
					break;
				}
			}
		}

		iteratorName = mapDefs.NextInorder( iteratorName );
	}

	if ( rgbVal == 0 )
	{
		m_iPaint = 0;
		m_pPaintNameLabel->SetText( "#Store_NoPaint" );
	}

	CUtlVector<CEconItemView> &items = m_pPlayerModelPanel->GetCarriedItems();
	for ( int i=0; i<items.Count(); ++i )
	{
		if ( items[i].GetStaticData()->GetCapabilities() & ITEM_CAP_PAINTABLE )
		{
			items[i].SetOrAddAttributeValueByName( "set item tint RGB", rgbVal );
		}
	}
	*/
}
