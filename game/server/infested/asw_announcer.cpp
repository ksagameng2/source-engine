//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "animation.h"
#include "asw_announcer.h"
#include "entitylist.h"
#include "asw_gamerules.h"
#include "ai_speech.h"
#include "missionchooser/iasw_random_missions.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace ResponseRules;

void CASW_VoiceOfGod::DispatchResponse( const char *conceptName )
{
	return DispatchResponse( conceptName, NULL );
}


void CASW_VoiceOfGod::DispatchResponse( const char *conceptName, const AI_CriteriaSet *pCriteria )
{
	IResponseSystem *rs = GetResponseSystem();
	if ( !rs )
		return;

	AI_CriteriaSet set;
	// Always include the concept name
	set.AppendCriteria( "concept", conceptName, CONCEPT_WEIGHT );
	if ( pCriteria )
	{
		set.Merge( pCriteria );
	}
	// Let NPC fill in most match criteria
	ModifyOrAppendCriteria( set );

	//// TODO: APPLY WORLD STATE CRITERIA

	// Now that we have a criteria set, ask for a suitable response
	AI_Response result;
	bool found = rs->FindBestResponse( set, result );
	if ( !found )
	{
		return;
	}

	// Handle the response here...
	char response[ 256 ];
	result.GetResponse( response, sizeof( response ) );
	switch ( result.GetType() )
	{
	case ResponseRules::RESPONSE_SPEAK:
		{
			EmitSoundInsidePlayersHead( response );
		}
		break;
	case ResponseRules::RESPONSE_ENTITYIO:
	{
		CAI_Expresser::FireEntIOFromResponse( response, this );
		break;
	}
	default:
		AssertMsg1( false,  "CASW_VoG tried a response type %d.\n", result.GetType()  );
		Warning( "Only RESPONSE_SPEAK is valid for the voice of god.\n" );
		// Don't know how to handle .vcds!!!
		break;
	}


	if ( result.IsApplyContextToWorld() )
	{
		CBaseEntity *pEntity = CBaseEntity::Instance( INDEXENT( 0 ) );
		if ( pEntity )
		{
			pEntity->AddContext( result.GetContext() );
		}
	}
	else
	{
		AddContext( result.GetContext() );
	}

}


void CASW_VoiceOfGod::ModifyOrAppendCriteria( AI_CriteriaSet& set )
{
	set.OverrideOnAppend( false );
	BaseClass::ModifyOrAppendCriteria( set );
	set.OverrideOnAppend( true );

	KeyValues *pKeys = missionchooser->RandomMissions()->GetGenerationOptions();

	if ( !pKeys )
	{
		return;
	}

	KeyValues * kvFilename = pKeys->FindKey( "Filename" );
	if ( kvFilename )
	{
		set.AppendCriteria( "MissionName", kvFilename->GetString( ) );
	}
}


void CASW_VoiceOfGod::EmitSoundInsidePlayersHead( const char *soundname )
{
	ASWGameRules()->BroadcastSound( soundname );
}


void CASW_VoiceOfGod::InputSpeakResponseConcept( inputdata_t &inputdata )
{
	const char *pInputString = STRING(inputdata.value.StringID());
	// if no params, early out
	if (!pInputString || *pInputString == 0)
	{
		Warning( "empty SpeakResponse input from %s to %s\n", inputdata.pCaller->GetDebugName(), GetDebugName() );
		return;
	}

	char buf[512]; // temporary for tokenizing
	char outputmodifiers[512]; // eventual output to speak
	int outWritten = 0;
	V_strncpy(buf, pInputString, 510);
	buf[511] = 0; // just in case the last character is a comma -- enforce that the 
	// last character in the buffer is always a terminator.
	// special syntax allowing designers to submit inputs with contexts like
	// "concept,context1:value1,context2:value2,context3:value3"
	// except that entity i/o seems to eat commas these days (didn't used to be the case)
	// so instead of commas we have to use spaces in the entity IO, 
	// and turn them into commas here. AWESOME.
	char *pModifiers = const_cast<char *>(V_strnchr(buf, ' ', 510));
	if ( pModifiers )
	{
		*pModifiers = 0;
		++pModifiers;

		// tokenize on spaces
		char *token = strtok(pModifiers, " ");
		while (token)
		{
			// find the start characters for the key and value
			// (seperated by a : which we replace with null)
			char * RESTRICT key = token;
			char * RESTRICT colon = const_cast<char *>(V_strnchr(key, ':', 510)); 
			char * RESTRICT value;
			if (!colon)
			{
				Warning( "faulty context k:v pair in entity io %s\n", pInputString );
				continue;
			}

			// write the key and colon to the output string
			int toWrite = colon - key + 1;
			if ( outWritten + toWrite >= 512 )
			{
				Warning( "Speak input to %s had overlong parameter %s", GetDebugName(), pInputString );
				return;
			}
			memcpy(outputmodifiers + outWritten, key, toWrite);
			outWritten += toWrite;

			*colon = 0;
			value = colon + 1;

			// determine if the value is actually a procedural name
			CBaseEntity *pProcedural = gEntList.FindEntityProcedural( value, this, inputdata.pActivator, inputdata.pCaller );

			// write the value to the output -- if it's a procedural name, replace appropriately; 
			// if not, just copy over.
			const char *valString; 
			if (pProcedural)
			{
				valString = STRING(pProcedural->GetEntityName());
			}
			else
			{
				valString = value;
			}
			toWrite = strlen(valString);
			toWrite = MIN( 511-outWritten, toWrite );
			V_strncpy( outputmodifiers + outWritten, valString, toWrite+1 );
			outWritten += toWrite;

			// get the next token
			token = strtok(NULL, " ");
			if (token)
			{
				// if there is a next token, write in a comma
				if (outWritten < 511)
				{
					outputmodifiers[outWritten++]=',';
				}
			}
		}
	}

	// null terminate just in case
	outputmodifiers[outWritten] = 0;

	AI_CriteriaSet criteria;
	criteria.AppendCriteria("concept",buf);
	if ( outWritten > 0 )
	{
		criteria.Merge( outputmodifiers );
	}

	DispatchResponse( buf, &criteria );
}

void CASW_VoiceOfGod::AnnouncerSpeak( const char *conceptName, const AI_CriteriaSet &criteria )
{
	ASWGameRules()->GetAnnouncer()->DispatchResponse( conceptName, &criteria );;
}

BEGIN_DATADESC( CASW_VoiceOfGod )
DEFINE_INPUTFUNC( FIELD_STRING,	"SpeakResponseConcept",	InputSpeakResponseConcept ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( asw_radioguy , CASW_VoiceOfGod ); 





void CC_ASW_TestAnnouncer_f( const CCommand &args )
{
	ASWGameRules()->GetAnnouncer()->DispatchResponse( "AnnouncerTest" );
}
static ConCommand asw_test_announcer("asw_test_announcer", CC_ASW_TestAnnouncer_f, 0 );







void CC_ASW_TestAnnouncerConcept_f( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg("Usage: asw_test_announcer_concept [concept]");
		return;
	}

	AI_CriteriaSet criteria;
	if ( args.ArgC() >= 3 )
	{
		criteria.Merge( args[2] );
	}

	ASWGameRules()->GetAnnouncer()->DispatchResponse( args[1], &criteria );
}
static ConCommand asw_test_announcer_concept("asw_test_announcer_concept", CC_ASW_TestAnnouncerConcept_f, 0 );