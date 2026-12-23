// RadialMenu_taunt.h

#ifndef RADIALMENU_TAUNT_H
#define RADIALMENU_TAUNT_H
#ifdef _WIN32
#pragma once
#endif

#include "radialmenu.h"
#include "portal_shareddefs.h"


class IPlayerLocal;


struct TauntStatusData
{
	char szName[ 16 ];
	char szCommand[ 32 ];
	char szIcon[ 64 ];
	char szIcon2[ 64 ];
	int nTextureID;
	int nTextureID2;
	bool bTeamTaunt;

	char szPosition[ 16 ];
	bool bOwned;
	bool bUsed;
};


class ClientMenuManagerTaunt : public ClientMenuManager
{
public:
	ClientMenuManagerTaunt()
	{
		m_customMenuKeys = NULL;
		ClearCustomMenuKeys();

		m_bLoadedSaveData = false;
		SetTauntMenuStale();
		m_bOldControllerMode = 0;
	}

	virtual ~ClientMenuManagerTaunt()
	{
		ClearTauntStatusData();

		if ( m_customMenuKeys )
		{
			m_customMenuKeys->deleteThis();
		}
		m_customMenuKeys = NULL;
	}

	void ClearTauntStatusData( void );

	virtual KeyValues *FindMenu( const char *menuName );
	virtual void Flush( void );

	void KeyValueProcessor( IPlayerLocal *pPlayer );

	CUtlVector< TauntStatusData >* GetTauntData( void ) { return &m_TauntData; }

	bool IsTauntTeam( const char *pchTaunt );

	void SetTauntMenuStale( void ) { m_bMenuStale = true; }

	void SetTauntOwned( const char *pchTaunt, bool bAwardSilently = false );
	void SetTauntUsed( const char *pchTaunt );
	void SetTauntPosition( const char *pchTaunt, const char *pchPosition );
	void SetTauntLocked( const char *pchTaunt );
	void SetAllTauntsLocked( );
	enum UpdateStorageFlags_t
	{
		UPDATE_STORAGE_OWNED			= ( 1 << 0 ),
		UPDATE_STORAGE_USED				= ( 1 << 1 ),
	};
	void UpdateStorageChange( TauntStatusData *pTauntData, uint32 uiUpdateFlags = 0 );

	int GetNumTauntsOwned( void );
	int GetNumTauntsUnused( void );
	const TauntStatusData* GetUnusedTaunt( int nIndex );

	void ClearCustomMenuKeys( void );
	void AddCustomMenuKey( KeyValues *pKeys );
	KeyValues * GetAllTauntKeys( void );
	void UpdateDefaultTaunts( void );

protected:

	TauntStatusData *GetTauntDataByName( const char *pchTaunt );

	KeyValues *m_customMenuKeys;
	int m_nNumCustomKeys;

	bool m_bLoadedSaveData;
	bool m_bMenuStale;
	bool m_bOldControllerMode;
	CUtlVector< TauntStatusData > m_TauntData;
};


ClientMenuManagerTaunt &GetClientMenuManagerTaunt( int nSlot = -1 );


#endif // RADIALMENU_TAUNT_H
