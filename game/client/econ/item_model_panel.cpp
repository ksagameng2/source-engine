//========= Copyright � 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "cbase.h"
#include "vgui/iinput.h"
#include <vgui/ivgui.h>
#include <vgui/ischeme.h>
#include "item_model_panel.h"
#include "iclientmode.h"
#include "baseviewport.h"
#include "econ_entity.h"
#include "gamestringpool.h"
#include "vgui_controls/textimage.h"
#include "vgui_controls/label.h"
#include "vgui_controls/button.h"
#include "econ_item_system.h"
#include "ienginevgui.h"
#include "vguimatsurface/imatsystemsurface.h"
#include "renderparm.h"
#include "vgui_controls/scalableimagepanel.h"
#include "engine/ienginesound.h"
#include "econ/tool_items/tool_items.h"
#include "econ_item_description.h"
#include "econ_item_tools.h"
#include "tool_items/custom_texture_cache.h"

#ifdef TF_CLIENT_DLL
#include "tf_shareddefs.h"
#endif // TF_CLIENT_DLL

/// Icon to show the paint swatch, or custom image, whichever has been applied
class CItemMaterialCustomizationIconPanel : public vgui::Panel {
	DECLARE_CLASS_SIMPLE( CItemMaterialCustomizationIconPanel, vgui::Panel );
public:
	CItemMaterialCustomizationIconPanel( vgui::Panel *pParent, const char *pName ) : BaseClass( pParent, pName )
	{
		m_iPaintSplat = -1;
	}

	virtual ~CItemMaterialCustomizationIconPanel()
	{
		if ( vgui::surface() )
		{
			if ( m_iPaintSplat != -1 )
			{
				vgui::surface()->DestroyTextureID( m_iPaintSplat );
				m_iPaintSplat = -1;
			}
		}
	}

	int m_iPaintSplat;

	/// UGC file of custom texture we are using.  0 in the more common case of none.
	uint64 m_hUGCId;

	/// Paint color. 
	CUtlVector<Color> m_colPaintColors;

	/// Custom painting
	virtual void PaintBackground( void )
	{
		// Draw custom texture, if we have one
		if ( m_hUGCId != 0 )
		{
			// Request it from the cache, and get filename, if it's downloaded
			// and ready
			int iCustomTexture = GetCustomTextureGuiHandle( m_hUGCId );
			if ( iCustomTexture != 0 )
			{
				surface()->DrawSetTexture( iCustomTexture );
				DrawQuad( 0, 1 );
				surface()->DrawSetColor(COLOR_WHITE);
			}
		}

		for ( int i = 0; i < m_colPaintColors.Count(); i++ )
		{
			const Color& c = m_colPaintColors[i];

			if ( m_iPaintSplat == -1 )
			{
				m_iPaintSplat = surface()->CreateNewTextureID();
				surface()->DrawSetTextureFile( m_iPaintSplat, "vgui/backpack_jewel_paint_splatter", true, false);
			}
			surface()->DrawSetTexture( m_iPaintSplat );
			surface()->DrawSetColor( c.r(), c.g(), c.b(), GetAlpha() );
			DrawQuad( i, m_colPaintColors.Count() );
			surface()->DrawSetColor(COLOR_WHITE);
		}

		// Clean up
		vgui::surface()->DrawSetTexture(0);
	}

	// Draw a quad that fills our extents
	void DrawQuad( int iSubtileIndex, int iSubtileCount )
	{
		int iWide, iTall;
		GetSize( iWide, iTall );

		// All of this math is to accomplish the following: allow us to split our single "icon"
		// into some number of equivalent columns. Then take each column and angle the divider so
		// it goes from the left image to the right image:
		//
		//			+-----+-----+				+------+----+
		//			|	  |     |				|     /		|
		//			|	  |	    |				|     |		|
		//			|	  |	    |				|	  /		|
		//			+-----+-----+				+--- +------+
		//
		// ...because the angle is prettier than a straight vertical cut.
		//
		// My hope is that this code is so awful I'm never allowed to write UI code again.
		float fXScale   = 1.0f / (float)iSubtileCount,
			  fXOffsetL = (float)iSubtileIndex * fXScale,
			  fXOffsetR = (float)(iSubtileIndex + 1) * fXScale,
			  fXUpperLowerOffset = fXScale * 0.65f;

		// We shift our coordinates on the top slightly to the right (by fXUpperLowerOffset) and on
		// the bottom slightly to the left (also by fXUpperLowerOffset). The far left side can't move
		// away from 0 and the far right side can't move away from 1, so the edge case handling makes
		// this look uglier than it really is.
		float fXUL = iSubtileIndex == 0 ? fXOffsetL : fXOffsetL + fXUpperLowerOffset,
			  fXUR = iSubtileIndex == iSubtileCount - 1 ? fXOffsetR : fXOffsetR + fXUpperLowerOffset,
			  fXBL = iSubtileIndex == 0 ? fXOffsetL : fXOffsetL - fXUpperLowerOffset,
			  fXBR = iSubtileIndex == iSubtileCount - 1 ? fXOffsetR : fXOffsetR - fXUpperLowerOffset;

		Vector2D uv11( fXUL, 0.0f );
		Vector2D uv21( fXUR, 0.0f );
		Vector2D uv22( fXBR, 1.0f );
		Vector2D uv12( fXBL, 1.0f );

		vgui::Vertex_t verts[4];
		verts[0].Init( Vector2D( iWide * fXUL,	0 ),	 uv11 );
		verts[1].Init( Vector2D( iWide * fXUR, 0 ),	 uv21 );
		verts[2].Init( Vector2D( iWide * fXBR, iTall ), uv22 );
		verts[3].Init( Vector2D( iWide * fXBL,	iTall ), uv12  );

		vgui::surface()->DrawTexturedPolygon( 4, verts );	

	}
};

DECLARE_BUILD_FACTORY( CItemModelPanel );
DECLARE_BUILD_FACTORY( CEmbeddedItemModelPanel );
DECLARE_BUILD_FACTORY( CItemMaterialCustomizationIconPanel );

int g_iNextCacheToUse = 0;

item_model_cache_t g_ItemModelImageCache[ITEM_MODEL_IMAGE_CACHE_SIZE];

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEmbeddedItemModelPanel::CEmbeddedItemModelPanel( vgui::Panel *pParent, const char *pName ) : BaseClass( pParent, pName )
{
	m_bUseItemRenderTarget = false;
	m_bForceUseModel = false;
	m_pOuterPanel = NULL;
	m_pItem = NULL;
	m_iTextureID = -1;
	m_iOverlayTextureIDs.SetLessFunc( DefLessFunc(int) );
	m_iOverlayTextureIDs.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEmbeddedItemModelPanel::SetItem( CEconItemView *pItem ) 
{ 
	m_iTextureID = -1; 
	m_iOverlayTextureIDs.Purge();
	m_pItem = pItem; 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEmbeddedItemModelPanel::Paint( void )
{
	if ( !m_pOuterPanel && !m_pItem )
		return;
	if ( m_pOuterPanel->ModelIsHidden() )
	{
		BaseClass::Paint();
		return;
	}

	CEconItemView *pItem = m_pItem;
	if ( m_pOuterPanel )
	{
		pItem = m_pOuterPanel->GetItem();
	}
	if ( !pItem )
		return;

	CMatRenderContextPtr pRenderContext( materials );

	int iWidth = GetWide();
	int iHeight = GetTall();
	float flTexW = 1.0;
	float flTexH = 1.0;
	float flTexX = 0.0;
	float flTexY = 0.0;
	int x = 0;
	int y = 0;

	// First, try and use the inventory image instead of the model.
	IMaterial *pMaterial = NULL;
	IMaterial *pOverlayMaterial = NULL;
	const char *pszInventoryImage = pItem->GetInventoryImage();
	if ( pszInventoryImage && !m_bForceUseModel )
	{
		// Look up the material (use the large one if we've been told to)
		if ( m_iInventoryImageType == IMAGETYPE_MAP_SINGLE_LARGE )
		{
			pMaterial = g_pMaterialSystem->FindMaterial( CFmtStr("%s_large_single",pszInventoryImage).Access(), TEXTURE_GROUP_VGUI );
		}
		else if ( m_iInventoryImageType == IMAGETYPE_LARGE )
		{
			pMaterial = g_pMaterialSystem->FindMaterial( CFmtStr("%s_large",pszInventoryImage).Access(), TEXTURE_GROUP_VGUI );
		}
		else if ( m_iInventoryImageType == IMAGETYPE_SMALL )
		{
			pMaterial = g_pMaterialSystem->FindMaterial( pszInventoryImage, TEXTURE_GROUP_VGUI );
		}

		int iCenter[2];
		iCenter[0] = x + (iWidth * 0.5);
		iCenter[1] = y + (iHeight * 0.5);

		// Maintain image aspect ratios. Fit to height.
		int iPosition[2];
		int iSize[2];
		pItem->GetInventoryImageData( iPosition, iSize );
		if ( m_bForceSquareImage )
		{
			iSize[0] = max( iSize[0], iSize[1] );
			iSize[1] = iSize[0];
		}
		if ( !iSize[0] && !iSize[1] )
		{
			iSize[0] = pMaterial->GetMappingWidth();
			iSize[1] = pMaterial->GetMappingHeight();
		}
		else
		{
			if ( m_iInventoryImageType != IMAGETYPE_SMALL )
			{
				// Normal is 128*128, large is 512x512
				iSize[0] *= 4;
				iSize[1] *= 4;
			}

			flTexW = ((float)iSize[0] / (float)pMaterial->GetMappingWidth());
			flTexH = ((float)iSize[1] / (float)pMaterial->GetMappingHeight());
			flTexX = ( 1.0 - flTexW ) * 0.5;
			flTexY = ( 1.0 - flTexH ) * 0.5;
		}
		if ( iPosition[0] || iPosition[1] )
		{
			x += XRES(iPosition[0]);
			y += YRES(iPosition[1]);
		}

		float flRatio = ((float)iSize[0] / (float)iSize[1]);
		if ( flRatio != ((float)iWidth / (float)iHeight) )
		{
			// Fit to the height
			int iCenter = x + (iWidth * 0.5);
			iWidth = iHeight * flRatio;
			x = iCenter - (iWidth * 0.5);
		}
	}

	if ( !pMaterial )
	{
		// If it's in our image cache, just use the current render target
		for ( int i = 0; i < ITEM_MODEL_IMAGE_CACHE_SIZE; i++ )
		{
			bool bMatch = ( ( g_ItemModelImageCache[i].iItemID > 0 && g_ItemModelImageCache[i].iItemID == pItem->GetItemID() ) ||
							( g_ItemModelImageCache[i].iItemID == 0 && g_ItemModelImageCache[i].iItemDefinitionIndex == pItem->GetItemIndex() ) );
			bMatch = bMatch ? (iWidth == g_ItemModelImageCache[i].iWidth && iHeight == g_ItemModelImageCache[i].iHeight) : false;
			if ( bMatch && g_ItemModelImageCache[i].pMaterial )
			{
				pMaterial = g_ItemModelImageCache[i].pMaterial;
				flTexW = ((float)iWidth / (float)pMaterial->GetMappingWidth());
				flTexH = ((float)iHeight / (float)pMaterial->GetMappingHeight());
				break;
			}
		}
	}

	if ( pMaterial )
	{
		// Reload our texture, if we need to
		if ( m_iTextureID == -1 ) 
		{
			m_iTextureID = vgui::surface()->DrawGetTextureId( pMaterial->GetName() );

			// If we didn't find it, create a new one
			if ( m_iTextureID == -1 )
			{
				m_iTextureID = vgui::surface()->CreateNewTextureID();	
				g_pMatSystemSurface->DrawSetTextureMaterial( m_iTextureID, pMaterial );
			}
		}

		surface()->DrawSetTexture( m_iTextureID );

		/*
		// drop shadow
		static int kShadowOffsetX = 4;
		static int kShadowOffsetY = 8;
		static int kAlpha = 196;
		surface()->DrawSetColor( 0, 0, 0, kAlpha );
		surface()->DrawTexturedSubRect( x + kShadowOffsetX, y + kShadowOffsetY, x + kShadowOffsetX + iWidth, y + kShadowOffsetY + iHeight, flTexX, flTexY, flTexX + flTexW, flTexY + flTexH );
		*/

		if ( m_pOuterPanel->IsGreyedOut() )
		{ 
			surface()->DrawSetColor( 96, 96, 96, 255 );
		}
		else
		{
			surface()->DrawSetColor( 255, 255, 255, 255 );
		}
		surface()->DrawTexturedSubRect( x, y, x + iWidth, y + iHeight, flTexX, flTexY, flTexX + flTexW, flTexY + flTexH );

		// Draw the overlay image now, and tint it by the tint attribute (if we have one)
		for ( int i=0; i<pItem->GetInventoryOverlayImageCount(); i++ )
		{
			const char *pszInventoryOverlayImage = pItem->GetInventoryOverlayImage( i );

			// Look up the material (use the large one if we've been told to)
			if ( m_iInventoryImageType == IMAGETYPE_MAP_SINGLE_LARGE )
			{
				pOverlayMaterial = pszInventoryOverlayImage ? g_pMaterialSystem->FindMaterial( CFmtStr("%s_large_single",pszInventoryOverlayImage).Access(), TEXTURE_GROUP_VGUI ) : NULL;
			}
			else if ( m_iInventoryImageType == IMAGETYPE_LARGE )
			{
				pOverlayMaterial = pszInventoryOverlayImage ? g_pMaterialSystem->FindMaterial( CFmtStr("%s_large",pszInventoryOverlayImage).Access(), TEXTURE_GROUP_VGUI ) : NULL;
			}
			else if ( m_iInventoryImageType == IMAGETYPE_SMALL )
			{
				pOverlayMaterial = pszInventoryOverlayImage ? g_pMaterialSystem->FindMaterial( pszInventoryOverlayImage, TEXTURE_GROUP_VGUI ) : NULL;
			}

			if ( !pOverlayMaterial )
				continue;

			int iTextureIDIdx = m_iOverlayTextureIDs.Find(i);
			if ( (iTextureIDIdx == m_iOverlayTextureIDs.InvalidIndex()
				|| m_iOverlayTextureIDs[iTextureIDIdx] == -1 ) )
			{
				int iTextureID = vgui::surface()->DrawGetTextureId( pOverlayMaterial->GetName() );

				// If we didn't find it, create a new one
				if ( iTextureID == -1 )
				{
					iTextureID = vgui::surface()->CreateNewTextureID();	
					g_pMatSystemSurface->DrawSetTextureMaterial( iTextureID, pOverlayMaterial );
				}

				m_iOverlayTextureIDs.Insert( i, iTextureID );
			}

			surface()->DrawSetTexture( m_iOverlayTextureIDs[m_iOverlayTextureIDs.Find( i )] );

			int iRGB = pItem->GetModifiedRGBValue( i == 0 );
			Color col;
			col.SetColor( clamp( (iRGB & 0xFF0000) >> 16, 0, 255 ), clamp( (iRGB & 0xFF00) >> 8, 0, 255 ), clamp( (iRGB & 0xFF), 0, 255 ), 255 );
			surface()->DrawSetColor( col );

			surface()->DrawTexturedSubRect( x, y, x + iWidth, y + iHeight, flTexX, flTexY, flTexX + flTexW, flTexY + flTexH );
		}

		return;
	}

	// Turn off depth-write to dest alpha so that we get white there instead.  The code that uses
	// the render target needs a mask of where stuff was rendered.
	pRenderContext->SetIntRenderingParameter( INT_RENDERPARM_WRITE_DEPTH_TO_DESTALPHA, false );

	if ( m_bUseItemRenderTarget )
	{
		g_iNextCacheToUse = (g_iNextCacheToUse < (ITEM_MODEL_IMAGE_CACHE_SIZE-1)) ? g_iNextCacheToUse+1 : 0;
		g_pMatSystemSurface->Set3DPaintTempRenderTarget( CFmtStr("_rt_ItemModelPanel%d",g_iNextCacheToUse).Access() );

		g_ItemModelImageCache[g_iNextCacheToUse].iItemID = pItem ? pItem->GetItemID() : 0;
		g_ItemModelImageCache[g_iNextCacheToUse].iItemDefinitionIndex = pItem ? pItem->GetItemIndex() : INVALID_ITEM_INDEX;
		g_ItemModelImageCache[g_iNextCacheToUse].iWidth = iWidth;
		g_ItemModelImageCache[g_iNextCacheToUse].iHeight = iHeight;

		if ( !g_ItemModelImageCache[g_iNextCacheToUse].pMaterial && g_pMaterialSystem )
		{
			KeyValues *pVMTKeyValues = new KeyValues( "UnlitGeneric" );
			pVMTKeyValues->SetString( "$basetexture", CFmtStr("_rt_ItemModelPanel%d",g_iNextCacheToUse).Access() );
			pVMTKeyValues->SetInt( "$translucent", 1 );
			pVMTKeyValues->SetInt( "$ignorez", 1 );
			g_ItemModelImageCache[g_iNextCacheToUse].pMaterial = g_pMaterialSystem->FindProceduralMaterial( CFmtStr("_rt_ItemModelPanel%d",g_iNextCacheToUse).Access(), TEXTURE_GROUP_OTHER, pVMTKeyValues );
		}
	}

	BaseClass::Paint();

	if ( m_bUseItemRenderTarget )
	{
		g_pMatSystemSurface->Reset3DPaintTempRenderTarget();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CItemModelPanel::CItemModelPanel( vgui::Panel *parent, const char *name ) : vgui::EditablePanel( parent, name )
{
	m_pModelPanel = NULL;
	m_pItemNameLabel = NULL;
	m_pPaintIcon = NULL;
	m_pTF2Icon = NULL;
	m_pItemAttribLabel = NULL;
	m_pItemEquippedLabel = NULL;
	m_pItemQuantityLabel = NULL;
//	m_ItemData = NULL;

	m_pFontNameSmallest = vgui::INVALID_FONT;
	m_pFontNameSmall = vgui::INVALID_FONT;
	m_pFontNameLarge = vgui::INVALID_FONT;
	m_pFontAttribSmallest = vgui::INVALID_FONT;
	m_pFontAttribSmall = vgui::INVALID_FONT;
	m_pFontAttribLarge = vgui::INVALID_FONT;

	m_pszNoItemText = NULL;
	m_pwcNoItemText = NULL;
	m_pwcNoItemAttrib = NULL;
	REGISTER_COLOR_AS_OVERRIDABLE( m_NoItemTextColor, "noitem_textcolor" );

	m_bClickable = false;
	m_bMouseOver = false;
	m_bSelected = false;
	m_bShowEquipped = false;
	m_bForceShowEquipped = false;
	m_bShowQuantity = false;
	m_pszGreyedOutReason = NULL;
	m_bShowGreyedOutTooltip = false;
	m_bShouldSendPanelEnterExits = false;
	m_bContainedItem = false;
	m_bShowOthersGiftWrappedItems = false;

	m_pContainedItemPanel = NULL;

	SetActAsButton( false, false );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CItemModelPanel::~CItemModelPanel( void )
{
	CleanupNoItemWChars();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	// These pointers must be zeroed here because their memory may be freed
	// by LoadControlSettings *and* if they remain non-zero they may be dereferenced
	// before LoadControlSettings returns. This causes reliable crashes if you
	// go to the store, shop, change resolutions, then return to the store -- and
	// if you use pageheap/AppVerifier.
	// This set of pointers is simply the set of pointers that are initialized after
	// LoadControlSettings.
	m_pModelPanel = 0;
	m_pItemNameLabel = 0;
	m_pItemAttribLabel = 0;
	m_pItemEquippedLabel = 0;
	m_pItemQuantityLabel = 0;
	m_pPaintIcon = 0;
	m_pTF2Icon = 0;
	m_pFontNameSmallest = 0;
	m_pFontNameSmall = 0;
	m_pFontNameLarge = 0;
	m_pFontAttribSmallest = 0;
	m_pFontAttribSmall = 0;
	m_pFontAttribLarge = 0;
	m_pContainedItemPanel = 0;

	LoadControlSettings( "Resource/UI/econ/ItemModelPanel.res" );
	m_pModelPanel = dynamic_cast<CEmbeddedItemModelPanel*>( FindChildByName("itemmodelpanel") );
	m_pItemNameLabel = dynamic_cast<CExLabel*>( FindChildByName("namelabel") );
	m_pItemAttribLabel = dynamic_cast<vgui::Label*>( FindChildByName("attriblabel") );
	m_pItemEquippedLabel = dynamic_cast<vgui::Label*>( FindChildByName("equippedlabel") );
	m_pItemQuantityLabel = dynamic_cast<vgui::Label*>( FindChildByName("quantitylabel") );
	if ( m_pItemEquippedLabel )
	{
		m_pItemEquippedLabel->SetKeyBoardInputEnabled( false );
		m_pItemEquippedLabel->SetMouseInputEnabled( false );
	}
	if ( m_pItemQuantityLabel )
	{
		m_pItemQuantityLabel->SetKeyBoardInputEnabled( false );
		m_pItemQuantityLabel->SetMouseInputEnabled( false );
	}

	m_pPaintIcon = dynamic_cast<CItemMaterialCustomizationIconPanel*>( FindChildByName("paint_icon") );
	if ( m_pPaintIcon )
	{
		m_pPaintIcon->SetMouseInputEnabled(false);
	}
	m_pTF2Icon = dynamic_cast<vgui::ScalableImagePanel*>( FindChildByName("tf2_icon") );
	if ( m_pTF2Icon )
	{
		m_pTF2Icon->SetMouseInputEnabled(false);
	}

	m_pFontNameSmallest = pScheme->GetFont( "ItemFontNameSmallest", true );
	m_pFontNameSmall = pScheme->GetFont( "ItemFontNameSmall", true );
	m_pFontNameLarge = pScheme->GetFont( "ItemFontNameLarge", true );
	m_pFontAttribSmallest = pScheme->GetFont( "ItemFontAttribSmallest", true );
	m_pFontAttribSmall = pScheme->GetFont( "ItemFontAttribSmall", true );
	m_pFontAttribLarge = pScheme->GetFont( "ItemFontAttribLarge", true );

	if ( m_bContainedItem )
	{
		// SetBorder( pScheme->GetBorder("TFThinLineBorder") );
		SetPaintBackgroundEnabled( true );
	}
	else
	{
		SetBorder( pScheme->GetBorder("ItemBaseBorder") );
		SetPaintBackgroundEnabled( false );
	}

	if ( m_pModelPanel )
	{
		m_pModelPanel->SetOuterPanel( this );
		m_pModelPanel->SetBgColor( Color(0, 0, 0, 255) );
		m_pModelPanel->SetBorder( pScheme->GetBorder("ItemBaseBorder") );
		m_pModelPanel->AddActionSignalTarget( this );
		m_pModelPanel->SetMouseInputEnabled( false );
	}

	if ( m_pItemNameLabel )
	{
		m_OrgItemTextColor = m_pItemNameLabel->GetFgColor();
		m_pItemNameLabel->SetMouseInputEnabled( false );
		m_pItemNameLabel->AddActionSignalTarget( this );
	}

	if ( m_pItemAttribLabel )
	{
		m_pItemAttribLabel->SetMouseInputEnabled( false );
		m_pItemAttribLabel->AddActionSignalTarget( this );
	}

	m_pContainedItemPanel = dynamic_cast<CItemModelPanel*>( FindChildByName("contained_item_panel") );

	UpdatePanels();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::PerformLayout( void ) 
{
	int w,h;
	GetSize( w, h );

	int iTextW = GetAttribWide(w);
	int iModelW = m_iModelWide ? m_iModelWide : w;
	int iModelT = m_iModelTall ? m_iModelTall : ( h * 0.75); // By default, leave the bottom quarter for our name & attributes

	ResizeLabels();

	if ( m_pModelPanel )
	{
		int iModelY = m_bModelCenterY ? ((h - iModelT) * 0.5) : m_iModelYPos;
		m_pModelPanel->SetBounds( m_iModelXPos, iModelY, iModelW, iModelT );
	}

	if ( m_bNoItemFullPanel )
	{
		// We want the "no item" text to use the entire panel, and hide the attribs entirely
		if ( m_pItemNameLabel && m_pItemAttribLabel )
		{
			m_pItemNameLabel->SetBounds( XRES(4), 0, GetWide() - XRES(8), GetTall() );
		}
	}
	else if ( m_pItemNameLabel && m_pItemAttribLabel && !m_bModelOnly )
	{
		// Force the labels to layout now, and get their height.
		m_pItemNameLabel->InvalidateLayout( true );
		m_pItemAttribLabel->InvalidateLayout( true );
		m_pItemNameLabel->SizeToContents();
		m_pItemAttribLabel->SizeToContents();

		// "" strings still size themselves as one font-heighth tall, but 0 wide. If there's no
		// text in the attribute, we want 0 tall as well, so we don't get blank lines.
		int iAttribTall = (m_pItemAttribLabel->GetWide() ? m_pItemAttribLabel->GetTall() : 0);
		int iNameTall = m_pItemNameLabel->GetTall();

		if ( m_bAttribOnly )
		{
			iNameTall = 0;
		}

		if ( m_iTextYPos )
		{
			m_pItemNameLabel->SetSize( iTextW, iNameTall );
			m_pItemAttribLabel->SetSize( iTextW, iAttribTall );
		}
		else if ( m_bTextCenter )
		{
			m_pItemNameLabel->SetSize( iTextW, iNameTall );
			m_pItemAttribLabel->SetSize( iTextW, iAttribTall );
		}
		else
		{
			m_pItemNameLabel->SetSize( iTextW, iNameTall );
			m_pItemAttribLabel->SetSize( iTextW, iAttribTall );
		}

		m_pItemNameLabel->InvalidateLayout( true );

		// Force attrib layout to update now in its new size.
		m_pItemAttribLabel->InvalidateLayout( true );
		m_pItemAttribLabel->SizeToContents();
		iAttribTall = (m_pItemAttribLabel->GetWide() ? m_pItemAttribLabel->GetTall() : 0);
		// HACK: Now we resize it again. Sets our height properly. Ridiculous. 
		m_pItemAttribLabel->SetSize( iTextW, iAttribTall );

		// Ignore attributes if we're only showing the name
		if ( m_bNameOnly || (!HasItem() && m_pszNoItemText && m_pszNoItemText[0]) )
		{
			iAttribTall = 0;
		}

		if ( m_bResizeToText )
		{
			h = m_iTextYPos + iNameTall + iAttribTall + m_iHPadding;

			// Must be at least tall enough to fit the image (if visible)
			if ( !m_bHideModel )
			{
				h = max( h, (iModelT + (m_iModelYPos * 2)) );
			}
		}

		// If we don't have a specific X pos, or attrib width, indent ourselves
		int iTextXPos = (m_iTextXPos || m_iTextWide) ? m_iTextXPos : ATTRIB_LABEL_INDENT;

		// Position the name label now we know where our attrib label is
		// If we've got a Y pos, use it. Otherwise, stack up from the bottom of the panel.
		if ( m_iTextYPos )
		{
			m_pItemNameLabel->SetPos( iTextXPos, m_iTextYPos );
			m_pItemAttribLabel->SetPos( iTextXPos, m_iTextYPos + iNameTall);
		}
		else if ( m_bTextCenter )
		{
			int iYTop = (h - (iNameTall + iAttribTall)) * 0.5;
			m_pItemNameLabel->SetPos( iTextXPos, iYTop );
			m_pItemAttribLabel->SetPos( iTextXPos, iYTop + iNameTall );
		}
		else
		{
			int iOffsetY = (m_iTextYOffset != 0) ? m_iTextYOffset : YRES(8);
			m_pItemNameLabel->SetPos( iTextXPos, h - iAttribTall - iNameTall - iOffsetY + m_iHPadding );
			m_pItemAttribLabel->SetPos( iTextXPos, h - iAttribTall - iOffsetY + m_iHPadding );
		}

		if ( m_bResizeToText )
		{
			SetSize( w, h );
		}
	}

	if ( !(m_bHideModel || m_bHidePaintIcon) )
	{
		int xpos = m_iModelXPos + (iModelW - (iModelW * 0.05));
		int ypos = m_iModelYPos + (iModelT * 0.05);

		if ( m_pPaintIcon )
		{
			int painticonx = xpos - m_pPaintIcon->GetWide();
			m_pPaintIcon->SetPos( painticonx, ypos );

			int width = 0;
			int height = 0;
			m_pPaintIcon->GetSize( width, height );
			ypos += height;
		}
		if ( m_pTF2Icon )
		{
			m_pTF2Icon->SetPos( xpos - m_pTF2Icon->GetWide() + m_iTF2IconOffsetX, ypos + m_iTF2IconOffsetY );
		}
	}

	if ( m_pItemNameLabel )
	{
		m_pItemNameLabel->SetContentAlignment( (vgui::Label::Alignment) m_iNameLabelAlignment );
	}

	// Portal 2's EditablePanel messes with its children in its PerformLayout. We don't
	// want it to do that, so we skip over EditablePanel::PerformLayout.
	Panel::PerformLayout();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::OnSizeChanged( int newWide, int newTall )
{
	BaseClass::OnSizeChanged( newWide, newTall );
	InvalidateLayout( true );

	if ( m_bModelOnly )
		return;

	if ( m_pItemNameLabel && m_pItemNameLabel->GetTextImage() )
	{
		m_pItemNameLabel->GetTextImage()->RecalculateNewLinePositions();
	}
	if ( m_pItemAttribLabel && m_pItemAttribLabel->GetTextImage() )
	{
		m_pItemAttribLabel->GetTextImage()->RecalculateNewLinePositions();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::ResizeLabels( void )
{
	if ( !m_pItemNameLabel || !m_pItemAttribLabel || m_bModelOnly )
		return;

	int w,h;
	GetSize( w, h );
	int iTextW = GetAttribWide(w);

	if ( m_iMaxTextHeight )
	{
		h = m_iMaxTextHeight;
	}

	if ( m_iForceTextSize && m_iForceTextSize <= 3 )
	{
		// Leave center wrap on if the noitem text is getting to use the whole panel
		if ( !m_bNoItemFullPanel )
		{
			m_pItemNameLabel->SetCenterWrap( false );
		}
		m_pItemNameLabel->InvalidateLayout(true,true);
		m_pItemAttribLabel->InvalidateLayout(true,true);

		switch ( m_iForceTextSize )
		{
		case 1:
			m_pItemNameLabel->SetFont( m_pFontNameLarge );
			m_pItemAttribLabel->SetFont( m_pFontAttribLarge );
			break;

		case 2:
			m_pItemNameLabel->SetFont( m_pFontNameSmall );
			m_pItemAttribLabel->SetFont( m_pFontAttribSmall );
			break;

		case 3:
			m_pItemNameLabel->SetFont( m_pFontNameSmallest );
			m_pItemAttribLabel->SetFont( m_pFontAttribSmallest );
			break;
		}

		m_pItemNameLabel->SizeToContents();
		m_pItemAttribLabel->SizeToContents();
	}
	else
	{
		m_pItemNameLabel->SetFont( m_pFontNameLarge );
		m_pItemNameLabel->SetCenterWrap( false );
		m_pItemNameLabel->SizeToContents();
		m_pItemAttribLabel->SetFont( m_pFontAttribLarge );
		m_pItemAttribLabel->SizeToContents();

		if ( !m_bResizeToText )
		{
			int iAttribTall = m_pItemAttribLabel->GetWide() ? m_pItemAttribLabel->GetTall() : 0;
			int iNameTall = m_bAttribOnly ? 0 : m_pItemNameLabel->GetTall();
			int iTotalH = iAttribTall + iNameTall;

			// If these fonts won't fit, use the smaller ones
			if ( m_pItemNameLabel->GetWide() > iTextW || (!m_bNameOnly && m_pItemAttribLabel->GetWide() > iTextW) || (iTotalH > h) )
			{
				m_pItemNameLabel->SetFont( m_pFontNameSmall );
				m_pItemAttribLabel->SetFont( m_pFontAttribSmall );

				m_pItemNameLabel->InvalidateLayout( true );
				m_pItemNameLabel->SizeToContents();

				iAttribTall = m_pItemAttribLabel->GetWide() ? m_pItemAttribLabel->GetTall() : 0;
				iNameTall = m_pItemNameLabel->GetTall();
				iTotalH = iAttribTall + iNameTall;

				// If they don't fit, go to the smallest
				if ( m_pItemNameLabel->GetWide() > iTextW || (!m_bNameOnly && m_pItemAttribLabel->GetWide() > iTextW) || (iTotalH > h) )
				{
					m_pItemNameLabel->SetFont( m_pFontNameSmallest );
					m_pItemAttribLabel->SetFont( m_pFontAttribSmallest );

					m_pItemNameLabel->InvalidateLayout( true );
					m_pItemNameLabel->SizeToContents();
				}
			}
		}
	}

	// If it still doesn't fit, turn on wrap and pray
	if ( m_pItemNameLabel->GetWide() > iTextW )
	{
		m_pItemNameLabel->SetCenterWrap( true );
	}

	// Now restore the sizes
	m_pItemNameLabel->SetSize( iTextW, m_pItemNameLabel->GetTall() );
	m_pItemAttribLabel->SetSize( iTextW, m_pItemAttribLabel->GetTall() );

	if ( m_pItemEquippedLabel )
	{
		m_pItemEquippedLabel->SetPos( GetWide() - m_pItemEquippedLabel->GetWide() - m_iEquippedInsetX, GetTall() - m_pItemEquippedLabel->GetTall() - m_iEquippedInsetY );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetItem( CEconItemView *pItem )
{
	HideContainedItemPanel();

	if ( pItem && pItem->IsValid() )
	{
		bool bMatch = false;

		// Items with kill eater attributes never match the previous version of themselves. This stops
		// the code from otherwise being intelligent and preventing the complicated update of the item
		// description, but in this case our kill count is part of that description and we want it to
		// get updated.
		static CSchemaFieldHandle<CEconItemAttributeDefinition> pAttrib_KillEater( "kill eater" );
		const bool bCanMatch = !pItem->FindAttribute( pAttrib_KillEater );

		if ( bCanMatch && m_ItemData.IsValid() )
		{
			if ( m_ItemData.GetItemID() > 0 )
			{
				// Our current item is non-base. We need to match global indices.
				bMatch = (m_ItemData.GetItemID() == pItem->GetItemID());
			}
			else if ( pItem->GetItemID() == 0 )
			{
				// Our current item is a base item. Our new item needs to be base too, and match item indices
				bMatch = m_ItemData.GetItemIndex() == pItem->GetItemIndex();
			}
		}
		if ( !bMatch )
		{
			m_ItemData = *pItem;

			// If the item hasn't built its attribute string, go ahead and do that.
			m_ItemData.SetGrayedOutReason( GetGreyedOutReason() );
		}
		else
		{
			// The rest of the data may match, but we still need the inventory position updates
			m_ItemData.SetInventoryPosition( pItem->GetInventoryPosition() );
		}

		ShowContainedItemPanel( pItem );
	}
	else
	{
		m_ItemData.DestroyAllAttributes();
		m_ItemData.Invalidate();
	}

	UpdatePanels();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::Dragged( bool bDragging )
{
	if ( m_pContainedItemPanel )
	{
		if ( bDragging )
		{
			m_pContainedItemPanel->SetActAsButton( false, false );
			m_pContainedItemPanel->SetVisible( false );
		}
		else
		{
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::ShowContainedItemPanel( CEconItemView *pItem )
{
	// If this item contains another item, create an interior item model panel.
	if ( pItem->GetSOCData() && pItem->GetSOCData()->GetInteriorItemId() && m_pContainedItemPanel )
	{
		if ( !m_pContainedItemPanel->IsContainedItem() )
		{
			m_pContainedItemPanel->SetContainedItem( true );
			m_pContainedItemPanel->InvalidateLayout( false, true );
		}

		CEconItem *pInteriorItem = pItem->GetSOCData()->GetInteriorItem();
		if ( !pInteriorItem )
			return;

		const IEconTool *pEconTool = pItem->GetItemDefinition()
								   ? pItem->GetItemDefinition()->GetEconTool()
								   : NULL;
		if ( !pEconTool )
			return;

		if ( !pEconTool->ShouldShowContainedItemPanel( pItem ) )
		{
			// Only show this to non-local, non-wrapping players if we've been told to (usually in trading panel)
			if ( !m_bShowOthersGiftWrappedItems )
				return;
		}

		m_pContainedItemPanel->SetEconItem( pInteriorItem );
		m_pContainedItemPanel->SetVisible( true );
		m_pContainedItemPanel->SetActAsButton( false, true );
		m_pContainedItemPanel->SetTooltip( GetTooltip(), "" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::HideContainedItemPanel()
{
	if ( m_pContainedItemPanel && m_pContainedItemPanel->IsVisible() )
	{
		m_pContainedItemPanel->SetActAsButton( false, false );
		m_pContainedItemPanel->SetVisible( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetEconItem( CEconItem* pItem )
{
	m_ItemData.SetItemIndex( pItem->GetDefinitionIndex() );
	m_ItemData.SetItemQuality( pItem->GetQuality() );
	m_ItemData.SetItemLevel( pItem->GetItemLevel() );
	m_ItemData.SetItemID( pItem->GetItemID() );
	m_ItemData.SetNonSOEconItem( pItem );
	m_ItemData.SetInitialized( true );

#ifdef CLIENT_DLL
	m_ItemData.SetIsTradeItem( false );
	m_ItemData.SetItemQuantity( pItem->GetQuantity() );
#endif

	m_ItemData.DestroyAllAttributes();

	m_ItemData.GenerateAttributes();

	if ( m_pModelPanel )
	{
		m_pModelPanel->SetItem( &m_ItemData );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetNoItemText( const char *pszText ) 
{
	m_pszNoItemText = pszText;
	CleanupNoItemWChars();

	if ( !HasItem() ) 
	{
		UpdatePanels(); 
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::CleanupNoItemWChars( void )
{
	if ( m_pwcNoItemText )
	{
		delete m_pwcNoItemText;
		m_pwcNoItemText = NULL;
	}
	if ( m_pwcNoItemAttrib )
	{
		delete m_pwcNoItemAttrib;
		m_pwcNoItemAttrib = NULL;
	}
}

//--------------------------------------------------------------------------------------------------------
/**
 * Simple utility function to allocate memory and duplicate a wide string
 */
inline wchar_t *CloneWString( const wchar_t *str )
{
	const int nLen = V_wcslen(str)+1;
	wchar_t *cloneStr = new wchar_t [ nLen ];
	const int nSize = nLen * sizeof( wchar_t );
	V_wcsncpy( cloneStr, str, nSize );
	return cloneStr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetNoItemText( const wchar_t *pwszTitleOverride, const wchar_t *pwszAttribs, int iNegAttribsBegin )
{ 
	static CSchemaColorDefHandle pColorDef_DescAttribPositive( "desc_attrib_positive" );
	static CSchemaColorDefHandle pColorDef_DescAttribNegative( "ItemAttribNegative" );

	CleanupNoItemWChars();

	m_pwcNoItemText = CloneWString( pwszTitleOverride );
	m_pszNoItemText = NULL;

	if ( pwszAttribs )
	{
		m_pwcNoItemAttrib = CloneWString( pwszAttribs ); 

		if ( m_pItemAttribLabel && m_pItemAttribLabel->GetTextImage() )
		{
			m_pItemAttribLabel->GetTextImage()->ClearColorChangeStream();

			if ( iNegAttribsBegin )
			{
				vgui::IScheme *pScheme = scheme()->GetIScheme( GetScheme() );

				if ( pColorDef_DescAttribPositive )
				{
					Color col = pScheme->GetColor( pColorDef_DescAttribPositive->GetColorName(), Color(255,255,255,255) );
					m_pItemAttribLabel->GetTextImage()->AddColorChange( col, 0 );
				}

				if ( pColorDef_DescAttribNegative )
				{
					Color col = pScheme->GetColor( pColorDef_DescAttribNegative->GetColorName(), Color(255,255,255,255) );
					m_pItemAttribLabel->GetTextImage()->AddColorChange( col, iNegAttribsBegin );
				}
			}
		}
	}

	if ( !HasItem() ) 
	{
		UpdatePanels(); 
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::UpdatePanels( void )
{
	if ( !m_pModelPanel )
		return;

	m_pModelPanel->SetItem( &m_ItemData );

	if ( !HasItem() )
	{
		if ( m_bModelOnly )
		{
			if ( m_pItemNameLabel )
			{
				m_pItemNameLabel->SetVisible( false );
			}
			if ( m_pItemAttribLabel )
			{
				m_pItemAttribLabel->SetVisible( false );
			}
		}
		else
		{
			if ( m_pItemNameLabel )
			{
				const wchar_t *wcNOText = NULL;
				if ( m_pszNoItemText && m_pszNoItemText[0] )
				{
					wcNOText = g_pVGuiLocalize->Find( m_pszNoItemText ); 
				}
				else if ( m_pwcNoItemText )
				{
					wcNOText = m_pwcNoItemText;
				}

				if ( wcNOText && wcNOText[0] )
				{
					SetDialogVariable( "itemname", wcNOText );
					m_pItemNameLabel->SetVisible( true );
					m_pItemNameLabel->SetColorStr( m_NoItemTextColor );

					m_pItemNameLabel->InvalidateLayout(true,true);
					if ( m_iForceTextSize && m_iForceTextSize <= 3 )
					{
						// Leave center wrap on if the noitem text is getting to use the whole panel
						if ( !m_bNoItemFullPanel )
						{
							m_pItemNameLabel->SetCenterWrap( false );
						}

						switch ( m_iForceTextSize )
						{
						case 1:
							m_pItemNameLabel->SetFont( m_pFontNameLarge );
							break;

						case 2:
							m_pItemNameLabel->SetFont( m_pFontNameSmall );
							break;

						case 3:
							m_pItemNameLabel->SetFont( m_pFontNameSmallest );
							break;
						}
					}
				}
				else
				{
					m_pItemNameLabel->SetVisible( false );
				}
			}
			
			if ( !m_bNameOnly && m_pwcNoItemAttrib )
			{
				SetDialogVariable( "attriblist", m_pwcNoItemAttrib );
				if ( m_pItemAttribLabel && !m_pItemAttribLabel->IsVisible() )
				{
					m_pItemAttribLabel->SetVisible( true );
				}
			}
			else
			{
				if ( m_pItemAttribLabel && m_pItemAttribLabel->IsVisible() )
				{
					m_pItemAttribLabel->SetVisible( false );
				}
			}
		}

		if ( m_pPaintIcon )
		{
			m_pPaintIcon->SetVisible( false );
		}
		if ( m_pTF2Icon )
		{
			m_pTF2Icon->SetVisible( false );
		}
		m_pModelPanel->SetMDL( MDLHANDLE_INVALID );
		if ( m_pItemEquippedLabel )
		{
			m_pItemEquippedLabel->SetVisible( false );
		}
		if ( m_pItemQuantityLabel )
		{
			m_pItemQuantityLabel->SetVisible( false );
		}
		if ( m_pItemEquippedLabel && m_bForceShowEquipped )
		{
			m_pItemEquippedLabel->SetVisible( m_bForceShowEquipped );
		}
		return;
	}

	bool bClearMDL = true;
	if ( !m_bHideModel )
	{
		if ( (!m_ItemData.GetInventoryImage() || m_pModelPanel->IsForcingModelUsage()) )
		{
			if ( m_ItemData.GetPlayerDisplayModel( 0 ) )
			{
				bClearMDL = false;

#ifndef PORTAL2 // DOTA COME BACK
				MDLHandle_t hMDL = mdlcache->FindMDL( m_ItemData.GetPlayerDisplayModel( 0 ) );
				m_pModelPanel->SetMDL( hMDL, static_cast<IClientRenderable*>(&m_ItemData) );
				mdlcache->Release( hMDL ); // counterbalance addref from within FindMDL
#endif

				int iTeam = GetLocalPlayerTeam(),
					iSkin = iTeam;

#ifdef TF_CLIENT_DLL
				// If we aren't in a game we default to previewing the red team skin.
				if ( iTeam == TEAM_UNASSIGNED )
				{
					iTeam = TF_TEAM_RED;
				}
#endif // TF_CLIENT_DLL

				if ( iSkin != TEAM_UNASSIGNED )
				{
					// Use the first skin for the first team, and the second skin for the other (but default to 0)
					iSkin = (iSkin == (FIRST_GAME_TEAM+1)) ? 1 : 0;
				}

				// Handle styles/visuals overriding the skin.
				int iOverrideSkin = m_ItemData.GetSkin( iTeam );
				if ( iOverrideSkin != -1 )
				{
					iSkin = iOverrideSkin;
				}
					
				m_pModelPanel->SetSkin( iSkin );

				// If we match a cache here, clear it so we redraw once when we appear.
				for ( int i = 0; i < ITEM_MODEL_IMAGE_CACHE_SIZE; i++ )
				{
					bool bMatch = ( g_ItemModelImageCache[i].iItemID > 0 && g_ItemModelImageCache[i].iItemID == m_ItemData.GetItemID() ||
									g_ItemModelImageCache[i].iItemID == 0 && g_ItemModelImageCache[i].iItemDefinitionIndex == m_ItemData.GetItemIndex() );
					if ( bMatch )
					{
						g_ItemModelImageCache[i].Clear();
					}
				}
			}
		}
	}

	if ( bClearMDL )
	{
		m_pModelPanel->SetMDL( MDLHANDLE_INVALID );
	}

	if ( m_pPaintIcon )
	{
		if ( m_bHideModel || m_bHidePaintIcon )
		{
			m_pPaintIcon->SetVisible( false );
		}
		else
		{
			// Empty out our list of paint colors. We may or may not put things back in -- an empty
			// list at the end means "don't draw the paint icon".
			m_pPaintIcon->m_colPaintColors.RemoveAll();

			// Set it visible.  The panel will only draw stuff if there is anything to draw
			m_pPaintIcon->SetVisible( true );

			// Fetch custom texture, if any
			m_pPaintIcon->m_hUGCId = m_ItemData.GetCustomUserTextureID();

			// Don't show paint icons on paint cans themselves, their icon contains the color
			const bool bIsPaintCan = (m_ItemData.GetItemDefinition()->GetTypedEconTool<CEconTool_PaintCan>() != NULL);

			// Has the item been painted?
			int iRGB0 = m_ItemData.GetModifiedRGBValue( false),
				iRGB1 = m_ItemData.GetModifiedRGBValue( true );

			if ( !bIsPaintCan && (iRGB0 != 0 || iRGB1 != 0))
			{
				m_pPaintIcon->m_colPaintColors.AddToTail( Color( clamp( (iRGB0 & 0xFF0000) >> 16, 0, 255 ), clamp( (iRGB0 & 0xFF00) >> 8, 0, 255 ), clamp( (iRGB0 & 0xFF), 0, 255 ), 255 ) );
				if ( iRGB0 != iRGB1 )
				{
					m_pPaintIcon->m_colPaintColors.AddToTail( Color( clamp( (iRGB1 & 0xFF0000) >> 16, 0, 255 ), clamp( (iRGB1 & 0xFF00) >> 8, 0, 255 ), clamp( (iRGB1 & 0xFF), 0, 255 ), 255 ) );
				}
			}
		}
	}

	if ( m_pTF2Icon )
	{
		if ( m_bHideModel || m_bHidePaintIcon )
		{
			m_pTF2Icon->SetVisible( false );
		}
		else
		{
			m_pTF2Icon->SetVisible( m_ItemData.GetSOCData() && m_ItemData.GetSOCData()->IsForeign() );
		}
	}

	if ( m_bNoItemFullPanel )
	{
		// If we're a noitem-fullpanel mode, we don't show strings when we have an item.
		m_pItemNameLabel->SetVisible( false );
		m_pItemAttribLabel->SetVisible( false );
	}
	else if ( m_bModelOnly )
	{
		if ( m_pItemNameLabel )
		{
			m_pItemNameLabel->SetVisible( false );
		}
		if ( m_pItemAttribLabel )
		{
			m_pItemAttribLabel->SetVisible( false );
		}
	}
	else
	{
		enum { kAttribBufferSize = 4 * 1024 };
		wchar_t wszAttribBuffer[ kAttribBufferSize ] = L"";

		const CEconItemDescription *pDescription = m_ItemData.GetDescription();
		if ( pDescription )
		{
			unsigned int unWrittenLines = 0;
			for ( unsigned int i = 0; i < pDescription->GetLineCount(); i++ )
			{
				const econ_item_description_line_t& line = pDescription->GetLine(i);
				if ( (line.unMetaType & kDescLineFlag_Name) == 0 )
				{
					wcsncat( wszAttribBuffer, unWrittenLines++ == 0 ? L"" : L"\n", kAttribBufferSize );					// add empty lines everywhere except before the first line
					wcsncat( wszAttribBuffer, line.sText.Get(), kAttribBufferSize );
				}
			}

			// Make sure our string is NUL-terminated.
			wszAttribBuffer[ kAttribBufferSize-1 ] = 0;
		}
		
		SetDialogVariable( "itemname", m_ItemData.GetItemName() );
		SetDialogVariable( "attriblist", wszAttribBuffer );

		if ( m_pItemNameLabel )
		{
			// Set the name to the quality color
			const char *pszQualityColorString = EconQuality_GetColorString( (EEconItemQuality)m_ItemData.GetItemQuality() );
			if ( m_ItemData.IsValid() && !m_bStandardTextColor && pszQualityColorString )
			{
				m_pItemNameLabel->SetColorStr( pszQualityColorString );
			}
			else
			{
				m_pItemNameLabel->SetColorStr( m_OrgItemTextColor );
			}
			m_pItemNameLabel->SetVisible( !m_bAttribOnly );
		}

		if ( m_pItemAttribLabel )
		{
			m_pItemAttribLabel->SetVisible( !m_bNameOnly );
		}
	}

	if ( m_pItemEquippedLabel )
	{
		m_pItemEquippedLabel->SetVisible( m_bForceShowEquipped || (m_bShowEquipped && IsEquipped()) );
	}

	if ( m_pItemQuantityLabel )
	{
		bool bVisible = m_bShowQuantity && m_ItemData.GetStaticData() != NULL;
		if ( bVisible )
		{
			const IEconTool *pEconTool = m_ItemData.GetStaticData()->GetEconTool();
			if ( pEconTool && pEconTool->ShouldDisplayQuantity( &m_ItemData ) )
			{
				wchar_t wszQuantity[16]=L"";
				_snwprintf( wszQuantity, ARRAYSIZE( wszQuantity ), L"%i", m_ItemData.GetQuantity() );
				m_pItemQuantityLabel->SetVisible( true );
				m_pItemQuantityLabel->SetText( wszQuantity );
			}
			else
			{
				bVisible = false;
			}
		}
		m_pItemQuantityLabel->SetVisible( bVisible );
	}

	vgui::IScheme *pScheme = scheme()->GetIScheme( GetScheme() );

	// Now that we've built the attribute description, give the attribute colors to our label
	Assert( m_ItemData.GetDescription() );
	if ( m_pItemAttribLabel && m_pItemAttribLabel->GetTextImage() && m_ItemData.GetDescription() )
	{
		const CEconItemDescription *pDescription = m_ItemData.GetDescription();
		Assert( pDescription );

		vgui::TextImage *pTextImage = m_pItemAttribLabel->GetTextImage();
		Assert( pTextImage );

		pTextImage->ClearColorChangeStream();

		Color prevCol;
		unsigned int unCurrentTextStreamIndex = 0;
		for ( unsigned int i = 0; i < pDescription->GetLineCount(); i++ )
		{
			const econ_item_description_line_t& line = pDescription->GetLine(i);
			if ( (line.unMetaType & kDescLineFlagSet_DisplayInAttributeBlock) != 0 )
			{
				Color col = pScheme->GetColor( GetColorNameForAttribColor( line.eColor ), Color( 255, 255, 255, 255 ) );

				// Output a color change if necessary.
				if ( i == 0 || prevCol != col )
				{
					pTextImage->AddColorChange( col, unCurrentTextStreamIndex );
					prevCol = col;
				}
			}
			
			if ( (line.unMetaType & kDescLineFlag_Name) == 0 )
			{
				unCurrentTextStreamIndex += StringFuncs<locchar_t>::Length( line.sText.Get() ) + 1;	// add one character to deal with newlines
			}
		}
	}

	InvalidateLayout();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CItemModelPanel::IsEquipped( void )
{
	if ( !HasItem() )
		return false;

	return m_ItemData.IsEquipped();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetGreyedOut( const char *pszGreyedOutReason ) 
{ 
	m_pszGreyedOutReason = pszGreyedOutReason;
	UpdateEquippedLabel(); 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CItemModelPanel::HasItem( void )
{
	return ( /*m_ItemData && */ m_ItemData.IsValid() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::SetActAsButton( bool bClickable, bool bMouseOver ) 
{ 
	m_bClickable = bClickable; 
	m_bMouseOver = bMouseOver; 

	SetMouseInputEnabled( m_bClickable || m_bMouseOver );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::OnCursorEntered( void )
{
	if ( !m_bMouseOver )
		return;

	if ( m_bShouldSendPanelEnterExits )
	{
		PostActionSignal( new KeyValues("ItemPanelEntered") );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::OnCursorExited( void )
{
	if ( !m_bMouseOver )
		return;

	if ( m_bShouldSendPanelEnterExits )
	{
		PostActionSignal( new KeyValues("ItemPanelExited") );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
extern ISoundEmitterSystemBase *soundemitterbase;
void CItemModelPanel::OnMousePressed(vgui::MouseCode code)
{
	if ( !m_bClickable || code != MOUSE_LEFT )
		return;

	PostActionSignal( new KeyValues("ItemPanelMousePressed") );

	// audible feedback
	const char *soundFilename = "ui/buttonclick.wav";

	if ( m_bUseItemSounds )
	{
		CEconItemView *item = GetItem();
		if ( item && item->GetStaticData() && item->GetStaticData()->GetRawDefinition() )
		{
			KeyValues *soundKey = item->GetStaticData()->GetRawDefinition()->FindKey( "mouse_pressed_sound" );
			soundFilename = soundKey ? soundKey->GetString() : "ui/item_default_pickup.wav";
		}
	}

	int soundIndex = soundemitterbase->GetSoundIndex( soundFilename );
	CSoundParametersInternal *internal = (soundIndex != -1) ? soundemitterbase->InternalGetParametersForSound( soundIndex ) : NULL;
	if ( internal )
	{
		int wave = RandomInt( 0, internal->NumSoundNames()-1 );
		soundFilename = soundemitterbase->GetWaveName( internal->GetSoundNames()[ wave ].symbol );
	}

	vgui::surface()->PlaySound( soundFilename );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::OnMouseReleased(vgui::MouseCode code)
{
	if ( !m_bClickable || code != MOUSE_LEFT )
		return;

	PostActionSignal( new KeyValues("ItemPanelMouseReleased") );

	// audible feedback
	// we're not using item sounds here because they are better handled by the drag/drop code elsewhere
	if ( !m_bUseItemSounds )
	{
		vgui::surface()->PlaySound( "ui/buttonclickrelease.wav" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CItemModelPanel::OnMouseDoublePressed(vgui::MouseCode code)
{
	if ( !m_bClickable || code != MOUSE_LEFT )
		return;

	PostActionSignal( new KeyValues("ItemPanelMouseDoublePressed") );

	// audible feedback
	const char *soundFilename = "ui/buttonclickrelease.wav";

	if ( m_bUseItemSounds )
	{
		CEconItemView *item = GetItem();
		if ( item && item->GetStaticData() && item->GetStaticData()->GetRawDefinition() )
		{
			KeyValues *soundKey = item->GetStaticData()->GetRawDefinition()->FindKey( "mouse_double_pressed_sound" );
			soundFilename = soundKey ? soundKey->GetString() : "ui/item_default_drop.wav";
		}
	}

	vgui::surface()->PlaySound( soundFilename );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanel::OnCursorMoved( int x, int y )
{
	if ( !m_bClickable )
		return;

	// Add our own xpos/ypos offset
	int iXPos;
	int iYPos;
	GetPos( iXPos, iYPos );
	PostActionSignal( new KeyValues("ItemPanelCursorMoved", "x", x + iXPos, "y", y + iYPos) );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanel::UpdateEquippedLabel( void )
{
	if ( !m_pItemEquippedLabel )
		return;

	if ( IsGreyedOut() )
	{
		m_pItemEquippedLabel->SetFgColor( Color(96,96,96,255) );
	}
	else
	{
		m_pItemEquippedLabel->SetFgColor( Color(200,80,60,255) );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanel::SetSkin( int iSkin )
{
	if ( m_pModelPanel )
	{
		m_pModelPanel->SetSkin( iSkin );
	}
}

itempanel_tooltippos_t g_iTooltipStrategies[NUM_IPTTP_STRATEGIES][NUM_POSITIONS_PER_STRATEGY] =
{
	{ IPTTP_BELOW, IPTTP_ABOVE, IPTTP_RIGHT, IPTTP_LEFT },	// IPTTP_DEFAULT
	{ IPTTP_RIGHT, IPTTP_BELOW, IPTTP_ABOVE, IPTTP_LEFT },	// IPTTP_LOADOUT
	{ IPTTP_BELOW, IPTTP_ABOVE, IPTTP_LEFT_CENTERED, IPTTP_RIGHT_CENTERED },	// IPTTP_ARMORY
	{ IPTTP_BELOW, IPTTP_ABOVE, IPTTP_LEFT_CENTERED, IPTTP_RIGHT_CENTERED },	// IPTTP_STORE
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CItemModelPanelToolTip::CItemModelPanelToolTip( vgui::Panel *parent, const char *text ) 
: vgui::BaseTooltip( parent, text )
, m_pMouseOverItemPanel( NULL )
, m_iPositioningStrategy( IPTTP_DEFAULT )
{
	m_hCurrentPanel = NULL;
	SetTooltipDelay( 100 );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanelToolTip::GetPosition( itempanel_tooltippos_t iTooltipPosition, CItemModelPanel *pItemPanel, int iItemX, int iItemY, int *iXPos, int *iYPos )
{
	switch ( iTooltipPosition )
	{
	case IPTTP_LEFT:
		*iXPos = (iItemX - m_pMouseOverItemPanel->GetWide() + XRES(18));
		*iYPos = iItemY - YRES(7);
		break;
	case IPTTP_RIGHT: 
		*iXPos = (iItemX + pItemPanel->GetWide() - XRES(20));
		*iYPos = iItemY - YRES(7);
		break;
	case IPTTP_LEFT_CENTERED:
		*iXPos = (iItemX - m_pMouseOverItemPanel->GetWide()) - XRES(4);
		*iYPos = (iItemY - (m_pMouseOverItemPanel->GetTall() * 0.5));
		break;
	case IPTTP_RIGHT_CENTERED:
		*iXPos = (iItemX + pItemPanel->GetWide()) + XRES(4);
		*iYPos = (iItemY - (m_pMouseOverItemPanel->GetTall() * 0.5));
		break;
	case IPTTP_ABOVE:
		*iXPos = (iItemX + (pItemPanel->GetWide() * 0.5)) - (m_pMouseOverItemPanel->GetWide() * 0.5);
		*iYPos = (iItemY - m_pMouseOverItemPanel->GetTall() - YRES(4));
		break;
	case IPTTP_BELOW:
		*iXPos = (iItemX + (pItemPanel->GetWide() * 0.5)) - (m_pMouseOverItemPanel->GetWide() * 0.5);
		*iYPos = (iItemY + pItemPanel->GetTall() + YRES(4));
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemModelPanelToolTip::ValidatePosition( CItemModelPanel *pItemPanel, int iItemX, int iItemY, int *iXPos, int *iYPos )
{
	bool bSucceeded = true;

	// Make sure the popup stays onscreen.
	if ( *iXPos < 0 )
	{
		*iXPos = 0;
	}
	else if ( (*iXPos + m_pMouseOverItemPanel->GetWide()) > m_pParentPanel->GetWide() )
	{
		int iXPosNew = m_pParentPanel->GetWide() - m_pMouseOverItemPanel->GetWide();
		// make sure it is still on the screen
		if ( iXPosNew >= 0 )
		{
			*iXPos = iXPosNew;
		}
		else
		{
			bSucceeded = false;
		}
	}

	if ( *iYPos < 0 )
	{
		*iYPos = 0;
	}
	else if ( (*iYPos + m_pMouseOverItemPanel->GetTall() + YRES(32)) > m_pParentPanel->GetTall() )
	{
		// Move it up above our item
		int iYPosNew = iItemY - m_pMouseOverItemPanel->GetTall() - YRES(4);
		// make sure it is still on the screen
		if ( iYPosNew >= 0 )
		{
			*iYPos = iYPosNew;
		}
		else
		{
			bSucceeded = false;
		}
	}

	if ( bSucceeded )
	{
		// We also fail if moving it to keep it on screen moved it over the item panel itself
		Vector2D vecToolTipMin, vecToolTipMax, vecItemMin, vecItemMax;
		vecToolTipMin.x = *iXPos;
		vecToolTipMin.y = *iYPos;
		vecToolTipMax.x = vecToolTipMin.x + m_pMouseOverItemPanel->GetWide();
		vecToolTipMax.y = vecToolTipMin.y + m_pMouseOverItemPanel->GetTall();

		vecItemMin.x = iItemX;
		vecItemMin.y = iItemY;
		vecItemMax.x = vecItemMin.x + m_hCurrentPanel->GetWide();
		vecItemMax.y = vecItemMin.y + m_hCurrentPanel->GetTall();
		
		bSucceeded = !( vecToolTipMin.x < vecItemMax.x && vecToolTipMax.x > vecItemMin.x &&	vecToolTipMin.y < vecItemMax.y && vecToolTipMax.y > vecItemMin.y );
	}

	return bSucceeded;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanelToolTip::PerformLayout() 
{
	BaseClass::PerformLayout();

	if ( !ShouldLayout() )
		return;

	CItemModelPanel *pItemPanel = m_hCurrentPanel.Get();
	if ( m_pMouseOverItemPanel &&  pItemPanel ) 
	{		
		CEconItemView *pItem = pItemPanel->GetItem();
		if ( pItem && pItemPanel->ShouldShowTooltip() /*&& !IsIgnoringItemPanelEnters()*/ )
		{
			m_pMouseOverItemPanel->SetGreyedOut( pItemPanel->GetGreyedOutReason() );
			m_pMouseOverItemPanel->SetItem( pItem );
			m_pMouseOverItemPanel->HideContainedItemPanel();
			m_pMouseOverItemPanel->InvalidateLayout(true);

			int x,y;

			// If the panel is somewhere in a derived class, we need to get its position in our space
			if ( pItemPanel->GetParent() != m_pMouseOverItemPanel->GetParent() )
			{
				int iItemAbsX, iItemAbsY;
				vgui::ipanel()->GetAbsPos( pItemPanel->GetVPanel(), iItemAbsX, iItemAbsY );
				int iParentAbsX, iParentAbsY;
				vgui::ipanel()->GetAbsPos( m_pMouseOverItemPanel->GetParent()->GetVPanel(), iParentAbsX, iParentAbsY );

				x = (iItemAbsX - iParentAbsX);
				y = (iItemAbsY - iParentAbsY);
			}
			else
			{
				pItemPanel->GetPos( x, y );
			}

			int iXPos = 0;
			int iYPos = 0;

			// Loop through the positions in our strategy, and hope we find a valid spot
			for ( int i = 0; i < NUM_POSITIONS_PER_STRATEGY; i++ )
			{
				itempanel_tooltippos_t iPos = g_iTooltipStrategies[m_iPositioningStrategy][i];
				GetPosition( iPos, pItemPanel, x, y, &iXPos, &iYPos );

				if ( ValidatePosition( pItemPanel, x, y, &iXPos, &iYPos ) )
					break;
			}

			m_pMouseOverItemPanel->SetPos( iXPos, iYPos );
			m_pMouseOverItemPanel->SetVisible( true );			

			m_pMouseOverItemPanel->SetVisible( true ); 
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanelToolTip::ShowTooltip( Panel *currentPanel ) 
{ 
	if ( m_pMouseOverItemPanel && currentPanel != m_hCurrentPanel.Get() ) 
	{
		CItemModelPanel *pItemPanel = assert_cast<CItemModelPanel *>(currentPanel);
		m_hCurrentPanel.Set( pItemPanel );
		pItemPanel->PostActionSignal( new KeyValues("ItemPanelEntered") );
		vgui::surface()->PlaySound( "ui/item_info_mouseover.wav" );

		m_pMouseOverItemPanel->HideContainedItemPanel();
	}
	BaseClass::ShowTooltip( currentPanel );	
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemModelPanelToolTip::HideTooltip() 
{ 
	if ( m_pMouseOverItemPanel ) 
	{
		m_pMouseOverItemPanel->SetVisible( false ); 
	}

	if ( m_hCurrentPanel )
	{
		m_hCurrentPanel.Get()->PostActionSignal( new KeyValues("ItemPanelExited") );
		m_hCurrentPanel = NULL;
	}
}
