#ifndef DOTA_CHARACTER_SHOP_H
#define DOTA_CHARACTER_SHOP_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_npc_building.h"
#include "ai_localnavigator.h"

class CDOTA_BaseNPC_Shop : public CDOTA_BaseNPC_Building
{
	DECLARE_CLASS( CDOTA_BaseNPC_Shop, CDOTA_BaseNPC_Building );
public:

	DECLARE_DATADESC();
	DECLARE_ENT_SCRIPTDESC();
	
	DOTA_SHOP_TYPE GetShopType() { return m_ShopType; }

	bool ShouldBeTargeted( void ) { return false; }

	virtual bool IsHero( void ) { return false; }
	virtual bool IsTower( void ) { return false; }
	virtual bool IsMechanical( void ) { return false; }

	virtual bool IsControllableByAnyPlayer( void ) { return false; }
	virtual bool IsControllableByPlayer( int iIndex ) { return false; }

	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo ) { return FL_EDICT_ALWAYS; }

	void Spawn( void );

private:

	DOTA_SHOP_TYPE m_ShopType;
};


#endif //DOTA_CHARACTER_SHOP_H