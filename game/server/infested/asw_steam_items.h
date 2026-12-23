#ifndef _INCLUDED_ASW_STEAM_ITEMS_H
#define _INCLUDED_ASW_STEAM_ITEMS_H

#include "steam/ISteamGameServerItems.h"

class CASW_Item_Crate;

class CASW_Queued_Item_Drop
{
public:
	CASW_Queued_Item_Drop()
	{
		m_vecAbsOrigin = vec3_origin;
		//m_vecAbsEndPos = vec3_origin;
		m_vecAbsAngles = vec3_angle;
		//m_vecVelocity = vec3_origin;
		m_hItemRequest = 0;
		m_bPlayDropSound = true;
		m_DropSource = ASW_DS_NONE;
	}

	Vector m_vecAbsOrigin;
	//Vector m_vecAbsEndPos;
	//Vector m_vecVelocity;
	QAngle m_vecAbsAngles;
	HNewItemRequest m_hItemRequest;
	bool m_bPlayDropSound;
	ASW_Drop_Source_t m_DropSource;
};

enum ERandomItemType
{
	EIT_Random,
	EIT_Weapon,
	EIT_Suit_Upgrade,
};

class CASW_Steam_Items
{
public:
	CASW_Steam_Items();
	virtual ~CASW_Steam_Items();

	void ConvertPickupsToRandomWeapons();
	void DebugCreateItem( const CCommand& args );

	void AddQueuedItemDrop( CASW_Queued_Item_Drop* pQueuedDrop );

#if !defined(NO_STEAM)
	STEAM_GAMESERVER_CALLBACK( CASW_Steam_Items, OnGSItemCount, GSItemCount_t, m_CallbackGSItemCount );
	STEAM_GAMESERVER_CALLBACK( CASW_Steam_Items, OnGSNewItemRequestResponse, GSNewItemRequestResponse_t, m_CallbackGSNewItemRequestResponse );
#endif

	bool FilloutItemFromBackend( CScriptCreatedItem *pItem, uint64 iGlobalIndex );
private:	

	CUtlVector<CASW_Queued_Item_Drop*> m_QueuedItemDrops;
};

CASW_Steam_Items* ASWSteamItems();
bool ShouldDrop( float &flRoll, float flChance );
const char *GetItemRequestResultString( EItemRequestResult req );

#endif // _INCLUDED_ASW_STEAM_ITEMS_H