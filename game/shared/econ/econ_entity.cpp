//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "econ_entity_creation.h"
#include "vgui/ilocalize.h"
#include "tier3/tier3.h"

#if defined( CLIENT_DLL )
#define UTIL_VarArgs VarArgs

#include "econ_item_inventory.h"
#include "model_types.h"
#include "eventlist.h"
#include "networkstringtable_clientdll.h"
#include "c_portal_player.h"
#include "vgui_int.h"

#if defined(TF_CLIENT_DLL)
#include "c_tf_player.h"
#include "tf_gamerules.h"
#include "c_playerresource.h"
#endif

#else // defined( CLIENT_DLL )

#include "activitylist.h"
#include "portal_player.h"

#if defined(TF_DLL)
#include "tf_player.h"
#endif
#endif // defined( CLIENT_DLL )

#include "portal_mp_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef NETWORK_ECON_ENTITIES
IMPLEMENT_NETWORKCLASS_ALIASED( EconEntity, DT_EconEntity )
IMPLEMENT_NETWORKCLASS_ALIASED( BaseAttributableItem, DT_BaseAttributableItem )
#endif // #ifdef NETWORK_ECON_ENTITIES

#if defined( CLIENT_DLL )
bool ParseItemKeyvalue( void *pObject, typedescription_t *pFields, int iNumFields, const char *szKeyName, const char *szValue );
#endif

#if defined(_DEBUG)
extern ConVar item_debug;
extern ConVar item_debug_validation;
#endif

#ifdef NETWORK_ECON_ENTITIES
BEGIN_NETWORK_TABLE( CEconEntity , DT_EconEntity )
#if !defined( CLIENT_DLL )
	#define DEFINE_ECON_ENTITY_NETWORK_TABLE() \
		SendPropDataTable( SENDINFO_DT( m_AttributeManager ), &REFERENCE_SEND_TABLE(DT_AttributeContainer) ),
#else
	#define DEFINE_ECON_ENTITY_NETWORK_TABLE() \
		RecvPropDataTable( RECVINFO_DT( m_AttributeManager ), 0, &REFERENCE_RECV_TABLE(DT_AttributeContainer) ),
#endif // CLIENT_DLL

BEGIN_NETWORK_TABLE( CEconEntity , DT_EconEntity )
	DEFINE_ECON_ENTITY_NETWORK_TABLE()
END_NETWORK_TABLE()
#endif // #ifdef NETWORK_ECON_ENTITIES

#ifdef GAME_DLL
BEGIN_DATADESC( CEconEntity )
END_DATADESC()
#endif

//
// Duplicating CEconEntity's network table and data description for backwards compat with demos.
// NOTE: NOTE_RENAMED_RECVTABLE() will not work with this class.
//
#ifdef NETWORK_ECON_ENTITIES
BEGIN_NETWORK_TABLE( CBaseAttributableItem, DT_BaseAttributableItem )
	DEFINE_ECON_ENTITY_NETWORK_TABLE()
END_NETWORK_TABLE()
#endif // #ifdef NETWORK_ECON_ENTITIES

#ifdef GAME_DLL
BEGIN_DATADESC( CBaseAttributableItem )
END_DATADESC()
#endif

#ifdef TF_CLIENT_DLL
extern ConVar cl_flipviewmodels;
#endif


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconEntity::CEconEntity()
{
	// Inform base entity system that we can deal with dynamic models
	EnableDynamicModels();

	m_iOldOwnerClass = 0;
#ifdef CLIENT_DLL
	m_flFlexDelayTime = 0.0f;
	m_flFlexDelayedWeight = NULL;
	m_iNumOwnerValidationRetries = 0;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconEntity::~CEconEntity()
{
#ifdef CLIENT_DLL
	SetParticleSystemsVisible( false );
	delete [] m_flFlexDelayedWeight;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CStudioHdr * CEconEntity::OnNewModel()
{
	CStudioHdr* hdr = BaseClass::OnNewModel();

#ifdef GAME_DLL
	// Adjust class-specific bodygroup after model load if we have a model and a class
	if ( hdr && m_iOldOwnerClass > 0 )
	{
		CEconItemView *pItem = GetAttributeContainer()->GetItem();
		if ( pItem && pItem->IsValid() && pItem->GetStaticData()->UsesPerClassBodygroups( GetTeamNumber() ) )
		{
			// Classes start at 1, bodygroups at 0
			SetBodygroup( 1, m_iOldOwnerClass - 1 );
		}
	}
#endif

#ifdef TF_CLIENT_DLL
	m_bValidatedOwner = false; // require item validation to re-run

	// If we're carried by a player, let him know he should recalc his bodygroups.
	C_TFPlayer *pPlayer = ToTFPlayer( GetOwnerEntity() );
	if ( pPlayer )
	{
		pPlayer->SetBodygroupsDirty();
	}

	// allocate room for delayed flex weights
	delete [] m_flFlexDelayedWeight;
	if ( hdr && hdr->numflexcontrollers() )
	{
		m_flFlexDelayedWeight = new float[  hdr->numflexcontrollers() ];
		memset( m_flFlexDelayedWeight, 0, sizeof( float ) * hdr->numflexdesc() ); 

		C_BaseFlex::LinkToGlobalFlexControllers( hdr );
	}
#endif // TF_CLIENT_DLL
	return hdr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::InitializeAttributes( void )
{
	m_AttributeManager.InitializeAttributes( this );
	m_AttributeManager.SetProviderType( PROVIDER_WEAPON );

#ifdef CLIENT_DLL
	if ( !m_bClientside )
		return;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::DebugDescribe( void )
{
	CEconItemView *pScriptItem = GetAttributeContainer()->GetItem();

	Msg("============================================\n");
	char tempstr[1024];
// FIXME:	ILocalize::ConvertUnicodeToANSI( pScriptItem->GetItemName(), tempstr, sizeof(tempstr) );
	const char *pszQualityString = EconQuality_GetQualityString( (EEconItemQuality)pScriptItem->GetItemQuality() );
	Msg("%s \"%s\" (level %d)\n", pszQualityString ? pszQualityString : "[unknown]", tempstr, pScriptItem->GetItemLevel() );
	// FIXME: ILocalize::ConvertUnicodeToANSI( pScriptItem->GetAttributeDescription(), tempstr, sizeof(tempstr) );
	Msg("%s", tempstr );
	Msg("\n============================================\n");
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::UpdateOnRemove( void )
{
	SetOwnerEntity( NULL );
	ReapplyProvision();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::ReapplyProvision( void )
{
#ifdef GAME_DLL
	UpdateModelToClass();
#endif

	CBaseEntity *pNewOwner = GetOwnerEntity();
	if ( pNewOwner == m_hOldProvidee.Get() )
		return;

	// Remove ourselves from the old providee's list
	if ( m_hOldProvidee.Get() )
	{
		GetAttributeManager()->StopProvidingTo( m_hOldProvidee.Get() );
	}

	// Add ourselves to our new owner's provider list
	if ( pNewOwner )
	{
		GetAttributeManager()->ProvideTo( pNewOwner );
	}

	m_hOldProvidee = pNewOwner;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Activity CEconEntity::TranslateViewmodelHandActivity( Activity actBase )
{
	CEconItemView *pItem = GetAttributeContainer()->GetItem();
	if ( pItem && pItem->IsValid() )
	{
		GameItemDefinition_t *pStaticData = pItem->GetStaticData();
		if ( pStaticData && pStaticData->ShouldAttachToHands() )
		{
			return TranslateViewmodelHandActivityInternal(actBase);
		}
	}

	return actBase;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::UpdateModelToClass( void )
{
#ifdef PORTAL2
	CEconItemView *pItem = GetAttributeContainer()->GetItem();
	if ( !pItem->IsValid() )
		return;

	const char *pszModel = NULL;

	CPortal_Player *pPlayer = ToPortalPlayer( GetOwnerEntity() );
	m_iOldOwnerClass = ( pPlayer->GetTeamNumber() == TEAM_BLUE ) ? P2BOT_ATLAS : P2BOT_PBODY;

	// If we attach to hands, we need to use the hand models
	pszModel = pItem->GetPlayerDisplayModel( m_iOldOwnerClass );
	if ( pszModel && pszModel[0] )
	{
		SetModel( pszModel );
	}

	if ( pItem->GetStaticData()->UsesPerClassBodygroups( GetTeamNumber() ) )
	{
		// Classes start at 1, bodygroups at 0, so we shift them all back 1.
		SetBodygroup( 1, (m_iOldOwnerClass-1) );
	}
#endif // PORTAL2
}


#if !defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::OnOwnerClassChange( void )
{
	CPortal_Player *pPlayer = ToPortalPlayer( GetOwnerEntity() );
	if ( pPlayer )
	{
		int iBot = ( pPlayer->GetTeamNumber() == TEAM_BLUE ) ? P2BOT_ATLAS : P2BOT_PBODY;
		if ( iBot != m_iOldOwnerClass )
		{
			UpdateModelToClass();
		}
	}
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconEntity::CalculateVisibleClassFor( CBaseCombatCharacter *pPlayer )
{
	return ( pPlayer->GetTeamNumber() == TEAM_BLUE ) ? P2BOT_ATLAS : P2BOT_PBODY;
}
#endif

//-----------------------------------------------------------------------------
// Purpose: double duty function - sets up model for current player class, and
// also sets bodygroups if the correct model is fully loaded.
//-----------------------------------------------------------------------------
void CEconEntity::PlayAnimForPlaybackEvent( wearableanimplayback_t iPlayback )
{
	CEconItemView *pItem = GetAttributeContainer()->GetItem();
	if ( !pItem->IsValid() || !GetOwnerEntity() )
		return;

	int iTeamNum = GetOwnerEntity()->GetTeamNumber();
	int iAnims = pItem->GetStaticData()->GetNumAnimations( iTeamNum );
	for ( int i = 0; i < iAnims; i++ )
	{
		animation_on_wearable_t *pData = pItem->GetStaticData()->GetAnimationData( iTeamNum, i );
		if ( pData && pData->iPlayback == iPlayback && pData->pszActivity )
		{
			// If this is the first time we've tried to use it, find the activity
			if ( pData->iActivity == -2 )
			{
				pData->iActivity = ActivityList_IndexForName( pData->pszActivity );
			}

			int sequence = SelectWeightedSequence( (Activity)pData->iActivity ); 
			if ( sequence != ACTIVITY_NOT_AVAILABLE )
			{
				ResetSequence( sequence );
				SetCycle( 0 );

#if !defined( CLIENT_DLL )
				if ( IsUsingClientSideAnimation() )
				{
					ResetClientsideFrame();
				}
#endif
			}
			return;
		}
	}
}

#endif // !CLIENT_DLL

#if defined( CLIENT_DLL )
// It's okay to draw attached entities with these models.
const char* g_modelWhiteList[] =
{
	"models/weapons/w_models/w_toolbox.mdl",
	"models/weapons/w_models/w_sapper.mdl",
	"models/flag/briefcase.mdl",
};

//-----------------------------------------------------------------------------
// Purpose: TF prevents drawing of any entity attached to players that aren't items in the inventory of the player.
//			This is to prevent servers creating fake cosmetic items and attaching them to players.
//-----------------------------------------------------------------------------
bool CEconEntity::ValidateEntityAttachedToPlayer( bool &bShouldRetry )
{
	bShouldRetry = false;

	// We only use this variable in debug or on the client.
#if defined( _DEBUG ) || defined( TF_CLIENT_DLL )
	bool bItemDebugValidation = false;
#endif // defined( _DEBUG ) || defined( TF_CLIENT_DLL )

#ifdef _DEBUG
	bItemDebugValidation = item_debug_validation.GetBool();

	// Always valid in debug if item_debug_validation is disabled
	if ( !bItemDebugValidation )
		return true;
#endif // _DEBUG

#if defined( TF_CLIENT_DLL )
	// Always valid in item testing mode
	if ( TFGameRules()->IsInItemTestingMode() )
		return true;

	C_TFPlayer *pOwner = ToTFPlayer( GetOwnerEntity() );

	// If we're not carried by a player, we're not valid. This prevents them
	// parenting hats to ents that they then parent to the player.
	if ( !pOwner )
	{
		//Msg( "NO OWNER SET! %i\n", m_iNumOwnerValidationRetries );
		bShouldRetry = ( m_iNumOwnerValidationRetries < 500 );
		m_iNumOwnerValidationRetries++;
		return false;
	}

	// The owner entity must also be a move parent of this entity.
	bool bPlayerIsParented = false;
	C_BaseEntity *pEntity = this;
	while ( (pEntity = pEntity->GetMoveParent()) != NULL )
	{
		if ( pOwner == pEntity )
		{
			bPlayerIsParented = true;
			break;
		}
	}

	if ( !bPlayerIsParented )
	{
		//Msg( "NOT PARENTED! %i\n", m_iNumOwnerValidationRetries );
		bShouldRetry = ( m_iNumOwnerValidationRetries < 500 );
		m_iNumOwnerValidationRetries++;
		return false;
	}

	m_iNumOwnerValidationRetries = 0;

	bool bOwnerIsBot = false;
#if defined( _DEBUG ) || defined( TF_PVE_MODE )
	// We only need this in debug (for item_debug_validation) or PvE mode
	bOwnerIsBot = pOwner->IsABot(); // THIS IS INSECURE -- DO NOT USE THIS OUTSIDE OF DEBUG OR PVE MODE
#endif

#ifdef TF_PVE_MODE
	// Allow bots to use anything in PvE mode
	if ( bOwnerIsBot && TFGameRules()->IsPVEModeActive() )
		return true;
#endif // TF_PVE_MODE

	int iClass = pOwner->GetPlayerClass()->GetClassIndex();

	// Allow all weapons parented to the local player
	if ( pOwner == C_BasePlayer::GetLocalPlayer() )
	{
		// They can change the owner entity, so we have to keep checking.
		bShouldRetry = true;
		return true;
	}

	// HACK: For now, if our owner is a disguised spy, we assume everything is valid.
	if ( (pOwner->m_Shared.InCond( TF_COND_DISGUISED ) || pOwner->m_Shared.InCond( TF_COND_DISGUISING )) && iClass == TF_CLASS_SPY )
	{
		bShouldRetry = true; // Keep checking in case the player switches class or becomes no longer disguised
		return true;
	}

	// If our owner is a disguised spy, we validate everything based 
	// on the items carried by the person we're disguised as.
	/*if ( pOwner->m_Shared.InCond( TF_COND_DISGUISED ) )
	{
		// DAMN: This won't work. If our disguise target is a player we've never seen before,
		//		 we won't have a client entity, and hence we don't have their inventory.
		C_TFPlayer *pDisguiseTarget = ToTFPlayer( pOwner->m_Shared.GetDisguiseTarget() );
		if ( pDisguiseTarget && pDisguiseTarget != pOwner )
		{
			pOwner = pDisguiseTarget;
			iClass = pOwner->GetPlayerClass()->GetClassIndex();
		}
		else
		{
			// We're not disguised as a specific player. Make sure we lookup base weapons with the disguise class.
			iClass = pOwner->m_Shared.GetDisguiseClass();
		}
	}
	*/

	const char *pszClientModel = modelinfo->GetModelName( GetModel() );
	if ( pszClientModel && g_modelWhiteList[0] )
	{
		// Certain builder models are okay to have.
		for ( int i=0; i<ARRAYSIZE( g_modelWhiteList ); ++i )
		{
				if ( FStrEq( pszClientModel, g_modelWhiteList[i] ) )
					return true;
		}
	}

	// If our player doesn't have an inventory, we're not valid. 
	CTFPlayerInventory *pInv = pOwner->Inventory();
	if ( !pInv )
		return false;

	// If we've lost connection to the GC, let's just trust the server to avoid breaking the appearance for everyone.
	bool bSkipInventoryCheck = bItemDebugValidation && bOwnerIsBot; // will always be false in release builds
	if ( ( !pInv->GetSOC() || !pInv->GetSOC()->BIsInitialized() ) && !bSkipInventoryCheck )
	{
		bShouldRetry = true;
		return true;
	}

	CEconItemView *pScriptItem = GetAttributeContainer()->GetItem();

	// If the item isn't valid, we're probably an extra wearable for another item. See if our model is 
	// a model specified as the extra wearable for any of the items we have equipped.
	if ( !pScriptItem->IsValid() )
	{
		// Uninitialized client models return their model as '?'
		if ( pszClientModel && pszClientModel[0] != '?' )
		{
			CSteamID steamIDForPlayer;
			pOwner->GetSteamID( &steamIDForPlayer );

			for ( int i = 0; i < LOADOUT_POSITION_COUNT; i++ )
			{
				CEconItemView *pItem = TFInventoryManager()->GetItemInLoadoutForClass( iClass, i, &steamIDForPlayer );
				if ( pItem && pItem->IsValid() )
				{
					const char *pszAttached = pItem->GetExtraWearableModel();
					if ( pszAttached && pszAttached[0] )
					{
						if ( FStrEq( pszClientModel, pszAttached ) )
							return true;
					}
				}
			}
		}
		else if ( pszClientModel && pszClientModel[0] == '?' )
		{
			bShouldRetry = true;
		}

		return false;
	}

	// Skip this check for bots if item_debug_validation is enabled.
	if ( !pInv->GetInventoryItemByItemID( pScriptItem->GetItemID() ) && !bSkipInventoryCheck )
	{
		// If it's a base item, we allow it.
		CEconItemView *pBaseItem = TFInventoryManager()->GetBaseItemForClass( iClass, pScriptItem->GetStaticData()->GetLoadoutSlot(iClass) );
		if ( *pScriptItem != *pBaseItem )
		{
			const wchar_t *pwzItemName = pScriptItem->GetItemName();

			char szItemName[ MAX_ITEM_NAME_LENGTH ];
			ILocalize::ConvertUnicodeToANSI( pwzItemName, szItemName, sizeof( szItemName ) );

#ifdef _DEBUG
			Warning("Item '%s' attached to %s, but it's not in his inventory.\n", szItemName, pOwner->GetPlayerName() );
#endif
			return false;
		}
	}

	// Our model has to match the model in our script
	const char *pszScriptModel = pScriptItem->GetWorldDisplayModel();
	if ( !pszScriptModel )
	{
		pszScriptModel = pScriptItem->GetPlayerDisplayModel( iClass );
	}

	if ( pszClientModel && pszClientModel[0] && pszClientModel[0] != '?' )
	{
		// A model was set on the entity, let's make sure it matches the model in the script.
		if ( !pszScriptModel || !pszScriptModel[0] )
			return false;
		if ( FStrEq( pszClientModel, pszScriptModel ) == false )
			return false;
	}
	else
	{
		// The client model was not set, so check that there isn't a model set in the script either.
		if ( pszScriptModel && pszScriptModel[0] )
		{
			if ( pszClientModel[0] == '?' )
				bShouldRetry = true;

			return false;
		}
	}

	return true;
#else
	return false;
#endif
}


//-----------------------------------------------------------------------------
// Purpose: Set a material override for this entity via code
//-----------------------------------------------------------------------------
void CEconEntity::SetMaterialOverride( int team, const char *pszMaterial )
{
	if ( team >= 0 && team < TEAM_VISUAL_SECTIONS )
	{
		m_MaterialOverrides[ team ].Init( pszMaterial, TEXTURE_GROUP_CLIENT_EFFECTS );
	}
}


//-----------------------------------------------------------------------------
void CEconEntity::SetMaterialOverride( int team, CMaterialReference &ref )
{
	if ( team >= 0 && team < TEAM_VISUAL_SECTIONS )
	{
		m_MaterialOverrides[ team ].Init( ref );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void C_ViewmodelAttachmentModel::SetOuter( CEconEntity *pOuter )
{
	m_hOuter = pOuter;
	SetOwnerEntity( pOuter );

	CEconItemView *pItem = pOuter->GetAttributeContainer()->GetItem();
	if ( pItem->IsValid() )
	{
		m_bAlwaysFlip = pItem->GetStaticData()->ShouldFlipViewmodels();
	}
}

bool C_ViewmodelAttachmentModel::InitializeAsClientEntity( const char *pszModelName, bool bRenderWithViewModels )
{
	if ( !BaseClass::InitializeAsClientEntity( pszModelName, bRenderWithViewModels ) )
		return false;

	AddEffects( EF_BONEMERGE );
	AddEffects( EF_BONEMERGE_FASTCULL );

	// Invisible by default, and made visible->drawn->made invisible when the viewmodel is drawn
	AddEffects( EF_NODRAW );
	return true;
}

int C_ViewmodelAttachmentModel::InternalDrawModel( int flags, const RenderableInstance_t &instance )
{
#ifdef TF_CLIENT_DLL
	CMatRenderContextPtr pRenderContext( materials );
	if ( cl_flipviewmodels.GetBool() != m_bAlwaysFlip )
	{
		pRenderContext->CullMode( MATERIAL_CULLMODE_CW );
	}
#endif
	int r = BaseClass::InternalDrawModel( flags, instance );

#ifdef TF_CLIENT_DLL
	pRenderContext->CullMode( MATERIAL_CULLMODE_CCW );
#endif

	return r;
}

void C_ViewmodelAttachmentModel::StandardBlendingRules( CStudioHdr *pStudioHdr, Vector pos[], QuaternionAligned q[], float currentTime, int boneMask )
{
	BaseClass::StandardBlendingRules( pStudioHdr, pos, q, currentTime, boneMask );

	// Will it blend?

	if ( !m_hOuter )
		return;

	m_hOuter->ViewModelAttachmentBlending( pStudioHdr, pos, q, currentTime, boneMask );
}

void FormatViewModelAttachment( C_BasePlayer *pPlayer, Vector &vOrigin, bool bInverse );
void C_ViewmodelAttachmentModel::FormatViewModelAttachment( int nAttachment, matrix3x4_t &attachmentToWorld )
{
	if ( m_hOuter )
	{
		C_BasePlayer *pPlayer = ToBasePlayer( m_hOuter->GetMoveParent() );
		if ( pPlayer )
		{
			Vector vecOrigin;
			MatrixPosition( attachmentToWorld, vecOrigin );
			::FormatViewModelAttachment( pPlayer, vecOrigin, false );
			PositionMatrix( vecOrigin, attachmentToWorld );
		}
	}
}

int C_ViewmodelAttachmentModel::GetSkin( void )
{
#ifdef TF_CLIENT_DLL
	// TODO: Oops - this is a game agnostic system. We need to move the GetSkinOverride() into CBaseCombatWeapon
	if ( m_hOuter != NULL )
	{
		CTFWeaponBase *pWeapon = assert_cast< CTFWeaponBase * >( m_hOuter->MyCombatWeaponPointer() );

		if ( pWeapon )
		{
			int nSkin = pWeapon->GetSkinOverride();
			if ( nSkin != -1 )
			{
				return nSkin;
			}
		}
	}
#endif

	return BaseClass::GetSkin();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::Release( void )
{
	if ( m_hViewmodelAttachment )
	{
		m_hViewmodelAttachment->Release();
	}

	BaseClass::Release();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::SetDormant( bool bDormant )
{
	// If I'm burning, stop the burning sounds
	if ( !IsDormant() && bDormant && m_bParticleSystemsCreated )
	{
		SetParticleSystemsVisible( false );
	}

	BaseClass::SetDormant( bDormant );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::OnPreDataChanged( DataUpdateType_t type )
{
	BaseClass::OnPreDataChanged( type );

	m_iOldTeam = m_iTeamNum;
}

IMaterial *CreateTempMaterialForPlayerLogo( int iPlayerIndex, player_info_t *info, char *texname, int nchars );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::OnDataChanged( DataUpdateType_t updateType )
{
	// If we were just created, setup from the script files
	if ( updateType == DATA_UPDATE_CREATED )
	{
		InitializeAttributes();
		m_bParticleSystemsCreated = false;
		m_bAttachmentDirty = true;
	}

	BaseClass::OnDataChanged( updateType );

	GetAttributeContainer()->OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		CEconItemView *pItem = m_AttributeManager.GetItem();

#if defined(_DEBUG)
		if ( item_debug.GetBool() )
		{
			DebugDescribe();
		}
#endif

		// Find & cache for easy leaf code usage
		for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
		{
			const char *pszMaterial = pItem->GetStaticData()->GetMaterialOverride( team );
			if ( pszMaterial )
			{
				m_MaterialOverrides[team].Init( pszMaterial, TEXTURE_GROUP_CLIENT_EFFECTS );
			}
		}
	}

	UpdateAttachmentModels();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::UpdateAttachmentModels( void )
{
	CEconItemView *pItem = GetAttributeContainer()->GetItem();
	GameItemDefinition_t *pItemDef = pItem && pItem->IsValid() ? pItem->GetStaticData() : NULL;

	// Update the state of additional model attachments
	m_vecAttachedModels.Purge();
	if ( pItemDef )
	{
		int iTeamNumber = GetTeamNumber();
		int iAttachedModels = pItemDef->GetNumAttachedModels( iTeamNumber );
		for ( int i = 0; i < iAttachedModels; i++ )
		{
			attachedmodel_t	*pModel = pItemDef->GetAttachedModelData( iTeamNumber, i );

			int iModelIndex = modelinfo->GetModelIndex( pModel->m_pszModelName );
			if ( iModelIndex >= 0 )
			{
				AttachedModelData_t attachedModelData;
				attachedModelData.m_pModel			   = modelinfo->GetModel( iModelIndex );
				attachedModelData.m_iModelDisplayFlags = pModel->m_iModelDisplayFlags;
				m_vecAttachedModels.AddToTail( attachedModelData );
			}
		}
	}

	// Update the state of attachment models for this item
 	bool bItemNeedsAttachment = pItemDef && (pItemDef->ShouldAttachToHands() || pItemDef->ShouldAttachToHandsVMOnly());
	if ( bItemNeedsAttachment )
	{
		bool bShouldShowAttachment = false;
		CBasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
		CBasePlayer *pOwner = ToBasePlayer( GetOwnerEntity() );
		bShouldShowAttachment = ( pOwner && (pOwner == pLocalPlayer) || ( pLocalPlayer->GetObserverMode() == OBS_MODE_IN_EYE && pLocalPlayer->GetObserverTarget() == pOwner ) );
		if ( bShouldShowAttachment && AttachmentModelsShouldBeVisible() )
		{
			if ( !m_hViewmodelAttachment )
			{
				C_BaseViewModel *vm = pOwner->GetViewModel( 0 );
				if ( vm )
				{
					C_ViewmodelAttachmentModel *pEnt = new class C_ViewmodelAttachmentModel;
					if ( !pEnt )
						return;

					pEnt->SetOuter( this );
					if ( pEnt->InitializeAsClientEntity( pItem->GetPlayerDisplayModel(), true ) == false )
						return;

					m_hViewmodelAttachment = pEnt;
					m_hViewmodelAttachment->SetParent( vm );
					m_hViewmodelAttachment->SetLocalOrigin( vec3_origin );
					m_hViewmodelAttachment->UpdatePartitionListEntry();
					m_hViewmodelAttachment->CollisionProp()->UpdatePartition();
					m_hViewmodelAttachment->UpdateVisibility();

					m_bAttachmentDirty = true;
				}
			}
			else if ( m_hViewmodelAttachment )
			{
				// If a player changes team, we may need to update the skin on the attachment weapon model
				if ( m_iOldTeam != m_iTeamNum )
				{
					m_bAttachmentDirty = true;
				}
			}

			// We can't pull data from the viewmodel until we're actually the active weapon.
			if ( m_bAttachmentDirty && m_hViewmodelAttachment )
			{
// 				CBasePlayer *pOwner = ToBasePlayer( GetOwnerEntity() );
// 				C_BaseViewModel *vm = pOwner->GetViewModel( 0 );
// 				if ( vm && vm->GetWeapon() == this )
// 				{
// 					m_hViewmodelAttachment->SetSkin( vm->GetSkin() );
// 					m_bAttachmentDirty = false;
// 				}

				// ROBIN: Unhooked base combat weapon from econ entity
				m_bAttachmentDirty = false;
			}
			return;
		}
	}

	// If we get here we shouldn't have an attachment.
	if ( m_hViewmodelAttachment )
	{
		m_hViewmodelAttachment->Release();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::HasCustomParticleSystems( void ) const
{
	// This is dumb -- we fill up a dynamic array and then use it for nothing except
	// to see if it's empty. It would make more sense to cache this list off somewhere.
	CUtlVector<const attachedparticlesystem_t *> vecParticles;
	GetEconParticleSystems( &vecParticles );

	return vecParticles.Count() > 0;
}

//-----------------------------------------------------------------z------------
// Purpose: Create / Destroy particle systems on this item as appropriate
//-----------------------------------------------------------------------------
void CEconEntity::UpdateParticleSystems( void )
{
	if ( !HasCustomParticleSystems() )
		return;

	bool bVisible = false;
	if ( IsEffectActive( EF_NODRAW ) || !ShouldDraw() )
	{
		bVisible = false;
	}
	else if ( !GetOwnerEntity() && !IsDormant() )
	{
		bVisible = true;
	}
	else if ( GetOwnerEntity() && !GetOwnerEntity()->IsDormant() && GetOwnerEntity()->IsPlayer() )
	{
		bVisible = true;
	}

	if ( bVisible )
	{
		bVisible = ShouldDrawParticleSystems();
	}

	SetParticleSystemsVisible( bVisible );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconEntity::ShouldDrawParticleSystems( void )
{
#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
	C_TFPlayer *pPlayer = ToTFPlayer( GetOwnerEntity() );
	if ( pPlayer )
	{
		bool bStealthed = pPlayer->m_Shared.InCond( TF_COND_STEALTHED );
		if ( bStealthed )
			return false;
		bool bDisguised = pPlayer->m_Shared.InCond( TF_COND_DISGUISED );
		if ( bDisguised )
		{
			CTFWeaponBase *pWeapon = dynamic_cast<CTFWeaponBase*>( this );
			bool bDisguiseWeapon = pWeapon && pWeapon->m_bDisguiseWeapon;
			if ( !bDisguiseWeapon )
			{
				return false;
			}
		}
	}
#endif

	// Make sure the entity we're attaching to is being drawn
	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pLocalPlayer )
	{
		C_BaseEntity *pEffectOwner = this;
		if ( pLocalPlayer == GetOwnerEntity() && pLocalPlayer->GetViewModel() && !pLocalPlayer->ShouldDrawLocalPlayer() )
		{
			pEffectOwner = pLocalPlayer->GetViewModel();
		}

		if ( !pEffectOwner->ShouldDraw() )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconEntity::FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options )
{
	if ( !InternalFireEvent( origin, angles, event, options ) )
	{
		BaseClass::FireEvent( origin, angles, event, options );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconEntity::OnFireEvent( C_BaseViewModel *pViewModel, const Vector& origin, const QAngle& angles, int event, const char *options )
{
	return InternalFireEvent( origin, angles, event, options );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconEntity::InternalFireEvent( const Vector& origin, const QAngle& angles, int event, const char *options )
{
	switch( event )
	{
	case AE_CL_BODYGROUP_SET_VALUE_CMODEL_WPN:
		if ( m_hViewmodelAttachment )
		{
			// Translate it into a set bodygroup event on our attached weapon
			m_hViewmodelAttachment->FireEvent( origin, angles, AE_CL_BODYGROUP_SET_VALUE, options );
		}
		return true;
		break;
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose: Does this model use delayed flex weights?
//-----------------------------------------------------------------------------
bool CEconEntity::UsesFlexDelayedWeights()
{
	return m_flFlexDelayedWeight != NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Rendering callback to allow the client to set up all the model specific flex weights
//-----------------------------------------------------------------------------
void CEconEntity::SetupWeights( const matrix3x4_t *pBoneToWorld, int nFlexWeightCount, float *pFlexWeights, float *pFlexDelayedWeights )
{
	if ( GetModelPtr() && GetModelPtr()->numflexcontrollers() )
	{
		if ( IsEffectActive( EF_BONEMERGE ) && GetMoveParent() )
		{
			C_BaseFlex *pParentFlex = dynamic_cast<C_BaseFlex*>( GetMoveParent() );
			if ( pParentFlex )
			{
				if ( pParentFlex->SetupGlobalWeights( pBoneToWorld, nFlexWeightCount, pFlexWeights, pFlexDelayedWeights ) )
				{
					// convert the flex controllers into actual flex values
					C_BaseFlex::RunFlexRules( GetModelPtr(), pFlexWeights );
					
					// aim the eyes
					// SetViewTarget( hdr ); // FIXME: Not enough info yet
					
					// process local versions of the delay weights
					if ( pFlexDelayedWeights )
					{
						C_BaseFlex::RunFlexDelay( nFlexWeightCount, pFlexWeights, m_flFlexDelayedWeight, m_flFlexDelayTime );
						memcpy( pFlexDelayedWeights, m_flFlexDelayedWeight, sizeof( float ) * nFlexWeightCount );
					}
					return;
				}
			}
		}
	}

	BaseClass::SetupWeights( pBoneToWorld, nFlexWeightCount, pFlexWeights, pFlexDelayedWeights );
	return;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void cc_dump_particlemanifest()
{
	Msg("Dumping particle list:\n");
	for ( int i = 0; i < g_pParticleSystemMgr->GetParticleSystemCount(); i++ )
	{
		const char *pParticleSystemName = g_pParticleSystemMgr->GetParticleSystemNameFromIndex(i);
		Msg(" %d: %s\n", i, pParticleSystemName );
	}
}
static ConCommand dump_particlemanifest( "dump_particlemanifest", cc_dump_particlemanifest, "Dump the list of particles loaded.", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::GetEconParticleSystems( CUtlVector<const attachedparticlesystem_t *> *out_pvecParticleSystems ) const
{
	Assert( out_pvecParticleSystems );
	
	const CEconItemView *pEconItemView = m_AttributeManager.GetItem();
	if ( pEconItemView )
	{
		const GameItemDefinition_t *pItemDef = pEconItemView->GetStaticData();

		// Count static particles included in the item definition -- these are things like
		// the kritzkrieg particles or the milk splash particles.
		const int iStaticParticleCount = pItemDef->GetNumAttachedParticles( GetTeamNumber() );
		for ( int i = 0; i < iStaticParticleCount; i++ )
		{
			out_pvecParticleSystems->AddToTail( pItemDef->GetAttachedParticleData( GetTeamNumber(), i ) );
		}

		// Do we have a particle effect that goes along with our specific quality? Self-made
		// and community items have a sparkle, for example.
		const int iQualityParticleType = pEconItemView->GetQualityParticleType();
		if ( iQualityParticleType > 0 )
		{
			out_pvecParticleSystems->AddToTail( GetItemSchema()->GetAttributeControlledParticleSystem( iQualityParticleType ) );
		}
	}

	// Do we have particle systems added on via static attributes (ie., pipe smoke)?
	// Note that this is functionally identical to the dynamic unusual particles. We don't support
	// having multiple attributes of the same type with independent values so we split these out
	// at a higher level, limiting ourself to one of each.
	int iStaticParticleEffect = 0;
	CALL_ATTRIB_HOOK_INT( iStaticParticleEffect, set_attached_particle_static );
	if ( iStaticParticleEffect > 0 )
	{
		out_pvecParticleSystems->AddToTail( GetItemSchema()->GetAttributeControlledParticleSystem( iStaticParticleEffect ) );
	}

	// Do we have particle systems added on dynamically (ie., unusuals?)?
	int iDynamicParticleEffect = 0;
	CALL_ATTRIB_HOOK_INT( iDynamicParticleEffect, set_attached_particle );
	if ( iDynamicParticleEffect > 0 )
	{
		out_pvecParticleSystems->AddToTail( GetItemSchema()->GetAttributeControlledParticleSystem( iDynamicParticleEffect ) );
	}

	// Clean up our list in case we fed in bad data from the schema or wherever.
	for ( int i = out_pvecParticleSystems->Count() - 1; i >= 0; i-- )
	{
		if ( !(*out_pvecParticleSystems)[i] ||
			 !(*out_pvecParticleSystems)[i]->pszSystemName ||
			 !(*out_pvecParticleSystems)[i]->pszSystemName[0] )
		{
			out_pvecParticleSystems->FastRemove( i );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::SetParticleSystemsVisible( bool bVisible )
{
	if ( bVisible == m_bParticleSystemsCreated )
		return;

	CUtlVector<const attachedparticlesystem_t *> vecParticleSystems;
	GetEconParticleSystems( &vecParticleSystems );
	
	FOR_EACH_VEC( vecParticleSystems, i )
	{
		const attachedparticlesystem_t *pSystem = vecParticleSystems[i];
		Assert( pSystem );
		Assert( pSystem->pszSystemName );
		Assert( pSystem->pszSystemName[0] );
		
		// Ignore custom particles. Weapons handle them in custom fashions.
		if ( pSystem->iCustomType )
			continue;

		UpdateSingleParticleSystem( bVisible, pSystem );
	}

	m_bParticleSystemsCreated = bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconEntity::UpdateSingleParticleSystem( bool bVisible, const attachedparticlesystem_t *pSystem )
{
	Assert( pSystem );

	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pLocalPlayer )
		return;

	const char *pszAttachmentName = pSystem->pszAttachmentName;

	if ( bVisible )
	{
		C_BaseEntity *pEffectOwner = this;
		if ( pLocalPlayer == GetOwnerEntity() && pLocalPlayer->GetViewModel() && !pLocalPlayer->ShouldDrawLocalPlayer() )
		{
			if ( pLocalPlayer->GetViewModel()->GetOwningWeapon() == pEffectOwner )
			{
				pEffectOwner = pLocalPlayer->GetViewModel();
			}
		}

		// We can't have fastcull on if we want particles attached to us
		if ( pEffectOwner == this )
		{
			RemoveEffects( EF_BONEMERGE_FASTCULL );
		}

		bool bAttached = false;
		if ( pszAttachmentName && pszAttachmentName[0] && pEffectOwner->GetBaseAnimating() )
		{
			int iAttachment = pEffectOwner->GetBaseAnimating()->LookupAttachment( pszAttachmentName );
			if ( iAttachment != INVALID_PARTICLE_ATTACHMENT )
			{
				pEffectOwner->ParticleProp()->Create( pSystem->pszSystemName, PATTACH_POINT_FOLLOW, pszAttachmentName );
				bAttached = true;
			}
		}

		// Attachments can fall back to following root bones if the attachment point wasn't found
		if ( !bAttached )
		{
			if ( pSystem->bFollowRootBone )
			{
				pEffectOwner->ParticleProp()->Create( pSystem->pszSystemName, PATTACH_ROOTBONE_FOLLOW );
			}
			else
			{
				pEffectOwner->ParticleProp()->Create( pSystem->pszSystemName, PATTACH_ABSORIGIN_FOLLOW );
			}
		}
	}
	else
	{
		// Stop it on both the viewmodel & the world model, because it may be removed due to first/thirdperson switch
		ParticleProp()->StopParticlesNamed( pSystem->pszSystemName, true );

		if ( pLocalPlayer->GetViewModel() )
		{
			pLocalPlayer->GetViewModel()->ParticleProp()->StopParticlesNamed( pSystem->pszSystemName, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::InitializeAsClientEntity( const char *pszModelName, bool bRenderWithViewModels )
{
	m_bClientside = true;
	return BaseClass::InitializeAsClientEntity( pszModelName, bRenderWithViewModels );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
IClientModelRenderable*	CEconEntity::GetClientModelRenderable()	
{ 
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CEconEntity::DrawModel( int flags, const RenderableInstance_t &instance )
{
	if ( !m_bReadyToDraw )
		return 0;

	C_BasePlayer *pOwner = ToBasePlayer( GetOwnerEntity() );

	if ( pOwner && C_BasePlayer::IsLocalPlayer( pOwner ) )
	{
		ACTIVE_SPLITSCREEN_PLAYER_GUARD_ENT( pOwner );
		if ( !g_pPortalRender->IsRenderingPortal() && !pOwner->ShouldDrawLocalPlayer() && !VGui_IsSplitScreen() )
			return 0;
	}

	int iRetVal = BaseClass::DrawModel( flags, instance );
	return iRetVal;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CEconEntity::InternalDrawModel( int flags, const RenderableInstance_t &instance )
{
	bool bUseOverride = (GetTeamNumber() >= 0 && GetTeamNumber() < TEAM_VISUAL_SECTIONS) && m_MaterialOverrides[GetTeamNumber()].IsValid();
	if ( bUseOverride && (flags & STUDIO_RENDER) )
	{
		modelrender->ForcedMaterialOverride( m_MaterialOverrides[GetTeamNumber()] );
	}

	int ret = BaseClass::InternalDrawModel( flags, instance );

	if ( bUseOverride && (flags & STUDIO_RENDER) )
	{
		modelrender->ForcedMaterialOverride( NULL );
	}

	return ret;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::ViewModel_IsTransparent( void )
{
	if ( m_hViewmodelAttachment != NULL && m_hViewmodelAttachment->IsTransparent() )
	{
		return true;
	}
	return IsTransparent();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::ViewModel_IsUsingFBTexture( void )
{
	if ( m_hViewmodelAttachment != NULL && m_hViewmodelAttachment->UsesPowerOfTwoFrameBufferTexture() )
	{
		return true;
	}
	return UsesPowerOfTwoFrameBufferTexture();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::IsOverridingViewmodel( void )
{
	bool bUseOverride = (GetTeamNumber() >= 0 && GetTeamNumber() < TEAM_VISUAL_SECTIONS) && m_MaterialOverrides[GetTeamNumber()].IsValid();
	bUseOverride = bUseOverride || (m_hViewmodelAttachment != NULL) || ( m_AttributeManager.GetItem()->GetStaticData()->GetNumAttachedModels( GetTeamNumber() ) > 0 );
	return bUseOverride;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CEconEntity::DrawOverriddenViewmodel( C_BaseViewModel *pViewmodel, int flags, const RenderableInstance_t &instance )
{
	int ret = 0;
	bool bIsAttachmentTranslucent = m_hViewmodelAttachment.Get() ? m_hViewmodelAttachment->IsTransparent() : false;
	bool bUseOverride = false;
	
	CEconItemView *pItem = GetAttributeContainer()->GetItem();
	bool bAttachesToHands = ( pItem->IsValid() && (pItem->GetStaticData()->ShouldAttachToHands() || pItem->GetStaticData()->ShouldAttachToHandsVMOnly()));

	// If the attachment is translucent, we need to render the viewmodel first
	if ( bIsAttachmentTranslucent && pViewmodel )
	{
		ret = pViewmodel->DrawOverriddenViewmodel( pViewmodel, flags, instance );
	}

	if ( flags & STUDIO_RENDER )
	{
		bUseOverride = (GetTeamNumber() >= 0 && GetTeamNumber() < TEAM_VISUAL_SECTIONS) && m_MaterialOverrides[GetTeamNumber()].IsValid();
		if ( bUseOverride )
		{
			modelrender->ForcedMaterialOverride( m_MaterialOverrides[GetTeamNumber()] );
		}
	
		if ( m_hViewmodelAttachment )
		{
			m_hViewmodelAttachment->RemoveEffects( EF_NODRAW );
			m_hViewmodelAttachment->DrawModel( flags, instance );
			m_hViewmodelAttachment->AddEffects( EF_NODRAW );
		}

		// if we are attached to the hands, then we DO NOT want have an override material when we draw our view model
		if ( bAttachesToHands && bUseOverride )
		{
			modelrender->ForcedMaterialOverride( NULL );
			bUseOverride = false;
		}
	}

	if ( !bIsAttachmentTranslucent && pViewmodel )
	{
		ret = pViewmodel->DrawOverriddenViewmodel( pViewmodel, flags, instance );
	}

	if ( bUseOverride )
	{
		modelrender->ForcedMaterialOverride( NULL );
	}

	return ret;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CEconEntity::LookupAttachment( const char *pAttachmentName )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->LookupAttachment( pAttachmentName );

	return BaseClass::LookupAttachment( pAttachmentName );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::GetAttachment( int number, matrix3x4_t &matrix )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, matrix );

	return BaseClass::GetAttachment( number, matrix );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::GetAttachment( int number, Vector &origin )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, origin );

	return BaseClass::GetAttachment( number, origin );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::GetAttachment( int number, Vector &origin, QAngle &angles )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, origin, angles );

	return BaseClass::GetAttachment( number, origin, angles );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CEconEntity::GetAttachmentVelocity( int number, Vector &originVel, Quaternion &angleVel )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachmentVelocity( number, originVel, angleVel );

	return BaseClass::GetAttachmentVelocity( number, originVel, angleVel );
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Hides or shows masked bodygroups associated with this item.
//-----------------------------------------------------------------------------
bool CEconEntity::UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState )
{
	if ( !pOwner )
		return false;

	CAttributeContainer *pCont = GetAttributeContainer();
	if ( !pCont )
		return false;

	CEconItemView *pItem = pCont->GetItem();
	if ( !pItem )
		return false;

	const CEconItemDefinition *pItemDef = pItem->GetItemDefinition();
	if ( !pItemDef )
		return false;

	int iNumBodyGroups = pItemDef->GetNumModifiedBodyGroups( 0 );
	for ( int i=0; i<iNumBodyGroups; ++i )
	{
		int iBody = 0;
		const char *pszBodyGroup = pItemDef->GetModifiedBodyGroup( 0, i, iBody );
		int iBodyGroup = pOwner->FindBodygroupByName( pszBodyGroup );

		if ( iBodyGroup == -1 )
			continue;

		pOwner->SetBodygroup( iBodyGroup, iState );
	}

	// Handle per-style bodygroup hiding
	const CEconStyleInfo *pStyle = pItemDef->GetStyleInfo( pItem->GetStyle() );
	if ( pStyle )
	{
		FOR_EACH_VEC( pStyle->GetAdditionalHideBodygroups(), i )
		{
			int iBodyGroup = pOwner->FindBodygroupByName( pStyle->GetAdditionalHideBodygroups()[i] );

			if ( iBodyGroup == -1 )
				continue;

			pOwner->SetBodygroup( iBodyGroup, iState );
		}
	}

	// Handle world model bodygroup overrides
	int iBodyOverride = pItemDef->GetWorldmodelBodygroupOverride( pOwner->GetTeamNumber() );
	int iBodyStateOverride = pItemDef->GetWorldmodelBodygroupStateOverride( pOwner->GetTeamNumber() );
	if ( iBodyOverride > -1 && iBodyStateOverride > -1 )
	{
		pOwner->SetBodygroup( iBodyOverride, iBodyStateOverride );
	}

	// Handle view model bodygroup overrides
	iBodyOverride = pItemDef->GetViewmodelBodygroupOverride( pOwner->GetTeamNumber() );
	iBodyStateOverride = pItemDef->GetViewmodelBodygroupStateOverride( pOwner->GetTeamNumber() );
	if ( iBodyOverride > -1 && iBodyStateOverride > -1 )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOwner );
		if ( pPlayer )
		{
			CBaseViewModel *pVM = pPlayer->GetViewModel();
			if ( pVM )
			{
				pVM->SetBodygroup( iBodyOverride, iBodyStateOverride );
			}
		}
	}
	 
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CBaseAttributableItem::CBaseAttributableItem()
{
}
