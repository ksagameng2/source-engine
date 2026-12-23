//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: CEconCraftingRecipe, a shared object for item recipes
//
//=============================================================================

#ifndef ITEMRECIPE_H
#define ITEMRECIPE_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsdk/gcclientsdk.h"

class CEconItem;
class CEconCraftingRecipeDefinition;

class CEconCraftingRecipe : public GCSDK::CSharedObject
{
#ifdef GC_DLL
	DECLARE_CLASS_MEMPOOL( CEconCraftingRecipe );
#endif

public:
	static const int k_nTypeID = k_EEconTypeRecipe;
	typedef GCSDK::CSharedObject BaseClass;
	virtual int GetTypeID() const { return k_nTypeID; }

#ifdef GC
	CEconCraftingRecipe( const CEconCraftingRecipeDefinition *pRecipe = NULL ) : BaseClass( ), m_pRecipe( pRecipe ) {}
#else
	CEconCraftingRecipe( ) : BaseClass( ), m_pRecipe( NULL ) {}
#endif
	virtual ~CEconCraftingRecipe();

#ifndef GC
	CEconCraftingRecipeDefinition *GetDefinition( void )
	{
		return m_pRecipe;
	}
#endif 
	const CEconCraftingRecipeDefinition *GetDefinition() const 
	{
		return m_pRecipe;
	}

	virtual bool BParseCreateFromMessage( const CUtlBuffer & bufCreate );
	virtual bool BUpdateFromNetwork( const CSharedObject & objUpdate,  const CUtlBuffer & bufUpdate ) { return false; }
	virtual bool BIsKeyLess( const CSharedObject & soRHS ) const;
	virtual void Copy( const CSharedObject & soRHS );
	virtual void Dump() const;

#ifdef GC
	virtual bool BIsDatabaseDirty() const { return false; }
	virtual bool BIsNetworkDirty() const{ return false; }
	virtual bool BAddCreateToMessage( CUtlBuffer & bufCreate ) const;
	virtual bool BAddFullCreateToMessage( CUtlBuffer & bufCreate ) const;
	virtual bool BAddUpdateToMessage( CUtlBuffer & bufUpdate, const CUtlVector< int > &fields ) const { return false; }
	virtual bool BAddDestroyToMessage( CUtlBuffer & bufDestroy ) const { return false; }

	// recipes never change
	virtual void DirtyField( int nField ) {}
	virtual void MakeDatabaseClean()  {}
	virtual void MakeNetworkClean()  {}
#endif // GC

private:
#ifdef GC
	const CEconCraftingRecipeDefinition	*m_pRecipe;
#else
	CEconCraftingRecipeDefinition	*m_pRecipe;
#endif
};

#endif // ITEMRECIPE_H