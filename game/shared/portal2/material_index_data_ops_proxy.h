//===== Copyright © 1996-2011, Valve Corporation, All rights reserved. ======//
//
// Purpose: Provides a proxy for the material index save/restore data ops in
//			vphysics
//
//===========================================================================//
#ifndef MATERIAL_INDEX_DATA_OPS_PROXY_H
#define MATERIAL_INDEX_DATA_OPS_PROXY_H

class MaterialIndexDataOpsProxy : public CDefSaveRestoreOps
{
public:
	virtual void Save( const SaveRestoreFieldInfo_t& fieldInfo, ISave* pSave );
	virtual void Restore( const SaveRestoreFieldInfo_t& fieldInfo, IRestore* pRestore );

	virtual bool IsEmpty( const SaveRestoreFieldInfo_t& fieldInfo );
	virtual void MakeEmpty( const SaveRestoreFieldInfo_t& fieldInfo );
	virtual bool Parse( const SaveRestoreFieldInfo_t& fieldInfo, char const* value );
};

MaterialIndexDataOpsProxy& GetMaterialIndexDataOpsProxy();

#endif // ifndef MATERIAL_INDEX_DATA_OPS_PROXY_H
