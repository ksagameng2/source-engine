//========= Copyright � 1996-2003, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
//=============================================================================

#ifndef ITEM_BASE_H
#define ITEM_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "ihasattributes.h"
#include "attribute_manager.h"
#if defined( CSTRIKE2_DLL )
	#include "cs_shareddefs.h"
#elif ( defined(TF_DLL) || defined(TF_CLIENT_DLL) )
	#include "tf_shareddefs.h"
#elif defined( INFESTED_DLL )
	#include "asw_shareddefs.h"
#endif
#include "persistent_items.h"

#if defined( CLIENT_DLL )
#define CBaseAttributableItem C_BaseAttributableItem
#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CBaseAttributableItem : public CBaseAnimating, public IHasAttributes
{
	DECLARE_CLASS( CBaseAttributableItem, CBaseAnimating );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();
	CBaseAttributableItem();
	~CBaseAttributableItem();

	virtual void			Spawn( void );
	void					InitializeAttributes( void );
	void					DebugDescribe( void );
	Activity				TranslateViewmodelHandActivity( Activity actBase );

#if !defined( CLIENT_DLL )
	// Custom save/restore
	virtual int				Save( ISave &save );
	virtual int				Restore( IRestore &restore );
	virtual int				DrawDebugTextOverlays(void);
	virtual void 			GiveTo( CBaseEntity *pOther ) {}
#else
	virtual void			Release();
	virtual void			SetDormant( bool bDormant );
	virtual void			OnPreDataChanged( DataUpdateType_t type );
	virtual void			OnDataChanged( DataUpdateType_t updateType );
	virtual bool			ShouldShowToolTip( void	) { return true; }
	virtual bool			InitializeAsClientEntity( const char *pszModelName, bool bRenderWithViewModels );
	virtual int				InternalDrawModel( int flags, const RenderableInstance_t &instance );
	virtual bool			OnInternalDrawModel( ClientModelRenderInfo_t *pInfo );
	virtual void			FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options );
	void					UpdateParticleSystems( void );
	void					SetParticleSystemsVisible( bool bVisible );
	void					UpdateAttachmentModels( void );

	// Viewmodel overriding
	virtual bool			IsOverridingViewmodel( void );
	virtual int				DrawOverriddenViewmodel( C_BaseViewModel *pViewmodel, int flags, const RenderableInstance_t &instance );

	// Attachments
	bool					WantsToOverrideViewmodelAttachments( void ) { return (m_hViewmodelAttachment != NULL); }
	virtual int				LookupAttachment( const char *pAttachmentName );
	virtual bool			GetAttachment( const char *szName, Vector &absOrigin ) { return BaseClass::GetAttachment(szName,absOrigin); }
	virtual bool			GetAttachment( const char *szName, Vector &absOrigin, QAngle &absAngles ) { return BaseClass::GetAttachment(szName,absOrigin,absAngles); }
	virtual bool			GetAttachment( int number, matrix3x4_t &matrix );
	virtual bool			GetAttachment( int number, Vector &origin );
	virtual	bool			GetAttachment( int number, Vector &origin, QAngle &angles );
	virtual bool			GetAttachmentVelocity( int number, Vector &originVel, Quaternion &angleVel );

	C_BaseAnimating			*GetViewmodelAttachment( void ) { return m_hViewmodelAttachment.Get(); }

#endif

	void					SetAutoGenerateAttributes( bool bAutoGenerate ) { m_bAutoGenerateAttributes = bAutoGenerate; }

public:
	// IHasAttributes
	CAttributeManager		*GetAttributeManager( void ) { return &m_AttributeManager; }
	CAttributeContainer		*GetAttributeContainer( void ) { return &m_AttributeManager; }
	CBaseEntity				*GetAttributeOwner( void ) { return GetOwnerEntity(); }

protected:
	virtual Activity		TranslateViewmodelHandActivityInternal( Activity actBase ) { return actBase; }

protected:
	CNetworkVarEmbedded(	CAttributeContainer, m_AttributeManager );

#ifdef CLIENT_DLL
	bool					m_bClientside;
	bool					m_bParticleSystemsCreated;
	CMaterialReference		m_MaterialOverrides[TEAM_VISUAL_SECTIONS];
	CHandle<C_BaseAnimating>	m_hViewmodelAttachment;
	int						m_iOldTeam;
	bool					m_bAttachmentDirty;
#endif
	bool					m_bAutoGenerateAttributes;
};

#define ITEM_PICKUP_BOX_BLOAT		24

#endif // ITEM_BASE_H