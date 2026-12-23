//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#ifndef DOTA_BASE_ABILITY_SHARED_H
#define DOTA_BASE_ABILITY_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"

struct DOTASpecialAbility_t 
{
	string_t m_iszName;
	string_t m_iszValue;
	fieldtype_t m_FieldType;
	int m_nCount;
	union
	{
		// TODO: Add more types to this as we need them!
		float m_flValues[DOTA_DEFAULT_SPECIAL_BASIC_LEVEL_MAX];
		int	m_nValues[DOTA_DEFAULT_SPECIAL_BASIC_LEVEL_MAX];
	};

	float GetFloat( int nLevel )	{ Assert( nLevel >= 0 ); Assert( nLevel <= DOTA_DEFAULT_SPECIAL_BASIC_LEVEL_MAX ); return m_flValues[nLevel]; }
	int GetInt( int nLevel )		{ Assert( nLevel >= 0 ); Assert( nLevel <= DOTA_DEFAULT_SPECIAL_BASIC_LEVEL_MAX ); return m_nValues[nLevel]; }
};


#endif //DOTA_BASE_ABILITY_SHARED_H