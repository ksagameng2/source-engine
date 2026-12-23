#ifndef _INCLUDED_ASW_MENU_FLASHLIGHT_SHARED_H
#define _INCLUDED_ASW_MENU_FLASHLIGHT_SHARED_H
#ifdef _WIN32
#pragma once
#endif

class CFlashlightEffect;

// this class was an experimental dynamic light to be used on the main menu
//  it would follow the mouse cursor about, allowing the player to explore the level in the background
//  by lighting up dark corners, etc.

//  Removed as it didn't look that good.

class CASW_Menu_Flashlight : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Menu_Flashlight, CBaseEntity );
	DECLARE_NETWORKCLASS();

	CASW_Menu_Flashlight();
	virtual ~CASW_Menu_Flashlight();

#ifndef CLIENT_DLL
	void Spawn();
	int ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int UpdateTransmitState();
#else
	void OnDataChanged(DataUpdateType_t updateType);
	void ClientThink();
	void UpdateFlashlight();
	bool m_bFlashlightActive;	
	CFlashlightEffect *m_pFlashlight;	// projector flashlight
#endif
	
};

#endif // _INCLUDED_ASW_MENU_FLASHLIGHT_SHARED_H