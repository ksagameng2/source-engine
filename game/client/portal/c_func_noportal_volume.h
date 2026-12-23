//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef C_FUNC_NOPORTAL_VOLUME_H
#define C_FUNC_NOPORTAL_VOLUME_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseentity.h"

class C_FuncNoPortalVolume : public C_BaseEntity
{
	DECLARE_CLASS( C_FuncNoPortalVolume, C_BaseEntity );
	DECLARE_CLIENTCLASS();

public:
	C_FuncNoPortalVolume( void );
	~C_FuncNoPortalVolume( void );

	bool m_bActive;
	bool IsActive( void ) { return m_bActive; };
	static C_FuncNoPortalVolume *s_pClassList;
	C_FuncNoPortalVolume *m_pNext;
};

typedef C_FuncNoPortalVolume CFuncNoPortalVolume;

CFuncNoPortalVolume *GetNoPortalVolumeList( void );

#endif // C_FUNC_NOPORTAL_VOLUME_H
