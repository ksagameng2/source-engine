#ifndef _INCLUDED_ASW_SERVER_USABLE_ENTITY_H
#define _INCLUDED_ASW_SERVER_USABLE_ENTITY_H

class CASW_Marine;
class CASW_Player;

abstract_class IASW_Server_Usable_Entity
{
public:	
	virtual CBaseEntity* GetEntity() = 0;
	virtual bool IsUsable(CBaseEntity *pUser) = 0;
	virtual bool RequirementsMet(CBaseEntity *pUser) = 0; ///< for cases where you want a use icon to appear, but nothing to happen when a marine hits +use. checked by CASW_Marine::StartUsing (and nowhere else)  
	virtual void ActivateUseIcon(CASW_Player* pPlayer) = 0; ///< called when a player has started using this item. can call pPlayer->GetMarine()->StartUsing() if the item is persistent use.
	virtual void MarineStartedUsing(CASW_Marine* pMarine) = 0; ///< called by CASW_Marine::StartUsing()
	virtual void MarineStoppedUsing(CASW_Marine* pMarine) = 0; ///< called by CASW_Marine::StopUsing(), or you can call it directly
	virtual void MarineUsing(CASW_Marine* pMarine, float fDeltaTime) = 0;
	virtual bool NeedsLOSCheck() = 0;
};

// example of minimal ActivateUseIcon:
/*
void IASW_Server_Usable_Entity::ActivateUseIcon( CASW_Player* pPlayer )
{
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	if ( IsBeingUsedByMarine(pMarine) )
		return;

	pMarine->StartUsing(this);
	// pMarine->GetMarineSpeech()->Chatter(CHATTER_USE);
}
*/

#endif // _INCLUDED_ASW_SERVER_USABLE_ENTITY_H