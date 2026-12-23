//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#ifdef _WIN32
#include "winlite.h"
#endif
#include "Sys_Utils.h"
#include "EngineInterface.h"

#if defined( _GAMECONSOLE )
#include "xbox/xbox_win32stubs.h"
#endif

#ifndef _WIN32
#include <errno.h>
#include <pthread.h>
#include "tier1/utlmap.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef _WIN32

const unsigned int SYS_NO_ERROR = NO_ERROR;
const unsigned int SYS_ERROR_INVALID_HANDLE = ERROR_INVALID_HANDLE;

void Sys_SetLastError(unsigned long error)
{
	::SetLastError(error);
}

unsigned long Sys_GetLastError()
{
	return ::GetLastError();
}

WHANDLE Sys_CreateMutex(const char *mutexName)
{
	return (WHANDLE)::CreateMutex(NULL, FALSE, TEXT(mutexName));
}

void Sys_ReleaseMutex(WHANDLE mutexHandle)
{
	::ReleaseMutex((HANDLE)mutexHandle);
}

const unsigned int SYS_WAIT_OBJECT_0 = WAIT_OBJECT_0;
const unsigned int SYS_WAIT_ABANDONED = WAIT_ABANDONED;

unsigned int Sys_WaitForSingleObject(WHANDLE mutexHandle, int milliseconds)
{
	return ::WaitForSingleObject((HANDLE)mutexHandle, milliseconds);
}

unsigned int Sys_RegisterWindowMessage(const char *msgName)
{
	return ::RegisterWindowMessage(msgName);
}

WHANDLE Sys_FindWindow(const char *className, const char *windowName)
{
	return (WHANDLE)::FindWindow(className, windowName);
}

void Sys_EnumWindows(void *callbackFunction, int lparam)
{
	::EnumWindows((WNDENUMPROC)callbackFunction, lparam);
}

void Sys_GetWindowText(WHANDLE wnd, char *buffer, int bufferSize)
{
	::GetWindowText((HWND)wnd, buffer, bufferSize);
}

void Sys_PostMessage(WHANDLE wnd, unsigned int msg, unsigned int wParam, unsigned int lParam)
{
	::PostMessage((HWND)wnd, msg, wParam, lParam);
}

WHANDLE Sys_CreateWindowEx(const char *windowName)
{
	return (WHANDLE)NULL;
}

void Sys_DestroyWindow(WHANDLE wnd)
{
}

void Sys_SetCursorPos(int x, int y)
{
	::SetCursorPos(x, y);
}

#else

const unsigned int SYS_NO_ERROR = 0;
const unsigned int SYS_ERROR_INVALID_HANDLE = EINVAL;
const unsigned int SYS_WAIT_OBJECT_0 = 0;
const unsigned int SYS_WAIT_ABANDONED = 0x80;

static unsigned long g_ulLastError = 0;

void Sys_SetLastError(unsigned long error)
{
	g_ulLastError = error;
}

unsigned long Sys_GetLastError()
{
	return g_ulLastError;
}

WHANDLE Sys_CreateMutex(const char *mutexName)
{
	return 1;
}

void Sys_ReleaseMutex(WHANDLE mutexHandle)
{
}

unsigned int Sys_WaitForSingleObject(WHANDLE mutexHandle, int milliseconds)
{
	return SYS_WAIT_OBJECT_0;
}

unsigned int Sys_RegisterWindowMessage(const char *msgName)
{
	return 0;
}

WHANDLE Sys_FindWindow(const char *className, const char *windowName)
{
	return 0;
}

void Sys_EnumWindows(void *callbackFunction, int lparam)
{
}

void Sys_GetWindowText(WHANDLE wnd, char *buffer, int bufferSize)
{
	if ( buffer && bufferSize > 0 )
		buffer[0] = 0;
}

void Sys_PostMessage(WHANDLE wnd, unsigned int msg, unsigned int wParam, unsigned int lParam)
{
}

WHANDLE Sys_CreateWindowEx(const char *windowName)
{
	return 0;
}

void Sys_DestroyWindow(WHANDLE wnd)
{
}

void Sys_SetCursorPos(int x, int y)
{
}

#endif
