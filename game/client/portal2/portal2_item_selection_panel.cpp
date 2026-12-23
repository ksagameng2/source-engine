//========= Copyright © 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"
#include "portal2_item_selection_panel.h"
#include "vgui/isurface.h"
#include "c_portal_player.h"
#include "gamestringpool.h"
#include "iclientmode.h"
#include "econ_item_inventory.h"
#include "ienginevgui.h"
#include <vgui/ilocalize.h>
#include "vgui_controls/textimage.h"
#include "vgui_controls/checkbutton.h"
#include "vgui_controls/combobox.h"
#include "vgui/iinput.h"
#include "item_model_panel.h"
#include "econ_item_constants.h"
#include "portal_mp_gamerules.h"
#include "vgui_controls/scrollbarslider.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

const char *g_szEquipSlotHeader[LOADOUT_POSITION_COUNT] = 
{
	"#ItemSel_HEAD",		// LOADOUT_POSITION_HEAD,
	"#ItemSel_MISC",		// LOADOUT_POSITION_MISC,
	"#ItemSel_GESTURE",	// LOADOUT_POSITION_GESTURE,
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalItemSelectionPanel::CPortalItemSelectionPanel(Panel *parent, int iBot, int iSlot) : vgui::EditablePanel(parent, "ItemSelectionPanel")
{
	m_pItemContainer = vgui::SETUP_PANEL( new vgui::EditablePanel( this, "itemcontainer" ) );
	m_pItemContainerScroller = vgui::SETUP_PANEL( new vgui::ScrollableEditablePanel( this, m_pItemContainer, "itemcontainerscroller" ) );
	m_pButtonKV = NULL;
	m_pItemKV = NULL;
	m_pEquipLabelKV = NULL;
	m_pItemSlotLabel = NULL;
	m_pEquipYourClassLabel = NULL;
	m_pShowDuplicateItemsCheckbox = NULL;
	m_iBot = iBot;
	m_iSlot = iSlot;
	m_iSelected = 0;

	SetKeyBoardInputEnabled( true );
	SetMouseInputEnabled( true );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalItemSelectionPanel::~CPortalItemSelectionPanel()
{
	if ( m_pButtonKV )
	{
		m_pButtonKV->deleteThis();
		m_pButtonKV = NULL;
	}
	if ( m_pItemKV )
	{
		m_pItemKV->deleteThis();
		m_pItemKV = NULL;
	}
	if ( m_pEquipLabelKV )
	{
		m_pEquipLabelKV->deleteThis();
		m_pEquipLabelKV = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/UI/ItemSelectionPanel.res" );

	m_pItemSlotLabel = dynamic_cast<vgui::Label*>( FindChildByName("ItemSlotLabel") );
	m_pEquipYourClassLabel = dynamic_cast<vgui::Label*>( FindChildByName("ClassLabel") );
	m_pNoItemsToEquipLabel = dynamic_cast<vgui::Label*>( FindChildByName("NoItemsLabel") );

	m_pItemContainerScroller->GetScrollbar()->SetAutohideButtons( true );
	m_pItemContainerScroller->GetScrollbar()->SetAutohideSelf( true );

	m_pCurrentlyEquippedImage = dynamic_cast<vgui::ImagePanel*>( m_pItemContainer->FindChildByName("CurrentlyEquippedImage") );

	m_pShowDuplicateItemsCheckbox = dynamic_cast<vgui::CheckButton*>( FindChildByName("ShowDuplicateItemsCheckbox") );
	if ( m_pShowDuplicateItemsCheckbox )
	{
		m_pShowDuplicateItemsCheckbox->AddActionSignalTarget( this );
	}

	if ( m_iBot == P2BOT_PBODY )
	{
		SetDialogVariable( "botbeingequipped", g_pVGuiLocalize->Find( "#P2_Team_RedUpper" ) );
	}
	else
	{
		SetDialogVariable( "botbeingequipped", g_pVGuiLocalize->Find( "#P2_Team_BlueUpper" ) );
	}

	if ( m_pItemSlotLabel )
	{
		m_pItemSlotLabel->SetText( g_szEquipSlotHeader[m_iSlot] );
	}

	UpdateModelPanels();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	KeyValues *pItemKV = inResourceData->FindKey( "buttonskv" );
	if ( pItemKV )
	{
		if ( m_pButtonKV )
		{
			m_pButtonKV->deleteThis();
		}
		m_pButtonKV = new KeyValues("buttonkv");
		pItemKV->CopySubkeys( m_pButtonKV );
	}

	pItemKV = inResourceData->FindKey( "itemskv" );
	if ( pItemKV )
	{
		if ( m_pItemKV )
		{
			m_pItemKV->deleteThis();
		}
		m_pItemKV = new KeyValues("itemkv");
		pItemKV->CopySubkeys( m_pItemKV );
	}

	pItemKV = inResourceData->FindKey( "EquippedLabelKV" );
	if ( pItemKV )
	{
		if ( m_pEquipLabelKV )
		{
			m_pEquipLabelKV->deleteThis();
		}
		m_pEquipLabelKV = new KeyValues("equiplabelkv");
		pItemKV->CopySubkeys( m_pEquipLabelKV );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::PerformLayout( void ) 
{
	BaseClass::PerformLayout();

	// Need to lay these out before we start making item panels inside them
	m_pItemContainer->InvalidateLayout( true );
	m_pItemContainerScroller->InvalidateLayout( true );

	// Figure out how tall the container needs to be
	int iContainerH = 0;	
	for ( int i = 0; i < m_vecItemPanels.Count(); i++ )
	{
		if ( m_pItemKV )
		{
			m_vecItemPanels[i]->ApplySettings( m_pItemKV );
			m_vecItemPanels[i]->InvalidateLayout();
		} 

		iContainerH += m_iItemPanelYDelta;
		iContainerH += m_vecItemPanels[i]->GetTall();
	}
	m_pItemContainer->SetSize( m_pItemContainer->GetWide(), iContainerH );
	m_pItemContainer->InvalidateLayout( true );

	// Position the item panels
	int iYPos = 0;
	for ( int i = 0; i < m_vecItemPanels.Count(); i++ )
	{
		m_vecItemPanels[i]->InvalidateLayout( true );
		m_vecItemPanels[i]->SetPos( m_iItemPanelXPos, iYPos );
		iYPos += m_vecItemPanels[i]->GetTall();
	}

	// Position the equip buttons
	for ( int i = 0; i < m_vecEquipButtons.Count(); i++ )
	{
		if ( m_pButtonKV )
		{
			m_vecEquipButtons[i]->ApplySettings( m_pButtonKV );
			m_vecEquipButtons[i]->PerformLayout();
		}

		int iX,iY;
		m_vecItemPanels[i]->GetPos( iX, iY );
		iY += ((m_vecItemPanels[i]->GetTall() - m_vecEquipButtons[0]->GetTall()) * 0.5);
		m_vecEquipButtons[i]->SetPos( m_iButtonXPos, iY );
	}

	// Position the currently equipped label
	if ( m_pCurrentlyEquippedImage )
	{
		m_pCurrentlyEquippedImage->SetVisible( false );

		for ( int i = 0; i < m_vecItemPanels.Count(); i++ )
		{
			CEconItemView *pCurItemData = PortalInventoryManager()->GetItemInLoadoutForClass( m_iBot, m_iSlot );
			bool bMatch = false;

			if ( pCurItemData )
			{
				if ( m_vecItemPanels[i]->GetItem() )
				{
					bMatch = (pCurItemData->GetItemID() == m_vecItemPanels[i]->GetItem()->GetItemID());
				}
				else
				{
					bMatch = !pCurItemData->IsValid();
				}

				if ( bMatch )
				{
					int iX, iY;
					m_vecEquipButtons[i]->GetPos( iX, iY );
					m_pCurrentlyEquippedImage->SetPos( iX - m_pCurrentlyEquippedImage->GetWide(), iY );
					m_pCurrentlyEquippedImage->SetVisible( true );

					m_vecEquipButtons[i]->SetText( "#P2Econ_Keep" );
					break;
				}
			}
		}
	}

	// Now that the container has been sized, tell the scroller to re-evaluate
	m_pItemContainerScroller->InvalidateLayout();

	// Force the class label to layout & resize, so we can align our title
	if ( m_pEquipYourClassLabel && m_pItemSlotLabel )
	{
		m_pEquipYourClassLabel->InvalidateLayout( true );
		m_pEquipYourClassLabel->SizeToContents();
		int iXPos, iYPos;
		m_pEquipYourClassLabel->GetPos( iXPos, iYPos );
		iXPos += m_pEquipYourClassLabel->GetWide();
		m_pItemSlotLabel->SetPos( iXPos, iYPos );
		//m_pEquipYourClassLabel->SetPos( iXPos, iYPos - m_pEquipYourClassLabel->GetTall() );
	}

	CExButton *pBackButton = dynamic_cast<CExButton*>( FindChildByName( "BackButton" ) );
	int iWide, iTall, iContentWide, iContentTall;
	pBackButton->GetSize( iWide, iTall );
	pBackButton->GetContentSize( iContentWide, iContentTall );

	if ( iContentWide > iWide )
	{
		pBackButton->SizeToContents();
		pBackButton->SetTall( iTall );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::OnCommand( const char *command )
{
	if ( !Q_strnicmp( command, "back", 4 ) )
	{
		m_iSelected = 0;
		OnClose();
	}
	else if ( !Q_stricmp( command, "vguicancel" ) )
	{
		m_iSelected = 0;
		OnClose();
	}
	else if ( !Q_strnicmp( command, "item", 4 ) )
	{
		const char *pszNum = command+4;
		if ( pszNum && pszNum[0] )
		{
			int iWpn = atoi(pszNum);
			if ( iWpn >= 0 && iWpn < m_vecEquipButtons.Count() )
			{
				m_iSelected = iWpn+1;
				OnClose();
			}
		}
	}
	else
	{
		engine->ClientCmd( const_cast<char *>( command ) );
	}

	BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::OnButtonChecked( KeyValues *pData )
{
	Panel *pPanel = reinterpret_cast<vgui::Panel *>( pData->GetPtr("panel") );

	if ( pPanel == m_pShowDuplicateItemsCheckbox )
	{
		UpdateModelPanels();
		InvalidateLayout();
		Repaint();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::OnClose( void )
{
	if ( m_iSelected <= 0 )
	{
		PostMessage( GetParent(), new KeyValues("SelectionReturned", "itemindex", -1 ) );
	}
	else 
	{
		CEconItemView *pItemData = m_vecItemPanels[m_iSelected-1]->GetItem();
		if ( pItemData && pItemData->IsValid() )
		{
			PostMessage( GetParent(), new KeyValues("SelectionReturned", "itemindexhigh", pItemData->GetItemIDHigh(), "itemindexlow", pItemData->GetItemIDLow() ) );
		}
		else
		{
			PostMessage( GetParent(), new KeyValues("SelectionReturned", "itemindex", 0 ) );
		}
	}

	BaseClass::OnClose();

	// Delete ourself now that we're done
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Helper classes/functions for CPortalItemSelectionPanel::UpdateModelPanels().
//-----------------------------------------------------------------------------
static void SetItemToPanelInternal( CPortalItemSelectionPanel *pPanel, CEconItemView *pItem, int &out_iButton )
{
	pPanel->SetButtonToItem( out_iButton, pItem );
	++out_iButton;
}

// Used to sort/verify uniqueness of user-facing items.
struct RarityEconIdKey
{
	int m_iQualitySort;
	item_definition_index_t m_defIndex;

	RarityEconIdKey ( )
		: m_iQualitySort( -1 )
		, m_defIndex( (item_definition_index_t)-1 )
	{
		//
	}

	RarityEconIdKey ( int iQuality, item_definition_index_t defIndex )
		: m_iQualitySort( EconQuality_GetRarityScore( EEconItemQuality(iQuality) ) )
		, m_defIndex( defIndex )
	{
		//
	}

	bool operator< ( const RarityEconIdKey& rhs ) const
	{
		return m_defIndex < rhs.m_defIndex
			|| m_iQualitySort < rhs.m_iQualitySort;
	}
};

static int SortRarityEconIdKeys ( CEconItemView *const *a, CEconItemView *const *b )
{
	Assert( a );
	Assert( *a );
	Assert( b );
	Assert( *b );

	if ( (*a)->GetItemIndex() < (*b)->GetItemIndex() ||
		 EconQuality_GetRarityScore( EEconItemQuality((*a)->GetItemQuality()) ) < EconQuality_GetRarityScore( EEconItemQuality((*b)->GetItemQuality()) ) ||
		 (*a)->GetItemLevel() < (*b)->GetItemLevel() )
	{
		return -1;
	}

	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: figure out what items should be displayed to the user for a specific
//			loadout and what order they should appear in.
//-----------------------------------------------------------------------------
#ifdef DEBUG
ConVar tf_loadout_show_equipped_item_first( "tf_loadout_show_equipped_item_first", "1", FCVAR_ARCHIVE );
#endif // DEBUG

void CPortalItemSelectionPanel::UpdateModelPanels( void )
{
	// Do we want to list duplicate items, ie., two hats of the same quality that differ only in level?
	const bool bShowDuplicateItems = m_pShowDuplicateItemsCheckbox
								   ? m_pShowDuplicateItemsCheckbox->IsSelected()
								   : false;
	
	// Where do we want our equipped item to show? Inline, or always at the head of the list?
	const bool bShowEquippedItemFirst =
#ifdef DEBUG
		tf_loadout_show_equipped_item_first.GetBool();
#else
		true;
#endif

	// Clean up any existing item panels we may have from a previous sort.
	Assert( m_vecItemPanels.Count() == m_vecEquipButtons.Count() );
	FOR_EACH_VEC( m_vecItemPanels, i )
	{
		m_vecItemPanels[i]->MarkForDeletion();
		m_vecEquipButtons[i]->MarkForDeletion();
	}
	m_vecItemPanels.RemoveAll();
	m_vecEquipButtons.RemoveAll();

	// To start with, generate a list of all items that we want to take up slots. We'll sort this at
	// the end.
	CUtlVector<CEconItemView*> vecItems;
	int iNumItems = PortalInventoryManager()->GetAllUsableItemsForSlot( m_iBot, m_iSlot, &vecItems );

	CEconItemView *pEquippedItem = NULL;
	CUtlVector<CEconItemView*> vecDisplayItems;

	CUtlMap<RarityEconIdKey, CEconItemView *> mapHighestLevel;
	SetDefLessFunc( mapHighestLevel );

	for ( int i = 0; i < iNumItems; i++ )
	{
		CEconItemView *pItem = vecItems[i];
		CEconItem *pSOCData = pItem->GetSOCData();
		
		// Track whether this is our currently-equipped item.
		CEconItemView *pCurItemData = PortalInventoryManager()->GetItemInLoadoutForClass( m_iBot, m_iSlot );
		if ( pCurItemData->GetItemID() == pItem->GetItemID() )
		{
			pEquippedItem = pItem;
		}

		// If we're listing *all* items, including duplicates, we just add everything to the list at once and
		// move on. We still do the above equipped-item specialcasing.
		if ( bShowDuplicateItems )
		{
			vecDisplayItems.AddToTail( pItem );
			continue;
		}

		// Has this item been modified by the user in some way? If so, always list.
		int iRGB = pItem->GetModifiedRGBValue();
		bool bHasCustomTexture = pItem->GetCustomUserTextureID() != 0;
		bool bHasCustomName = pSOCData && pSOCData->GetCustomName() != NULL;
		bool bHasCustomDesc = pSOCData && pSOCData->GetCustomDesc() != NULL;
		bool bIsCustomized = iRGB != 0 || bHasCustomTexture || bHasCustomName || bHasCustomDesc;

		if ( bIsCustomized )
		{
			vecDisplayItems.AddToTail( pItem );
			continue;
		}

		// Throw this item into the running map of the highest level item of this type we've seen so far.
		// "Of this type" means "has a matching rarity and item definition index", so uniques will be sorted
		// differently from unusuals, but both will show their highest-level item.
		RarityEconIdKey keyEconId( pItem->GetItemQuality(), pItem->GetItemIndex() );
		int iIndex = mapHighestLevel.Find( keyEconId );
		if ( iIndex == mapHighestLevel.InvalidIndex() || pItem->GetItemLevel() > mapHighestLevel[iIndex]->GetItemLevel() )
		{
			mapHighestLevel.InsertOrReplace( keyEconId, pItem );
		}
	}

	// Take the resulting list of items we've force-added and items we've taken the highest-level representative
	// from and put them all into our unsorted display list.
	FOR_EACH_MAP( mapHighestLevel, i )
	{
		vecDisplayItems.AddToTail( mapHighestLevel[i] );
	}

	// Always leave a base item in the list. We don't have to worry about level changes or other weird overlaps
	// for base weapons.
	CEconItemView *pBaseItem = PortalInventoryManager()->GetBaseItemForClass( m_iBot, m_iSlot );
	if ( pBaseItem && pBaseItem->IsValid() )
	{
		vecDisplayItems.AddToTail( pBaseItem );
	}

	// If the equipped item is in the list, remove it if we're going to manually add it at the top of the display
	// list later. We add it to the list above and remove it here to make sure that we don't get weird effects
	// when the equipped item would be the highest level example of an item, etc.
	if ( pEquippedItem )
	{
		if ( bShowEquippedItemFirst )
		{
			vecDisplayItems.FindAndFastRemove( pEquippedItem );
		}
		// Special case adding our equipped item even if it doesn't meet the ordinary display criteria. It might
		// not be the highest level or rarity, but the user equipped it somehow so make sure it shows up.
		else if ( vecDisplayItems.Find( pEquippedItem ) == -1 )
		{
			vecDisplayItems.AddToTail( pEquippedItem );
		}
	}

	// Remove duplicates and sort to put it into the order they'll be displayed to the user.
	vecDisplayItems.Sort( &SortRarityEconIdKeys );
	
	// Finally display to the user.
	int iButton = 0;
	if ( pEquippedItem && bShowEquippedItemFirst )
	{
		SetItemToPanelInternal( this, pEquippedItem, iButton );
	}

	FOR_EACH_VEC( vecDisplayItems, i )
	{
		SetItemToPanelInternal( this, vecDisplayItems[i], iButton );
	}

	// If the loadout slot is one that players can have empty, put a "nothing" entry in the list. This doesn't
	// need to be sorted because it will always be the last option displayed.
	if ( !SlotContainsBaseItems( m_iSlot ) )
	{
		SetItemToPanelInternal( this, NULL, iButton );
	}

	if ( m_pNoItemsToEquipLabel )
	{
		m_pNoItemsToEquipLabel->SetVisible( iButton == 0 );
	}

	if ( m_pItemContainerScroller )
	{
		m_pItemContainerScroller->InvalidateLayout( true );
		m_pItemContainerScroller->GetScrollbar()->SetVisible( true );//m_pItemContainerScroller->GetScrollbar()->GetSlider()->IsSliderVisible() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalItemSelectionPanel::SetButtonToItem( int iButton, CEconItemView *pItem )
{
	CItemModelPanel *pItemPanel;
	if ( iButton < m_vecItemPanels.Count() )
	{
		pItemPanel = m_vecItemPanels[iButton];
	}
	else
	{
		const char *pszCommand = VarArgs("itempanel%d",iButton);
		pItemPanel = new CItemModelPanel( m_pItemContainer, pszCommand );
		if ( m_pItemKV )
		{
			pItemPanel->ApplySettings( m_pItemKV );
		} 
		pItemPanel->MakeReadyForUse();
		m_vecItemPanels.AddToTail( pItemPanel );

		pszCommand = VarArgs("item%d",iButton);
		CExButton *pEquipButton = vgui::SETUP_PANEL( new CExButton( m_pItemContainer, pszCommand, pszCommand, this, pszCommand ) );
		m_vecEquipButtons.AddToTail( pEquipButton );
	}

	pItemPanel->SetNoItemText( "#P2Econ_SelectNoItemSlot" );
	pItemPanel->SetItem( pItem );
}

