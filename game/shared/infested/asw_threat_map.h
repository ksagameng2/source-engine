#ifndef _INCLUDED_ASW_THREAT_MAP_H
#define _INCLUDED_ASW_THREAT_MAP_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include <vgui_controls/Panel.h>
#endif

#define ASW_THREAT_TILE_SIZE 256.0f

class CASW_Threat_Influence
{
public:
	CASW_Threat_Influence()
	{
		m_vecPosition = vec3_origin;
		m_flStrength = 1.0f;
		m_flRadius = 500.0f;
		m_flPriority = 1.0f;
	}
	Vector m_vecPosition;
	float m_flStrength;
	float m_flRadius;
	float m_flPriority;
};

class CASW_Threat_Tile
{
public:
	CASW_Threat_Tile()
	{
		m_flThreatLevel = 0;
		m_flAlienSupply = 0;
		m_iPosX = -1;
		m_iPosY = -1;
		m_bVisited = false;
		m_vecCenter = m_vecMins = m_vecMaxs = vec3_origin;
	}
	float m_flThreatLevel;
	float m_flAlienSupply;
	Vector m_vecCenter;
	Vector m_vecMins;
	Vector m_vecMaxs;
	int m_iPosX;
	int m_iPosY;
	bool m_bVisited;
};

class CASW_Threat_Map
{
public:
	CASW_Threat_Map();
	virtual ~CASW_Threat_Map();

	void Reset();
	void InitThreatMap();
	void Update();
	CASW_Threat_Tile* GetThreatTile( int x, int y );
	CASW_Threat_Tile* GetThreatTile( const Vector& pos );
	float GetThreatLevelAt( const Vector& pos );

	bool ValidThreatMap() { return m_bValidThreatMap; }
	int GetTilesWide() { return m_iTilesWide; }
	int GetTilesTall() { return m_iTilesTall; }

	/// return a point somewhere in the start room
	inline const Vector &GetStartRoomPos() const;

	/// return a point somewhere in the end room
	inline const Vector &GetEscapeRoomPos() const;

	void DebugThreatMap( bool bMini );

//private:
	void AddThreatInfluence( const Vector &vecPos, float flRadius, float flStrength, float flPriority );
	float GetThreatInfluenceAt( const Vector &vecPos );
	void CreateGapsBetweenThreats();

	bool m_bValidThreatMap;
	int m_iTilesWide;
	int m_iTilesTall;
	Vector m_vecWorldMins;
	Vector m_vecWorldMaxs;
	CUtlVector<CASW_Threat_Tile*> m_Tiles;
	CUtlVector<CASW_Threat_Influence*> m_ThreatInfluence;
	Vector m_vecStartRoom;
	Vector m_vecEscapeRoom;
};

#ifdef CLIENT_DLL
class ThreatMapPanel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( ThreatMapPanel, vgui::Panel );
public:
	ThreatMapPanel( Panel *parent, const char *name );

	virtual void Paint();

	CASW_Threat_Map *m_pThreatMap;
};
#endif

/// return a point somewhere in the start room
inline const Vector &CASW_Threat_Map::GetStartRoomPos() const
{
	return m_vecStartRoom;
}

/// return a point somewhere in the end room
inline const Vector &CASW_Threat_Map::GetEscapeRoomPos() const
{
	return m_vecEscapeRoom;
}

#endif // _INCLUDED_ASW_THREAT_MAP_H