//========= Copyright (c), Valve Corporation, All rights reserved. ============//
//
// Purpose: Holds the CDOTAGameAccount object
//
// $NoKeywords: $
//=============================================================================//

#include "gcsdk/schemasharedobject.h"

//---------------------------------------------------------------------------------
// Purpose: All the account-level information that the GC tracks for DOTA
//---------------------------------------------------------------------------------
class CDOTAGameAccount : public GCSDK::CSchemaSharedObject< CSchGameAccount >
{
public:
	CDOTAGameAccount() : GCSDK::CSchemaSharedObject< CSchGameAccount >() {}
	CDOTAGameAccount( uint32 unAccountID ) : GCSDK::CSchemaSharedObject< CSchGameAccount >()
	{
		Obj().m_unAccountID = unAccountID;
	}
};
