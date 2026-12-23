#ifndef DOTA_NPC_UTILS_H
#define DOTA_NPC_UTILS_H
#ifdef _WIN32
#pragma once
#endif

class CDOTA_BaseNPC;
class CRecipientFilter;

enum
{
	FIND_ANY_ORDER = 0,
	FIND_CLOSEST,
	FIND_FARTHEST,
};

const char *DOTA_TeamNumberToString( int iTeamNumber );
bool NodeGridFindGround( Vector *pos, Vector *normal, Vector *vMins, Vector *vMaxs );
CDOTA_BaseNPC *DOTA_Character_ScriptSpawn( const char *pszScriptName, Vector vOrigin );
CDOTA_BaseNPC *DOTA_CreateUnitByName( const char *pUnitName, const Vector &vLocation );
bool FindClearSpaceForUnit( CBaseEntity *pUnit, Vector vPos, Vector &vReturn );
bool FindClearSpaceForUnitAroundEntity( CBaseEntity *pSpot, CDOTA_BaseNPC *pNPC, Vector &vReturn );
void LinkEnumsToScope( CScriptScope &hScope );
bool DoesEntityPassFilter( CBaseEntity *pEntity, int iFilter, int iTeam=TEAM_ANY);
void SendEventMessage( CRecipientFilter *pFilter, int iMessageType, Vector vPosition, int iValue = 0, int iKillerUserID = -1, int iVictimUserID = -1);
void UTIL_ScriptSendEventMessage( int iMessageType, Vector vPosition, int iValue );
void DeselectAsEnemy( CBaseEntity *pUnit );
void FindUnitsInRadius( int iTeamNumber, const Vector &vPosition, float flRadius, CUtlVector< EHANDLE > *pEntities, int iFlags, int iOrder = FIND_ANY_ORDER );
bool ExtractUnitName( const char *pszName, char *outname );

void AirTime( CDOTA_BaseNPC *pVictim, float fDuration, CDOTABaseAbility *pAbility, CDOTA_BaseNPC *pAttacker );

class CAutoKeyValues
{
public:

	CAutoKeyValues( const char *pName )
	{
		pKV = new KeyValues( pName );
	}

	~CAutoKeyValues()
	{
		pKV->deleteThis();
		pKV = NULL;
	}

	operator KeyValues *() { return pKV; }

	// Data access
	int   GetInt( const char *keyName = NULL, int defaultValue = 0 )								{ return pKV->GetInt( keyName, defaultValue ); }
	uint64 GetUint64( const char *keyName = NULL, uint64 defaultValue = 0 )							{ return pKV->GetUint64( keyName, defaultValue ); }
	float GetFloat( const char *keyName = NULL, float defaultValue = 0.0f )							{ return pKV->GetFloat( keyName, defaultValue ); }
	const char *GetString( const char *keyName = NULL, const char *defaultValue = "" )				{ return pKV->GetString( keyName, defaultValue ); }
	const wchar_t *GetWString( const char *keyName = NULL, const wchar_t *defaultValue = L"" )		{ return pKV->GetWString( keyName, defaultValue ); }
	void *GetPtr( const char *keyName = NULL, void *defaultValue = (void*)0 )						{ return pKV->GetPtr( keyName, defaultValue ); }
	Color GetColor( const char *keyName = NULL , const Color &defaultColor = Color( 0, 0, 0, 0 ) )	{ return pKV->GetColor( keyName, defaultColor ); }
	bool GetBool( const char *keyName = NULL, bool defaultValue = false ) { return GetInt( keyName, defaultValue ? 1 : 0 ) ? true : false; }
	bool  IsEmpty(const char *keyName = NULL) { return pKV->IsEmpty( keyName ); }

	// Data access
	int   GetInt( int keySymbol, int defaultValue = 0 )									{ return pKV->GetInt( keySymbol, defaultValue ); }
	uint64 GetUint64( int keySymbol, uint64 defaultValue = 0 )							{ return pKV->GetUint64( keySymbol, defaultValue ); }
	float GetFloat( int keySymbol, float defaultValue = 0.0f )							{ return pKV->GetFloat( keySymbol, defaultValue ); }
	const char *GetString( int keySymbol, const char *defaultValue = "" )				{ return pKV->GetString( keySymbol, defaultValue ); }
	const wchar_t *GetWString( int keySymbol, const wchar_t *defaultValue = L"" )		{ return pKV->GetWString( keySymbol, defaultValue ); }
	void *GetPtr( int keySymbol, void *defaultValue = (void*)0 )						{ return pKV->GetPtr( keySymbol, defaultValue ); }
	Color GetColor( int keySymbol /* default value is all black */)						{ return pKV->GetColor( keySymbol ); }
	bool GetBool( int keySymbol, bool defaultValue = false ) { return GetBool( keySymbol, defaultValue ? 1 : 0 ) ? true : false; }
	bool  IsEmpty( int keySymbol )								{ return pKV->IsEmpty( keySymbol ); }

	// Key writing
	void SetWString( const char *keyName, const wchar_t *value )		{ pKV->SetWString( keyName, value ); }
	void SetString( const char *keyName, const char *value )			{ pKV->SetString( keyName, value ); }
	void SetInt( const char *keyName, int value )						{ pKV->SetInt( keyName, value ); }
	void SetUint64( const char *keyName, uint64 value )					{ pKV->SetUint64( keyName, value ); }
	void SetFloat( const char *keyName, float value )					{ pKV->SetFloat( keyName, value ); }
	void SetPtr( const char *keyName, void *value )						{ pKV->SetPtr( keyName, value ); }
	void SetColor( const char *keyName, Color value)					{ pKV->SetColor( keyName, value ); }
	void SetBool( const char *keyName, bool value ) { SetInt( keyName, value ? 1 : 0 ); }

private:
	KeyValues *pKV;
};



#endif //DOTA_NPC_UTILS_H