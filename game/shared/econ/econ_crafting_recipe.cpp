//====== Copyright ©, Valve Corporation, All rights reserved. =======
//
// Purpose: CEconCraftingRecipe, a shared object for item recipes
//
//=============================================================================

#include "cbase.h"
#include "econ_crafting_recipe.h"
#include "econ_item.h"
#include "game_item_schema.h"

using namespace GCSDK;

#ifdef GC
IMPLEMENT_CLASS_MEMPOOL( CEconCraftingRecipe, 100 * 1000, CUtlMemoryPool::GROW_SLOW );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CEconCraftingRecipe::~CEconCraftingRecipe()
{
#ifndef GC
	delete m_pRecipe;
#endif
}

bool CEconCraftingRecipe::BParseCreateFromMessage( const CUtlBuffer & bufCreate )
{
#ifdef GC
	return false;
#else
	CSOItemRecipe recipe;
	if( !CProtoBufSharedObjectHelper::BParseCreateFromMessage( bufCreate, recipe ) )
		return false;

	m_pRecipe = GetItemSchema()->CreateCraftingRecipeDefinition();
	return m_pRecipe->BDeserializeFromMsg( recipe );
#endif
}


bool CEconCraftingRecipe::BIsKeyLess( const CSharedObject & soRHS ) const
{
	const CEconCraftingRecipe & soRHSRecipe = ( const CEconCraftingRecipe & )soRHS;
	if( GetDefinition() && soRHSRecipe.GetDefinition() )
		return GetDefinition()->GetDefinitionIndex() < soRHSRecipe.GetDefinition()->GetDefinitionIndex();
	else
		return false;
}

void CEconCraftingRecipe::Copy( const CSharedObject & soRHS )
{
	const CEconCraftingRecipe & soRHSRecipe = ( const CEconCraftingRecipe & )soRHS;
#ifdef GC
	m_pRecipe = (CEconCraftingRecipeDefinition *)soRHSRecipe.GetDefinition();
#else
	delete m_pRecipe;
	m_pRecipe = GetItemSchema()->CreateCraftingRecipeDefinition();
	m_pRecipe->CopyPolymorphic( soRHSRecipe.GetDefinition() );
#endif
}


void CEconCraftingRecipe::Dump() const
{
	if( GetDefinition() )
	{
		EmitInfo( SPEW_SHAREDOBJ, SPEW_ALWAYS, LOG_ALWAYS, "Recipe %d\n", GetDefinition()->GetDefinitionIndex() );
	}
	else
	{
		EmitInfo( SPEW_SHAREDOBJ, SPEW_ALWAYS, LOG_ALWAYS, "Recipe null\n" );
	}
}

#ifdef GC
bool CEconCraftingRecipe::BAddCreateToMessage( CUtlBuffer & bufCreate ) const
{
	CSOItemRecipe recipe;
	if( GetDefinition() )
	{
		if( !GetDefinition()->BSerializeToMsg( recipe ) )
			return false;
	}
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufCreate, recipe, false );
}

bool CEconCraftingRecipe::BAddFullCreateToMessage( CUtlBuffer & bufCreate ) const
{
	return BAddCreateToMessage( bufCreate );
	CSOItemRecipe recipe;
	if( GetDefinition() )
	{
		if( !GetDefinition()->BSerializeToMsg( recipe ) )
			return false;
	}
	return CProtoBufSharedObjectHelper::BAddCreateToMessage( bufCreate, recipe, true );
}
#endif
