//========= Copyright Valve Corporation, All rights reserved. ============//
//                       TOGL CODE LICENSE
//
//  Copyright 2011-2014 Valve Corporation
//  All Rights Reserved.
//
//  Permission is hereby granted, free of charge, to any person obtaining a copy
//  of this software and associated documentation files (the "Software"), to deal
//  in the Software without restriction, including without limitation the rights
//  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//  copies of the Software, and to permit persons to whom the Software is
//  furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//  THE SOFTWARE.
//
// cglmprogram.cpp
//
//===============================================================================

#include "appframework/MetalRenderer.h"
#include "metal/TomtPerf.h"
#include "metal/TomtPipelineManager.h"
#include "Metal/MTLRenderPipeline.hpp"
#include "togl/rendermechanism.h"
#include "tomt/linuxwin/cglmprogram.h"
#include "convar.h"

#include "filesystem.h"
#include "tier1/fmtstr.h"
#include "tier1/KeyValues.h"
#include "tier0/fasttimer.h"
#include <unordered_map>
#include <vector>

#if GLMDEBUG && defined( _MSC_VER )
#include <direct.h>
#endif

// memdbgon -must- be the last include file in a .cpp file.
#include "tier0/memdbgon.h"

#if GLMDEBUG
#define GLM_FREE_SHADER_TEXT 0
#else
#define GLM_FREE_SHADER_TEXT 1
#endif

//===============================================================================

ConVar	gl_shaderpair_cacherows_lg2( "gl_paircache_rows_lg2", "10");		// 10 is minimum
ConVar	gl_shaderpair_cacheways_lg2( "gl_paircache_ways_lg2", "5");		// 5 is minimum
ConVar	gl_shaderpair_cachelog( "gl_shaderpair_cachelog", "0" );

static CCycleCount	gShaderCompileTime;
static int			gShaderCompileCount = 0;
static CCycleCount	gShaderCompileQueryTime;
static CCycleCount	gShaderLinkTime;
static int			gShaderLinkCount = 0;
static CCycleCount	gShaderLinkQueryTime;
CON_COMMAND( gl_shader_compile_time_dump, "Dump  stats shader compile time." )
{
	ConMsg( "Shader Compile Time: %u ms (Count: %d) / Query: %u ms \n", (uint32)gShaderCompileTime.GetMilliseconds(), gShaderCompileCount, (uint32)gShaderCompileQueryTime.GetMilliseconds() );
	ConMsg( "Shader Link Time   : %u ms (Count: %d) / Query: %u ms \n", (uint32)gShaderLinkTime.GetMilliseconds(), gShaderLinkCount, (uint32)gShaderLinkQueryTime.GetMilliseconds() );
}

//===============================================================================

CGLMProgram::CGLMProgram( GLMContext *ctx, EGLMProgramType type )
{
	m_ctx = ctx;
	m_ctx->CheckCurrent();

	m_type		= type;
	m_nHashTag	= rand() ^ ( rand() << 15 );
	m_text		= NULL;	// no text yet
	

	memset( &m_descs, 0, sizeof( m_descs ) );

	m_samplerMask    = 0;	// dxabstract sets this field later
	m_samplerTypes   = 0;
	m_fragDataMask   = 0;
	m_numDrawBuffers = 0;
	memset( &m_drawBuffers, 0, sizeof( m_drawBuffers ) );

	m_maxSamplers    = GLM_SAMPLER_COUNT;
	m_nNumUsedSamplers = GLM_SAMPLER_COUNT;
	m_maxVertexAttrs = kGLMVertexAttributeIndexMax;

	// create a GLSL shader object.
	GLMShaderDesc *mtDesc= &m_descs[ kGLMMSL ];

	m_shaderName[0] = '\0';

	m_bTranslatedProgram = false;
	m_pCachedShaderEntry = nullptr;

	m_nCentroidMask = 0;
	m_nShadowDepthSamplerMask = 0;

	m_labelName[0]	= '\0';
	m_labelIndex	= -1;
	m_labelCombo	= -1;

	// no text has arrived yet.  That's done in SetProgramText.
}

CGLMProgram::~CGLMProgram( )
{
	m_ctx->CheckCurrent();
	
	MTL::Function *function = m_descs[kGLMMSL].m_object.m_pFunction;
	if ( function )
		function->release();

	if (m_text)
	{
		free( m_text );
		m_text = NULL;
	}
	m_ctx = NULL;
}

enum EShaderSection
{
	kGLMARBVertex,		kGLMARBVertexDisabled,
	kGLMARBFragment,	kGLMARBFragmentDisabled,
	kGLMGLSLVertex,		kGLMGLSLVertexDisabled,
	kGLMGLSLFragment,	kGLMGLSLFragmentDisabled,

};

void	CGLMProgram::SetShaderName( const char *name )
{
	V_strncpy( m_shaderName, name, sizeof( m_shaderName ) );
}

void	CGLMProgram::CompileActiveSources	( void )
{
	// compile everything we have text for
	for( int i=0; i<kGLMNumProgramTypes; i++)
	{
		if (m_descs[i].m_textPresent)
		{
			Compile( (EGLMProgramLang)i );
		}
	}
}

void CGLMProgram::SetProgramText( char *text )
{
	GLMShaderDesc &desc = m_descs[kGLMMSL];
	if ( desc.m_object.m_pFunction )
		desc.m_object.m_pFunction->release();
	desc.m_object.m_pFunction = nullptr;
	m_pCachedShaderEntry = nullptr;

	free( m_text );
	m_text = text ? strdup( text ) : nullptr;
	desc.m_textPresent = m_text && *m_text;
	desc.m_textOffset = 0;
	desc.m_textLength = desc.m_textPresent ? strlen( m_text ) : 0;
	desc.m_compiled = false;
	desc.m_valid = false;
}

namespace
{
struct TomtCachedShaderFunctions
{
	MTL::Function *opaque = nullptr;          // no sRGB fetch, no clip planes, kTomtFCAlphaTest=false
	MTL::Function *alphaTest = nullptr;       // no sRGB fetch, no clip planes, kTomtFCAlphaTest=true
	MTL::Function *opaqueSRGB = nullptr;      // with sRGB fetch, kTomtFCAlphaTest=false (lazy)
	MTL::Function *alphaTestSRGB = nullptr;   // with sRGB fetch, kTomtFCAlphaTest=true (lazy)
	MTL::Function *clipPlanes = nullptr;      // with clip planes enabled (lazy)
	bool hasAlphaTestFC = false;
	bool hasSRGBFetch = false;
	bool hasClipPlanes = false;
	bool compiledSRGBVariant = false;
	bool compiledClipPlanesVariant = false;
};

static std::unordered_map<std::string, TomtCachedShaderFunctions> s_mslFunctionCache;
static ConVar tomt_half_temp( "tomt_half_temp", "0", 0, "Compile DXSO HalfTemp registers as Metal half4 (A/B test; set before shader load, e.g. +tomt_half_temp 1)." );
static MTL::CompileOptions *s_pCompileOptionsCache[8] = {};

static MTL::CompileOptions *TomtGetCompileOptions( bool allowSRGBFetch, bool allowClipPlanes = false )
{
	const bool useHalfTemp = tomt_half_temp.GetBool();
	const int idx = ( allowSRGBFetch ? 1 : 0 ) | ( allowClipPlanes ? 2 : 0 ) | ( useHalfTemp ? 4 : 0 );
	if ( !s_pCompileOptionsCache[idx] )
	{
		MTL::CompileOptions *opts = MTL::CompileOptions::alloc()->init();
		NS::Object *objects[3];
		NS::Object *keys[3];
		NS::UInteger count = 0;
		NS::String *one = NS::String::string( "1", NS::UTF8StringEncoding );
		if ( !allowSRGBFetch )
		{
			keys[count] = NS::String::string( "TOMT_NO_SRGB_FETCH", NS::UTF8StringEncoding );
			objects[count++] = one;
		}
		if ( !allowClipPlanes )
		{
			keys[count] = NS::String::string( "TOMT_NO_CLIP_PLANES", NS::UTF8StringEncoding );
			objects[count++] = one;
		}
		if ( useHalfTemp )
		{
			keys[count] = NS::String::string( "TOMT_USE_HALF_TEMP", NS::UTF8StringEncoding );
			objects[count++] = one;
		}
		if ( count > 0 )
			opts->setPreprocessorMacros( NS::Dictionary::dictionary( objects, keys, count ) );
		s_pCompileOptionsCache[idx] = opts;
	}
	return s_pCompileOptionsCache[idx];
}

static MTL::Function *TomtSpecializeAlphaTest( MTL::Library *library, bool alphaTestEnabled, const char *shaderName )
{
	MTL::FunctionConstantValues *fcValues = MTL::FunctionConstantValues::alloc()->init();
	fcValues->setConstantValue( &alphaTestEnabled, MTL::DataTypeBool, NS::UInteger( 0 ) );
	NS::Error *fnError = nullptr;
	MTL::Function *fn = library->newFunction( NS::String::string( "main0", NS::UTF8StringEncoding ), fcValues, &fnError );
	fcValues->release();
	if ( !fn )
	{
		Warning( "TOMT: %s function constant specialization failed: %s\n", shaderName ? shaderName : "unnamed",
			fnError ? fnError->localizedDescription()->utf8String() : "unknown error" );
	}
	return fn;
}

static void TomtCompilePairFromSource( const char *mslSource, const char *shaderName, bool allowSRGBFetch, bool allowClipPlanes, bool hasAlphaTestFC, MTL::Function *&outOpaque, MTL::Function *&outAlphaTest )
{
	NS::Error *metalError = nullptr;
	MTL::Library *library = nullptr;
	{
		++g_tomtPerf.shaderCompileCount;
		TomtPerfScopeTimer shTimer( g_tomtPerf.shaderCompileUs );
		library = g_pMetalRenderer->CreateShader( mslSource, TomtGetCompileOptions( allowSRGBFetch, allowClipPlanes ), &metalError );
	}
	if ( !library )
	{
		Warning( "TOMT: %s compilation failed: %s\n", shaderName ? shaderName : "unnamed",
			metalError ? metalError->localizedDescription()->utf8String() : "Metal returned no error details" );
		return;
	}

	if ( hasAlphaTestFC )
	{
		outOpaque = TomtSpecializeAlphaTest( library, false, shaderName );
		outAlphaTest = TomtSpecializeAlphaTest( library, true, shaderName );
	}
	else
	{
		outOpaque = library->newFunction( NS::String::string( "main0", NS::UTF8StringEncoding ) );
		outAlphaTest = outOpaque;
	}
	library->release();
}

static TomtCachedShaderFunctions *TomtCompileOrGetCachedEntry( const char *mslSource, const char *shaderName )
{
	if ( !mslSource || !*mslSource )
		return nullptr;

	auto it = s_mslFunctionCache.find( mslSource );
	if ( it != s_mslFunctionCache.end() )
		return &it->second;

	TomtCachedShaderFunctions entry;
	entry.hasAlphaTestFC = ( strstr( mslSource, "kTomtFCAlphaTest" ) != nullptr );
	entry.hasSRGBFetch = ( strstr( mslSource, "TOMT_NO_SRGB_FETCH" ) != nullptr );
	entry.hasClipPlanes = ( strstr( mslSource, "TOMT_NO_CLIP_PLANES" ) != nullptr );
	TomtCompilePairFromSource( mslSource, shaderName, false, false, entry.hasAlphaTestFC, entry.opaque, entry.alphaTest );

	if ( !entry.opaque )
	{
		Warning( "TOMT: %s has no Metal entry point.\n", shaderName ? shaderName : "unnamed" );
		if ( entry.alphaTest && entry.alphaTest != entry.opaque )
			entry.alphaTest->release();
		return nullptr;
	}

	auto [insertedIt, ok] = s_mslFunctionCache.emplace( mslSource, entry );
	return &insertedIt->second;
}

static MTL::Function *TomtCompileOrGetCachedFunction( const char *mslSource, const char *shaderName )
{
	TomtCachedShaderFunctions *entry = TomtCompileOrGetCachedEntry( mslSource, shaderName );
	if ( !entry || !entry->opaque )
		return nullptr;
	entry->opaque->retain();
	return entry->opaque;
}

static MTL::Function *TomtGetFragmentFunctionVariant( TomtCachedShaderFunctions *entry, const char *mslSource, const char *shaderName, bool alphaTestEnable, bool srgbFetch )
{
	if ( !entry )
		return nullptr;
	if ( srgbFetch && entry->hasSRGBFetch )
	{
		if ( !entry->compiledSRGBVariant )
		{
			entry->compiledSRGBVariant = true;
			TomtCompilePairFromSource( mslSource, shaderName, true, false, entry->hasAlphaTestFC, entry->opaqueSRGB, entry->alphaTestSRGB );
		}
		MTL::Function *fn = alphaTestEnable ? entry->alphaTestSRGB : entry->opaqueSRGB;
		if ( fn )
			return fn;
	}
	if ( !entry->hasAlphaTestFC )
		return entry->opaque;
	return alphaTestEnable ? entry->alphaTest : entry->opaque;
}

static MTL::Function *TomtGetVertexFunctionVariant( TomtCachedShaderFunctions *entry, const char *mslSource, const char *shaderName, bool clipPlanesEnable )
{
	if ( !entry )
		return nullptr;
	if ( clipPlanesEnable && entry->hasClipPlanes )
	{
		if ( !entry->compiledClipPlanesVariant )
		{
			entry->compiledClipPlanesVariant = true;
			MTL::Function *unused = nullptr;
			TomtCompilePairFromSource( mslSource, shaderName, false, true, false, entry->clipPlanes, unused );
		}
		if ( entry->clipPlanes )
			return entry->clipPlanes;
	}
	return entry->opaque;
}
} // namespace

void CGLMProgram::Compile( EGLMProgramLang lang )
{
	Assert( lang == kGLMMSL );
	GLMShaderDesc &desc = m_descs[kGLMMSL];
	if ( !desc.m_textPresent || desc.m_compiled )
		return;

	desc.m_compiled = true;

	TomtCachedShaderFunctions *entry = TomtCompileOrGetCachedEntry( m_text, m_shaderName );
	m_pCachedShaderEntry = entry;
	if ( entry && entry->opaque )
	{
		entry->opaque->retain();
		desc.m_object.m_pFunction = entry->opaque;
	}
	else
	{
		desc.m_object.m_pFunction = nullptr;
	}
	desc.m_valid = desc.m_object.m_pFunction != nullptr;
	if ( desc.m_valid )
		m_bTranslatedProgram = true;
}

// attributes which are general to both stages
//	VP and FP:
//	
//	0x88A0         PROGRAM_INSTRUCTIONS_ARB                         VP  FP
//	0x88A1         MAX_PROGRAM_INSTRUCTIONS_ARB                     VP  FP
//	0x88A2         PROGRAM_NATIVE_INSTRUCTIONS_ARB                  VP  FP
//	0x88A3         MAX_PROGRAM_NATIVE_INSTRUCTIONS_ARB              VP  FP
//	
//	0x88A4         PROGRAM_TEMPORARIES_ARB                          VP  FP
//	0x88A5         MAX_PROGRAM_TEMPORARIES_ARB                      VP  FP
//	0x88A6         PROGRAM_NATIVE_TEMPORARIES_ARB                   VP  FP
//	0x88A7         MAX_PROGRAM_NATIVE_TEMPORARIES_ARB               VP  FP
//	
//	0x88A8         PROGRAM_PARAMETERS_ARB                           VP  FP
//	0x88A9         MAX_PROGRAM_PARAMETERS_ARB                       VP  FP
//	0x88AA         PROGRAM_NATIVE_PARAMETERS_ARB                    VP  FP
//	0x88AB         MAX_PROGRAM_NATIVE_PARAMETERS_ARB                VP  FP
//	
//	0x88AC         PROGRAM_ATTRIBS_ARB                              VP  FP
//	0x88AD         MAX_PROGRAM_ATTRIBS_ARB                          VP  FP
//	0x88AE         PROGRAM_NATIVE_ATTRIBS_ARB                       VP  FP
//	0x88AF         MAX_PROGRAM_NATIVE_ATTRIBS_ARB                   VP  FP
//	
//	0x88B4         MAX_PROGRAM_LOCAL_PARAMETERS_ARB                 VP  FP
//	0x88B5         MAX_PROGRAM_ENV_PARAMETERS_ARB                   VP  FP
//	0x88B6         PROGRAM_UNDER_NATIVE_LIMITS_ARB                  VP  FP
//
//	VP only:
//	
//	0x88B0         PROGRAM_ADDRESS_REGISTERS_ARB                    VP
//	0x88B1         MAX_PROGRAM_ADDRESS_REGISTERS_ARB                VP
//	0x88B2         PROGRAM_NATIVE_ADDRESS_REGISTERS_ARB             VP
//	0x88B3         MAX_PROGRAM_NATIVE_ADDRESS_REGISTERS_ARB         VP
//	
//	FP only:
//	
//	0x8805         PROGRAM_ALU_INSTRUCTIONS_ARB                         FP
//	0x880B         MAX_PROGRAM_ALU_INSTRUCTIONS_ARB                     FP
//	0x8808         PROGRAM_NATIVE_ALU_INSTRUCTIONS_ARB                  FP
//	0x880E         MAX_PROGRAM_NATIVE_ALU_INSTRUCTIONS_ARB              FP

//	0x8806         PROGRAM_TEX_INSTRUCTIONS_ARB                         FP
//	0x880C         MAX_PROGRAM_TEX_INSTRUCTIONS_ARB                     FP
//	0x8809         PROGRAM_NATIVE_TEX_INSTRUCTIONS_ARB                  FP
//	0x880F         MAX_PROGRAM_NATIVE_TEX_INSTRUCTIONS_ARB              FP

//	0x8807         PROGRAM_TEX_INDIRECTIONS_ARB                         FP
//	0x880D         MAX_PROGRAM_TEX_INDIRECTIONS_ARB                     FP
//	0x880A         PROGRAM_NATIVE_TEX_INDIRECTIONS_ARB                  FP
//	0x8810         MAX_PROGRAM_NATIVE_TEX_INDIRECTIONS_ARB              FP

struct GLMShaderLimitDesc
{
	GLenum	m_valueEnum;
	GLenum	m_limitEnum;
	const char	*m_debugName;
	char	m_flags;
	// m_flags - 0x01 for VP, 0x02 for FP, or set both if applicable to both
};

// macro to help make the table of what to check
#ifndef	LMD
#define	LMD( val, flags )	{ GL_PROGRAM_##val##_ARB, GL_MAX_PROGRAM_##val##_ARB, #val, flags }
#else
#error you need to use a different name for this macro.
#endif

GLMShaderLimitDesc	g_glmShaderLimitDescs[] = 
{
	// VP and FP..
	LMD( INSTRUCTIONS,				3 ),
	LMD( NATIVE_INSTRUCTIONS,		3 ),
	LMD( NATIVE_TEMPORARIES,		3 ),
	LMD( PARAMETERS,				3 ),
	LMD( NATIVE_PARAMETERS,			3 ),
	LMD( ATTRIBS,					3 ),
	LMD( NATIVE_ATTRIBS,			3 ),

	// VP only..
	LMD( ADDRESS_REGISTERS,			1 ),
	LMD( NATIVE_ADDRESS_REGISTERS,	1 ),

	// FP only..
	LMD( ALU_INSTRUCTIONS,			2 ),
	LMD( NATIVE_ALU_INSTRUCTIONS,	2 ),
	LMD( TEX_INSTRUCTIONS,			2 ),
	LMD( NATIVE_TEX_INSTRUCTIONS,	2 ),
	LMD( TEX_INDIRECTIONS,			2 ),
	LMD( NATIVE_TEX_INDIRECTIONS,	2 ),
	
	{ 0, 0, NULL, 0 }
};

#undef LMD

void	CGLMProgram::LogSlow( EGLMProgramLang lang )
{
	// find the desc, see if it's marked
	GLMShaderDesc *desc = &m_descs[ lang ];

	if (desc->m_slowMark) // complain on a decreasing basis (powers of two)
	{
		if ( (desc->m_slowMark & (desc->m_slowMark-1)) == 0 )
		{
			// short blurb
			printf(	"\n               Slow %s ( CGLMProgram @ %p, lang MSL) (%d times)",
					m_type==kGLMVertexProgram ? "VS" : "FS",
					this,
					desc->m_slowMark+1
			);
		}
	}
	// mark it
	desc->m_slowMark++;
}

void	CGLMProgram::GetLabelIndexCombo		( char *labelOut, int labelOutMaxChars, int *indexOut, int *comboOut )
{
	// find the label string
	// example:
	// trans#2871 label:vs-file vertexlit_and_unlit_generic_vs20 vs-index 294912 vs-combo 1234
	// Done in SetProgramText
	
	*labelOut = 0;
	*indexOut = -1;

	if ((strlen( m_labelName ) != 0))
	{
		Q_strncpy( labelOut, m_labelName, labelOutMaxChars );
		*indexOut = m_labelIndex;
		*comboOut = m_labelCombo;
	}
}

void	CGLMProgram::GetComboIndexNameString	( char *stringOut, int stringOutMaxChars )		// mmmmmmmm-nnnnnnnn-filename
{
	// find the label string
	// example:
	// trans#2871 label:vs-file vertexlit_and_unlit_generic_vs20 vs-index 294912 vs-combo 1234
	// Done in SetProgramText
	
	*stringOut = 0;

	int len = strlen( m_labelName );
		
	if ( (len+20) < stringOutMaxChars )
	{
		// output formatted version
		sprintf( stringOut, "%08X-%08X-%s", m_labelCombo, m_labelIndex, m_labelName );
	}
}

//===============================================================================


CGLMShaderPair::CGLMShaderPair( GLMContext *ctx  )
{
	m_ctx = ctx;
	m_vertexProg = m_fragmentProg = NULL;

	m_program = MTL::RenderPipelineDescriptor::alloc()->init();
	pVertexDesc = nullptr;
	m_pPipelineCache = nullptr;
	m_bLastPipelineValid = false;
	m_lastPipelineState = nullptr;
	m_lastVertexFunction = nullptr;
	m_lastFragmentFunction = nullptr;
	m_screenUniform[0] = m_screenUniform[1] = 0.0f;
	m_screenUniform[2] = m_screenUniform[3] = 1.0f;

	m_locVertexParams = -1;
	m_locVertexBoneParams = -1;
	m_locVertexScreenParams = -1;
	m_nScreenWidthHeight = 0xFFFFFFFF;
	m_locVertexInteger0 = -1;	// "i0"
	memset( m_locVertexBool, 0xFF, sizeof( m_locVertexBool ) );
	memset( m_locFragmentBool, 0xFF, sizeof( m_locFragmentBool ) );
	m_bHasBoolOrIntUniforms = false;
	
	m_locFragmentParams = -1;
	
	m_locFragmentFakeSRGBEnable = -1;
	m_fakeSRGBEnableValue = -1.0f;
	
	memset( m_locSamplers, 0xFF, sizeof( m_locSamplers ) );
	memset( m_NumUniformBufferParams, 0, sizeof( m_NumUniformBufferParams ) );
	memset( m_UniformBufferParams, 0xFF, sizeof( m_UniformBufferParams ) );
	
	m_valid = false;
	m_bCheckLinkStatus = false;
	m_revision = 0;				// bumps to 1 once linked
}

CGLMShaderPair::~CGLMShaderPair( )
{
	if ( m_program )
		TomtPipelineManager::Instance().ReleasePipelinesForDescriptor( m_program );
	if ( pVertexDesc )
	{
		pVertexDesc->release();
		pVertexDesc = nullptr;
	}
	if (m_program)
	{
		m_program->release();
		m_program = NULL;
	}
}

MTL::RenderPipelineState *CGLMShaderPair::GetOrCreatePipelineState( const TomtPipelineKey &key )
{
	if ( !m_valid || !m_program )
		return nullptr;

	if ( m_bLastPipelineValid && m_lastPipelineKey == key )
		return m_lastPipelineState;

	if ( m_vertexProg && m_vertexProg->m_pCachedShaderEntry )
	{
		MTL::Function *vsVariant = TomtGetVertexFunctionVariant(
			static_cast<TomtCachedShaderFunctions *>( m_vertexProg->m_pCachedShaderEntry ),
			m_vertexProg->m_text, m_vertexProg->m_shaderName, key.clipPlanesEnable );
		if ( vsVariant && vsVariant != m_lastVertexFunction )
		{
			m_program->setVertexFunction( vsVariant );
			m_lastVertexFunction = vsVariant;
		}
	}

	if ( m_fragmentProg && m_fragmentProg->m_pCachedShaderEntry )
	{
		MTL::Function *fsVariant = TomtGetFragmentFunctionVariant(
			static_cast<TomtCachedShaderFunctions *>( m_fragmentProg->m_pCachedShaderEntry ),
			m_fragmentProg->m_text, m_fragmentProg->m_shaderName, key.alphaTestEnable, key.srgbFetch );
		if ( fsVariant && fsVariant != m_lastFragmentFunction )
		{
			m_program->setFragmentFunction( fsVariant );
			m_lastFragmentFunction = fsVariant;
		}
	}

	MTL::RenderPipelineState *state = TomtPipelineManager::Instance().GetOrCreatePipelineState(
		g_pMetalRenderer->GetDevice(),
		m_program,
		key,
		m_vertexProg ? m_vertexProg->m_shaderName : nullptr,
		m_fragmentProg ? m_fragmentProg->m_shaderName : nullptr );

	m_lastPipelineKey = key;
	m_lastPipelineState = state;
	m_bLastPipelineValid = ( state != nullptr );
	return state;
}

static void TomtEnsureMatchingVertexOutputs( CGLMProgram *vs, CGLMProgram *fs, MTL::RenderPipelineDescriptor *desc )
{
	if ( !vs || !fs || !vs->m_text || !fs->m_text || !desc )
		return;

	const char *fsInStart = strstr( fs->m_text, "struct ShaderInput {" );
	const char *vsOutStart = strstr( vs->m_text, "struct ShaderOutput {" );
	if ( !fsInStart || !vsOutStart )
		return;

	const char *fsInEnd = strstr( fsInStart, "};" );
	const char *vsOutEnd = strstr( vsOutStart, "};" );
	if ( !fsInEnd || !vsOutEnd )
		return;

	std::string vsOutBlock( vsOutStart, vsOutEnd - vsOutStart );
	std::string missing;

	const char *p = fsInStart;
	while ( p < fsInEnd )
	{
		const char *nl = strchr( p, '\n' );
		if ( !nl || nl > fsInEnd )
			nl = fsInEnd;
		std::string line( p, nl - p );
		p = ( nl < fsInEnd ) ? nl + 1 : fsInEnd;

		const size_t userPos = line.find( "user(" );
		if ( userPos == std::string::npos )
			continue;
		const size_t userEnd = line.find( ')', userPos );
		if ( userEnd == std::string::npos )
			continue;
		const std::string userTag = line.substr( userPos, userEnd - userPos + 1 );
		if ( vsOutBlock.find( userTag ) != std::string::npos )
			continue;

		// Strip fragment-only interpolation qualifiers (e.g. centroid_perspective) when injecting into VS output.
		const size_t commaPos = line.find( ',', userEnd );
		const size_t closeAttr = line.find( "]]", userEnd );
		if ( commaPos != std::string::npos && closeAttr != std::string::npos && commaPos < closeAttr )
			line.erase( commaPos, closeAttr - commaPos );

		missing += line;
		missing += '\n';
	}

	if ( missing.empty() )
		return;

	std::string patchedVS( vs->m_text );
	const size_t insertPos = static_cast<size_t>( vsOutEnd - vs->m_text );
	patchedVS.insert( insertPos, missing );

	MTL::Function *patchedFn = TomtCompileOrGetCachedFunction( patchedVS.c_str(), vs->m_shaderName );
	if ( patchedFn )
	{
		desc->setVertexFunction( patchedFn );
		patchedFn->release();
	}
}

bool CGLMShaderPair::ValidateProgramPair()
{
	const bool vsValid = m_vertexProg && m_vertexProg->m_descs[kGLMMSL].m_valid && m_vertexProg->m_descs[kGLMMSL].m_object.m_pFunction;
	const bool fsValid = m_fragmentProg && m_fragmentProg->m_descs[kGLMMSL].m_valid && m_fragmentProg->m_descs[kGLMMSL].m_object.m_pFunction;
	m_valid = vsValid && fsValid;

	if ( m_valid )
	{
		TomtEnsureMatchingVertexOutputs( m_vertexProg, m_fragmentProg, m_program );
		m_ctx->NewLinkedProgram();

		// Fixed buffer/texture slots matching Tomt::TranslateDXSOToMetal.
		m_locVertexParams = 16;
		m_locVertexBoneParams = 17;
		m_locVertexScreenParams = 18;
		m_nScreenWidthHeight = 0xFFFFFFFF;
		m_locVertexInteger0 = 20;
		for ( uint i = 0; i < cMaxVertexShaderBoolUniforms; ++i )
			m_locVertexBool[i] = 20;
		for ( uint i = 0; i < cMaxFragmentShaderBoolUniforms; ++i )
			m_locFragmentBool[i] = 20;
		m_bHasBoolOrIntUniforms = true;

		m_locFragmentParams = 16;
		m_locFragmentFakeSRGBEnable = 19;
		m_fakeSRGBEnableValue = -1.0f;

		for ( int sampler = 0; sampler < GLM_SAMPLER_COUNT; ++sampler )
			m_locSamplers[sampler] = sampler;

		m_revision = 1;
	}
	else
	{
		m_locVertexParams = -1;
		m_locVertexBoneParams = -1;
		m_locVertexScreenParams = -1;
		m_nScreenWidthHeight = 0xFFFFFFFF;
		m_locVertexInteger0 = -1;
		memset( m_locVertexBool, 0xFF, sizeof( m_locVertexBool ) );
		memset( m_locFragmentBool, 0xFF, sizeof( m_locFragmentBool ) );
		m_bHasBoolOrIntUniforms = false;
		m_locFragmentParams = -1;
		m_locFragmentFakeSRGBEnable = -1;
		m_fakeSRGBEnableValue = -999.0f;
		memset( m_locSamplers, 0xFF, sizeof( m_locSamplers ) );
		m_revision = 0;
	}

	return m_valid;
}

bool CGLMShaderPair::SetProgramPair( CGLMProgram *vp, CGLMProgram *fp )
{
	bool bTimeShaderCompiles = (CommandLine()->FindParm( "-gl_time_shader_compiles" ) != 0);
	CFastTimer shaderCompileTimer;
	if (bTimeShaderCompiles)
	{
		shaderCompileTimer.Start();
	}

	if ( m_program )
		TomtPipelineManager::Instance().ReleasePipelinesForDescriptor( m_program );
	m_bLastPipelineValid = false;
	m_lastPipelineState = nullptr;

	m_valid = false;
	bool vpgood = (vp != NULL);
	bool fpgood = (fp != NULL);
	
	if ( !fpgood )
	{
		fp = m_ctx->m_pNullFragmentProgram;
		fpgood = (fp != NULL);
	}

	if ( vpgood && fpgood )
	{
		if ( vp->m_nCentroidMask != fp->m_nCentroidMask )
		{
			static std::vector<std::string> s_warnedCentroidPairs;
			const std::string key = std::string( vp->m_shaderName ) + "|" + fp->m_shaderName;
			bool seen = false;
			for ( const auto &entry : s_warnedCentroidPairs )
			{
				if ( entry == key )
				{
					seen = true;
					break;
				}
			}
			if ( !seen )
			{
				s_warnedCentroidPairs.push_back( key );
				Warning( "CGLMShaderPair::SetProgramPair: Centroid masks differ at link time of vertex shader %s and pixel shader %s!\n",
					vp->m_shaderName, fp->m_shaderName );
			}
		}

		MTL::Function *initialVS = vp->m_descs[kGLMMSL].m_object.m_pFunction;
		m_program->setVertexFunction( initialVS );
		m_lastVertexFunction = initialVS;
		m_vertexProg = vp;

		MTL::Function *initialFS = fp->m_descs[kGLMMSL].m_object.m_pFunction;
		m_program->setFragmentFunction( initialFS );
		m_lastFragmentFunction = initialFS;
		m_fragmentProg = fp;

		m_bCheckLinkStatus = false;
		ValidateProgramPair();
	}
	else
	{
		Assert(!"Can't link these programs");
	}

	if (bTimeShaderCompiles)
	{
		shaderCompileTimer.End();
		gShaderLinkTime += shaderCompileTimer.GetDuration();
		gShaderLinkCount++;
	}

	return m_valid;
}


bool	CGLMShaderPair::RefreshProgramPair		( void )
{
	CGLMProgram	*vp = m_vertexProg;
	CGLMProgram	*fp = m_fragmentProg;
	
	bool vpgood = (vp!=NULL) && (vp->m_descs[ kGLMMSL ].m_valid);
	bool fpgood = (fp!=NULL) && (fp->m_descs[ kGLMMSL ].m_valid);

	if (vpgood && fpgood)
	{
		return SetProgramPair( vp, fp );
	}
	else
	{
		DebuggerBreak();
		return false;
	}
}


//===============================================================================

CGLMShaderPairCache::CGLMShaderPairCache( GLMContext *ctx  )
{
	m_ctx = ctx;
	
	m_mark = 1;
	
	m_rowsLg2 = gl_shaderpair_cacherows_lg2.GetInt();
	if (m_rowsLg2 < 10)
			m_rowsLg2 = 10;
	m_rows = 1<<m_rowsLg2;
	m_rowsMask = m_rows - 1;

	m_waysLg2 = gl_shaderpair_cacheways_lg2.GetInt();
	if (m_waysLg2 < 5)
		m_waysLg2 = 5;
	m_ways = 1<<m_waysLg2;

	m_entryCount = m_rows * m_ways;
	
	uint entryTableSize = m_rows * m_ways * sizeof(CGLMPairCacheEntry);
	m_entries = (CGLMPairCacheEntry*)malloc( entryTableSize );				// array[ m_rows ][ m_ways ]
	memset( m_entries, 0, entryTableSize );
	
	uint evictTableSize = m_rows * sizeof(uint);
	m_evictions = (uint*)malloc( evictTableSize );
	memset (m_evictions, 0, evictTableSize);

#if GL_SHADER_PAIR_CACHE_STATS
	// hit counter table is same size
	m_hits = (uint*)malloc( evictTableSize );
	memset (m_hits, 0, evictTableSize);
#endif
}

CGLMShaderPairCache::~CGLMShaderPairCache( )
{
	if (gl_shaderpair_cachelog.GetInt())
	{
		DumpStats();
	}

	// free all the built pairs
	// free the entry table
	bool purgeResult = this->Purge();
	(void)purgeResult;
	Assert( !purgeResult );
	
	if (m_entries)
	{
		free( m_entries );
		m_entries = NULL;
	}

	if (m_evictions)
	{
		free( m_evictions );
		m_evictions = NULL;
	}

#if GL_SHADER_PAIR_CACHE_STATS
	if (m_hits)
	{
		free( m_hits );
		m_hits = NULL;
	}
#endif
}

// Set this convar internally to build or add to the shader pair cache file (link hints)
// We really only expect this to work on POSIX
static ConVar glm_cacheprograms( "glm_cacheprograms", "0", FCVAR_DEVELOPMENTONLY );

#define PROGRAM_CACHE_FILE "program_cache.cfg"

static void WriteToProgramCache( CGLMShaderPair *pair )
{
	KeyValues *pProgramCache = new KeyValues( "programcache" );
	pProgramCache->LoadFromFile( g_pFullFileSystem, PROGRAM_CACHE_FILE, "MOD" );

	if ( !pProgramCache )
	{
		Warning( "Could not write to program cache file!\n" );
		return;
	}

	// extract values of interest which represent a pair of shaders
	
	char	vprogramName[128];
	int		vprogramStaticIndex = -1;
	int		vprogramDynamicIndex = -1;
	pair->m_vertexProg->GetLabelIndexCombo( vprogramName, sizeof(vprogramName), &vprogramStaticIndex, &vprogramDynamicIndex );

	
	char	pprogramName[128];
	int		pprogramStaticIndex = -1;
	int		pprogramDynamicIndex = -1;
	pair->m_fragmentProg->GetLabelIndexCombo( pprogramName, sizeof(pprogramName), &pprogramStaticIndex, &pprogramDynamicIndex );

	// make up a key - this thing is really a list of tuples, so need not be keyed by anything particular
	KeyValues *pProgramKey = pProgramCache->CreateNewKey();
	Assert( pProgramKey );

	pProgramKey->SetString	( "vs", vprogramName );
	pProgramKey->SetString	( "ps", pprogramName );

	pProgramKey->SetInt		( "vs_static", vprogramStaticIndex );
	pProgramKey->SetInt		( "ps_static", pprogramStaticIndex );

	pProgramKey->SetInt		( "vs_dynamic", vprogramDynamicIndex );
	pProgramKey->SetInt		( "ps_dynamic", pprogramDynamicIndex );

	pProgramCache->SaveToFile( g_pFullFileSystem, PROGRAM_CACHE_FILE, "MOD" );
	pProgramCache->deleteThis();
}

// Calls glUseProgram() as a side effect
CGLMShaderPair	*CGLMShaderPairCache::SelectShaderPairInternal( CGLMProgram *vp, CGLMProgram *fp, uint extraKeyBits, int rowIndex )
{
	CGLMShaderPair	*result = NULL;
		
#if GLMDEBUG
	int loglevel = gl_shaderpair_cachelog.GetInt();
#else
	const int loglevel = 0;
#endif

	char vtempname[128];
	int vtempindex = -1; vtempindex;
	int vtempcombo = -1; vtempcombo;

	char ptempname[128];
	int ptempindex = -1; ptempindex;
	int ptempcombo = -1; ptempcombo;
	
	CGLMPairCacheEntry *row = HashRowPtr( rowIndex );
	
	// Re-probe to find the oldest and first unoccupied entry (this func should be very rarely called if the cache is properly configured so re-scanning shouldn't matter).
	int hitway, emptyway, oldestway;
	HashRowProbe( row, vp, fp, extraKeyBits, hitway, emptyway, oldestway );
	Assert( hitway == -1 );

	// we missed.  if there is no empty way, then somebody's getting evicted.
	int destway = -1;
		
	if (emptyway>=0)
	{			
		destway = emptyway;

		if (loglevel >= 2)  // misses logged at level 3 and higher
		{
			printf("\nSSP: miss - row %05d - ", rowIndex );
		}
	}
	else
	{
		// evict the oldest way
		Assert( oldestway >= 0);	// better not come back negative
			
		CGLMPairCacheEntry *evict = row + oldestway;
			
		Assert( evict->m_pair != NULL );
		Assert( evict->m_pair != m_ctx->m_pBoundPair );	// just check
			
		///////////////////////FIXME may need to do a shoot-down if the pair being evicted is currently active in the context
			
		m_evictions[ rowIndex ]++;

		// log eviction if desired
		if (loglevel >= 2)  // misses logged at level 3 and higher
		{
			//evict->m_vertexProg->GetLabelIndexCombo( vtempname, sizeof(vtempname), &vtempindex, &vtempcombo );
			//evict->m_fragmentProg->GetLabelIndexCombo( ptempname, sizeof(ptempname), &ptempindex, &ptempcombo );
			//printf("\nSSP: miss - row %05d - [ %s/%d/%d %s/%d/%d ]'s %d'th eviction - ", rowIndex, vtempname, vtempindex, vtempcombo, ptempname, ptempindex, ptempcombo, m_evictions[ rowIndex ] );

			evict->m_vertexProg->GetComboIndexNameString( vtempname, sizeof(vtempname) );
			evict->m_fragmentProg->GetComboIndexNameString( ptempname, sizeof(ptempname) );				
			printf("\nSSP: miss - row %05d - [ %s + %s ]'s %d'th eviction - ", rowIndex, vtempname, ptempname, m_evictions[ rowIndex ] );
		}

		delete evict->m_pair;	evict->m_pair = NULL;
		memset( evict, 0, sizeof(*evict) );
			
		destway = oldestway;
	}

	// make the new entry
	CGLMPairCacheEntry *newentry = row + destway;
		
	newentry->m_lastMark = m_mark;
	newentry->m_vertexProg = vp;
	newentry->m_fragmentProg = fp;
	newentry->m_extraKeyBits = extraKeyBits;
	newentry->m_pair = new CGLMShaderPair( m_ctx );
	Assert( newentry->m_pair );
	newentry->m_pair->SetProgramPair( vp, fp );

	if (loglevel >= 2)  // say a little bit more
	{
		//newentry->m_vertexProg->GetLabelIndexCombo( vtempname, sizeof(vtempname), &vtempindex, &vtempcombo );
		//newentry->m_fragmentProg->GetLabelIndexCombo( ptempname, sizeof(ptempname), &ptempindex, &ptempcombo );			
		//printf("new [ %s/%d/%d %s/%d/%d ]", vtempname, vtempindex, vtempcombo, ptempname, ptempindex, ptempcombo );

		newentry->m_vertexProg->GetComboIndexNameString( vtempname, sizeof(vtempname) );
		newentry->m_fragmentProg->GetComboIndexNameString( ptempname, sizeof(ptempname) );				
		printf("new [ %s + %s ]", vtempname, ptempname );
	}

	m_mark = m_mark+1;
	if (!m_mark)		// somewhat unlikely this will ever be reached.. but we need to avoid zero as a mark value
	{
		m_mark = 1;
	}

	result = newentry->m_pair;

	if (glm_cacheprograms.GetInt())
	{
		WriteToProgramCache( newentry->m_pair );
	}
		
	return result;
}

void	CGLMShaderPairCache::QueryShaderPair( int index, GLMShaderPairInfo *infoOut )
{
	if ( (index<0) || ( static_cast<uint>(index) >= (m_rows*m_ways) ) )
	{
		// no such location
		memset( infoOut, 0, sizeof(*infoOut) );
		
		infoOut->m_status = -1;
	}
	else
	{
		// locate the entry, and see if an active pair is present.
		// if so, extract info and return with m_status=1.
		// if not, exit with m_status = 0.

		CGLMPairCacheEntry *entry = &m_entries[index];
		
		if (entry->m_pair)
		{
			// live
			// extract values of interest for caller

			entry->m_pair->m_vertexProg->GetLabelIndexCombo		( infoOut->m_vsName, sizeof(infoOut->m_vsName), &infoOut->m_vsStaticIndex, &infoOut->m_vsDynamicIndex );
			entry->m_pair->m_fragmentProg->GetLabelIndexCombo	( infoOut->m_psName, sizeof(infoOut->m_psName), &infoOut->m_psStaticIndex, &infoOut->m_psDynamicIndex );

			infoOut->m_status = 1;
		}
		else
		{
			// not
			memset( infoOut, 0, sizeof(*infoOut) );
			infoOut->m_status = 0;
		}
	}
}

bool CGLMShaderPairCache::PurgePairsWithShader( CGLMProgram *prog )
{
	bool result = false;
	
	// walk all rows*ways
	int limit = m_rows * m_ways;
	for( int i=0; i < limit; i++)
	{
		CGLMPairCacheEntry *entry = &m_entries[i];
		
		if (entry->m_pair)
		{
			//scrub it, if not currently bound, and if the supplied shader matches either stage
			if ( (entry->m_vertexProg==prog) || (entry->m_fragmentProg==prog) )
			{
				// found it, but does it conflict with bound pair ?
				if (entry->m_pair == m_ctx->m_pBoundPair)
				{
					m_ctx->m_pBoundPair = NULL;
					m_ctx->m_bDirtyPrograms = true;
				}
				delete entry->m_pair;
				memset( entry, 0, sizeof(*entry) );
			}
		}
	}
	return result;
}

bool CGLMShaderPairCache::Purge( void )
{
	bool result = false;
	
	// walk all rows*ways
	int limit = m_rows * m_ways;
	for( int i=0; i < limit; i++)
	{
		CGLMPairCacheEntry *entry = &m_entries[i];
		
		if (entry->m_pair)
		{
			//scrub it, unless the pair is the currently bound pair in our parent glm context
			if (entry->m_pair != m_ctx->m_pBoundPair)
			{
				delete entry->m_pair;
				memset( entry, 0, sizeof(*entry) );
			}
			else
			{
				result = true;
			}
		}
	}
	return result;
}
	
void			CGLMShaderPairCache::DumpStats			( void )
{
#if GL_SHADER_PAIR_CACHE_STATS
	printf("\n------------------\npair cache stats");
	int total = 0;
	for( uint row=0; row < m_rows; row++ )
	{
		if ( (m_evictions[row] != 0) || (m_hits[row] != 0) )
		{
			printf("\n row %d : %d evictions, %d hits",row,m_evictions[row], m_hits[row]);
			total += m_evictions[row];
		}
	}
	printf("\n\npair cache evictions: %d\n-----------------------\n",total );
#endif
}
	
	//===============================


