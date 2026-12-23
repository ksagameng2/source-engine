//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "c_func_noportal_volume.h"


C_FuncNoPortalVolume *C_FuncNoPortalVolume::s_pClassList = NULL;

IMPLEMENT_CLIENTCLASS_DT( C_FuncNoPortalVolume, DT_FuncNoPortalVolume, CFuncNoPortalVolume )
RecvPropBool( RECVINFO(m_bActive) ),
END_RECV_TABLE()

C_FuncNoPortalVolume::C_FuncNoPortalVolume( void )
{
	m_pNext = s_pClassList;
	s_pClassList = this;
}

C_FuncNoPortalVolume::~C_FuncNoPortalVolume( void )
{
	//just link over this element
	if( this == s_pClassList )
	{
		s_pClassList = m_pNext;
	}
	else
	{
		C_FuncNoPortalVolume *pWalk = s_pClassList;
		while( pWalk->m_pNext != this )
		{
			pWalk = pWalk->m_pNext;
		}

		pWalk->m_pNext = this->m_pNext;
	}
}

CFuncNoPortalVolume *GetNoPortalVolumeList( void )
{
	return C_FuncNoPortalVolume::s_pClassList;
}
