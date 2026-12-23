//===== Copyright © 1996-2011, Valve Corporation, All rights reserved. ======//
//
// Purpose: Provides a proxy for the material index save/restore data ops in
//			vphysics
//
//===========================================================================//

#include "cbase.h"

#include "material_index_data_ops_proxy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

MaterialIndexDataOpsProxy& GetMaterialIndexDataOpsProxy()
{
	static MaterialIndexDataOpsProxy s_MaterialIndexDataOpsProxy;
	return s_MaterialIndexDataOpsProxy;
}

void MaterialIndexDataOpsProxy::Save( const SaveRestoreFieldInfo_t& fieldInfo, ISave* pSave )
{
	physprops->GetMaterialIndexDataOps()->Save( fieldInfo, pSave );
}

void MaterialIndexDataOpsProxy::Restore( const SaveRestoreFieldInfo_t& fieldInfo, IRestore* pRestore )
{
	physprops->GetMaterialIndexDataOps()->Restore( fieldInfo, pRestore );
}

bool MaterialIndexDataOpsProxy::IsEmpty( const SaveRestoreFieldInfo_t& fieldInfo )
{
	return physprops->GetMaterialIndexDataOps()->IsEmpty( fieldInfo );
}

void MaterialIndexDataOpsProxy::MakeEmpty( const SaveRestoreFieldInfo_t& fieldInfo )
{
	physprops->GetMaterialIndexDataOps()->MakeEmpty( fieldInfo );
}

bool MaterialIndexDataOpsProxy::Parse( const SaveRestoreFieldInfo_t& fieldInfo, char const* value )
{
	return physprops->GetMaterialIndexDataOps()->Parse( fieldInfo, value );
}
