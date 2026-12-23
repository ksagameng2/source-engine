//===== Copyright 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//
//===========================================================================//
#define DISABLE_PROTECTED_THINGS
#include "togl/rendermechanism.h"
#include "transitiontable.h"
#include "recording.h"
#include "shaderapidx8.h"
#include "shaderapi/ishaderutil.h"
#include "tier1/convar.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "vertexshaderdx8.h"
#include "tier0/vprof.h"
#include "shaderdevicedx8.h"
#include "shaderapi_global.h"
#include "materialsystem/materialsystem_config.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
 

enum
{
	TEXTURE_STAGE_BIT_COUNT = 4,
	TEXTURE_STAGE_MAX_STAGE = 1 << TEXTURE_STAGE_BIT_COUNT,
	TEXTURE_STAGE_MASK = TEXTURE_STAGE_MAX_STAGE - 1,

	TEXTURE_OP_BIT_COUNT = 7 - TEXTURE_STAGE_BIT_COUNT,
	TEXTURE_OP_SHIFT = TEXTURE_STAGE_BIT_COUNT,
	TEXTURE_OP_MASK = ((1 << TEXTURE_OP_BIT_COUNT) - 1) << TEXTURE_OP_SHIFT,
};


//-----------------------------------------------------------------------------
// Singleton
//-----------------------------------------------------------------------------
CTransitionTable *g_pTransitionTable = NULL;

#ifdef DEBUG_BOARD_STATE
static bool g_SpewTransitions = false;
inline ShadowState_t& BoardState()
{
	return g_pTransitionTable->BoardState();
}
#endif

inline CTransitionTable::CurrentState_t& CurrentState()
{
	return g_pTransitionTable->CurrentState();
}


//-----------------------------------------------------------------------------
// Less functions
//-----------------------------------------------------------------------------
bool CTransitionTable::ShadowStateDictLessFunc::Less( const CTransitionTable::ShadowStateDictEntry_t &src1, const CTransitionTable::ShadowStateDictEntry_t &src2, void *pCtx )
{
	return src1.m_nChecksum < src2.m_nChecksum;
}

bool CTransitionTable::SnapshotDictLessFunc::Less( const CTransitionTable::SnapshotDictEntry_t &src1, const CTransitionTable::SnapshotDictEntry_t &src2, void *pCtx )
{
	return src1.m_nChecksum < src2.m_nChecksum;
}

	
//-----------------------------------------------------------------------------
// Constructor, destructor
//-----------------------------------------------------------------------------
CTransitionTable::CTransitionTable() : m_DefaultStateSnapshot(-1),
	m_CurrentShadowId(-1), m_CurrentSnapshotId(-1), m_ShadowStateList( 0, 256 ),
	m_TransitionTable( 0, 256 ), m_SnapshotList( 0, 256 ), 
	m_ShadowStateDict(0, 256 ), 
	m_SnapshotDict( 0, 256 ), 
	m_bShadowDepthBiasValuesDirty( false )
{
	Assert( !g_pTransitionTable );
	g_pTransitionTable = this;

#ifdef DEBUG_BOARD_STATE
	memset( &m_BoardState, 0, sizeof( m_BoardState ) );
	memset( &m_BoardShaderState, 0, sizeof( m_BoardShaderState ) );
#endif
}

CTransitionTable::~CTransitionTable()
{
	Assert( g_pTransitionTable == this );
	g_pTransitionTable = NULL;
}


//-----------------------------------------------------------------------------
// Initialization, shutdown
//-----------------------------------------------------------------------------
bool CTransitionTable::Init( )
{
	return true;
}

void CTransitionTable::Shutdown( )
{
	Reset();
}


//-----------------------------------------------------------------------------
// Creates a shadow, adding an entry into the shadow list and transition table
//-----------------------------------------------------------------------------
StateSnapshot_t CTransitionTable::CreateStateSnapshot( ShadowStateId_t shadowStateId, const ShadowShaderState_t& currentShaderState )
{
	StateSnapshot_t snapshotId = m_SnapshotList.AddToTail();

	// Copy our snapshot into the list
	SnapshotShaderState_t &shaderState = m_SnapshotList[snapshotId];
	shaderState.m_ShadowStateId = shadowStateId;
	memcpy( &shaderState.m_ShaderState, &currentShaderState, sizeof(ShadowShaderState_t) );
	shaderState.m_nReserved = 0;	// needed to get a good CRC
	shaderState.m_nReserved2 = 0;

	// Insert entry into the lookup table
	SnapshotDictEntry_t insert;

	CRC32_Init(	&insert.m_nChecksum );
	CRC32_ProcessBuffer( &insert.m_nChecksum, &shaderState, sizeof(SnapshotShaderState_t) );
	CRC32_Final( &insert.m_nChecksum );

	insert.m_nSnapshot = snapshotId;
	m_SnapshotDict.Insert( insert );

	return snapshotId;
}


//-----------------------------------------------------------------------------
// Creates a shadow, adding an entry into the shadow list and transition table
//-----------------------------------------------------------------------------
CTransitionTable::ShadowStateId_t CTransitionTable::CreateShadowState( const ShadowState_t &currentState )
{
	int newShaderState = m_ShadowStateList.AddToTail();

	// Copy our snapshot into the list
	memcpy( &m_ShadowStateList[newShaderState], &currentState, sizeof(ShadowState_t) );

	// all existing states must transition to the new state
	int i;
	for ( i = 0; i < newShaderState; ++i )
	{
		// Add a new transition to all existing states
		int newElem = m_TransitionTable[i].AddToTail();
		m_TransitionTable[i][newElem].m_FirstOperation = INVALID_TRANSITION_OP;
		m_TransitionTable[i][newElem].m_NumOperations = 0;
	}

	// Add a new vector for this transition
	int newTransitionElem = m_TransitionTable.AddToTail();
	m_TransitionTable[newTransitionElem].EnsureCapacity( 32 );
	Assert( newShaderState == newTransitionElem );

	for ( i = 0; i <= newShaderState; ++i )
	{
		// Add a new transition from all existing states
		int newElem = m_TransitionTable[newShaderState].AddToTail();
		m_TransitionTable[newShaderState][newElem].m_FirstOperation = INVALID_TRANSITION_OP;
		m_TransitionTable[newShaderState][newElem].m_NumOperations = 0;
	}

	// Insert entry into the lookup table
	ShadowStateDictEntry_t insert;

	CRC32_Init(	&insert.m_nChecksum );
	CRC32_ProcessBuffer( &insert.m_nChecksum, &m_ShadowStateList[newShaderState], sizeof(ShadowState_t) );
	CRC32_Final( &insert.m_nChecksum );

	insert.m_nShadowStateId = newShaderState;
	m_ShadowStateDict.Insert( insert );

	return newShaderState;
}


//-----------------------------------------------------------------------------
// Finds a snapshot, if it exists. Or creates a new one if it doesn't.
//-----------------------------------------------------------------------------
CTransitionTable::ShadowStateId_t CTransitionTable::FindShadowState( const ShadowState_t& currentState ) const
{
	ShadowStateDictEntry_t find;

	CRC32_Init(	&find.m_nChecksum );
	CRC32_ProcessBuffer( &find.m_nChecksum, &currentState, sizeof(ShadowState_t) );
	CRC32_Final( &find.m_nChecksum );
	
	int nDictCount = m_ShadowStateDict.Count();
	int i = m_ShadowStateDict.FindLessOrEqual( find );
	if ( i < 0 )
		return (ShadowStateId_t)-1;

	for ( ; i < nDictCount; ++i )
	{
		const ShadowStateDictEntry_t &entry = m_ShadowStateDict[i];

		// Didn't find a match
		if ( entry.m_nChecksum > find.m_nChecksum )
			break;

		if ( entry.m_nChecksum != find.m_nChecksum )
			continue;

		ShadowStateId_t nShadowState = entry.m_nShadowStateId;
		if (!memcmp(&m_ShadowStateList[nShadowState], &currentState, sizeof(ShadowState_t) ))
			return nShadowState;
	}

	// Need to create a new one
	return (ShadowStateId_t)-1;
}


//-----------------------------------------------------------------------------
// Finds a snapshot, if it exists. Or creates a new one if it doesn't.
//-----------------------------------------------------------------------------
StateSnapshot_t CTransitionTable::FindStateSnapshot( ShadowStateId_t id, const ShadowShaderState_t& currentState ) const
{
	SnapshotShaderState_t temp;
	temp.m_ShaderState = currentState;
	temp.m_ShadowStateId = id;
	temp.m_nReserved = 0;	// needed to get a good CRC
	temp.m_nReserved2 = 0;

	SnapshotDictEntry_t find;

	CRC32_Init(	&find.m_nChecksum );
	CRC32_ProcessBuffer( &find.m_nChecksum, &temp, sizeof(temp) );
	CRC32_Final( &find.m_nChecksum );

	int nDictCount = m_SnapshotDict.Count();
	int i = m_SnapshotDict.FindLessOrEqual( find );
	if ( i < 0 )
		return (StateSnapshot_t)-1;

	for ( ; i < nDictCount; ++i )
	{
		// Didn't find a match
		if ( m_SnapshotDict[i].m_nChecksum > find.m_nChecksum )
			break;

		if ( m_SnapshotDict[i].m_nChecksum != find.m_nChecksum )
			continue;

		StateSnapshot_t nShapshot = m_SnapshotDict[i].m_nSnapshot;
		if ( (id == m_SnapshotList[nShapshot].m_ShadowStateId) && 
			!memcmp(&m_SnapshotList[nShapshot].m_ShaderState, &currentState, sizeof(ShadowShaderState_t)) )
		{
			return nShapshot;
		}
	}

	// Need to create a new one
	return (StateSnapshot_t)-1;
}


//-----------------------------------------------------------------------------
// Used to clear the transition table when we know it's become invalid.
//-----------------------------------------------------------------------------
void CTransitionTable::Reset()
{
	m_ShadowStateList.RemoveAll();
	m_SnapshotList.RemoveAll();
	m_TransitionTable.RemoveAll();
	m_ShadowStateDict.RemoveAll();
	m_SnapshotDict.RemoveAll();
	m_CurrentShadowId = -1;
	m_CurrentSnapshotId = -1;
	m_DefaultStateSnapshot = -1;
}


//-----------------------------------------------------------------------------
// Set sampler/render state
//-----------------------------------------------------------------------------
#ifdef _WIN32
#pragma warning( disable : 4189 )
#endif

//Moved to a #define so every instance of this skips unsupported render states at compile time
#define SetSamplerState( _stage, _state, _val )								\
	{																		\
		if ( (_state != D3DSAMP_NOTSUPPORTED) )								\
		{																	\
			Assert( !g_pShaderDeviceDx8->IsDeactivated() );					\
			Dx9Device()->SetSamplerState( _stage, _state, _val );			\
		}																	\
	}

//Moved to a #define so every instance of this skips unsupported render states at compile time
#define SetRenderState( _state, _val )						\
	{														\
		if ( _state != D3DRS_NOTSUPPORTED )					\
		{													\
			Assert( !g_pShaderDeviceDx8->IsDeactivated() ); \
			Dx9Device()->SetRenderState( _state, _val );	\
		}													\
	}

#ifdef DX_TO_GL_ABSTRACTION
#define SetRenderStateConstMacro( state, val ) { if ( state != D3DRS_NOTSUPPORTED ) Dx9Device()->SetRenderStateConstInline( state, val ); }
#else
#define SetRenderStateConstMacro( state, val ) SetRenderState( state, val )
#endif

#ifdef _WIN32
#pragma warning( default : 4189 )
#endif

//-----------------------------------------------------------------------------
// Methods that actually apply the state
//-----------------------------------------------------------------------------
void CTransitionTable::ApplySRGBWriteEnable( const ShadowState_t& shaderState  )
{
	// ApplySRGBWriteEnable set to true means that the shader is writing linear values.
	if ( CurrentState().m_bLinearColorSpaceFrameBufferEnable )
	{
		// The shader had better be writing linear values since we can't convert to gamma here.
		// Can't leave this assert here since there are cases where the shader is doing the right thing.
		// This is good to test occasionally to make sure that the shaders are doing the right thing.
		//		Assert( shaderState.m_SRGBWriteEnable );

		// render target is linear
		SetRenderState( D3DRS_SRGBWRITEENABLE, 0 );
		ShaderAPI()->EnabledSRGBWrite( false );

		// fog isn't fixed-function with linear frame buffers, so don't bother with that here.
	}
	else
	{
		// render target is gamma

		// SRGBWrite enable can affect the space in which fog color is defined		
		if ( HardwareConfig()->NeedsShaderSRGBConversion() )
		{
			if ( HardwareConfig()->GetDXSupportLevel() >= 92 ) //in 2b supported devices, we never actually enable SRGB writes, but instead handle the conversion in the pixel shader. But we want all other code to be unaware.
			{
				SetRenderState( D3DRS_SRGBWRITEENABLE, 0 );
			}
			else
			{
				SetRenderState( D3DRS_SRGBWRITEENABLE, shaderState.m_FogAndMiscState.m_SRGBWriteEnable );
			}
		}
		else
		{
			SetRenderState( D3DRS_SRGBWRITEENABLE, shaderState.m_FogAndMiscState.m_SRGBWriteEnable );
		}

		ShaderAPI()->EnabledSRGBWrite( shaderState.m_FogAndMiscState.m_SRGBWriteEnable );

		if ( HardwareConfig()->SpecifiesFogColorInLinearSpace() )
		{
			ShaderAPI()->ApplyFogMode( shaderState.m_FogAndMiscState.FogMode(), shaderState.m_FogAndMiscState.m_bVertexFogEnable, shaderState.m_FogAndMiscState.m_SRGBWriteEnable, shaderState.m_FogAndMiscState.m_bDisableFogGammaCorrection );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_FogAndMiscState = shaderState.m_FogAndMiscState;
#endif
		}
		else
		{
#ifdef DEBUG_BOARD_STATE
			BoardState().m_FogAndMiscState.m_SRGBWriteEnable = shaderState.m_FogAndMiscState.m_SRGBWriteEnable;
#endif
		}
	}

#ifdef DEBUG_BOARD_STATE
	if (g_SpewTransitions)											
	{																
		char buf[128];												
		sprintf( buf, "Apply %s : %d\n", "D3DRS_SRGBWRITEENABLE", shaderState.m_FogAndMiscState.m_SRGBWriteEnable );
		Plat_DebugString(buf);										
	}																
#endif
}



//-----------------------------------------------------------------------------
// Create startup snapshot
//-----------------------------------------------------------------------------
void CTransitionTable::TakeDefaultStateSnapshot( )
{
	if (m_DefaultStateSnapshot == -1)
	{
		m_DefaultStateSnapshot = TakeSnapshot();

		// This will create a transition which sets *all* shadowed state
		//CreateTransitionTableEntry( m_DefaultStateSnapshot, -1 );
	}
}


//-----------------------------------------------------------------------------
// Takes a snapshot, hooks it into the material
//-----------------------------------------------------------------------------
StateSnapshot_t CTransitionTable::TakeSnapshot( )
{
	// Do any final computation of the shadow state
	ShaderShadow()->ComputeAggregateShadowState();

	// Get the current snapshot
	const ShadowState_t& currentState = ShaderShadow()->GetShadowState();

	// Create a new snapshot
	ShadowStateId_t shadowStateId = FindShadowState( currentState );
	if (shadowStateId == -1)
	{
		// Create entry in state transition table
		shadowStateId = CreateShadowState( currentState );
	}

	const ShadowShaderState_t& currentShaderState = ShaderShadow()->GetShadowShaderState();
 	StateSnapshot_t snapshotId = FindStateSnapshot( shadowStateId, currentShaderState );
	if (snapshotId == -1)
	{
		// Create entry in state transition table
		snapshotId = CreateStateSnapshot( shadowStateId, currentShaderState );
	}

	return snapshotId;
}


//-----------------------------------------------------------------------------
// Apply shader state (stuff that doesn't lie in the transition table)
//-----------------------------------------------------------------------------
void CTransitionTable::ApplyShaderState( const ShadowShaderState_t &shaderState )
{
	VPROF("CTransitionTable::ApplyShaderState");

	// FIXME: Improve early-binding of vertex shader index
	ShaderManager()->SetVertexShader( shaderState.m_VertexShader );
	ShaderManager()->SetPixelShader( shaderState.m_PixelShader );

#ifdef DEBUG_BOARD_STATE
	BoardShaderState().m_VertexShader = shaderState.m_VertexShader;
	BoardShaderState().m_PixelShader = shaderState.m_PixelShader;
	BoardShaderState().m_nStaticVshIndex = shaderState.m_nStaticVshIndex;
	BoardShaderState().m_nStaticPshIndex = shaderState.m_nStaticPshIndex;
#endif
}


void CTransitionTable::SetBoardStateFromShadowState( ShadowState_t const &shadowState )
{
	if ( m_CurrentState.m_nDepthTestStateAsInt != shadowState.m_nDepthTestStateAsInt )
	{
		SetRenderState( D3DRS_ZWRITEENABLE, shadowState.m_DepthTestState.m_ZWriteEnable );
		SetRenderState( D3DRS_ZENABLE, shadowState.m_DepthTestState.m_ZEnable );
		if (shadowState.m_DepthTestState.m_ZEnable != D3DZB_FALSE)
		{
			SetRenderState( D3DRS_ZFUNC, shadowState.m_DepthTestState.m_ZFunc );
		}
		if ( ( m_CurrentState.m_DepthTestState.m_ZBias != shadowState.m_DepthTestState.m_ZBias ) || 
			 ( ( shadowState.m_DepthTestState.m_ZBias == SHADER_POLYOFFSET_SHADOW_BIAS ) ) && m_bShadowDepthBiasValuesDirty )
		{
			ShaderAPI()->ApplyZBias( shadowState.m_DepthTestState );
		}
		SetRenderState( D3DRS_COLORWRITEENABLE, shadowState.m_DepthTestState.m_ColorWriteEnable );

		m_CurrentState.m_nDepthTestStateAsInt = shadowState.m_nDepthTestStateAsInt;
#ifdef DEBUG_BOARD_STATE
		BoardState().m_DepthTestState = shadowState.m_DepthTestState;
#endif
	}

	if ( m_CurrentState.m_nAlphaTestAndMiscStateAsInt != shadowState.m_nAlphaTestAndMiscStateAsInt )
	{
		SetRenderState( D3DRS_ALPHATESTENABLE, shadowState.m_AlphaTestAndMiscState.m_AlphaTestEnable );
		SetRenderState( D3DRS_ALPHAFUNC, shadowState.m_AlphaTestAndMiscState.m_AlphaFunc );
		SetRenderState( D3DRS_ALPHAREF, shadowState.m_AlphaTestAndMiscState.m_AlphaRef );
		ShaderAPI()->ApplyAlphaToCoverage( shadowState.m_AlphaTestAndMiscState.m_EnableAlphaToCoverage );
		ShaderAPI()->ApplyCullEnable( shadowState.m_AlphaTestAndMiscState.m_CullEnable );
		SetRenderState( D3DRS_FILLMODE, shadowState.m_AlphaTestAndMiscState.m_FillMode );

		m_CurrentState.m_nAlphaTestAndMiscStateAsInt = shadowState.m_nAlphaTestAndMiscStateAsInt;
#ifdef DEBUG_BOARD_STATE
		BoardState().m_AlphaTestAndMiscState = shadowState.m_AlphaTestAndMiscState;
#endif
	}

	if ( m_CurrentState.m_nFogAndMiscStateAsInt  != shadowState.m_nFogAndMiscStateAsInt )
	{
		bool bSetting = shadowState.m_FogAndMiscState.m_SRGBWriteEnable;
		if ( m_CurrentState.m_FogAndMiscState.m_SRGBWriteEnable != bSetting )
		{
			// ApplySRGBWriteEnable set to true means that the shader is writing linear values.
			if ( ( CurrentState().m_bLinearColorSpaceFrameBufferEnable ) ||
				 ( 
					 HardwareConfig()->NeedsShaderSRGBConversion() && 
					 ( HardwareConfig()->GetDXSupportLevel() >= 92 ) ) ) //in 2b supported devices, we never actually enable SRGB writes, but instead handle the conversion in the pixel shader. But we want all other code to be unaware.
				
			{
				// The shader had better be writing linear values since we can't convert to gamma here.
				// Can't leave this assert here since there are cases where the shader is doing the right thing.
				// This is good to test occasionally to make sure that the shaders are doing the right thing.
				//		Assert( shaderState.m_SRGBWriteEnable );
				
				// render target is linear
				bSetting = false;
				// fog isn't fixed-function with linear frame buffers, so don't bother with that here.
			}
			ShaderAPI()->SetSRGBWrite( bSetting );
		}
		ShaderAPI()->ApplyFogMode( shadowState.m_FogAndMiscState.FogMode(), shadowState.m_FogAndMiscState.m_bVertexFogEnable, bSetting, shadowState.m_FogAndMiscState.m_bDisableFogGammaCorrection );
		m_CurrentState.m_nFogAndMiscStateAsInt = shadowState.m_nFogAndMiscStateAsInt;

#ifdef DEBUG_BOARD_STATE
		BoardState().m_FogAndMiscState = shadowState.m_FogAndMiscState;
		if (g_SpewTransitions)											
		{																
			char buf[128];												
			sprintf( buf, "Apply %s : %d\n", "D3DRS_SRGBWRITEENABLE", shadowState.m_FogAndMiscState.m_SRGBWriteEnable );
			Plat_DebugString(buf);										
		}																
#endif
	}

	if ( m_CurrentState.m_nAlphaBlendStateAsInt != shadowState.m_nAlphaBlendStateAsInt )
	{
		SetRenderState( D3DRS_ALPHABLENDENABLE, shadowState.m_AlphaBlendState.m_AlphaBlendEnable );

		if (shadowState.m_AlphaBlendState.m_AlphaBlendEnable)
		{
			// Set the blend state here...
			SetRenderState( D3DRS_SRCBLEND, shadowState.m_AlphaBlendState.m_SrcBlend );
			SetRenderState( D3DRS_DESTBLEND, shadowState.m_AlphaBlendState.m_DestBlend );
			SetRenderState( D3DRS_BLENDOP, shadowState.m_AlphaBlendState.m_BlendOp );
		}

		SetRenderState( D3DRS_SEPARATEALPHABLENDENABLE, shadowState.m_AlphaBlendState.m_SeparateAlphaBlendEnable );

		if (shadowState.m_AlphaBlendState.m_SeparateAlphaBlendEnable)
		{
			// Set the blend state here...
			SetRenderState( D3DRS_SRCBLENDALPHA, shadowState.m_AlphaBlendState.m_SrcBlendAlpha );
			SetRenderState( D3DRS_DESTBLENDALPHA, shadowState.m_AlphaBlendState.m_DestBlendAlpha );
			SetRenderState( D3DRS_BLENDOPALPHA, shadowState.m_AlphaBlendState.m_BlendOpAlpha );
		}

		m_CurrentState.m_nAlphaBlendStateAsInt = shadowState.m_nAlphaBlendStateAsInt;
#ifdef DEBUG_BOARD_STATE
		// This isn't quite true, but it's necessary for other error checking to work
		BoardState().m_nAlphaBlendStateAsInt = shadowState.m_nAlphaBlendStateAsInt;
#endif
	}

	if ( m_CurrentState.m_ForceDepthFuncEquals || 
		 m_CurrentState.m_bOverrideDepthEnable ||
		 m_CurrentState.m_bOverrideAlphaWriteEnable || 
		 m_CurrentState.m_bOverrideColorWriteEnable )
	{
		PerformShadowStateOverrides();
	}
}

//-----------------------------------------------------------------------------
// Makes the board state match the snapshot
//-----------------------------------------------------------------------------
void CTransitionTable::UseSnapshot( StateSnapshot_t snapshotId )
{
	VPROF("CTransitionTable::UseSnapshot");
	ShadowStateId_t id = m_SnapshotList[snapshotId].m_ShadowStateId;
	if (m_CurrentSnapshotId != snapshotId)
	{
		// apply the shadow state
		if ( m_CurrentShadowId != id )
		{
			SetBoardStateFromShadowState( m_ShadowStateList[id] );
			m_CurrentShadowId = id;
		}
		
		
		m_CurrentSnapshotId = snapshotId;
	}
	// NOTE: This occurs regardless of whether the snapshot changed because it depends
	// on dynamic state (namely, the dynamic vertex + pixel shader index)
	// Followed by things that are not
	ApplyShaderState( m_SnapshotList[snapshotId].m_ShaderState );
}


//-----------------------------------------------------------------------------
// Cause the board to match the default state snapshot
//-----------------------------------------------------------------------------
void CTransitionTable::UseDefaultState( )
{
	VPROF("CTransitionTable::UseDefaultState");
	// Need to blat these out because they are tested during transitions
	m_CurrentState.m_AlphaBlendState.m_AlphaBlendEnable = false;
	m_CurrentState.m_AlphaBlendState.m_SrcBlend = D3DBLEND_ONE;
	m_CurrentState.m_AlphaBlendState.m_DestBlend = D3DBLEND_ZERO;
	m_CurrentState.m_AlphaBlendState.m_BlendOp = D3DBLENDOP_ADD;
	SetRenderState( D3DRS_ALPHABLENDENABLE, m_CurrentState.m_AlphaBlendState.m_AlphaBlendEnable );
	SetRenderState( D3DRS_SRCBLEND, m_CurrentState.m_AlphaBlendState.m_SrcBlend );
	SetRenderState( D3DRS_DESTBLEND, m_CurrentState.m_AlphaBlendState.m_DestBlend );
	SetRenderState( D3DRS_BLENDOP, m_CurrentState.m_AlphaBlendState.m_BlendOp );

	m_CurrentState.m_AlphaBlendState.m_SeparateAlphaBlendEnable = false;
	m_CurrentState.m_AlphaBlendState.m_SrcBlendAlpha = D3DBLEND_ONE;
	m_CurrentState.m_AlphaBlendState.m_DestBlendAlpha = D3DBLEND_ZERO;
	m_CurrentState.m_AlphaBlendState.m_BlendOpAlpha = D3DBLENDOP_ADD;
	SetRenderState( D3DRS_SEPARATEALPHABLENDENABLE, m_CurrentState.m_AlphaBlendState.m_SeparateAlphaBlendEnable );
	SetRenderState( D3DRS_SRCBLENDALPHA, m_CurrentState.m_AlphaBlendState.m_SrcBlendAlpha );
	SetRenderState( D3DRS_DESTBLENDALPHA, m_CurrentState.m_AlphaBlendState.m_DestBlendAlpha );
	SetRenderState( D3DRS_BLENDOPALPHA, m_CurrentState.m_AlphaBlendState.m_BlendOpAlpha );

	m_CurrentState.m_nDepthTestStateAsInt = 0;
	m_CurrentState.m_DepthTestState.m_ZEnable = D3DZB_TRUE;
	m_CurrentState.m_DepthTestState.m_ZFunc = (ShaderUtil()->GetConfig().bReverseDepth ^ ReverseDepthOnX360()) ? D3DCMP_GREATEREQUAL : D3DCMP_LESSEQUAL;
	m_CurrentState.m_DepthTestState.m_ZBias = SHADER_POLYOFFSET_DISABLE;
	SetRenderState( D3DRS_ZENABLE, D3DZB_TRUE );
	SetRenderState( D3DRS_ZFUNC, m_CurrentState.m_DepthTestState.m_ZFunc );

	m_CurrentState.m_nAlphaTestAndMiscStateAsInt = 0;
	m_CurrentState.m_AlphaTestAndMiscState.m_AlphaFunc = D3DCMP_GREATEREQUAL;
	m_CurrentState.m_AlphaTestAndMiscState.m_AlphaRef = 0;
	m_CurrentState.m_AlphaTestAndMiscState.m_FillMode = D3DFILL_SOLID;
	m_CurrentState.m_AlphaTestAndMiscState.m_AlphaTestEnable = false;
	m_CurrentState.m_AlphaTestAndMiscState.m_EnableAlphaToCoverage = false;
	m_CurrentState.m_AlphaTestAndMiscState.m_CullEnable = true;
	
	SetRenderState( D3DRS_ALPHATESTENABLE, m_CurrentState.m_AlphaTestAndMiscState.m_AlphaTestEnable );
	SetRenderState( D3DRS_ALPHAFUNC, m_CurrentState.m_AlphaTestAndMiscState.m_AlphaFunc );
	SetRenderState( D3DRS_ALPHAREF, m_CurrentState.m_AlphaTestAndMiscState.m_AlphaRef );
	ShaderAPI()->ApplyAlphaToCoverage( m_CurrentState.m_AlphaTestAndMiscState.m_EnableAlphaToCoverage );
	ShaderAPI()->ApplyCullEnable( m_CurrentState.m_AlphaTestAndMiscState.m_CullEnable );
	SetRenderState( D3DRS_FILLMODE, m_CurrentState.m_AlphaTestAndMiscState.m_FillMode );

	m_CurrentState.m_FogAndMiscState.m_SRGBWriteEnable = 0;
	if ( D3DRS_SRGBWRITEENABLE != D3DRS_NOTSUPPORTED )
	{
		SetRenderState( D3DRS_SRGBWRITEENABLE, 0 ); 
	}

	int nSamplerCount = ShaderAPI()->GetActualSamplerCount();
	for ( int i = 0; i < nSamplerCount; ++i)
	{
		SetSamplerState( i, D3DSAMP_SRGBTEXTURE, SamplerState(i).m_SRGBReadEnable );

#if 0 // LINUXTODO - remove?
		// Set default Fetch4 state on parts which support it
		if ( HardwareConfig()->SupportsFetch4() )
		{
			SetSamplerState( i, ATISAMP_FETCH4, SamplerState(i).m_Fetch4Enable ? ATI_FETCH4_ENABLE : ATI_FETCH4_DISABLE );
		}
#endif
		
#ifdef DX_TO_GL_ABSTRACTION
		SetSamplerState( i, D3DSAMP_SHADOWFILTER, SamplerState(i).m_ShadowFilterEnable );
#endif
	}

	// Disable z overrides...
	m_CurrentState.m_bOverrideDepthEnable = false;
	m_CurrentState.m_bOverrideAlphaWriteEnable = false;
	m_CurrentState.m_bOverrideColorWriteEnable = false;
	m_CurrentState.m_ForceDepthFuncEquals = false;
	m_CurrentState.m_bLinearColorSpaceFrameBufferEnable = false;

	ShaderManager()->SetVertexShader( INVALID_SHADER );
	ShaderManager()->SetPixelShader( INVALID_SHADER );

	m_CurrentSnapshotId = -1;
	m_CurrentShadowId = -1;

#ifdef DEBUG_BOARD_STATE
	BoardState().m_DepthTestState			= m_CurrentState.m_DepthTestState;
	BoardState().m_AlphaTestAndMiscState	= m_CurrentState.m_AlphaTestAndMiscState;
	BoardState().m_FogAndMiscState			= m_CurrentState.m_FogAndMiscState;
	BoardState().m_AlphaBlendState			= m_CurrentState.m_AlphaBlendState;
#endif
}




//-----------------------------------------------------------------------------
// Snapshotted state overrides
//-----------------------------------------------------------------------------
void CTransitionTable::ForceDepthFuncEquals( bool bEnable )
{
	if( bEnable != m_CurrentState.m_ForceDepthFuncEquals )
	{
		m_CurrentState.m_ForceDepthFuncEquals = bEnable;

		if( bEnable )
		{
			SetRenderState( D3DRS_ZFUNC, D3DCMP_EQUAL );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ZFunc = D3DCMP_EQUAL;
#endif
		}
		else
		{
			if ( CurrentShadowState() )
			{
				SetRenderState( D3DRS_ZFUNC, (D3DCMPFUNC)CurrentShadowState()->m_DepthTestState.m_ZFunc );
#ifdef DEBUG_BOARD_STATE
				BoardState().m_DepthTestState.m_ZFunc = (D3DCMPFUNC)CurrentShadowState()->m_DepthTestState.m_ZFunc;
#endif
			}
		}
	}
}

void CTransitionTable::OverrideDepthEnable( bool bEnable, bool bDepthWriteEnable, bool bDepthTestEnable )
{
	if ( bEnable != m_CurrentState.m_bOverrideDepthEnable || 
		( bEnable && ( bDepthWriteEnable != m_CurrentState.m_OverrideZWriteEnable || bDepthTestEnable != m_CurrentState.m_OverrideZTestEnable ) ) )
	{
		m_CurrentState.m_bOverrideDepthEnable = bEnable;
		m_CurrentState.m_OverrideZWriteEnable = bDepthWriteEnable;
		m_CurrentState.m_OverrideZTestEnable = bDepthTestEnable;

		if ( m_CurrentState.m_bOverrideDepthEnable )
		{
			SetRenderState( D3DRS_ZENABLE, D3DZB_TRUE );
			SetRenderState( D3DRS_ZWRITEENABLE, m_CurrentState.m_OverrideZWriteEnable ? TRUE : FALSE );
			if ( !m_CurrentState.m_OverrideZTestEnable )
			{
				SetRenderState( D3DRS_ZFUNC, D3DCMP_ALWAYS );
			}
#if defined( _X360 )
			//SetRenderState( D3DRS_HIZENABLE, D3DHIZ_AUTOMATIC );
			//SetRenderState( D3DRS_HIZWRITEENABLE, m_CurrentState.m_OverrideZWriteEnable ? D3DHIZ_AUTOMATIC : D3DHIZ_DISABLE );
#endif
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ZEnable = D3DZB_TRUE;
			BoardState().m_DepthTestState.m_ZWriteEnable = m_CurrentState.m_OverrideZWriteEnable ? TRUE : FALSE;
			if ( !m_CurrentState.m_OverrideZTestEnable )
			{
				BoardState().m_DepthTestState.m_ZFunc = D3DCMP_ALWAYS;
			}
#endif
		}
		else
		{
			if ( CurrentShadowState() )
			{
				SetRenderState( D3DRS_ZENABLE, (D3DZBUFFERTYPE ) CurrentShadowState()->m_DepthTestState.m_ZEnable );
				SetRenderState( D3DRS_ZWRITEENABLE, CurrentShadowState()->m_DepthTestState.m_ZWriteEnable );
				SetRenderState( D3DRS_ZFUNC, CurrentShadowState()->m_DepthTestState.m_ZFunc );
#if defined( _X360 )
				//SetRenderState( D3DRS_HIZENABLE,      CurrentShadowState()->m_DepthTestState.m_ZEnable      ? D3DHIZ_AUTOMATIC : D3DHIZ_DISABLE );
				//SetRenderState( D3DRS_HIZWRITEENABLE, CurrentShadowState()->m_DepthTestState.m_ZWriteEnable ? D3DHIZ_AUTOMATIC : D3DHIZ_DISABLE );
#endif
#ifdef DEBUG_BOARD_STATE
				BoardState().m_DepthTestState.m_ZEnable = (D3DZBUFFERTYPE ) CurrentShadowState()->m_DepthTestState.m_ZEnable;
				BoardState().m_DepthTestState.m_ZWriteEnable = CurrentShadowState()->m_DepthTestState.m_ZWriteEnable;
				BoardState().m_DepthTestState.m_ZFunc = CurrentShadowState()->m_DepthTestState.m_ZFunc;
#endif
			}
		}
	}
}

void CTransitionTable::OverrideAlphaWriteEnable( bool bOverrideEnable, bool bAlphaWriteEnable )
{
	if ( bOverrideEnable != m_CurrentState.m_bOverrideAlphaWriteEnable ||
		( bOverrideEnable && ( bAlphaWriteEnable != m_CurrentState.m_bOverrideAlphaWriteEnable ) ) )
	{
		m_CurrentState.m_bOverrideAlphaWriteEnable = bOverrideEnable;
		m_CurrentState.m_bOverriddenAlphaWriteValue = bAlphaWriteEnable;

		DWORD dwSetValue = m_CurrentState.m_DepthTestState.m_ColorWriteEnable;
		if ( m_CurrentState.m_bOverrideAlphaWriteEnable )
		{			
			if( m_CurrentState.m_bOverriddenAlphaWriteValue )
			{
				dwSetValue |= D3DCOLORWRITEENABLE_ALPHA;
			}
			else
			{
				dwSetValue &= ~D3DCOLORWRITEENABLE_ALPHA;
			}
		}
		else
		{
			if ( CurrentShadowState() )
			{
				//probably being paranoid, but only copy the alpha flag from the shadow state
				dwSetValue &= ~D3DCOLORWRITEENABLE_ALPHA;
				dwSetValue |= CurrentShadowState()->m_DepthTestState.m_ColorWriteEnable & D3DCOLORWRITEENABLE_ALPHA;
			}
		}

		if( dwSetValue != m_CurrentState.m_DepthTestState.m_ColorWriteEnable )
		{
			m_CurrentState.m_DepthTestState.m_ColorWriteEnable = dwSetValue;
			SetRenderState( D3DRS_COLORWRITEENABLE, m_CurrentState.m_DepthTestState.m_ColorWriteEnable );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ColorWriteEnable = dwSetValue;
#endif
		}
	}
}

void CTransitionTable::OverrideColorWriteEnable( bool bOverrideEnable, bool bColorWriteEnable )
{
	if ( bOverrideEnable != m_CurrentState.m_bOverrideColorWriteEnable ||
		( bOverrideEnable && ( bColorWriteEnable != m_CurrentState.m_bOverriddenColorWriteValue ) ) )
	{
		m_CurrentState.m_bOverrideColorWriteEnable = bOverrideEnable;
		m_CurrentState.m_bOverriddenColorWriteValue = bColorWriteEnable;

		DWORD dwSetValue = m_CurrentState.m_DepthTestState.m_ColorWriteEnable;
		if ( m_CurrentState.m_bOverrideColorWriteEnable )
		{			
			if( m_CurrentState.m_bOverriddenColorWriteValue )
			{
				dwSetValue |= (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
			}
			else
			{
				dwSetValue &= ~(D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
			}
		}
		else
		{
			if ( CurrentShadowState() )
			{
				//probably being paranoid, but only copy the alpha flag from the shadow state
				dwSetValue &= ~(D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
				dwSetValue |= CurrentShadowState()->m_DepthTestState.m_ColorWriteEnable & (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
			}
		}

		if( dwSetValue != m_CurrentState.m_DepthTestState.m_ColorWriteEnable )
		{
			m_CurrentState.m_DepthTestState.m_ColorWriteEnable = dwSetValue;
			SetRenderState( D3DRS_COLORWRITEENABLE, m_CurrentState.m_DepthTestState.m_ColorWriteEnable );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ColorWriteEnable = dwSetValue;
#endif
		}
	}
}

void CTransitionTable::EnableLinearColorSpaceFrameBuffer( bool bEnable )
{
	if ( m_CurrentState.m_bLinearColorSpaceFrameBufferEnable != bEnable && CurrentShadowState() )
	{
		m_CurrentState.m_bLinearColorSpaceFrameBufferEnable = bEnable;
		ApplySRGBWriteEnable( *CurrentShadowState() );	
	}
}

//-----------------------------------------------------------------------------
// Perform state block overrides
//-----------------------------------------------------------------------------
void CTransitionTable::PerformShadowStateOverrides( )
{
	VPROF("CTransitionTable::PerformShadowStateOverrides");
	// Deal with funky overrides here, because the state blocks can't...

	if ( m_CurrentState.m_ForceDepthFuncEquals )
	{
		SetRenderState( D3DRS_ZFUNC, D3DCMP_EQUAL );
#ifdef DEBUG_BOARD_STATE
		BoardState().m_DepthTestState.m_ZFunc = D3DCMP_EQUAL;
#endif
	}

	if ( m_CurrentState.m_bOverrideDepthEnable )
	{
		SetRenderState( D3DRS_ZENABLE, D3DZB_TRUE );
		SetRenderState( D3DRS_ZWRITEENABLE, m_CurrentState.m_OverrideZWriteEnable ? TRUE : FALSE );
		if ( !m_CurrentState.m_OverrideZTestEnable )
		{
			SetRenderState( D3DRS_ZFUNC, D3DCMP_ALWAYS );
		}
#if defined( _X360 )
		//SetRenderState( D3DRS_HIZENABLE, D3DHIZ_AUTOMATIC );
		//SetRenderState( D3DRS_HIZWRITEENABLE, m_CurrentState.m_OverrideZWriteEnable ? D3DHIZ_AUTOMATIC : D3DHIZ_DISABLE );
#endif
#ifdef DEBUG_BOARD_STATE
		BoardState().m_DepthTestState.m_ZEnable = D3DZB_TRUE;
		BoardState().m_DepthTestState.m_ZWriteEnable = m_CurrentState.m_OverrideZWriteEnable ? TRUE : FALSE;
		if ( !m_CurrentState.m_OverrideZTestEnable )
		{
			BoardState().m_DepthTestState.m_ZFunc = D3DCMP_ALWAYS;
		}
#endif
	}

	if ( m_CurrentState.m_bOverrideAlphaWriteEnable )
	{
		DWORD dwSetValue = m_CurrentState.m_DepthTestState.m_ColorWriteEnable & ~D3DCOLORWRITEENABLE_ALPHA;
		dwSetValue |= m_CurrentState.m_bOverriddenAlphaWriteValue ? D3DCOLORWRITEENABLE_ALPHA : 0;
		if ( dwSetValue != m_CurrentState.m_DepthTestState.m_ColorWriteEnable )
		{
			m_CurrentState.m_DepthTestState.m_ColorWriteEnable = dwSetValue;
			SetRenderState( D3DRS_COLORWRITEENABLE, m_CurrentState.m_DepthTestState.m_ColorWriteEnable );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ColorWriteEnable = dwSetValue;
#endif
		}
	}

	if ( m_CurrentState.m_bOverrideColorWriteEnable )
	{
		DWORD dwSetValue = m_CurrentState.m_DepthTestState.m_ColorWriteEnable & ~(D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
		dwSetValue |= m_CurrentState.m_bOverriddenColorWriteValue ? (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE) : 0;
		if ( dwSetValue != m_CurrentState.m_DepthTestState.m_ColorWriteEnable )
		{
			m_CurrentState.m_DepthTestState.m_ColorWriteEnable = dwSetValue;
			SetRenderState( D3DRS_COLORWRITEENABLE, m_CurrentState.m_DepthTestState.m_ColorWriteEnable );
#ifdef DEBUG_BOARD_STATE
			BoardState().m_DepthTestState.m_ColorWriteEnable = dwSetValue;
#endif
		}
	}
}
