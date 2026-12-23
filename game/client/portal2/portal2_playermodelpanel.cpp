//========= Copyright 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "portal2_playermodelpanel.h"
#include "econ_item_inventory.h"
#include "vgui/ivgui.h"
#include "portal_mp_gamerules.h"
#include "portal_player_shared.h"
#include "bone_setup.h"
#include "portal2_item_schema.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

extern void SetBodygroup( CStudioHdr *pstudiohdr, int& body, int iGroup, int iValue );
extern int FindBodygroupByName( CStudioHdr *pstudiohdr, const char *name );
extern int LookupSequence( CStudioHdr *pstudiohdr, const char *label );

DECLARE_BUILD_FACTORY( CPortalPlayerModelPanel );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPortalPlayerModelPanel::CPortalPlayerModelPanel( vgui::Panel *pParent, const char *pName ) : BaseClass( pParent, pName )
{
	m_iBot = P2BOT_INVALID;
	m_iCurrentSlotIndex = -1;
	m_nBody = 0;
	pHeldItem = NULL;
	m_iTeam = TEAM_RED;
	m_iStyle = 0;
	m_bZoomedToHead = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::SetToBot( int iBot )
{
	if ( m_iBot == iBot )
		return;

	m_iBot = iBot;

	if ( m_iBot >= 0 && m_iBot < P2BOT_NUMBOTS )
	{
		SetMDL( m_iBot == P2BOT_PBODY ? GetEggBotModel() : GetBallBotModel() ); //"models/props/toilet_body_reference.mdl" );
		HoldFirstValidItem();
	}
	else
	{
		SetMDL( MDLHANDLE_INVALID );
		RemoveAdditionalModels();
	}

	m_iStyle = 0;
	SetTeam( m_iBot == P2BOT_PBODY ? TEAM_BLUE : TEAM_RED );

	m_nBody = 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::HoldFirstValidItem( void )
{
	RemoveAdditionalModels();
	EquipAllWearables();

	if ( m_iBot == -1 )
		return;

	int iDesiredSlot = -1;

	FOR_EACH_VEC( m_ItemsToCarry, i )
	{
		if ( m_ItemsToCarry[i].GetStaticData()->IsAWearable() )
			continue;
		if ( m_ItemsToCarry[i].GetAnimationSlot() == -2 )
			continue;

		// Found a weapon. Wield it.
		iDesiredSlot = m_ItemsToCarry[i].GetStaticData()->GetLoadoutSlot( m_iBot );
		break;
	}

	if ( iDesiredSlot != -1 )
	{
		UpdateHeldItem( iDesiredSlot );
		return;
	}

	// If we have a gesture equipped, play that gesture animation
	CEconItemView *pGesture = GetItemInSlot( LOADOUT_POSITION_GESTURE );
	if ( pGesture )
	{
		const char *pszName = pGesture->GetStaticData()->GetIconClassname();
		//SetModelAnim( pszName );

		CStudioHdr studioHdr( GetStudioHdr(), g_pMDLCache );
		int iSequence = LookupSequence( &studioHdr, pszName );

		MDLSquenceLayer_t	tmpSequenceLayers[1];
		tmpSequenceLayers[0].m_nSequenceIndex = iSequence;
		tmpSequenceLayers[0].m_flWeight = 1.0;
		SetSequenceLayers( tmpSequenceLayers, 1 );
	}

	// Do nothing, P2 has no base items	
	SetModelAnim( FindDefaultAnim() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalPlayerModelPanel::HoldItemInSlot( int iSlot )
{
	if ( m_iBot == P2BOT_INVALID )
		return false;

	return UpdateHeldItem( iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalPlayerModelPanel::HoldItem( int iItemNumber )
{
	if ( m_iBot == P2BOT_INVALID )
		return false;

	if ( iItemNumber < 0 || iItemNumber >= m_ItemsToCarry.Count() )
		return false;

	CEconItemView &item = m_ItemsToCarry[iItemNumber];
	
	// Ignore requests to equip wearables, because they're always equipped
	// Also ignore requests to equip non-wearables that are never actively equipped
	if ( !item.GetStaticData()->IsAWearable() && item.GetAnimationSlot() != -2 )
	{
		SwitchHeldItemTo( &item );
		return true;
	}

	// If we were trying to switch to a new item, and it's not valid, stick to our current
	if ( item.GetStaticData()->GetLoadoutSlot( m_iBot ) != m_iCurrentSlotIndex )
	{
		UpdateHeldItem( m_iCurrentSlotIndex );
		return false;
	}

	// We were trying to stay on the current weapon, and it's not valid. Find anything.
	HoldFirstValidItem();

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CPortalPlayerModelPanel::UpdateHeldItem( int iDesiredSlot )
{
	pHeldItem = NULL;

	CEconItemView *pItem = GetItemInSlot( iDesiredSlot );
	if ( pItem )
	{
		// Ignore requests to equip wearables, because they're always equipped
		// Also ignore requests to equip non-wearables that are never actively equipped
		if ( !pItem->GetStaticData()->IsAWearable() && pItem->GetAnimationSlot() != -2 )
		{
			SwitchHeldItemTo( pItem );
			pHeldItem = pItem;
			return true;
		}
	}

	// If we were trying to switch to a new item, and it's not valid, stick to our current
	if ( iDesiredSlot != m_iCurrentSlotIndex )
	{
		UpdateHeldItem( m_iCurrentSlotIndex );
		return false;
	}

	// We were trying to stay on the current weapon, and it's not valid. Find anything.
	HoldFirstValidItem();
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::SwitchHeldItemTo( CEconItemView *pItem )
{
	m_nBody = 0;

	// Clear out visible items, and re-equip out wearables
	RemoveAdditionalModels();
	EquipAllWearables();

	// Then equip the held item
	EquipItem( pItem );
	m_iCurrentSlotIndex = pItem->GetStaticData()->GetLoadoutSlot( m_iBot );
	pHeldItem = pItem;

	UpdateWeaponBodygroups();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::UpdateWeaponBodygroups( void )
{
	for ( int i=0; i<MAX_WEAPON_SLOTS; i++ )
	{
		CEconItemView *pItem = GetItemInSlot( i );
		if ( !pItem )
			return;

		if ( pItem->GetStaticData()->GetHideBodyGroupsDeployedOnly() && pHeldItem != pItem )
			continue;

		UpdateHiddenBodyGroups( pItem, 1 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::UpdateHiddenBodyGroups( CEconItemView* pItem, int iState )
{
	CStudioHdr studioHdr( GetStudioHdr(), g_pMDLCache );

	int iNumBodyGroups = pItem->GetStaticData()->GetNumModifiedBodyGroups( 0 );
	for ( int i=0; i<iNumBodyGroups; ++i )
	{
		int iBody = 0;
		const char *pszBodyGroup = pItem->GetStaticData()->GetModifiedBodyGroup( 0, i, iBody );
		int iBodyGroup = FindBodygroupByName( &studioHdr, pszBodyGroup );

		if ( iBodyGroup == -1 )
			continue;

		::SetBodygroup( &studioHdr, m_nBody, iBodyGroup, iState );
		SetBody( m_nBody );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CPortalPlayerModelPanel::GetItemInSlot( int iSlot )
{
	FOR_EACH_VEC( m_ItemsToCarry, i )
	{
		int iLoadoutSlot = m_ItemsToCarry[i].GetStaticData()->GetLoadoutSlot( m_iBot );
		if ( iSlot == iLoadoutSlot )
			return &m_ItemsToCarry[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::EquipAllWearables( void )
{
	// First, reset all our bodygroups
	CStudioHdr studioHdr( GetStudioHdr(), g_pMDLCache );

	int iBodyGroup = FindBodygroupByName( &studioHdr, "hat" );
	if ( iBodyGroup > -1 )
	{
		::SetBodygroup( &studioHdr, m_nBody, iBodyGroup, 0 );
	}
	iBodyGroup = FindBodygroupByName( &studioHdr, "headphones" );
	if ( iBodyGroup > -1 )
	{
		::SetBodygroup( &studioHdr, m_nBody, iBodyGroup, 0 );
	}
	SetBody( m_nBody );

	bool bFoundSkin = false;

	// Now equip each of our wearables
	FOR_EACH_VEC( m_ItemsToCarry, i )
	{
		// See if we have a misc item equipped that modifies our skin
		if ( !Q_strcmp( m_ItemsToCarry[i].GetStaticData()->GetItemClass(), "skin" ) )
		{
			SetMDL( m_ItemsToCarry[i].GetPlayerDisplayModel(m_iBot) );
			bFoundSkin = true;
		}

		// Only show wearable items
		if ( !Q_strcmp( m_ItemsToCarry[i].GetStaticData()->GetItemClass(), "wearable_item" ) )
		{
			EquipItem( &m_ItemsToCarry[i] );
		}

		// Then see if there's an extra wearable we need to attach for this item
		const char *pszAttached = m_ItemsToCarry[i].GetExtraWearableModel();
		if ( pszAttached && pszAttached[0] )
		{
			FinishAttachAdditionalModel( pszAttached, &m_ItemsToCarry[i] );
		}
	}

	if ( !bFoundSkin )
	{
		SetMDL( m_iBot == P2BOT_PBODY ? GetEggBotModel() : GetBallBotModel() );
	}

	// Equip the portalgun
	SetMergeMDL( "models/weapons/w_portalgun.mdl" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::EquipItem( CEconItemView *pItem )
{
	if ( m_iBot == P2BOT_INVALID )
		return;

	// Non wearables can modify the animation
	if ( !pItem->GetStaticData()->IsAWearable() )
	{
		int iAnimSlot = pItem->GetAnimationSlot();

		// Ignore items that don't want to control player animation
		if ( iAnimSlot == -2 )
			return;

		if ( iAnimSlot == -1 )
		{
			iAnimSlot = pItem->GetStaticData()->GetLoadoutSlot( m_iBot );
		}

		int iAnim = FindAnimByName( GetItemSchema()->GetWeaponTypeSubstrings()[iAnimSlot] );
		SetModelAnim( iAnim );
	}

	// Attach the models for the item
	const char *pszAttached = pItem->GetWorldDisplayModel();
	if ( !pszAttached )
	{
		pszAttached = pItem->GetPlayerDisplayModel( m_iBot );
	}
	if ( pszAttached && pszAttached[0] )
	{
		FinishAttachAdditionalModel( pszAttached, pItem );

		// Set attached models.
		for ( int i=0; i<pItem->GetStaticData()->GetNumAttachedModels( 0 ); ++i )
		{
			attachedmodel_t	*pModel = pItem->GetStaticData()->GetAttachedModelData( 0, i );

			if ( pModel->m_iModelDisplayFlags == kAttachedModelDisplayFlag_ViewModel )
				continue;

			FinishAttachAdditionalModel( pModel->m_pszModelName, pItem );
		}
	}

	CStudioHdr studioHdr( GetStudioHdr(), g_pMDLCache );

	// Hide any item associated groups.
	UpdateHiddenBodyGroups( pItem, 1 );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CPortalPlayerModelPanel::AddCarriedItem( CEconItemView *pItem )
{
	int iNewItemLoadoutSlot = pItem->GetStaticData()->GetLoadoutSlot( m_iBot );

	// Don't add it to our items to carry if we already have an item in that loadout slot
	FOR_EACH_VEC( m_ItemsToCarry, i )
	{
		int iLoadoutSlot = m_ItemsToCarry[i].GetStaticData()->GetLoadoutSlot( m_iBot );
		if ( iNewItemLoadoutSlot == iLoadoutSlot )
			return -1;
	}

	int iIdx = m_ItemsToCarry.AddToTail();
	m_ItemsToCarry[iIdx] = *pItem;
	return iIdx;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::ClearCarriedItems( void )
{
	RemoveAdditionalModels();
	m_ItemsToCarry.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::RemoveAdditionalModels( void )
{
	ClearMergeMDLs();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::FinishAttachAdditionalModel( const char *pMDLName, CEconItemView *pItem )
{
	MDLHandle_t hMDL = SetMergeMDL( pMDLName, static_cast<IClientRenderable*>(pItem) );

	int nBody = 0;
	if ( pItem->GetStaticData()->UsesPerClassBodygroups( m_iTeam ) )
	{
		CMDL *pMDL = GetMergeMDL(hMDL);
		if ( pMDL )
		{
			// Classes start at 1, bodygroups at 0, so we shift them all back 1.
			CStudioHdr sHDR( pMDL->GetStudioHdr() );
			::SetBodygroup( &sHDR, nBody, 1, m_iBot-1 );
			pMDL->m_nBody = nBody;
		}
	}
}

void CPortalPlayerModelPanel::SetStyle( int iStyle )
{
	m_iStyle = iStyle;
	SetTeam( m_iTeam );
}

void CPortalPlayerModelPanel::SetTeam( int iTeam )
{
	m_iTeam = iTeam;

	/*
	// Set the skin for all other equipped items (wearables, etc).
	for ( int i=0; i<m_vecDynamicAssetsLoaded.Count(); i++ )
	{
		const model_t *pModel = modelinfo->GetModel( m_vecDynamicAssetsLoaded[i] );
		if ( pModel )
		{
			MDLHandle_t hMDL = modelinfo->GetCacheHandle( pModel );
			CMDL *pMDL = GetMergeMDL( hMDL );
			if ( pMDL )
			{
				// Ask the item for a skin...
				int nSkin = m_vecItemsLoaded[i].GetSkin( m_iTeam );

				if ( nSkin == -1 )
				{
					// ... the item doesn't provide a skin.

					// Find out if we need to use a style specific skin...
					if ( m_vecItemsLoaded[i].HasStyles() )
					{
						nSkin = m_vecItemsLoaded[i].GetStyleSkin( m_iStyle );
					}
					
					// ... if not, use the team skin.
					if ( nSkin == -1 )
					{
						nSkin = iTeam == TEAM_RED ? 0 : 1;
					}
				}

				pMDL->m_nSkin = nSkin;
			}
		}
	}
	*/
}

static int ClassZoomZ[] =
{
	0,
	25, // P2BOT_PBODY,
	5, // P2BOT_ATLAS,	
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::ToggleZoom( int iClass )
{
	if ( m_bZoomedToHead )
	{
		m_vecPlayerPos.x += 100;
		m_vecPlayerPos.z += ClassZoomZ[iClass];
	}
	else
	{
		m_vecPlayerPos.x -= 100;
		m_vecPlayerPos.z -= ClassZoomZ[iClass];
	}

	SetModelAnglesAndPosition( m_angPlayer, m_vecPlayerPos );

	m_bZoomedToHead = !m_bZoomedToHead;
}

//-----------------------------------------------------------------------------
// input
//-----------------------------------------------------------------------------
void CPortalPlayerModelPanel::OnMouseDoublePressed( vgui::MouseCode code )
{
	// Deliberately swallowing this to stop base class moving the view
}