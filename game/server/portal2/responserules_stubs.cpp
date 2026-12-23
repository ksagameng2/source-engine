//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: ResponseRules runtime and SplitContext implementation for Portal 2.
//
//=============================================================================//

#include "cbase.h"
#include "AI_Criteria.h"
#include "responserules/response_types.h"
#include "responserules/response_host_interface.h"
#include "responserules/rr_speechconcept.h"
#include "responserules/response_types_internal.h"
#include "responserules/response_system.h"
#include "tier0/vprof.h"
#include "tier1/strtools.h"
#include "vstdlib/random.h"
#include <ctype.h>
#include <stdlib.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar rr_debugresponses( "rr_debugresponses", "0", FCVAR_NONE, "Show verbose matching output (1 for simple, 2 for rule scoring, 3 for noisy). If set to 4, it will only show response success/failure for npc_selected NPCs." );
ConVar rr_debugrule( "rr_debugrule", "", FCVAR_NONE, "If set to the name of the rule, that rule's score will be shown whenever a concept is passed into the response rules system." );
ConVar rr_dumpresponses( "rr_dumpresponses", "0", FCVAR_NONE, "Dump all response_rules.txt and rules (requires restart)" );
ConVar rr_debugresponseconcept( "rr_debugresponseconcept", "", FCVAR_NONE, "If set, rr_debugresponses will print only responses testing for the specified concept" );

//-----------------------------------------------------------------------------
// Purpose: Splits a comma-separated context string "key:value:duration,..."
//-----------------------------------------------------------------------------
const char *SplitContext( const char *raw, char *key, int keylen, char *value, int valuelen, float *duration, const char *entireContext )
{
	if ( key && keylen > 0 ) key[0] = 0;
	if ( value && valuelen > 0 ) value[0] = 0;
	if ( duration ) *duration = 0.0f;

	if ( !raw || !raw[0] )
		return NULL;

	const char *p = raw;
	while ( *p && ( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' ) )
		++p;

	if ( !*p )
		return NULL;

	char *outKey = key;
	int keyRem = keylen - 1;
	while ( *p && *p != ':' && *p != ',' )
	{
		if ( outKey && keyRem > 0 )
		{
			*outKey++ = *p;
			--keyRem;
		}
		++p;
	}
	if ( outKey && keylen > 0 )
	{
		*outKey = 0;
		// Trim trailing whitespace from key
		while ( outKey > key && ( outKey[-1] == ' ' || outKey[-1] == '\t' ) )
			*--outKey = 0;
	}

	if ( *p == ':' )
	{
		++p;
		char *outVal = value;
		int valRem = valuelen - 1;
		while ( *p && *p != ':' && *p != ',' )
		{
			if ( outVal && valRem > 0 )
			{
				*outVal++ = *p;
				--valRem;
			}
			++p;
		}
		if ( outVal && valuelen > 0 )
		{
			*outVal = 0;
			while ( outVal > value && ( outVal[-1] == ' ' || outVal[-1] == '\t' ) )
				*--outVal = 0;
		}

		if ( *p == ':' )
		{
			++p;
			char durBuf[64];
			int durLen = 0;
			while ( *p && *p != ',' )
			{
				if ( durLen < (int)sizeof( durBuf ) - 1 )
					durBuf[durLen++] = *p;
				++p;
			}
			durBuf[durLen] = 0;
			if ( duration && durLen > 0 )
			{
				*duration = (float)atof( durBuf );
			}
		}
	}

	if ( *p == ',' )
	{
		++p;
		while ( *p && ( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' ) )
			++p;
		return *p ? p : NULL;
	}

	return NULL;
}

namespace ResponseRules
{

CUtlSymbolTable g_RS( 0, 32, true );
CUtlSymbolTable CriteriaSet::sm_CriteriaSymbols( 0, 32, true );
static CUtlSymbolTable &GetConceptSymbols()
{
	static CUtlSymbolTable s_ConceptSymbols( 0, 32, true );
	return s_ConceptSymbols;
}
CResponseSystem::ExcludeList_t CResponseSystem::m_DebugExcludeList;

const char *ResponseCopyString( const char *in )
{
	if ( !in )
		return NULL;
	int len = Q_strlen( in ) + 1;
	char *out = new char[len];
	Q_memcpy( out, in, len );
	return out;
}

IEngineEmulator *IEngineEmulator::Get()
{
	return s_pSingleton;
}

//-----------------------------------------------------------------------------
// Helpers
//-----------------------------------------------------------------------------
static float ParseFloatOrEnum( CResponseSystem *pSys, const char *pStr, bool &bFound )
{
	if ( !pStr || !pStr[0] )
	{
		bFound = false;
		return 0.0f;
	}

	if ( pStr[0] == '[' )
	{
		char name[128];
		Q_strncpy( name, pStr + 1, sizeof( name ) );
		char *close = Q_strrchr( name, ']' );
		if ( close ) *close = 0;
		return pSys->LookupEnumeration( name, bFound );
	}

	char *endPtr = NULL;
	float val = (float)strtod( pStr, &endPtr );
	if ( endPtr && endPtr != pStr && *endPtr == 0 )
	{
		bFound = true;
		return val;
	}

	bFound = false;
	return 0.0f;
}

static void ParseInterval( const char *pStr, responseparams_interval_t &out )
{
	if ( !pStr || !pStr[0] )
	{
		out.start = 0.0f;
		out.range = 0.0f;
		return;
	}

	const char *comma = strchr( pStr, ',' );
	if ( comma )
	{
		float a = (float)atof( pStr );
		float b = (float)atof( comma + 1 );
		out.start = a;
		out.range = MAX( 0.0f, b - a );
	}
	else
	{
		out.start = (float)atof( pStr );
		out.range = 0.0f;
	}
}

static bool IsValidResponseTypeToken( const char *pToken, ResponseType_t &outType )
{
	if ( !Q_stricmp( pToken, "speak" ) ) { outType = RESPONSE_SPEAK; return true; }
	if ( !Q_stricmp( pToken, "sentence" ) ) { outType = RESPONSE_SENTENCE; return true; }
	if ( !Q_stricmp( pToken, "scene" ) ) { outType = RESPONSE_SCENE; return true; }
	if ( !Q_stricmp( pToken, "response" ) ) { outType = RESPONSE_RESPONSE; return true; }
	if ( !Q_stricmp( pToken, "print" ) ) { outType = RESPONSE_PRINT; return true; }
	if ( !Q_stricmp( pToken, "entityio" ) ) { outType = RESPONSE_ENTITYIO; return true; }
	return false;
}

//-----------------------------------------------------------------------------
// CRR_Concept
//-----------------------------------------------------------------------------
CRR_Concept::CRR_Concept( const char *fromString )
{
	if ( fromString && fromString[0] )
		m_iConcept = GetConceptSymbols().AddString( fromString );
	else
		m_iConcept = UTL_INVAL_SYMBOL;
}

const char *CRR_Concept::GetStringConcept() const
{
	if ( !m_iConcept.IsValid() )
		return "";
	return GetConceptSymbols().String( m_iConcept );
}

const char *CRR_Concept::GetStringForGenericId( tGenericId genericId )
{
	if ( !genericId.IsValid() )
		return "";
	return GetConceptSymbols().String( genericId );
}

bool CRR_Concept::operator==( const char *pszConcept )
{
	if ( !pszConcept )
		return !m_iConcept.IsValid();
	return Q_stricmp( GetStringConcept(), pszConcept ) == 0;
}

//-----------------------------------------------------------------------------
// CriteriaSet
//-----------------------------------------------------------------------------
CriteriaSet::CriteriaSet()
	: m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( 0 ), m_bOverrideOnAppend( true )
{
}

CriteriaSet::CriteriaSet( const CriteriaSet &src )
	: m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( src.m_nNumPrefixedContexts ), m_bOverrideOnAppend( src.m_bOverrideOnAppend )
{
	for ( int i = src.m_Lookup.FirstInorder(); i != src.m_Lookup.InvalidIndex(); i = src.m_Lookup.NextInorder( i ) )
	{
		m_Lookup.Insert( src.m_Lookup[i] );
	}
}

CriteriaSet::CriteriaSet( const char *criteria, const char *value )
	: m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( 0 ), m_bOverrideOnAppend( true )
{
	AppendCriteria( criteria, value, 1.0f );
}

CriteriaSet::CritSymbol_t CriteriaSet::ComputeCriteriaSymbol( const char *criteria )
{
	if ( !criteria || !criteria[0] )
		return UTL_INVAL_SYMBOL;
	return sm_CriteriaSymbols.AddString( criteria );
}

void CriteriaSet::AppendCriteria( CritSymbol_t criteria, const char *value, float weight )
{
	if ( !criteria.IsValid() )
		return;

	CritEntry_t search;
	search.criterianame = criteria;
	int idx = m_Lookup.Find( search );
	if ( idx != m_Lookup.InvalidIndex() )
	{
		if ( m_bOverrideOnAppend )
		{
			m_Lookup[idx].SetValue( value );
			m_Lookup[idx].weight = weight;
		}
		return;
	}

	const char *pName = sm_CriteriaSymbols.String( criteria );
	if ( pName && pName[0] == kAPPLYTOWORLDPREFIX )
		++m_nNumPrefixedContexts;

	search.SetValue( value );
	search.weight = weight;
	m_Lookup.Insert( search );
}

void CriteriaSet::AppendCriteria( const char *criteria, const char *value, float weight )
{
	if ( !criteria || !criteria[0] )
		return;
	AppendCriteria( ComputeCriteriaSymbol( criteria ), value, weight );
}

void CriteriaSet::AppendCriteria( const char *criteria, float value, float weight )
{
	char sz[64];
	Q_snprintf( sz, sizeof( sz ), "%f", value );
	AppendCriteria( criteria, sz, weight );
}

void CriteriaSet::RemoveCriteria( int idx, bool bTestForPrefix )
{
	if ( !IsValidIndex( idx ) )
		return;
	if ( bTestForPrefix )
	{
		const char *pName = sm_CriteriaSymbols.String( m_Lookup[idx].criterianame );
		if ( pName && pName[0] == kAPPLYTOWORLDPREFIX && m_nNumPrefixedContexts > 0 )
			--m_nNumPrefixedContexts;
	}
	m_Lookup.RemoveAt( idx );
}

void CriteriaSet::RemoveCriteria( const char *criteria )
{
	int idx = FindCriterionIndex( criteria );
	if ( idx != -1 )
		RemoveCriteria( idx, true );
}

void CriteriaSet::Describe() const
{
	for ( int i = Head(); IsValidIndex( i ); i = Next( i ) )
	{
		Msg( "  %20s = '%s' (weight %f)\n", GetName( i ), GetValue( i ), GetWeight( i ) );
	}
}

int CriteriaSet::GetCount() const
{
	return m_Lookup.Count();
}

int CriteriaSet::FindCriterionIndex( CritSymbol_t criteria ) const
{
	if ( !criteria.IsValid() )
		return -1;
	CritEntry_t search;
	search.criterianame = criteria;
	int idx = m_Lookup.Find( search );
	return ( idx == m_Lookup.InvalidIndex() ) ? -1 : idx;
}

int CriteriaSet::FindCriterionIndex( const char *name ) const
{
	if ( !name || !name[0] )
		return -1;
	CritSymbol_t sym = sm_CriteriaSymbols.Find( name );
	if ( !sym.IsValid() )
		return -1;
	return FindCriterionIndex( sym );
}

CriteriaSet::CritSymbol_t CriteriaSet::GetNameSymbol( int nIndex ) const
{
	if ( !IsValidIndex( nIndex ) )
		return UTL_INVAL_SYMBOL;
	return m_Lookup[nIndex].criterianame;
}

const char *CriteriaSet::GetName( int index ) const
{
	if ( !IsValidIndex( index ) )
		return "";
	return sm_CriteriaSymbols.String( m_Lookup[index].criterianame );
}

const char *CriteriaSet::GetValue( int index ) const
{
	if ( !IsValidIndex( index ) )
		return "";
	return m_Lookup[index].value;
}

float CriteriaSet::GetWeight( int index ) const
{
	if ( !IsValidIndex( index ) )
		return 0.0f;
	return m_Lookup[index].weight;
}

void CriteriaSet::Merge( const CriteriaSet *otherCriteria )
{
	if ( !otherCriteria )
		return;
	for ( int i = otherCriteria->Head(); otherCriteria->IsValidIndex( i ); i = otherCriteria->Next( i ) )
	{
		AppendCriteria( otherCriteria->GetNameSymbol( i ), otherCriteria->GetValue( i ), otherCriteria->GetWeight( i ) );
	}
}

void CriteriaSet::Merge( const char *modifiers )
{
	if ( !modifiers || !modifiers[0] )
		return;
	char key[128];
	char val[128];
	float duration = 0.0f;
	const char *cur = modifiers;
	while ( cur )
	{
		cur = SplitContext( cur, key, sizeof( key ), val, sizeof( val ), &duration, modifiers );
		if ( key[0] )
		{
			AppendCriteria( key, val, 1.0f );
		}
	}
}

void CriteriaSet::WriteToEntity( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return;
	for ( int i = Head(); IsValidIndex( i ); i = Next( i ) )
	{
		pEntity->AddContext( GetName( i ), GetValue( i ), 0.0f );
	}
}

void CriteriaSet::Reset()
{
	m_Lookup.RemoveAll();
	m_nNumPrefixedContexts = 0;
}

int CriteriaSet::InterceptWorldSetContexts( CriteriaSet * RESTRICT pFrom, CriteriaSet * RESTRICT pSetOnWorld )
{
	if ( !pFrom || !pSetOnWorld || pFrom->m_nNumPrefixedContexts <= 0 )
		return 0;

	CUtlVector<int> toRemove;
	struct Pending_t
	{
		char name[128];
		char val[64];
		float weight;
	};
	CUtlVector<Pending_t> toAdd;

	for ( int i = pFrom->Head(); pFrom->IsValidIndex( i ); i = pFrom->Next( i ) )
	{
		const char *pName = pFrom->GetName( i );
		if ( pName && pName[0] == kAPPLYTOWORLDPREFIX )
		{
			const char *pBase = pName + 1;
			Pending_t item;
			Q_snprintf( item.name, sizeof( item.name ), "world%s", pBase );
			Q_strncpy( item.val, pFrom->GetValue( i ), sizeof( item.val ) );
			item.weight = pFrom->GetWeight( i );
			toAdd.AddToTail( item );
			toRemove.AddToTail( i );

			pSetOnWorld->AppendCriteria( pBase, item.val, item.weight );
		}
	}

	for ( int i = 0; i < toRemove.Count(); ++i )
		pFrom->RemoveCriteria( toRemove[i], true );

	for ( int i = 0; i < toAdd.Count(); ++i )
		pFrom->AppendCriteria( toAdd[i].name, toAdd[i].val, toAdd[i].weight );

	return toAdd.Count();
}

//-----------------------------------------------------------------------------
// CRR_Response
//-----------------------------------------------------------------------------
CRR_Response::CRR_Response()
{
	m_Type = RESPONSE_NONE;
	m_szResponseName[0] = 0;
	m_szMatchingRule[0] = 0;
	m_fMatchScore = 0.0f;
	m_szContext = NULL;
	m_bApplyContextToWorld = false;
}

CRR_Response::CRR_Response( const CRR_Response &from )
{
	m_Type = from.m_Type;
	Q_strncpy( m_szResponseName, from.m_szResponseName, sizeof( m_szResponseName ) );
	Q_strncpy( m_szMatchingRule, from.m_szMatchingRule, sizeof( m_szMatchingRule ) );
	m_Params = from.m_Params;
	m_fMatchScore = from.m_fMatchScore;
	m_bApplyContextToWorld = from.m_bApplyContextToWorld;
	m_szContext = from.m_szContext ? const_cast<char *>( ResponseCopyString( from.m_szContext ) ) : NULL;
}

CRR_Response &CRR_Response::operator=( const CRR_Response &from )
{
	if ( this == &from )
		return *this;

	m_Type = from.m_Type;
	Q_strncpy( m_szResponseName, from.m_szResponseName, sizeof( m_szResponseName ) );
	Q_strncpy( m_szMatchingRule, from.m_szMatchingRule, sizeof( m_szMatchingRule ) );
	m_Params = from.m_Params;
	m_fMatchScore = from.m_fMatchScore;
	m_bApplyContextToWorld = from.m_bApplyContextToWorld;
	SetContext( from.m_szContext );
	return *this;
}

CRR_Response::~CRR_Response()
{
	delete[] m_szContext;
	m_szContext = NULL;
}

void CRR_Response::Invalidate()
{
	m_Type = RESPONSE_NONE;
	m_szResponseName[0] = 0;
	m_szMatchingRule[0] = 0;
	m_fMatchScore = 0.0f;
	delete[] m_szContext;
	m_szContext = NULL;
	m_bApplyContextToWorld = false;
}

void CRR_Response::GetName( char *buf, size_t buflen ) const
{
	if ( buf && buflen > 0 )
		Q_strncpy( buf, m_szMatchingRule, buflen );
}

void CRR_Response::GetResponse( char *buf, size_t buflen ) const
{
	if ( buf && buflen > 0 )
		Q_strncpy( buf, m_szResponseName, buflen );
}

soundlevel_t CRR_Response::GetSoundLevel() const
{
	if ( m_Params.flags & ResponseParams::RG_SOUNDLEVEL )
		return (soundlevel_t)m_Params.soundlevel;
	return SNDLVL_NORM;
}

float CRR_Response::GetRespeakDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_RESPEAKDELAY )
		return m_Params.respeakdelay.Random();
	return 0.0f;
}

float CRR_Response::GetWeaponDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_WEAPONDELAY )
		return m_Params.weapondelay.Random();
	return 0.0f;
}

bool CRR_Response::GetSpeakOnce() const
{
	return ( m_Params.flags & ResponseParams::RG_SPEAKONCE ) != 0;
}

bool CRR_Response::ShouldntUseScene() const
{
	return ( m_Params.flags & ResponseParams::RG_DONT_USE_SCENE ) != 0;
}

bool CRR_Response::ShouldBreakOnNonIdle() const
{
	return ( m_Params.flags & ResponseParams::RG_STOP_ON_NONIDLE ) != 0;
}

int CRR_Response::GetOdds() const
{
	if ( m_Params.flags & ResponseParams::RG_ODDS )
		return m_Params.odds;
	return 100;
}

float CRR_Response::GetDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_DELAYAFTERSPEAK )
		return m_Params.delay.Random();
	return 0.0f;
}

float CRR_Response::GetPreDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_DELAYBEFORESPEAK )
		return m_Params.predelay.Random();
	return 0.0f;
}

void CRR_Response::SetContext( const char *context )
{
	delete[] m_szContext;
	m_szContext = context ? const_cast<char *>( ResponseCopyString( context ) ) : NULL;
}

void CRR_Response::Init( ResponseType_t type, const char *responseName, const ResponseParams &responseparams, const char *matchingRule, const char *applyContext, bool bApplyContextToWorld )
{
	m_Type = (byte)type;
	Q_strncpy( m_szResponseName, responseName ? responseName : "", sizeof( m_szResponseName ) );
	Q_strncpy( m_szMatchingRule, matchingRule ? matchingRule : "", sizeof( m_szMatchingRule ) );
	m_Params = responseparams;
	m_bApplyContextToWorld = bApplyContextToWorld;
	SetContext( applyContext );
}

const char *CRR_Response::DescribeResponse( ResponseType_t type )
{
	switch ( type )
	{
	case RESPONSE_SPEAK: return "speak";
	case RESPONSE_SENTENCE: return "sentence";
	case RESPONSE_SCENE: return "scene";
	case RESPONSE_RESPONSE: return "response";
	case RESPONSE_PRINT: return "print";
	case RESPONSE_ENTITYIO: return "entityio";
	default: return "none";
	}
}

void CRR_Response::Describe( const CriteriaSet *pDebugCriteria )
{
	Msg( "Response: type=%s name=%s rule=%s score=%.2f\n",
		DescribeResponse( (ResponseType_t)m_Type ), m_szResponseName, m_szMatchingRule, m_fMatchScore );
}

//-----------------------------------------------------------------------------
// Matcher
//-----------------------------------------------------------------------------
Matcher::Matcher()
	: maxval( 0.0f ), minval( 0.0f ), valid( false ), isnumeric( false ), notequal( false ),
	  usemin( false ), minequals( false ), usemax( false ), maxequals( false ),
	  token( UTL_INVAL_SYMBOL ), rawtoken( UTL_INVAL_SYMBOL )
{
}

void Matcher::SetToken( char const *s )
{
	token = ( s && s[0] ) ? g_RS.AddString( s ) : CUtlSymbol( UTL_INVAL_SYMBOL );
}

char const *Matcher::GetToken()
{
	return token.IsValid() ? g_RS.String( token ) : "";
}

void Matcher::SetRaw( char const *raw )
{
	rawtoken = ( raw && raw[0] ) ? g_RS.AddString( raw ) : CUtlSymbol( UTL_INVAL_SYMBOL );
}

char const *Matcher::GetRaw()
{
	return rawtoken.IsValid() ? g_RS.String( rawtoken ) : "";
}

void Matcher::Describe()
{
	Msg( "Matcher: raw=%s tok=%s valid=%d num=%d ne=%d min=%d(%f) max=%d(%f)\n",
		GetRaw(), GetToken(), valid, isnumeric, notequal, usemin, minval, usemax, maxval );
}

//-----------------------------------------------------------------------------
// Criteria
//-----------------------------------------------------------------------------
Criteria::Criteria()
	: nameSym( UTL_INVAL_SYMBOL ), value( NULL ), required( false )
{
	weight.SetFloat( 1.0f );
}

Criteria::Criteria( const Criteria &src )
	: nameSym( src.nameSym ), value( ResponseCopyString( src.value ) ), weight( src.weight ),
	  required( src.required ), matcher( src.matcher )
{
	subcriteria.CopyArray( src.subcriteria.Base(), src.subcriteria.Count() );
}

Criteria &Criteria::operator=( const Criteria &src )
{
	if ( this == &src )
		return *this;
	delete[] value;
	nameSym = src.nameSym;
	value = ResponseCopyString( src.value );
	weight = src.weight;
	required = src.required;
	matcher = src.matcher;
	subcriteria.CopyArray( src.subcriteria.Base(), src.subcriteria.Count() );
	return *this;
}

Criteria::~Criteria()
{
	delete[] value;
	value = NULL;
}

//-----------------------------------------------------------------------------
// ParserResponse
//-----------------------------------------------------------------------------
ParserResponse::ParserResponse()
	: value( NULL ), depletioncount( 0 ), type( RESPONSE_NONE ), first( 0 ), last( 0 )
{
	weight.SetFloat( 1.0f );
	params.m_pFollowup = NULL;
}

ParserResponse::ParserResponse( const ParserResponse &src )
	: params( src.params ), value( ResponseCopyString( src.value ) ), weight( src.weight ),
	  depletioncount( src.depletioncount ), type( src.type ), first( src.first ), last( src.last ),
	  m_followup( src.m_followup )
{
	params.m_pFollowup = m_followup.IsValid() ? &m_followup : NULL;
}

ParserResponse &ParserResponse::operator=( const ParserResponse &src )
{
	if ( this == &src )
		return *this;
	delete[] value;
	params = src.params;
	value = ResponseCopyString( src.value );
	weight = src.weight;
	depletioncount = src.depletioncount;
	type = src.type;
	first = src.first;
	last = src.last;
	m_followup = src.m_followup;
	params.m_pFollowup = m_followup.IsValid() ? &m_followup : NULL;
	return *this;
}

ParserResponse::~ParserResponse()
{
	delete[] value;
	value = NULL;
}

//-----------------------------------------------------------------------------
// Rule
//-----------------------------------------------------------------------------
Rule::Rule()
	: m_szContext( NULL ), m_nForceWeight( 0 ), m_bApplyContextToWorld( false ), m_bMatchOnce( false ), m_bEnabled( true )
{
}

Rule::Rule( const Rule &src )
	: m_szContext( ResponseCopyString( src.m_szContext ) ), m_nForceWeight( src.m_nForceWeight ),
	  m_bApplyContextToWorld( src.m_bApplyContextToWorld ), m_bMatchOnce( src.m_bMatchOnce ), m_bEnabled( src.m_bEnabled )
{
	m_Criteria.CopyArray( src.m_Criteria.Base(), src.m_Criteria.Count() );
	m_Responses.CopyArray( src.m_Responses.Base(), src.m_Responses.Count() );
}

Rule &Rule::operator=( const Rule &src )
{
	if ( this == &src )
		return *this;
	delete[] m_szContext;
	m_szContext = ResponseCopyString( src.m_szContext );
	m_nForceWeight = src.m_nForceWeight;
	m_bApplyContextToWorld = src.m_bApplyContextToWorld;
	m_bMatchOnce = src.m_bMatchOnce;
	m_bEnabled = src.m_bEnabled;
	m_Criteria.CopyArray( src.m_Criteria.Base(), src.m_Criteria.Count() );
	m_Responses.CopyArray( src.m_Responses.Base(), src.m_Responses.Count() );
	return *this;
}

Rule::~Rule()
{
	delete[] m_szContext;
	m_szContext = NULL;
}

void Rule::SetContext( const char *context )
{
	delete[] m_szContext;
	m_szContext = ResponseCopyString( context );
}

const Criteria *Rule::RecursiveGetPointerForRuleCriterionByName( CResponseSystem *pSystem, const Criteria *pCrit, const CUtlSymbol &pCritNameSym )
{
	if ( !pCrit )
		return NULL;
	if ( pCrit->nameSym == pCritNameSym )
		return pCrit;
	for ( int i = 0; i < pCrit->subcriteria.Count(); ++i )
	{
		int sub = pCrit->subcriteria[i];
		if ( sub >= 0 && sub < (int)pSystem->m_Criteria.Count() )
		{
			const Criteria *pFound = RecursiveGetPointerForRuleCriterionByName( pSystem, &pSystem->m_Criteria[sub], pCritNameSym );
			if ( pFound )
				return pFound;
		}
	}
	return NULL;
}

const char *Rule::RecursiveGetValueForRuleCriterionByName( CResponseSystem *pSystem, const Criteria *pCrit, const CUtlSymbol &pCritNameSym )
{
	const Criteria *pFound = RecursiveGetPointerForRuleCriterionByName( pSystem, pCrit, pCritNameSym );
	return pFound ? pFound->value : NULL;
}

const Criteria *Rule::GetPointerForRuleCriterionByName( CResponseSystem *pSystem, const CUtlSymbol &pCritNameSym )
{
	for ( int i = 0; i < m_Criteria.Count(); ++i )
	{
		int idx = m_Criteria[i];
		if ( idx >= 0 && idx < (int)pSystem->m_Criteria.Count() )
		{
			const Criteria *pFound = RecursiveGetPointerForRuleCriterionByName( pSystem, &pSystem->m_Criteria[idx], pCritNameSym );
			if ( pFound )
				return pFound;
		}
	}
	return NULL;
}

const char *Rule::GetValueForRuleCriterionByName( CResponseSystem *pSystem, const CUtlSymbol &pCritNameSym )
{
	const Criteria *pFound = GetPointerForRuleCriterionByName( pSystem, pCritNameSym );
	return pFound ? pFound->value : NULL;
}

//-----------------------------------------------------------------------------
// ResponseRulePartition
//-----------------------------------------------------------------------------
ResponseRulePartition::ResponseRulePartition()
{
}

ResponseRulePartition::~ResponseRulePartition()
{
	RemoveAll();
}

void ResponseRulePartition::RemoveAll()
{
	for ( int i = 0; i < N_RESPONSE_PARTITIONS; ++i )
	{
		tRuleDict &dict = m_RuleParts[i];
		for ( int j = dict.FirstInorder(); j != dict.InvalidIndex(); j = dict.NextInorder( j ) )
		{
			delete dict[j];
		}
		dict.RemoveAll();
	}
}

int ResponseRulePartition::Count()
{
	int total = 0;
	for ( int i = 0; i < N_RESPONSE_PARTITIONS; ++i )
		total += m_RuleParts[i].Count();
	return total;
}

unsigned int ResponseRulePartition::GetBucketForSpeakerAndConcept( const char *pszSpeaker, const char *pszConcept, const char *pszSubject )
{
	if ( !pszConcept || !pszConcept[0] )
		return 0;
	unsigned int h = RR_HASH( pszConcept );
	if ( pszSpeaker && pszSpeaker[0] )
		h ^= RR_HASH( pszSpeaker );
	if ( pszSubject && pszSubject[0] )
		h ^= RR_HASH( pszSubject );
	// Bucket 0 is reserved for wildcard rules (no concept specified)
	return 1u + ( h % ( N_RESPONSE_PARTITIONS - 1 ) );
}

ResponseRulePartition::tRuleDict &ResponseRulePartition::GetDictForRule( CResponseSystem *pSystem, Rule *pRule )
{
	// Keep all rules in bucket 0 for simple, exact matching with zero missed-bucket risk.
	return m_RuleParts[0];
}

void ResponseRulePartition::GetDictsForCriteria( CUtlVectorFixed<ResponseRulePartition::tRuleDict *, 2> *pResult, const CriteriaSet &criteria )
{
	pResult->RemoveAll();
	pResult->AddToTail( &m_RuleParts[0] );
}

ResponseRulePartition::tIndex ResponseRulePartition::IndexFromDictElem( tRuleDict *pDict, int elem )
{
	for ( int i = 0; i < N_RESPONSE_PARTITIONS; ++i )
	{
		if ( &m_RuleParts[i] == pDict )
			return ( (tIndex)i << 16 ) | ( (tIndex)elem & kIDX_ELEM_MASK );
	}
	return InvalidIdx();
}

char const *ResponseRulePartition::GetElementName( const tIndex &i ) const
{
	if ( !IsValid( i ) )
		return "";
	return m_RuleParts[BucketFromIdx( i )].GetElementName( PartFromIdx( i ) );
}

//-----------------------------------------------------------------------------
// CResponseSystem
//-----------------------------------------------------------------------------
CResponseSystem::CResponseSystem()
	: m_bUnget( false ), m_bCustomManagable( false )
{
}

CResponseSystem::~CResponseSystem()
{
	Clear();
}

void CResponseSystem::Clear()
{
	m_Responses.RemoveAll();
	m_Criteria.RemoveAll();
	m_RulePartitions.RemoveAll();
	m_Enumerations.RemoveAll();
	m_IncludedFiles.FreeAll();
	while ( m_ScriptStack.Count() > 0 )
		PopScript();
	m_bUnget = false;
}

void CResponseSystem::ResetResponseGroups()
{
	for ( int i = 0; i < (int)m_Responses.Count(); ++i )
	{
		m_Responses[i].Reset();
	}
}

void CResponseSystem::PushScript( const char *scriptfile, unsigned char *buffer )
{
	ScriptEntry entry;
	entry.buffer = buffer;
	entry.name = IEngineEmulator::Get()->GetFilesystem()->FindOrAddFileName( scriptfile );
	entry.currenttoken = (const char *)buffer;
	entry.tokencount = 0;
	m_ScriptStack.AddToHead( entry );
}

void CResponseSystem::PopScript()
{
	if ( m_ScriptStack.Count() <= 0 )
		return;
	IEngineEmulator::Get()->FreeFile( m_ScriptStack[0].buffer );
	m_ScriptStack.Remove( 0 );
}

void CResponseSystem::LoadRuleSet( const char *setname )
{
	if ( !setname || !setname[0] )
		return;

	int len = 0;
	byte *buf = IEngineEmulator::Get()->LoadFileForMe( setname, &len );
	if ( !buf )
		return;

	m_IncludedFiles.Allocate( setname );
	PushScript( setname, buf );

	while ( ParseToken() )
	{
		if ( !Q_stricmp( token, "#include" ) )
		{
			ParseInclude();
		}
		else if ( !Q_stricmp( token, "enumeration" ) )
		{
			ParseEnumeration();
		}
		else if ( !Q_stricmp( token, "criterion" ) || !Q_stricmp( token, "criteria" ) )
		{
			ParseCriterion();
		}
		else if ( !Q_stricmp( token, "response" ) )
		{
			ParseResponse();
		}
		else if ( !Q_stricmp( token, "rule" ) )
		{
			ParseRule();
		}
	}

	PopScript();
}

void CResponseSystem::LoadFromBuffer( const char *scriptfile, const char *buffer )
{
	if ( !buffer )
		return;
	int len = Q_strlen( buffer ) + 1;
	byte *copy = (byte *)IEngineEmulator::Get()->GetFilesystem()->AllocOptimalReadBuffer( FILESYSTEM_INVALID_HANDLE, len, 0 );
	if ( !copy )
		return;
	Q_memcpy( copy, buffer, len );
	PushScript( scriptfile ? scriptfile : "buffer", copy );
	while ( ParseToken() )
	{
		if ( !Q_stricmp( token, "#include" ) )
			ParseInclude();
		else if ( !Q_stricmp( token, "enumeration" ) )
			ParseEnumeration();
		else if ( !Q_stricmp( token, "criterion" ) || !Q_stricmp( token, "criteria" ) )
			ParseCriterion();
		else if ( !Q_stricmp( token, "response" ) )
			ParseResponse();
		else if ( !Q_stricmp( token, "rule" ) )
			ParseRule();
	}
	PopScript();
}

void CResponseSystem::ParseInclude()
{
	if ( !ParseToken() )
		return;

	char incName[MAX_PATH];
	Q_snprintf( incName, sizeof( incName ), "scripts/%s", token );
	if ( m_IncludedFiles.Find( incName ) )
		return;

	LoadRuleSet( incName );
}

void CResponseSystem::ParseEnumeration()
{
	if ( !ParseToken() )
		return;

	char enumName[128];
	Q_strncpy( enumName, token, sizeof( enumName ) );

	if ( !ParseToken() || Q_stricmp( token, "{" ) )
		return;

	while ( ParseToken() )
	{
		if ( !Q_stricmp( token, "}" ) )
			break;

		char key[128];
		Q_strncpy( key, token, sizeof( key ) );
		if ( !ParseToken() )
			break;

		char fullName[256];
		Q_snprintf( fullName, sizeof( fullName ), "%s::%s", enumName, key );
		Enumeration e;
		e.value = (float)atof( token );
		int existing = m_Enumerations.Find( fullName );
		if ( existing == m_Enumerations.InvalidIndex() )
			m_Enumerations.Insert( fullName, e );
		else
			m_Enumerations[existing] = e;
	}
}

float CResponseSystem::LookupEnumeration( const char *name, bool &found )
{
	int idx = m_Enumerations.Find( name );
	if ( idx == m_Enumerations.InvalidIndex() )
	{
		found = false;
		return 0.0f;
	}
	found = true;
	return m_Enumerations[idx].value;
}

void CResponseSystem::ResolveToken( Matcher &matcher, char *outToken, size_t bufsize, char const *rawtoken )
{
	if ( !rawtoken )
	{
		if ( bufsize > 0 ) outToken[0] = 0;
		return;
	}
	Q_strncpy( outToken, rawtoken, bufsize );
}

void CResponseSystem::ComputeMatcher( Criteria *c, Matcher &matcher )
{
	matcher = Matcher();
	if ( !c || !c->value || !c->value[0] )
		return;

	matcher.SetRaw( c->value );
	const char *p = c->value;

	if ( p[0] == '!' )
	{
		matcher.notequal = true;
		++p;
	}

	if ( p[0] == '>' || p[0] == '<' )
	{
		bool isGt = ( p[0] == '>' );
		++p;
		bool hasEq = ( p[0] == '=' );
		if ( hasEq ) ++p;

		bool found = false;
		float val = ParseFloatOrEnum( this, p, found );
		if ( found )
		{
			matcher.isnumeric = true;
			if ( isGt )
			{
				matcher.usemin = true;
				matcher.minequals = hasEq;
				matcher.minval = val;
			}
			else
			{
				matcher.usemax = true;
				matcher.maxequals = hasEq;
				matcher.maxval = val;
			}
			matcher.valid = true;
			return;
		}
	}

	// Range "[a,b]" or "(a,b)"
	if ( ( p[0] == '[' || p[0] == '(' ) && strchr( p, ',' ) )
	{
		bool incMin = ( p[0] == '[' );
		const char *comma = strchr( p + 1, ',' );
		char aBuf[64], bBuf[64];
		int aLen = (int)( comma - ( p + 1 ) );
		if ( aLen > 0 && aLen < (int)sizeof( aBuf ) )
		{
			Q_memcpy( aBuf, p + 1, aLen );
			aBuf[aLen] = 0;
			Q_strncpy( bBuf, comma + 1, sizeof( bBuf ) );
			int bLen = Q_strlen( bBuf );
			bool incMax = true;
			if ( bLen > 0 && ( bBuf[bLen - 1] == ']' || bBuf[bLen - 1] == ')' ) )
			{
				incMax = ( bBuf[bLen - 1] == ']' );
				bBuf[bLen - 1] = 0;
			}
			bool fA = false, fB = false;
			float vA = ParseFloatOrEnum( this, aBuf, fA );
			float vB = ParseFloatOrEnum( this, bBuf, fB );
			if ( fA && fB )
			{
				matcher.isnumeric = true;
				matcher.usemin = true;
				matcher.minequals = incMin;
				matcher.minval = vA;
				matcher.usemax = true;
				matcher.maxequals = incMax;
				matcher.maxval = vB;
				matcher.valid = true;
				return;
			}
		}
	}

	// Plain numeric or string
	bool found = false;
	float val = ParseFloatOrEnum( this, p, found );
	if ( found )
	{
		matcher.isnumeric = true;
		matcher.usemin = true;
		matcher.minequals = true;
		matcher.minval = val;
		matcher.usemax = true;
		matcher.maxequals = true;
		matcher.maxval = val;
	}
	matcher.SetToken( p );
	matcher.valid = true;
}

bool CResponseSystem::CompareUsingMatcher( const char *setValue, Matcher &m, bool verbose )
{
	if ( !m.valid )
		return false;

	bool result = false;
	if ( m.isnumeric )
	{
		float val = ( setValue && setValue[0] ) ? (float)atof( setValue ) : 0.0f;
		result = true;
		if ( m.usemin )
			result = result && ( m.minequals ? ( val >= m.minval ) : ( val > m.minval ) );
		if ( m.usemax )
			result = result && ( m.maxequals ? ( val <= m.maxval ) : ( val < m.maxval ) );
	}
	else
	{
		const char *tok = m.GetToken();
		result = ( setValue && !Q_stricmp( setValue, tok ) );
	}

	return m.notequal ? !result : result;
}

bool CResponseSystem::Compare( const char *setValue, Criteria *c, bool verbose )
{
	if ( !c )
		return false;
	return CompareUsingMatcher( setValue, c->matcher, verbose );
}

int CResponseSystem::ParseOneCriterion( const char *criterionName )
{
	Criteria newCrit;
	if ( !ParseToken() )
		return m_Criteria.InvalidIndex();

	newCrit.nameSym = CriteriaSet::ComputeCriteriaSymbol( token );

	if ( !ParseToken() )
		return m_Criteria.InvalidIndex();

	newCrit.value = ResponseCopyString( token );
	ComputeMatcher( &newCrit, newCrit.matcher );

	while ( TokenWaiting() && ParseToken() )
	{
		if ( !Q_stricmp( token, "weight" ) )
		{
			if ( ParseToken() )
				newCrit.weight.SetFloat( (float)atof( token ) );
		}
		else if ( !Q_stricmp( token, "required" ) )
		{
			newCrit.required = true;
		}
		else
		{
			Unget();
			break;
		}
	}

	int existing = m_Criteria.Find( criterionName );
	if ( existing != m_Criteria.InvalidIndex() )
	{
		m_Criteria[existing] = newCrit;
		return existing;
	}
	return m_Criteria.Insert( criterionName, newCrit );
}

void CResponseSystem::ParseCriterion()
{
	if ( !ParseToken() )
		return;
	char name[128];
	Q_strncpy( name, token, sizeof( name ) );
	ParseOneCriterion( name );
}

void CResponseSystem::ParseOneResponse( const char *responseGroupName, ResponseGroup &group, ResponseParams *defaultParams )
{
	if ( !ParseToken() )
		return;

	ResponseType_t rtype = RESPONSE_NONE;
	if ( !IsValidResponseTypeToken( token, rtype ) )
		return;

	ParserResponse newResponse;
	newResponse.type = (byte)rtype;
	if ( defaultParams )
		newResponse.params = *defaultParams;

	if ( !ParseToken() )
		return;
	newResponse.value = ResponseCopyString( token );

	while ( TokenWaiting() && ParseToken() )
	{
		if ( !Q_stricmp( token, "weight" ) && ParseToken() )
			newResponse.weight.SetFloat( (float)atof( token ) );
		else if ( !Q_stricmp( token, "predelay" ) && ParseToken() )
		{
			ParseInterval( token, newResponse.params.predelay );
			newResponse.params.flags |= ResponseParams::RG_DELAYBEFORESPEAK;
		}
		else if ( !Q_stricmp( token, "nodelay" ) )
		{
			newResponse.params.delay.start = 0;
			newResponse.params.delay.range = 0;
			newResponse.params.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "defaultdelay" ) )
		{
			newResponse.params.delay.start = AIS_DEF_MIN_DELAY;
			newResponse.params.delay.range = AIS_DEF_MAX_DELAY - AIS_DEF_MIN_DELAY;
			newResponse.params.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "delay" ) && ParseToken() )
		{
			ParseInterval( token, newResponse.params.delay );
			newResponse.params.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "speakonce" ) )
			newResponse.params.flags |= ResponseParams::RG_SPEAKONCE;
		else if ( !Q_stricmp( token, "noscene" ) )
			newResponse.params.flags |= ResponseParams::RG_DONT_USE_SCENE;
		else if ( !Q_stricmp( token, "stop_on_nonidle" ) )
			newResponse.params.flags |= ResponseParams::RG_STOP_ON_NONIDLE;
		else if ( !Q_stricmp( token, "odds" ) && ParseToken() )
		{
			newResponse.params.odds = (short)atoi( token );
			newResponse.params.flags |= ResponseParams::RG_ODDS;
		}
		else if ( !Q_stricmp( token, "respeakdelay" ) && ParseToken() )
		{
			ParseInterval( token, newResponse.params.respeakdelay );
			newResponse.params.flags |= ResponseParams::RG_RESPEAKDELAY;
		}
		else if ( !Q_stricmp( token, "weapondelay" ) && ParseToken() )
		{
			ParseInterval( token, newResponse.params.weapondelay );
			newResponse.params.flags |= ResponseParams::RG_WEAPONDELAY;
		}
		else if ( !Q_stricmp( token, "soundlevel" ) && ParseToken() )
		{
			newResponse.params.soundlevel = (byte)atoi( token );
			newResponse.params.flags |= ResponseParams::RG_SOUNDLEVEL;
		}
		else if ( !Q_stricmp( token, "displayfirst" ) )
		{
			newResponse.first = 1;
			group.m_bHasFirst = true;
		}
		else if ( !Q_stricmp( token, "displaylast" ) )
		{
			newResponse.last = 1;
			group.m_bHasLast = true;
		}
		else if ( !Q_stricmp( token, "then" ) )
		{
			// Skip optional followup args on the same line
			if ( ParseToken() ) newResponse.m_followup.followup_target = ResponseCopyString( token );
			if ( ParseToken() ) newResponse.m_followup.followup_concept = ResponseCopyString( token );
			if ( ParseToken() ) newResponse.m_followup.followup_contexts = ResponseCopyString( token );
			if ( ParseToken() ) newResponse.m_followup.followup_delay = (float)atof( token );
		}
		else
		{
			Unget();
			break;
		}
	}

	group.group.AddToTail( newResponse );
}

void CResponseSystem::ParseResponse()
{
	if ( !ParseToken() )
		return;

	char responseGroupName[256];
	Q_strncpy( responseGroupName, token, sizeof( responseGroupName ) );

	ResponseGroup newGroup;
	ResponseParams groupParams;

	while ( ParseToken() )
	{
		if ( !Q_stricmp( token, "{" ) )
		{
			while ( ParseToken() )
			{
				if ( !Q_stricmp( token, "}" ) )
					break;
				if ( !Q_stricmp( token, "permitrepeats" ) )
					newGroup.m_bDepleteBeforeRepeat = false;
				else if ( !Q_stricmp( token, "sequential" ) )
					newGroup.SetSequential( true );
				else if ( !Q_stricmp( token, "norepeat" ) )
					newGroup.SetNoRepeat( true );
				else
				{
					Unget();
					ParseOneResponse( responseGroupName, newGroup, &groupParams );
				}
			}
			break;
		}
		else if ( !Q_stricmp( token, "predelay" ) && ParseToken() )
		{
			ParseInterval( token, groupParams.predelay );
			groupParams.flags |= ResponseParams::RG_DELAYBEFORESPEAK;
		}
		else if ( !Q_stricmp( token, "nodelay" ) )
		{
			groupParams.delay.start = 0;
			groupParams.delay.range = 0;
			groupParams.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "defaultdelay" ) )
		{
			groupParams.delay.start = AIS_DEF_MIN_DELAY;
			groupParams.delay.range = AIS_DEF_MAX_DELAY - AIS_DEF_MIN_DELAY;
			groupParams.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "delay" ) && ParseToken() )
		{
			ParseInterval( token, groupParams.delay );
			groupParams.flags |= ResponseParams::RG_DELAYAFTERSPEAK;
		}
		else if ( !Q_stricmp( token, "speakonce" ) )
			groupParams.flags |= ResponseParams::RG_SPEAKONCE;
		else if ( !Q_stricmp( token, "noscene" ) )
			groupParams.flags |= ResponseParams::RG_DONT_USE_SCENE;
		else if ( !Q_stricmp( token, "stop_on_nonidle" ) )
			groupParams.flags |= ResponseParams::RG_STOP_ON_NONIDLE;
		else if ( !Q_stricmp( token, "odds" ) && ParseToken() )
		{
			groupParams.odds = (short)atoi( token );
			groupParams.flags |= ResponseParams::RG_ODDS;
		}
		else if ( !Q_stricmp( token, "respeakdelay" ) && ParseToken() )
		{
			ParseInterval( token, groupParams.respeakdelay );
			groupParams.flags |= ResponseParams::RG_RESPEAKDELAY;
		}
		else if ( !Q_stricmp( token, "weapondelay" ) && ParseToken() )
		{
			ParseInterval( token, groupParams.weapondelay );
			groupParams.flags |= ResponseParams::RG_WEAPONDELAY;
		}
		else if ( !Q_stricmp( token, "soundlevel" ) && ParseToken() )
		{
			groupParams.soundlevel = (byte)atoi( token );
			groupParams.flags |= ResponseParams::RG_SOUNDLEVEL;
		}
		else
		{
			Unget();
			ParseOneResponse( responseGroupName, newGroup, &groupParams );
			break;
		}
	}

	int existing = m_Responses.Find( responseGroupName );
	if ( existing == m_Responses.InvalidIndex() )
		m_Responses.Insert( responseGroupName, newGroup );
	else
		m_Responses[existing] = newGroup;
}

void CResponseSystem::ParseRule()
{
	if ( !ParseToken() )
		return;

	char ruleName[256];
	Q_strncpy( ruleName, token, sizeof( ruleName ) );

	if ( !ParseToken() || Q_stricmp( token, "{" ) )
		return;

	Rule *pRule = new Rule();

	while ( ParseToken() )
	{
		if ( !Q_stricmp( token, "}" ) )
			break;

		if ( !Q_stricmp( token, "matchonce" ) )
		{
			pRule->m_bMatchOnce = true;
		}
		else if ( !Q_stricmp( token, "applycontexttoworld" ) )
		{
			pRule->m_bApplyContextToWorld = true;
		}
		else if ( !Q_stricmp( token, "applycontext" ) && ParseToken() )
		{
			pRule->SetContext( token );
		}
		else if ( !Q_stricmp( token, "response" ) && ParseToken() )
		{
			int idx = m_Responses.Find( token );
			if ( idx != m_Responses.InvalidIndex() )
				pRule->m_Responses.AddToTail( (unsigned short)idx );
		}
		else if ( !Q_stricmp( token, "criteria" ) || !Q_stricmp( token, "criterion" ) )
		{
			while ( TokenWaiting() && ParseToken() )
			{
				int idx = m_Criteria.Find( token );
				if ( idx != m_Criteria.InvalidIndex() )
					pRule->m_Criteria.AddToTail( (unsigned short)idx );
			}
		}
	}

	ResponseRulePartition::tRuleDict &dict = m_RulePartitions.GetDictForRule( this, pRule );
	dict.Insert( ruleName, pRule );
}

float CResponseSystem::RecursiveLookForCriteria( const CriteriaSet &criteriaSet, Criteria *pParent )
{
	if ( !pParent )
		return 0.0f;

	if ( !pParent->IsSubCriteriaType() )
	{
		int idx = criteriaSet.FindCriterionIndex( pParent->nameSym );
		if ( idx == -1 )
			return 0.0f;
		return Compare( criteriaSet.GetValue( idx ), pParent, false ) ? pParent->weight.GetFloat() : 0.0f;
	}

	float total = 0.0f;
	for ( int i = 0; i < pParent->subcriteria.Count(); ++i )
	{
		int sub = pParent->subcriteria[i];
		if ( sub >= 0 && sub < (int)m_Criteria.Count() )
			total += RecursiveLookForCriteria( criteriaSet, &m_Criteria[sub] );
	}
	return total;
}

float CResponseSystem::LookForCriteria( const CriteriaSet &criteriaSet, int iCriteria )
{
	if ( iCriteria < 0 || iCriteria >= (int)m_Criteria.Count() )
		return 0.0f;
	return RecursiveLookForCriteria( criteriaSet, &m_Criteria[iCriteria] );
}

float CResponseSystem::RecursiveScoreSubcriteriaAgainstRule( const CriteriaSet &set, Criteria *parent, bool &exclude, bool verbose )
{
	if ( !parent )
		return 0.0f;

	if ( !parent->IsSubCriteriaType() )
	{
		int idx = set.FindCriterionIndex( parent->nameSym );
		if ( idx == -1 )
		{
			if ( parent->required )
				exclude = true;
			return 0.0f;
		}
		if ( !Compare( set.GetValue( idx ), parent, verbose ) )
		{
			if ( parent->required )
				exclude = true;
			return 0.0f;
		}
		return parent->weight.GetFloat() * set.GetWeight( idx );
	}

	float total = 0.0f;
	for ( int i = 0; i < parent->subcriteria.Count(); ++i )
	{
		int sub = parent->subcriteria[i];
		if ( sub >= 0 && sub < (int)m_Criteria.Count() )
		{
			total += RecursiveScoreSubcriteriaAgainstRule( set, &m_Criteria[sub], exclude, verbose );
			if ( exclude )
				return 0.0f;
		}
	}
	return total;
}

float CResponseSystem::ScoreCriteriaAgainstRuleCriteria( const CriteriaSet &set, int icriterion, bool &exclude, bool verbose )
{
	if ( icriterion < 0 || icriterion >= (int)m_Criteria.Count() )
		return 0.0f;
	return RecursiveScoreSubcriteriaAgainstRule( set, &m_Criteria[icriterion], exclude, verbose );
}

float CResponseSystem::ScoreCriteriaAgainstRule( const CriteriaSet &set, ResponseRulePartition::tRuleDict &dict, int irule, bool verbose )
{
	Rule *rule = dict[irule];
	if ( !rule || !rule->IsEnabled() )
		return 0.0f;

	float score = 0.0f;
	bool exclude = false;
	for ( int i = 0; i < rule->m_Criteria.Count(); ++i )
	{
		score += ScoreCriteriaAgainstRuleCriteria( set, rule->m_Criteria[i], exclude, verbose );
		if ( exclude )
			return 0.0f;
	}
	return score;
}

ResponseRulePartition::tIndex CResponseSystem::FindBestMatchingRule( const CriteriaSet &set, bool verbose, float &scoreOfBestMatchingRule )
{
	scoreOfBestMatchingRule = 0.0f;
	ResponseRulePartition::tIndex bestIdx = ResponseRulePartition::InvalidIdx();

	CUtlVectorFixed<ResponseRulePartition::tRuleDict *, 2> dicts;
	m_RulePartitions.GetDictsForCriteria( &dicts, set );

	for ( int d = 0; d < dicts.Count(); ++d )
	{
		ResponseRulePartition::tRuleDict &dict = *dicts[d];
		for ( int i = dict.FirstInorder(); i != dict.InvalidIndex(); i = dict.NextInorder( i ) )
		{
			float score = ScoreCriteriaAgainstRule( set, dict, i, verbose );
			if ( score > scoreOfBestMatchingRule )
			{
				scoreOfBestMatchingRule = score;
				bestIdx = m_RulePartitions.IndexFromDictElem( &dict, i );
			}
		}
	}
	return bestIdx;
}

int CResponseSystem::SelectWeightedResponseFromResponseGroup( ResponseGroup *g, IResponseFilter *pFilter )
{
	if ( !g || !g->IsEnabled() || g->group.Count() <= 0 )
		return -1;

	if ( g->IsSequential() )
	{
		int count = g->group.Count();
		for ( int step = 0; step < count; ++step )
		{
			int idx = ( g->GetCurrentIndex() + step ) % count;
			ParserResponse &r = g->group[idx];
			if ( pFilter && !pFilter->IsValidResponse( r.GetType(), r.value ) )
				continue;
			g->SetCurrentIndex( (byte)( ( idx + 1 ) % count ) );
			if ( g->IsNoRepeat() && idx == count - 1 )
				g->SetEnabled( false );
			return idx;
		}
		return -1;
	}

	if ( !g->HasUndepletedChoices() )
		g->ResetDepletionCount();

	int specialIdx = -1;
	if ( g->m_bHasFirst && g->HasUndepletedFirst( specialIdx ) )
		return specialIdx;

	float totalWeight = 0.0f;
	for ( int i = 0; i < g->group.Count(); ++i )
	{
		ParserResponse &r = g->group[i];
		if ( g->ShouldCheckRepeats() && r.depletioncount == g->GetDepletionCount() )
			continue;
		if ( pFilter && !pFilter->IsValidResponse( r.GetType(), r.value ) )
			continue;
		totalWeight += r.weight.GetFloat();
	}

	if ( totalWeight <= 0.0f )
		return -1;

	float pick = IEngineEmulator::Get()->GetRandomStream()->RandomFloat( 0.0f, totalWeight );
	float accum = 0.0f;
	for ( int i = 0; i < g->group.Count(); ++i )
	{
		ParserResponse &r = g->group[i];
		if ( g->ShouldCheckRepeats() && r.depletioncount == g->GetDepletionCount() )
			continue;
		if ( pFilter && !pFilter->IsValidResponse( r.GetType(), r.value ) )
			continue;
		accum += r.weight.GetFloat();
		if ( pick <= accum )
			return i;
	}

	return -1;
}

bool CResponseSystem::ResolveResponse( ResponseSearchResult &result, int depth, const char *name, bool verbose, IResponseFilter *pFilter )
{
	if ( depth > 4 || !name )
		return false;

	int groupIdx = m_Responses.Find( name );
	if ( groupIdx == m_Responses.InvalidIndex() )
		return false;

	ResponseGroup *g = &m_Responses[groupIdx];
	int sel = SelectWeightedResponseFromResponseGroup( g, pFilter );
	if ( sel < 0 )
		return false;

	ParserResponse *action = &g->group[sel];
	g->MarkResponseUsed( sel );

	if ( action->GetType() == RESPONSE_RESPONSE )
	{
		return ResolveResponse( result, depth + 1, action->value, verbose, pFilter );
	}

	result.group = g;
	result.action = action;
	return true;
}

bool CResponseSystem::GetBestResponse( ResponseSearchResult &result, Rule *rule, bool verbose, IResponseFilter *pFilter )
{
	if ( !rule || rule->m_Responses.Count() <= 0 )
		return false;

	int pick = IEngineEmulator::Get()->GetRandomStream()->RandomInt( 0, rule->m_Responses.Count() - 1 );
	int groupIdx = rule->m_Responses[pick];
	if ( groupIdx < 0 || groupIdx >= (int)m_Responses.Count() )
		return false;

	return ResolveResponse( result, 0, m_Responses.GetElementName( groupIdx ), verbose, pFilter );
}

bool CResponseSystem::FindBestResponse( const CriteriaSet &set, CRR_Response &response, IResponseFilter *pFilter )
{
	VPROF_BUDGET( "CResponseSystem::FindBestResponse", VPROF_BUDGETGROUP_OTHER_UNACCOUNTED );
	response.Invalidate();

	bool verbose = ( rr_debugresponses.GetInt() > 0 );
	float bestScore = 0.0f;
	ResponseRulePartition::tIndex bestIdx = FindBestMatchingRule( set, verbose, bestScore );
	if ( !m_RulePartitions.IsValid( bestIdx ) )
		return false;

	Rule *pRule = &m_RulePartitions[bestIdx];
	ResponseSearchResult result;
	if ( !GetBestResponse( result, pRule, verbose, pFilter ) || !result.action )
		return false;

	if ( ( result.action->params.flags & ResponseParams::RG_ODDS ) &&
		 IEngineEmulator::Get()->GetRandomStream()->RandomInt( 1, 100 ) > result.action->params.odds )
	{
		return false;
	}

	response.Init(
		result.action->GetType(),
		result.action->value,
		result.action->params,
		m_RulePartitions.GetElementName( bestIdx ),
		pRule->GetContext(),
		pRule->IsApplyContextToWorld() );
	response.SetMatchScore( bestScore );

	if ( pRule->IsMatchOnce() )
		pRule->Disable();

	return true;
}

void CResponseSystem::GetAllResponses( CUtlVector<CRR_Response> *pResponses )
{
	if ( !pResponses )
		return;
	for ( int i = 0; i < (int)m_Responses.Count(); ++i )
	{
		ResponseGroup &g = m_Responses[i];
		for ( int j = 0; j < g.group.Count(); ++j )
		{
			ParserResponse &pr = g.group[j];
			CRR_Response resp;
			resp.Init( pr.GetType(), pr.value, pr.params, m_Responses.GetElementName( i ), NULL, false );
			pResponses->AddToTail( resp );
		}
	}
}

void CResponseSystem::DumpRules()
{
	int count = 0;
	for ( ResponseRulePartition::tIndex i = m_RulePartitions.First(); m_RulePartitions.IsValid( i ); i = m_RulePartitions.Next( i ) )
	{
		Msg( "Rule %s\n", m_RulePartitions.GetElementName( i ) );
		++count;
	}
	Msg( "Total rules: %d\n", count );
}

void CResponseSystem::CopyRuleFrom( Rule *pSrcRule, ResponseRulePartition::tIndex iRule, CResponseSystem *pCustomSystem )
{
	if ( !pSrcRule || !pCustomSystem )
		return;
	Rule *pDst = new Rule();
	pDst->SetContext( pSrcRule->GetContext() );
	pDst->m_bApplyContextToWorld = pSrcRule->IsApplyContextToWorld();
	pDst->m_bMatchOnce = pSrcRule->IsMatchOnce();
	pDst->m_bEnabled = pSrcRule->IsEnabled();
	pDst->m_nForceWeight = pSrcRule->m_nForceWeight;

	CopyCriteriaFrom( pSrcRule, pDst, pCustomSystem );
	CopyResponsesFrom( pSrcRule, pDst, pCustomSystem );

	ResponseRulePartition::tRuleDict &dict = pCustomSystem->m_RulePartitions.GetDictForRule( pCustomSystem, pDst );
	dict.Insert( m_RulePartitions.GetElementName( iRule ), pDst );
}

void CResponseSystem::CopyCriteriaFrom( Rule *pSrcRule, Rule *pDstRule, CResponseSystem *pCustomSystem )
{
	for ( int i = 0; i < pSrcRule->m_Criteria.Count(); ++i )
	{
		int srcIdx = pSrcRule->m_Criteria[i];
		const char *name = m_Criteria.GetElementName( srcIdx );
		int dstIdx = pCustomSystem->m_Criteria.Find( name );
		if ( dstIdx == pCustomSystem->m_Criteria.InvalidIndex() )
			dstIdx = pCustomSystem->m_Criteria.Insert( name, m_Criteria[srcIdx] );
		pDstRule->m_Criteria.AddToTail( (unsigned short)dstIdx );
	}
}

void CResponseSystem::CopyResponsesFrom( Rule *pSrcRule, Rule *pDstRule, CResponseSystem *pCustomSystem )
{
	for ( int i = 0; i < pSrcRule->m_Responses.Count(); ++i )
	{
		int srcIdx = pSrcRule->m_Responses[i];
		const char *name = m_Responses.GetElementName( srcIdx );
		int dstIdx = pCustomSystem->m_Responses.Find( name );
		if ( dstIdx == pCustomSystem->m_Responses.InvalidIndex() )
			dstIdx = pCustomSystem->m_Responses.Insert( name, m_Responses[srcIdx] );
		pDstRule->m_Responses.AddToTail( (unsigned short)dstIdx );
	}
}

void CResponseSystem::CopyEnumerationsFrom( CResponseSystem *pCustomSystem )
{
	if ( !pCustomSystem )
		return;
	for ( int i = 0; i < (int)m_Enumerations.Count(); ++i )
	{
		const char *name = m_Enumerations.GetElementName( i );
		if ( pCustomSystem->m_Enumerations.Find( name ) == pCustomSystem->m_Enumerations.InvalidIndex() )
			pCustomSystem->m_Enumerations.Insert( name, m_Enumerations[i] );
	}
}

} // namespace ResponseRules
