#ifndef _DEFINED_ASW_AMMO_QUEST_ITEM_H
#define _DEFINED_ASW_AMMO_QUEST_ITEM_H
#pragma once


#ifndef CLIENT_DLL
	#include "asw_ammo.h"
#else
	#include "c_asw_ammo.h"
	#define CASW_Ammo_Quest_Item C_ASW_Ammo_Quest_Item
#endif


class CASW_Ammo_Quest_Item : public CASW_Ammo
{
public:
	DECLARE_CLASS( CASW_Ammo_Quest_Item, CASW_Ammo );

#ifndef CLIENT_DLL

public:
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn( void );
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	virtual void ConvertAmmoPickupToAmmoItem( void );
	virtual void CopyInfoFromOther( CASW_Ammo *otherAmmo );

	// Don't fix up the names on quest items!
	virtual void MakeWeaponNameFromEntity( CBaseEntity *pOther ) {}

	void InputEnable( inputdata_t &inputdata );
	void InputDisable( inputdata_t &inputdata );

public:
	static int m_nTotalQuestItems;

#else

public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	virtual void OnDataChanged( DataUpdateType_t type );

	virtual const char *GetSparkleEffectName( void );

	virtual bool ShouldShowUseBrackets( void ) { return true; }

#endif

public:
	CASW_Ammo_Quest_Item();
	virtual ~CASW_Ammo_Quest_Item();

	virtual bool AllowedToPickup( CASW_Marine *pMarine );

	virtual const char *GetViewModel( int viewmodelindex = 0 ) const;
	virtual const char *GetWorldModel( void ) const;
	virtual char const *GetPrintName( void ) const;
	virtual const char *GetEquipIconName();

	virtual bool CanTouchToPickup()	{ return false; }

	CNetworkString( m_IconTextureName, MAX_PATH );
	CNetworkString( m_PrintName, MAX_PATH );

	CNetworkVar( bool, m_bDisabled );
};


#endif /* _DEFINED_ASW_AMMO_QUEST_ITEM_H */