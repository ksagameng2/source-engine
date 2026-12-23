//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "item_creation.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"

#if defined( CLIENT_DLL )
#define UTIL_VarArgs VarArgs
#include "item_inventory.h"
#include "model_types.h"
#include "eventlist.h"
#include "c_baseplayer.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


IMPLEMENT_NETWORKCLASS_ALIASED( BaseAttributableItem , DT_BaseAttributableItem )

#if defined( CLIENT_DLL )
bool ParseItemKeyvalue( void *pObject, typedescription_t *pFields, int iNumFields, const char *szKeyName, const char *szValue );
#endif

#if defined(_DEBUG)
extern ConVar item_debug;
#endif

BEGIN_NETWORK_TABLE( CBaseAttributableItem , DT_BaseAttributableItem )
#if !defined( CLIENT_DLL )
	SendPropDataTable( SENDINFO_DT( m_AttributeManager ), &REFERENCE_SEND_TABLE(DT_AttributeContainer) ),
#else
	RecvPropDataTable( RECVINFO_DT( m_AttributeManager ), 0, &REFERENCE_RECV_TABLE(DT_AttributeContainer) ),
#endif // CLIENT_DLL
END_NETWORK_TABLE()

BEGIN_DATADESC( CBaseAttributableItem )
	//DEFINE_EMBEDDED( m_AttributeManager ),		// Manually saved in Save()
END_DATADESC()

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void DrawViewmodelAttachedModels( C_BaseAnimating *pEnt, ClientModelRenderInfo_t *pInfo, CScriptCreatedItem *pItem, int iTeam )
{
	if ( !pEnt || !pInfo || !pItem )
		return;

	// Draw our attached models as well
	int iAttachedModels = pItem->GetNumAttachedModels( iTeam );
	for ( int i = 0; i < iAttachedModels; i++ )
	{
		attachedmodel_t	*pModel = pItem->GetAttachedModelData( iTeam, i );
		if ( pModel && ( pModel->m_bViewModelOnly || !pModel->m_bWorldModelOnly ) )
		{
			ClientModelRenderInfo_t info;
			ClientModelRenderInfo_t *pAttachedInfo;

			pAttachedInfo = &info;

			pAttachedInfo->flags = pInfo->flags;
			pAttachedInfo->pRenderable = pEnt;
			pAttachedInfo->instance = pModel->m_ModelInstance;
			pAttachedInfo->entity_index = pEnt->index;
			pAttachedInfo->pModel = pModel->m_Model;
			pAttachedInfo->origin = pInfo->origin;
			pAttachedInfo->angles = pInfo->angles;
			pAttachedInfo->skin = pInfo->skin;
			pAttachedInfo->body = pInfo->body;
			pAttachedInfo->hitboxset = pInfo->hitboxset;

			Assert( !pAttachedInfo->pModelToWorld);
			if ( !pAttachedInfo->pModelToWorld )
			{
				pAttachedInfo->pModelToWorld = &pAttachedInfo->modelToWorld;

				// Turns the origin + angles into a matrix
				AngleMatrix( pAttachedInfo->angles, pAttachedInfo->origin, pAttachedInfo->modelToWorld );
			}

			DrawModelState_t state;
			matrix3x4_t *pBoneToWorld;
			bool bMarkAsDrawn = modelrender->DrawModelSetup( *pAttachedInfo, &state, &pBoneToWorld );
			pEnt->DoInternalDrawModel( pAttachedInfo, ( bMarkAsDrawn && ( pAttachedInfo->flags & STUDIO_RENDER ) ) ? &state : NULL, pBoneToWorld );
		}
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseAttributableItem::CBaseAttributableItem()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseAttributableItem::~CBaseAttributableItem()
{
#ifdef CLIENT_DLL
	SetParticleSystemsVisible( false );
#endif
}

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
#if !defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CBaseAttributableItem::Save( ISave &save )
{
	if ( !BaseClass::Save(save) )
		return 0;

	return m_AttributeManager.Save(save);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CBaseAttributableItem::Restore( IRestore &restore )
{
	int status = BaseClass::Restore(restore);
	if ( !status )
		return 0;

	return m_AttributeManager.Restore(restore);
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::Spawn( void )
{
	// Don't add code here, it's never called, because CBaseCombatWeapon doesn't call back.

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::InitializeAttributes( void )
{
	m_AttributeManager.InitializeAttributes( this );
	m_AttributeManager.SetProviderType( PROVIDER_WEAPON );

#ifdef CLIENT_DLL
	if ( !m_bClientside )
		return;
#endif

	if ( m_bAutoGenerateAttributes )
	{
		m_AttributeManager.GetItem()->GenerateAttributes();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::DebugDescribe( void )
{
	CScriptCreatedItem *pScriptItem = GetAttributeContainer()->GetItem();

	Msg("============================================\n");
	char tempstr[1024];
	g_pVGuiLocalize->ConvertUnicodeToANSI( pScriptItem->GetItemName(), tempstr, sizeof(tempstr) );
	Msg("%s \"%s\" (level %d)\n", g_szQualityStrings[pScriptItem->GetItemQuality()], tempstr, pScriptItem->GetItemLevel() );
	g_pVGuiLocalize->ConvertUnicodeToANSI( pScriptItem->GetAttributeDescription(), tempstr, sizeof(tempstr) );
	Msg("%s", tempstr );
	Msg("\n============================================\n");
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Activity CBaseAttributableItem::TranslateViewmodelHandActivity( Activity actBase )
{
	CScriptCreatedItem *pItem = GetAttributeContainer()->GetItem();
	if ( pItem->IsValid() && pItem->GetStaticData()->m_bAttachToHands )
		return TranslateViewmodelHandActivityInternal(actBase);

	return actBase;
}

#if !defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: Draw any debug text overlays
//-----------------------------------------------------------------------------
int CBaseAttributableItem::DrawDebugTextOverlays( void )
{
	int text_offset = 0;

	// ---------------------
	// Print Baseclass text
	// ---------------------
	text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT)
	{
		char tempstr[512];

		CScriptCreatedItem *pItem = m_AttributeManager.GetItem();

		// Print quality & item description
		char szItemName[1024];
		g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetItemName(), szItemName, sizeof(szItemName) );
		Q_snprintf(tempstr,sizeof(tempstr), "   %s %s\n", g_szQualityStrings[pItem->GetItemQuality()], szItemName );
		NDebugOverlay::EntityText(entindex(),text_offset,tempstr,0);
		text_offset++;

		// Describe any attributes
		int iAttribs = pItem->GetNumAttributes();
		for ( int i = 0; i < iAttribs; i++ )
		{
			CScriptCreatedAttribute *pAttribute = pItem->GetAttribute(i);
			g_pVGuiLocalize->ConvertUnicodeToANSI( pAttribute->GetDescription(), tempstr, sizeof(tempstr) );
			NDebugOverlay::EntityText(entindex(),text_offset,tempstr,0);
			text_offset++;
		}
	}
	return text_offset;
}
#endif // !CLIENT_DLL

#if defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class C_ViewmodelAttachmentModel : public C_BaseAnimating
{
	DECLARE_CLASS( C_ViewmodelAttachmentModel, C_BaseAnimating );
public:
	void SetOuter( CBaseAttributableItem *pOuter )
	{
		m_hOuter = pOuter;
	}

	bool InitializeAsClientEntity( const char *pszModelName, bool bRenderWithViewModels )
	{
		if ( !BaseClass::InitializeAsClientEntity( pszModelName, bRenderWithViewModels ) )
			return false;

		AddEffects( EF_BONEMERGE );
		AddEffects( EF_BONEMERGE_FASTCULL );
		AddEffects( EF_NODRAW );
		return true;
	}

	bool OnPostInternalDrawModel( ClientModelRenderInfo_t *pInfo )
	{
		if ( !BaseClass::OnPostInternalDrawModel( pInfo ) )
			return false;

		if ( !m_hOuter )
			return true;
		if ( !m_hOuter->GetAttributeContainer() )
			return true;
		if ( !m_hOuter->GetAttributeContainer()->GetItem() )
			return true;

		DrawViewmodelAttachedModels( this, pInfo, m_hOuter->GetAttributeContainer()->GetItem(), m_hOuter->GetTeamNumber() );
		return true;
	}

private:
	CHandle<CBaseAttributableItem>  m_hOuter;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::Release( void )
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
void CBaseAttributableItem::SetDormant( bool bDormant )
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
void CBaseAttributableItem::OnPreDataChanged( DataUpdateType_t type )
{
	BaseClass::OnPreDataChanged( type );

	m_iOldTeam = m_iTeamNum;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::OnDataChanged( DataUpdateType_t updateType )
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
		CScriptCreatedItem *pItem = m_AttributeManager.GetItem();

		pItem->UpdateDescription();

#if defined(_DEBUG)
		if ( item_debug.GetBool() )
		{
			Msg("============================================\n");
			Msg("Client: Received level %d item...\n", pItem->GetItemLevel() );
			char tempstr[1024];
			g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetItemName(), tempstr, sizeof(tempstr) );
			Msg("Generated: %s \"%s\"\n", g_szQualityStrings[pItem->GetItemQuality()], tempstr );
			g_pVGuiLocalize->ConvertUnicodeToANSI( pItem->GetAttributeDescription(), tempstr, sizeof(tempstr) );
			Msg("%s", tempstr );
			Msg("============================================\n");
		}
#endif

		// Find & cache for easy leaf code usage
		for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
		{
			const char *pszMaterial = pItem->GetMaterialOverride( team );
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
void CBaseAttributableItem::UpdateAttachmentModels( void )
{
	// Update the state of attachment models fo
	CScriptCreatedItem *pItem = GetAttributeContainer()->GetItem();
 	bool bItemNeedsAttachment = ( pItem->IsValid() && pItem->GetStaticData()->m_bAttachToHands );
	if ( bItemNeedsAttachment )
	{
		bool bShouldShowAttachment = false;
		CBasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
		CBasePlayer *pOwner = ToBasePlayer( GetOwnerEntity() );
		bShouldShowAttachment = ( pOwner && (pOwner == pLocalPlayer) || ( pLocalPlayer->GetObserverMode() == OBS_MODE_IN_EYE && pLocalPlayer->GetObserverTarget() == pOwner ) );
		if ( bShouldShowAttachment )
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
					if ( pEnt->InitializeAsClientEntity( pItem->GetPlayerDisplayModel(), false ) == false )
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
				CBasePlayer *pOwner = ToBasePlayer( GetOwnerEntity() );
				C_BaseViewModel *vm = pOwner->GetViewModel( 0 );
				if ( vm && vm->GetWeapon() == this )
				{
					m_hViewmodelAttachment->SetSkin( vm->GetSkin() );
					m_bAttachmentDirty = false;
				}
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
// Purpose: Create / Destroy particle systems on this item as appropriate
//-----------------------------------------------------------------------------
void CBaseAttributableItem::UpdateParticleSystems( void )
{
	if ( !m_AttributeManager.GetItem()->GetNumAttachedParticles( GetTeamNumber() ) )
		return;

	bool bVisible = false;
	if ( IsEffectActive( EF_NODRAW ) )
	{
		bVisible = false;
	}
	else if ( !GetOwnerEntity() && !IsDormant() )
	{
		bVisible = true;
	}
	else if ( GetOwnerEntity() && !GetOwnerEntity()->IsDormant() && GetOwnerEntity()->IsPlayer() )
	{
// ITEMTODO: revist and add function in base player to handle this case
#if ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
		C_TFPlayer *pPlayer = ToTFPlayer( GetOwnerEntity() );
		bool bStealthed = pPlayer->m_Shared.InCond( TF_COND_STEALTHED );
		bool bDisguised = pPlayer->m_Shared.InCond( TF_COND_DISGUISED );
		if ( !bStealthed && !bDisguised )
		{
			bVisible = true;
		}
#endif //TF_DLL || TF_CLIENT_DLL
	}

	SetParticleSystemsVisible( bVisible );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBaseAttributableItem::FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options )
{
	switch( event )
	{
	case AE_CL_BODYGROUP_SET_VALUE_CMODEL_WPN:
		if ( m_hViewmodelAttachment )
		{
			// Translate it into a set bodygroup event on our attached weapon
			m_hViewmodelAttachment->FireEvent( origin, angles, AE_CL_BODYGROUP_SET_VALUE, options );
		}
		break;

	default:
		BaseClass::FireEvent( origin, angles, event, options );
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBaseAttributableItem::SetParticleSystemsVisible( bool bVisible )
{
	if ( bVisible == m_bParticleSystemsCreated )
		return;

	int iSystems = m_AttributeManager.GetItem()->GetNumAttachedParticles( GetTeamNumber() );
	if ( !iSystems )
		return;

	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pLocalPlayer )
		return;

	for ( int i = 0; i < iSystems; i++ )
	{
		attachedparticlesystem_t *pSystem = m_AttributeManager.GetItem()->GetAttachedParticleData( GetTeamNumber(), i );
		Assert( pSystem->pszSystemName && pSystem->pszSystemName[0] );

		// Ignore custom particles. Weapons handle them in custom fashions.
		if ( pSystem->iCustomType )
			continue;

		if ( bVisible )
		{
			C_BaseEntity *pEffectOwner = this;
			if ( pLocalPlayer == GetOwnerEntity() && pLocalPlayer->GetViewModel() && !pLocalPlayer->ShouldDrawLocalPlayer() )
			{
				pEffectOwner = pLocalPlayer->GetViewModel();
			}

			if ( pSystem->pszAttachmentName && pSystem->pszAttachmentName[0] )
			{
				pEffectOwner->ParticleProp()->Create( pSystem->pszSystemName, PATTACH_POINT_FOLLOW, pSystem->pszAttachmentName );
			}
			else
			{
				pEffectOwner->ParticleProp()->Create( pSystem->pszSystemName, PATTACH_ABSORIGIN_FOLLOW );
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

	m_bParticleSystemsCreated = bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::InitializeAsClientEntity( const char *pszModelName, bool bRenderWithViewModels )
{
	m_bClientside = true;
	return BaseClass::InitializeAsClientEntity( pszModelName, bRenderWithViewModels );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CBaseAttributableItem::InternalDrawModel( int flags, const RenderableInstance_t &instance )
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
bool CBaseAttributableItem::IsOverridingViewmodel( void )
{
	bool bUseOverride = (GetTeamNumber() >= 0 && GetTeamNumber() < TEAM_VISUAL_SECTIONS) && m_MaterialOverrides[GetTeamNumber()].IsValid();
	bUseOverride = bUseOverride || (m_hViewmodelAttachment != NULL) || ( m_AttributeManager.GetItem()->GetNumAttachedModels( GetTeamNumber() ) > 0 );
	return bUseOverride;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CBaseAttributableItem::DrawOverriddenViewmodel( C_BaseViewModel *pViewmodel, int flags, const RenderableInstance_t &instance )
{
	bool bUseOverride = false;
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
	}

	int ret = pViewmodel->DrawOverriddenViewmodel( flags, instance );

	if ( flags & STUDIO_RENDER )
	{
		if ( bUseOverride )
		{
			modelrender->ForcedMaterialOverride( NULL );
		}
	}

	return ret;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::OnInternalDrawModel( ClientModelRenderInfo_t *pInfo )
{
	if ( BaseClass::OnInternalDrawModel( pInfo ) )
	{
		// Draw our attached models as well
		int iAttachedModels = m_AttributeManager.GetItem()->GetNumAttachedModels( GetTeamNumber() );
		for ( int i = 0; i < iAttachedModels; i++ )
		{
			attachedmodel_t	*pModel = m_AttributeManager.GetItem()->GetAttachedModelData( GetTeamNumber(), i );
			if ( pModel && ( pModel->m_bWorldModelOnly || !pModel->m_bViewModelOnly ) )
			{
				ClientModelRenderInfo_t info;
				ClientModelRenderInfo_t *pAttachedInfo;

				pAttachedInfo = &info;

				pAttachedInfo->flags = pInfo->flags;
				pAttachedInfo->pRenderable = this;
				pAttachedInfo->instance = pModel->m_ModelInstance;
				pAttachedInfo->entity_index = index;
				pAttachedInfo->pModel = pModel->m_Model;
				pAttachedInfo->origin = pInfo->origin;
				pAttachedInfo->angles = pInfo->angles;
				pAttachedInfo->skin = pInfo->skin;
				pAttachedInfo->body = pInfo->body;
				pAttachedInfo->hitboxset = pInfo->hitboxset;

				Assert( !pAttachedInfo->pModelToWorld);
				if ( !pAttachedInfo->pModelToWorld )
				{
					pAttachedInfo->pModelToWorld = &pAttachedInfo->modelToWorld;

					// Turns the origin + angles into a matrix
					AngleMatrix( pAttachedInfo->angles, pAttachedInfo->origin, pAttachedInfo->modelToWorld );
				}

				DrawModelState_t state;
				matrix3x4_t *pBoneToWorld;
				bool bMarkAsDrawn = modelrender->DrawModelSetup( *pAttachedInfo, &state, &pBoneToWorld );
				DoInternalDrawModel( pAttachedInfo, ( bMarkAsDrawn && ( pAttachedInfo->flags & STUDIO_RENDER ) ) ? &state : NULL, pBoneToWorld );
			}
		}

		return true;
	}

	return false;
}

// Colors
//"NormalItem"			"128 128 128 255"
//"CommonItem"			"100 210 250 255"
//"RareItem"			"250 250 40 255"
//"UniqueItem"			"255 200 30 255"
Vector g_vecItemColors[] = 
{
	Vector(128,128,128),
	Vector(100, 210, 250),
	Vector(250,250,40),
	Vector(250,170,0),
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CBaseAttributableItem::LookupAttachment( const char *pAttachmentName )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->LookupAttachment( pAttachmentName );

	return BaseClass::LookupAttachment( pAttachmentName );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::GetAttachment( int number, matrix3x4_t &matrix )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, matrix );

	return BaseClass::GetAttachment( number, matrix );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::GetAttachment( int number, Vector &origin )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, origin );

	return BaseClass::GetAttachment( number, origin );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::GetAttachment( int number, Vector &origin, QAngle &angles )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachment( number, origin, angles );

	return BaseClass::GetAttachment( number, origin, angles );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBaseAttributableItem::GetAttachmentVelocity( int number, Vector &originVel, Quaternion &angleVel )
{
	if ( m_hViewmodelAttachment )
		return m_hViewmodelAttachment->GetAttachmentVelocity( number, originVel, angleVel );

	return BaseClass::GetAttachmentVelocity( number, originVel, angleVel );
}

#endif