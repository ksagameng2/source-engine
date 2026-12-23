#ifndef _INCLUDED_ASW_EDIT_ENTITIES_H
#define _INCLUDED_ASW_EDIT_ENTITIES_H
#pragma once

// This stores information about an entity that's we've edited
class CASW_Changed_Entity
{
public:
	CASW_Changed_Entity( CBaseEntity *pEnt );

	EHANDLE m_hEntity;

	Vector m_vecOriginalPosition;
	QAngle m_angOriginalRotation;

	Vector m_vecPosition;
	QAngle m_angRotation;

	// stores key and value for other properties we might want to change
	KeyValues *m_pChangedKeys;
	// TODO: To support undo, need original keyvalues
};

// manipulates entities and stores the fields we change
//  can open and save the map's VMF file to update entities with the new values
class CASW_Edit_Entities : public CBaseEntity
{
public:
	DECLARE_CLASS( CASW_Edit_Entities, CBaseEntity );
	DECLARE_SERVERCLASS();

	CASW_Edit_Entities();
	virtual ~CASW_Edit_Entities();

	virtual bool ClientCommand( const CCommand &args );
	virtual int	ShouldTransmit( const CCheckTransmitInfo *pInfo );

	void UpdateVMF();
	
protected:
	CASW_Changed_Entity* GetChanged( CBaseEntity *pEnt, bool bCreate );
	KeyValues* FindEntityInMapKeys( const char *szClassName, const Vector& vecPos, const QAngle& angRot );

	bool LoadVMF();
	bool SaveVMF();

	void UpdatePropertyList();
	void ClearPropertyList( int iStartIndex = 0 );

	void SelectEntity( CBaseEntity *pEnt );

	KeyValues *m_pMapKeys;
	CUtlVector<CASW_Changed_Entity*> m_Changed;
	char m_szFilename[MAX_PATH];

	// key values of the entity we're editing
	CNetworkArray( string_t, m_iszKeyNames, ASW_MAX_EDIT_PROPERTIES );
	CNetworkArray( string_t, m_iszHumanNames, ASW_MAX_EDIT_PROPERTIES );
	CNetworkArray( string_t, m_iszValues, ASW_MAX_EDIT_PROPERTIES );
	CNetworkVar( EHANDLE, m_hSelectedEntity );
};

CASW_Edit_Entities* EditEntities();

#endif /* _INCLUDED_ASW_EDIT_ENTITIES_H */