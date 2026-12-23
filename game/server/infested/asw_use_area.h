#ifndef _DEFINED_ASW_USE_AREA_H
#define _DEFINED_ASW_USE_AREA_H

#include "triggers.h"
#include "asw_shareddefs.h"
#include "iasw_server_usable_entity.h"

class CASW_Player;
class CRopeKeyframe;

class CASW_Use_Area : public CTriggerMultiple, public IASW_Server_Usable_Entity, public INumAliveMarinesListener
{
	DECLARE_CLASS( CASW_Use_Area, CTriggerMultiple );
public:
	CASW_Use_Area();
	void Spawn( void );

	virtual int				ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int				UpdateTransmitState();

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	string_t m_iUseTargetName;	// the name of the door area's door; linked into m_pParent during Activate()
	CNetworkHandle( CBaseEntity, m_hUseTarget );	// the door we're attached to
	CNetworkVar( bool, m_bUseAreaEnabled );
	CNetworkVar( bool, m_bUnwantedForAlivePlayers );
	int m_nPlayersRequired;
	int m_nQuestItemsRequired;
	bool m_bShowRequirementHints;
	string_t m_iszHintTouchCaption;
	string_t m_iszHintNoTouchCaption;
	int m_nPrevPlayersTouching;
	bool m_bSiblingsRequired;
	CNetworkVar( int, m_nSiblingsUsed );
	CNetworkVar( int, m_nNeedSiblingsUsed );

	COutputEvent m_OnRequirementFailed;

	virtual Class_T Classify() { return (Class_T) CLASS_ASW_BUTTON_PANEL; }

	// attaching marines
	virtual void AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange );
	virtual void DetachMarine( CASW_Marine *pMarine );
	virtual CRopeKeyframe *CreateRope( CBaseEntity *pEntity, int iPropAttachPoint, int iMarineAttachPoint, float flRange );
	CUtlVector< CHandle< CRopeKeyframe > > m_hRopes;
	CUtlVector< CHandle< CASW_Marine > > m_hAttachedMarines;
	virtual CBaseEntity* GetProp() { return NULL; }

	// IASW_Server_Usable_Entity implementation
	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool IsActive( void );
	virtual bool RequirementsMet(CBaseEntity *pUser);
	virtual bool AllSiblingsBeingUsed( void );
	// fill in by subclasses
	virtual void ActivateUseIcon(CASW_Player* pPlayer) { }
	virtual void MarineStartedUsing(CASW_Marine* pMarine) { }
	virtual void MarineStoppedUsing(CASW_Marine* pMarine) { }
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime) { } 
	virtual void ActivateMultiTrigger(CBaseEntity *pActivator);
	virtual bool NeedsLOSCheck() { return false; }

	// Input handlers
	virtual void OnEndTouchAll( CBaseEntity *pOther );

	// override these and do our own enabling/disabling
	virtual void InputEnable( inputdata_t &inputdata );
	virtual void InputDisable( inputdata_t &inputdata );
	virtual void InputToggle( inputdata_t &inputdata );

	//INumAliveMarinesListener
	virtual void OnNumAliveMarinesChanged( int nNumAliveMarines );
};

#endif /* _DEFINED_ASW_USE_AREA_H */