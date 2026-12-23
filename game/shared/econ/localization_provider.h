//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: provide a layer of abstraction between GC and vgui localization systems
//
//=============================================================================

#ifndef LOCALIZATION_PROVIDER_H
#define LOCALIZATION_PROVIDER_H

#ifdef _WIN32
#pragma once
#endif

#include "language.h"
#include "vgui/ilocalize.h"
extern vgui::ILocalize				*g_pVGuiLocalize;

#ifdef GC
typedef char locchar_t;

#define loc_snprintf	Q_snprintf
#define loc_sncat		Q_strncat
#define loc_sncpy		Q_strncpy
#define loc_strlen		Q_strlen
#define LOCCHAR( x )	x

#else

typedef wchar_t locchar_t;

#define loc_snprintf	Q_snwprintf
#define loc_sncat		Q_wcsncat
#define loc_sncpy		Q_wcsncpy
#define loc_strlen		Q_wcslen
#define LOCCHAR(x)		L ## x

#endif


// interface matches a subset of VGUI functions
class CLocalizationProvider
{
public:
	virtual locchar_t *Find( const char *pchKey ) const = 0;

	// new interface
	virtual void ConvertLoccharToANSI	( const locchar_t *loc_In, CUtlConstString *out_ansi ) const = 0;
	virtual void ConvertLoccharToUnicode( const locchar_t *loc_In, CUtlConstWideString *out_unicode ) const = 0;
	virtual void ConvertUTF8ToLocchar	( const char *utf8_In, CUtlConstStringBase<locchar_t> *out_loc ) const = 0;
	
	// old C-style interface
	virtual int ConvertLoccharToANSI( const locchar_t *loc, char *ansi, int ansiBufferSize ) const = 0;
	virtual int ConvertLoccharToUnicode( const locchar_t *loc, wchar_t *unicode, int unicodeBufferSize ) const = 0;

	virtual void ConvertUTF8ToLocchar( const char *utf8, locchar_t *locchar, int loccharBufferSize ) const = 0;

	virtual ELanguage GetELang() const = 0;
};
CLocalizationProvider *GLocalizationProvider();

#ifdef GC 
// GC localization is handled by the GC itself
class CGCLocalizationProvider : public CLocalizationProvider
{
public:
	CGCLocalizationProvider( CGCGameBase *pGC, ELanguage eLang = k_Lang_English )
	{
		m_pGC = pGC;
		m_eLang = eLang;
	}

	virtual locchar_t *Find( const char *pchKey ) const;

	// new interface
	virtual void ConvertLoccharToANSI	( const locchar_t *loc_In, CUtlConstString *out_ansi ) const;
	virtual void ConvertLoccharToUnicode( const locchar_t *loc_In, CUtlConstWideString *out_unicode ) const;
	virtual void ConvertUTF8ToLocchar	( const char *utf8_In, CUtlConstStringBase<locchar_t> *out_loc ) const;

	// old C-style interface
	virtual int ConvertLoccharToANSI( const locchar_t *loc, char *ansi, int ansiBufferSize ) const;
	virtual int ConvertLoccharToUnicode( const locchar_t *loc, wchar_t *unicode, int unicodeBufferSize ) const;

	virtual void ConvertUTF8ToLocchar( const char *utf8, locchar_t *locchar, int loccharBufferSize ) const;

	virtual ELanguage GetELang() const { return m_eLang; }

private:
	CGCGameBase		*m_pGC;
	ELanguage		m_eLang;

	void EnsureCleanUTF8Truncation( locchar_t *unicodeOutput, int unicodeBufferSizeInBytes ) const;
};


#else

// Game localization is handled by vgui
class CVGUILocalizationProvider : public CLocalizationProvider
{
public:
	CVGUILocalizationProvider();

	virtual locchar_t *Find( const char *pchKey ) const;
	
	// new interface
	virtual void ConvertLoccharToANSI	( const locchar_t *loc_In, CUtlConstString *out_ansi ) const;
	virtual void ConvertLoccharToUnicode( const locchar_t *loc_In, CUtlConstWideString *out_unicode ) const;
	virtual void ConvertUTF8ToLocchar	( const char *utf8_In, CUtlConstStringBase<locchar_t> *out_loc ) const;

	// old C-style interface
	virtual int ConvertLoccharToANSI( const locchar_t *loc, char *ansi, int ansiBufferSize ) const;
	virtual int ConvertLoccharToUnicode( const locchar_t *loc, wchar_t *unicode, int unicodeBufferSize ) const;

	virtual void ConvertUTF8ToLocchar( const char *utf8, locchar_t *locchar, int loccharBufferSize ) const;

	virtual ELanguage GetELang() const { return k_Lang_None; }

};
#endif

#endif // LOCALIZATION_PROVIDER_H
