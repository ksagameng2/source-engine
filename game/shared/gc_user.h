//=========== Copyright (c), Valve Corporation, All rights reserved. ==========
//
//
//
//=============================================================================
#ifndef GC_USER_H
#define GC_USER_H
#ifdef _WIN32
#pragma once
#endif

enum
{
	GC_USER_NONE = 0,
	GC_USER_ECONOMY,
	GC_USER_GAME_CLIENT,
	GC_USER_GAME_SERVER,

	// NOTE: This has to be last.
	GC_USER_COUNT
};

//=============================================================================
//
// A system that uses the GC Client System.
//
//=============================================================================
class IGCUser
{
public:

	// Set the type of System
	virtual int Type() = 0;

	// Initialize the GC.
	virtual void PreInitGC() = 0;
	virtual void InitGC() = 0;
	virtual void PostInitGC() = 0;

	virtual void ShutdownGC() = 0;
};

#endif // GC_USER_H