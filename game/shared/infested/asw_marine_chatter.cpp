#include "cbase.h"
#include "asw_marine_chatter.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ASW_Voice_Type GetASWVoiceType( const char *szVoiceType )
{
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_SARGE" ) )			return ASW_VOICE_SARGE;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_JAEGER" ) )		return ASW_VOICE_JAEGER;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_WILDCAT" ) )		return ASW_VOICE_WILDCAT;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_WOLFE" ) )			return ASW_VOICE_WOLFE;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_FAITH" ) )			return ASW_VOICE_FAITH;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_BASTILLE" ) )		return ASW_VOICE_BASTILLE;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_CRASH" ) )			return ASW_VOICE_CRASH;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_FLYNN" ) )			return ASW_VOICE_FLYNN;
	if ( !Q_stricmp( szVoiceType, "ASW_VOICE_VEGAS" ) )			return ASW_VOICE_VEGAS;

	return ASW_VOICE_SARGE;
}

const char* GetASWVoiceString( ASW_Voice_Type VoiceType )
{
	switch ( VoiceType )
	{
	case ASW_VOICE_SARGE: return "ASW_VOICE_SARGE"; break;
	case ASW_VOICE_JAEGER: return "ASW_VOICE_JAEGER"; break;
	case ASW_VOICE_WILDCAT: return "ASW_VOICE_WILDCAT"; break;
	case ASW_VOICE_WOLFE: return "ASW_VOICE_WOLFE"; break;
	case ASW_VOICE_FAITH: return "ASW_VOICE_FAITH"; break;
	case ASW_VOICE_BASTILLE: return "ASW_VOICE_BASTILLE"; break;
	case ASW_VOICE_CRASH: return "ASW_VOICE_CRASH"; break;
	case ASW_VOICE_FLYNN: return "ASW_VOICE_FLYNN"; break;
	case ASW_VOICE_VEGAS: return "ASW_VOICE_VEGAS"; break;
	}

	return "ASW_VOICE_SARGE";
}

const char* GetVoiceShortName( ASW_Voice_Type voice )
{
	switch( voice )
	{
	case ASW_VOICE_SARGE: return "Sarge";
	case ASW_VOICE_JAEGER: return "Jaeger";
	case ASW_VOICE_WILDCAT: return "Wildcat";
	case ASW_VOICE_WOLFE: return "Wolfe";
	case ASW_VOICE_FAITH: return "Faith";
	case ASW_VOICE_BASTILLE: return "Bastille";
	case ASW_VOICE_CRASH: return "Crash";
	case ASW_VOICE_FLYNN: return "Flynn";
	case ASW_VOICE_VEGAS: return "Vegas";
	}

	return "Sarge";
}