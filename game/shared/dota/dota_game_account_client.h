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
class CDOTAGameAccountClient : public GCSDK::CSchemaSharedObject< CSchGameAccountClient >
{
public:
	CDOTAGameAccountClient() : GCSDK::CSchemaSharedObject< CSchGameAccountClient >() {}
	CDOTAGameAccountClient( uint32 unAccountID ) : GCSDK::CSchemaSharedObject< CSchGameAccountClient >()
	{
		Obj().m_unAccountID = unAccountID;
	}
};
