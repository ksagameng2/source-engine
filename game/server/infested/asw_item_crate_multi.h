//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef _INCLUDED_ASW_ITEM_CRATE_MULTI_H
#define _INCLUDED_ASW_ITEM_CRATE_MULTI_H
#pragma once

#include "asw_prop_physics.h"
#include "asw_usable_coop_master.h"
#include "rope.h"
#include "rope_shared.h"


/** @brief Multi-user item crate
	@desc This is a crate that must be used by multiple marines in order to open.
		  This object isn't the drawn entity, but rather the one that contains
		  the master logic per the IASW_Usable_Coop_Master pattern.
		  The CASW_Item_Crate_TwoMan_Model class is the one that is actually
		  an object in the world at the usable location.
*/
class CASW_Item_Crate_TwoMan : public IASW_Usable_Coop_Master, public IDifficultyListener
{
public:
	DECLARE_CLASS( CASW_Item_Crate_TwoMan, IASW_Usable_Coop_Master );
	DECLARE_DATADESC();

	enum
	{
		kMultiCrateUsers = 2, ///< number of users needed to open a multicrate (hardcoded for now)
	};

	inline CASW_Item_Crate_TwoMan( ) : BaseClass(kMultiCrateUsers) {};
	virtual void Spawn();

	#pragma region IASW_Usable_Coop_Master
	virtual void CreateSlaves();
	virtual void OnThinkWithUsers(); ///< called each Think interval while at least one marine is using this object
	virtual void OnThinkPerMarinePerTick( CASW_Marine *pMarine, float flDeltaTime ) { }
	virtual void OnFull() { }  ///< called immediately when we have adequate users. You can ignore it and do a later poll in OnThink if you prefer.

	virtual void SetNumUsersRequired( int numUsers ); ///< call with zero to disable

	virtual void RegisterAddUser( const SlaveIdx_t &, CASW_Marine *pUser );
	virtual void RegisterRemoveUser( const SlaveIdx_t &, CASW_Marine *pUser );
	#pragma endregion // overrides

	void SetAllSlavesUsable( bool bEnabled );

	#pragma region IDifficultyListener
	virtual void OnDifficultyChanged( int iDifficulty );
	#pragma endregion // overrides

private:
	void UpdateSlaveUsability();
	void DispenseGoodiesAndGoAway();

};

class CASW_Item_Crate_TwoMan_Model : public CASW_Prop_Physics, public IASW_Usable_Coop_Slave
{
public:
	DECLARE_CLASS( CASW_Item_Crate_TwoMan_Model, CASW_Prop_Physics );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	virtual void Precache();

	CASW_Item_Crate_TwoMan_Model();
	virtual ~CASW_Item_Crate_TwoMan_Model();
	virtual void	Spawn( void );

#pragma region IASW_Server_Usable_Entity overrides
	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool RequirementsMet(CBaseEntity *pUser) { return true; } // redundant with IsUsable
	virtual void ActivateUseIcon(CASW_Player* pPlayer); // called when thing is used
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime);
	virtual bool NeedsLOSCheck() { return false; }
#pragma endregion

	virtual bool IsMarineAttached(CASW_Marine *pMarine); ///< returns true iff given marine is using me 

	// attaching marines
	virtual void AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange );
	virtual void DetachMarine( CASW_Marine *pMarine );
	inline  CBaseProp* GetProp() { return this; }

	inline void SetUsable( bool bUsable ) { m_bUsable = bUsable; }


	void	AnimThink( void );
protected:
	// every animation update goes through here for sanity's sake. we change anims when marines
	// connect or disconnect. Passes in old and new values for attached marines.
	void UpdateCurrentAnimation( int nOldMarines, int nNuMarines ) ;


	CUtlVector< CHandle< CRopeKeyframe > > m_hRopes;
	CUtlVector< CHandle< CASW_Marine > > m_hAttachedMarines;
	CNetworkVar(bool, m_bUsable);

	// clumsy but q&d approach to tracking which spots have someone attached to them
	// an array is better but networked arrays always blow up in my face.
	CNetworkVar(EHANDLE, m_hSlot0User);
	CNetworkVar(EHANDLE, m_hSlot1User);

	// static data
	static int m_nSeqHalfwayOpen; ///< animation to go from zero to halfway open
	static int m_nSeqFullOpen; ///< animation to go from halfway to all open

};



/** @brief Multi-user item crate
@desc This is a crate that must be used by all players in order to open.
This object isn't the drawn entity, but rather the one that contains
the master logic per the IASW_Usable_Coop_Master pattern.
The CASW_Item_Crate_Team_Model class is the one that is actually
an object in the world at the usable location.
*/
class CASW_Item_Crate_Team : public IASW_Usable_Coop_Master, public IDifficultyListener, public CGameEventListener
{
public:
	DECLARE_CLASS( CASW_Item_Crate_Team, IASW_Usable_Coop_Master );
	DECLARE_DATADESC();

	CASW_Item_Crate_Team( );
	virtual void Spawn();

#pragma region IASW_Usable_Coop_Master
protected:
	virtual void CreateSlaves(); ///< don't call directly.
	virtual void OnThinkWithUsers(); ///< called each Think interval while at least one marine is using this object
	virtual void OnThinkPerMarinePerTick( CASW_Marine *pMarine, float flDeltaTime ) { }
	virtual void OnFull() { }  ///< called immediately when we have adequate users. You can ignore it and do a later poll in OnThink if you prefer.

public:
	virtual void SetNumUsersRequired( int numUsers ); ///< call with zero to disable

	virtual void RegisterAddUser( const SlaveIdx_t &, CASW_Marine *pUser );
	virtual void RegisterRemoveUser( const SlaveIdx_t &, CASW_Marine *pUser );
#pragma endregion // overrides

	void SetAllSlavesUsable( bool bEnabled );

#pragma region IDifficultyListener
	virtual void OnDifficultyChanged( int iDifficulty );
#pragma endregion // overrides

#pragma region CGameEventListener
	virtual void FireGameEvent( IGameEvent *event );
#pragma endregion

protected:
	void UpdateSlaveUsability();
	void DispenseGoodiesAndGoAway();


};

// needs all four players to open.
class CASW_Item_Crate_Team_Model : public CASW_Prop_Physics, public IASW_Usable_Coop_Slave
{
public:
	DECLARE_CLASS( CASW_Item_Crate_Team_Model, CASW_Prop_Physics );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	enum { kNumExpectedMaxPlayers = 4 };

	virtual void Precache();

	CASW_Item_Crate_Team_Model() {};
	virtual ~CASW_Item_Crate_Team_Model() {};
	virtual void	Spawn( void );

#pragma region IASW_Server_Usable_Entity overrides
	virtual CBaseEntity* GetEntity() { return this; }
	virtual bool IsUsable(CBaseEntity *pUser);
	virtual bool RequirementsMet(CBaseEntity *pUser) { return true; } // redundant with IsUsable
	virtual void ActivateUseIcon(CASW_Player* pPlayer); // called when thing is used
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime);
	virtual bool NeedsLOSCheck() { return false; }
#pragma endregion

	virtual bool IsMarineAttached(CASW_Marine *pMarine); ///< returns true iff given marine is using me 

	// attaching marines
	virtual void AttachMarineToProp( CASW_Marine *pMarine, int iPropAttachPoint, int iMarineAttachPoint, float flRange );
	virtual void DetachMarine( CASW_Marine *pMarine );
	inline  CBaseProp* GetProp() { return this; }

	inline void SetUsable( bool bUsable ) { m_bUsable = bUsable; }
	void UpdateUsableSlots( );


	void	AnimThink( void );
protected:
	// every animation update goes through here for sanity's sake. we change anims when marines
	// connect or disconnect. Passes in old and new values for attached marines.
	void UpdateCurrentAnimation( int nOldMarines, int nNuMarines ) ;
	void InitializeStatics();

	CUtlVector< CHandle< CRopeKeyframe > > m_hRopes;
	CUtlVector< CHandle< CASW_Marine > > m_hAttachedMarines;
	CNetworkVar(bool, m_bUsable);

	// which spots have someone attached to them.
	// TODO: redundant with m_hAttachedMarines, go back and fix
	// NOTE: filled slots may not be contiguous (they correspond to the attachment points)
	CNetworkArray( EHANDLE, m_hSlotUsers, kNumExpectedMaxPlayers );
	CNetworkArray( bool, m_bEnabledSlots, kNumExpectedMaxPlayers ); /// we only enable as many slots as players are present

	// static data
	static int m_nOpenAnimations[ kNumExpectedMaxPlayers ]; // the expected stages of opening and their associated anims.
	static int m_nIdleAnim;
	static int m_nFinishedAnim;
	// these points seem to order clockwise from +x:
	static signed char s_nRopeAttachmentPoints[ kNumExpectedMaxPlayers ];
	static signed char s_nLightAttachmentPoints[ kNumExpectedMaxPlayers ];
};




#endif /* _INCLUDED_ASW_ITEM_CRATE_H */
