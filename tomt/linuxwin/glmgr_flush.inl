// BE VERY VERY CAREFUL what you do in these functions. They are extremely hot.
#include "metal/TomtPerf.h"

FORCEINLINE uint32 bitmix32(uint32 a)
{
	a -= (a<<6);
	a ^= (a<<4);
	a ^= (a>>15);
	return a;
}

#ifndef OSX

FORCEINLINE GLuint GLMContext::FindSamplerObject( const GLMTexSamplingParams &desiredParams )
{
	int h = bitmix32( desiredParams.m_bits + desiredParams.m_borderColor ) & ( cSamplerObjectHashSize - 1 );
	while ( ( m_samplerObjectHash[h].m_params.m_bits != desiredParams.m_bits ) || ( m_samplerObjectHash[h].m_params.m_borderColor != desiredParams.m_borderColor ) )
	{
		if ( !m_samplerObjectHash[h].m_params.m_packed.m_isValid )
			break;
		if ( ++h >= cSamplerObjectHashSize )
			h = 0;
	}

	if ( !m_samplerObjectHash[h].m_params.m_packed.m_isValid )
	{
		GLMTexSamplingParams &hashParams = m_samplerObjectHash[h].m_params;
		hashParams = desiredParams;
		if ( ++m_nSamplerObjectHashNumEntries == cSamplerObjectHashSize )
		{
			Error( "Sampler object hash is full, increase cSamplerObjectHashSize" );
		}
	}

	return m_samplerObjectHash[h].m_samplerObject;
}

#endif // !OSX

FORCEINLINE MTL::VertexFormat TomtGLToMTLVertexFormat( GLenum datatype, GLuint nCompCount, GLboolean normalized )
{
	switch ( datatype )
	{
	case GL_FLOAT:
		switch ( nCompCount )
		{
		case 1: return MTL::VertexFormatFloat;
		case 2: return MTL::VertexFormatFloat2;
		case 3: return MTL::VertexFormatFloat3;
		case 4: return MTL::VertexFormatFloat4;
		default: return MTL::VertexFormatInvalid;
		}
	case GL_HALF_FLOAT:
		switch ( nCompCount )
		{
		case 2: return MTL::VertexFormatHalf2;
		case 4: return MTL::VertexFormatHalf4;
		default: return MTL::VertexFormatInvalid;
		}
	case GL_UNSIGNED_BYTE:
		if ( nCompCount == 4 )
			return normalized ? MTL::VertexFormatUChar4Normalized : MTL::VertexFormatUChar4;
		return MTL::VertexFormatInvalid;
	case GL_BYTE:
		if ( nCompCount == 4 )
			return normalized ? MTL::VertexFormatChar4Normalized : MTL::VertexFormatChar4;
		return MTL::VertexFormatInvalid;
	case GL_SHORT:
		if ( nCompCount == 2 )
			return normalized ? MTL::VertexFormatShort2Normalized : MTL::VertexFormatShort2;
		if ( nCompCount == 4 )
			return normalized ? MTL::VertexFormatShort4Normalized : MTL::VertexFormatShort4;
		return MTL::VertexFormatInvalid;
	case GL_UNSIGNED_SHORT:
		if ( nCompCount == 2 )
			return normalized ? MTL::VertexFormatUShort2Normalized : MTL::VertexFormatUShort2;
		if ( nCompCount == 4 )
			return normalized ? MTL::VertexFormatUShort4Normalized : MTL::VertexFormatUShort4;
		return MTL::VertexFormatInvalid;
	case GL_INT:
		if ( nCompCount == 1 ) return MTL::VertexFormatInt;
		if ( nCompCount == 2 ) return MTL::VertexFormatInt2;
		if ( nCompCount == 3 ) return MTL::VertexFormatInt3;
		if ( nCompCount == 4 ) return MTL::VertexFormatInt4;
		return MTL::VertexFormatInvalid;
	default:
		return MTL::VertexFormatInvalid;
	}
}

FORCEINLINE uint32 TomtColorWriteMask( const GLColorMaskSingle_t &m )
{
	uint32 mask = MTL::ColorWriteMaskNone;
	if ( m.r ) mask |= MTL::ColorWriteMaskRed;
	if ( m.g ) mask |= MTL::ColorWriteMaskGreen;
	if ( m.b ) mask |= MTL::ColorWriteMaskBlue;
	if ( m.a ) mask |= MTL::ColorWriteMaskAlpha;
	return mask;
}

// BE VERY CAREFUL WHAT YOU DO IN HERE. This is called on every batch.
FORCEINLINE void GLMContext::FlushDrawStates( uint nStartIndex, uint nEndIndex, uint nBaseVertex )
{
	TomtPerfScopeTimer flushTimer( g_tomtPerf.flushCpuUs );
	Assert( m_drawingLang == kGLMMSL );
	Assert( ( m_drawingFBO == m_boundDrawFBO ) && ( m_drawingFBO == m_boundReadFBO ) );
	Assert( m_pDevice->m_pVertDecl );

	GL_BATCH_PERF( m_FlushStats.m_nTotalBatchFlushes++; )

	Assert( m_drawingProgram[ kGLMVertexProgram ] );
	Assert( m_drawingProgram[ kGLMFragmentProgram ] );
	Assert( ( m_drawingProgram[kGLMVertexProgram]->m_type == kGLMVertexProgram ) && ( m_drawingProgram[kGLMFragmentProgram]->m_type == kGLMFragmentProgram ) );
	Assert( m_drawingProgram[ kGLMVertexProgram ]->m_bTranslatedProgram && m_drawingProgram[ kGLMFragmentProgram ]->m_bTranslatedProgram );

	const bool wantSRGBWrite = m_caps.m_hasGammaWrites ? ( m_BlendEnableSRGB.GetData().enable != 0 ) : m_FakeBlendEnableSRGB;
	static uint32 s_srgbLogFrame = 0xFFFFFFFF;
	static uint32 s_srgbLogCount = 0;
	extern ConVar tomt_log_srgb;
	const bool logSRGB = tomt_log_srgb.GetBool();
	if ( logSRGB && m_nCurFrame != s_srgbLogFrame )
	{
		s_srgbLogFrame = m_nCurFrame;
		s_srgbLogCount = 0;
	}
	if ( m_drawingFBO && m_drawingFBO->m_name )
	{
		m_drawingFBO->m_bSRGBViewsDirty = false;
		const bool wantSRGB = wantSRGBWrite;
		if ( logSRGB && m_nCurFrame == s_srgbLogFrame && s_srgbLogCount < 64 )
		{
			const char *fsName = m_drawingProgram[kGLMFragmentProgram] ? m_drawingProgram[kGLMFragmentProgram]->m_shaderName : "?";
			if ( !fsName || !strstr( fsName, "depthwrite" ) )
			{
				auto *att0 = m_drawingFBO->m_name->colorAttachments()->object( 0 );
				MTL::Texture *t0 = att0 ? att0->texture() : nullptr;
				const int fmt0 = t0 ? static_cast<int>( t0->pixelFormat() ) : 0;
				const bool hasParent = t0 && t0->parentTexture() != nullptr;
				const bool hasPFV = t0 && ( ( t0->usage() & MTL::TextureUsagePixelFormatView ) != 0 );
				const int wantInt = wantSRGBWrite ? 1 : 0;
				const int blendInt = m_BlendEnable.GetData().enable ? 1 : 0;

				// Extract base shader name (skip "ps-file " prefix and stop at space) so combos don't flood the cap.
				char baseName[64] = "?";
				if ( fsName )
				{
					const char *p = strstr( fsName, "ps-file " );
					p = p ? ( p + 8 ) : fsName;
					size_t len = 0;
					while ( p[len] && p[len] != ' ' && len < sizeof( baseName ) - 1 )
					{
						baseName[len] = p[len];
						++len;
					}
					baseName[len] = '\0';
				}

				static uint32 s_seenFrame = 0xFFFFFFFF;
				struct TomtSRGBSeen { char name[64]; int want; int fmt0; int blend; };
				static TomtSRGBSeen s_seen[64];
				static uint32 s_seenCount = 0;
				if ( s_seenFrame != m_nCurFrame )
				{
					s_seenFrame = m_nCurFrame;
					s_seenCount = 0;
				}
				bool alreadySeen = false;
				for ( uint32 k = 0; k < s_seenCount; ++k )
				{
					if ( s_seen[k].want == wantInt && s_seen[k].fmt0 == fmt0 && s_seen[k].blend == blendInt && strcmp( s_seen[k].name, baseName ) == 0 )
					{
						alreadySeen = true;
						break;
					}
				}
				if ( !alreadySeen && s_seenCount < 64 )
				{
					TomtSRGBSeen &entry = s_seen[s_seenCount++];
					Q_strncpy( entry.name, baseName, sizeof( entry.name ) - 1 );
					entry.name[sizeof( entry.name ) - 1] = '\0';
					entry.want = wantInt;
					entry.fmt0 = fmt0;
					entry.blend = blendInt;
					Msg( "TOMT SRGB [%u]: fs=%s wantSRGB=%d fmt0=%d parent=%d pfv=%d blend=%d\n",
						s_srgbLogCount++, baseName, wantInt, fmt0, hasParent ? 1 : 0, hasPFV ? 1 : 0, blendInt );
				}
			}
		}
		for ( unsigned i = 0; i < 4; ++i )
		{
			auto *att = m_drawingFBO->m_name->colorAttachments()->object( i );
			MTL::Texture *tex = att->texture();
			if ( !tex )
				continue;
			const MTL::PixelFormat curFmt = tex->pixelFormat();
			const bool isSRGB = ( curFmt == MTL::PixelFormatBGRA8Unorm_sRGB || curFmt == MTL::PixelFormatRGBA8Unorm_sRGB );
			if ( isSRGB && !wantSRGB )
			{
				MTL::Texture *resTex = att->resolveTexture();
				const bool hasPFV = ( tex->usage() & MTL::TextureUsagePixelFormatView ) != 0;
				const bool resHasPFV = !resTex || ( ( resTex->usage() & MTL::TextureUsagePixelFormatView ) != 0 );
				if ( !hasPFV || !resHasPFV )
					continue;
				if ( m_pCurrentEncoder ) ++g_tomtPerf.srgbBreaks;
				EndRenderPass();
				extern MTL::Texture *TomtGetTexSRGBView( MTL::Texture *tex, bool wantSRGB );
				const NS::UInteger level = att->level();
				const NS::UInteger slice = att->slice();
				MTL::Texture *linearView = TomtGetTexSRGBView( tex, false );
				if ( linearView && linearView != tex )
				{
					att->setTexture( linearView );
					att->setLevel( level );
					att->setSlice( slice );
				}
				if ( resTex && ( resTex->pixelFormat() == MTL::PixelFormatBGRA8Unorm_sRGB || resTex->pixelFormat() == MTL::PixelFormatRGBA8Unorm_sRGB ) )
				{
					MTL::Texture *resLinearView = TomtGetTexSRGBView( resTex, false );
					if ( resLinearView && resLinearView != resTex )
						att->setResolveTexture( resLinearView );
				}
			}
			else if ( !isSRGB && wantSRGB )
			{
				MTL::Texture *parent = tex->parentTexture();
				if ( parent && ( parent->pixelFormat() == MTL::PixelFormatBGRA8Unorm_sRGB || parent->pixelFormat() == MTL::PixelFormatRGBA8Unorm_sRGB ) )
				{
					if ( m_pCurrentEncoder ) ++g_tomtPerf.srgbBreaks;
					EndRenderPass();
					const NS::UInteger level = att->level();
					const NS::UInteger slice = att->slice();
					att->setTexture( parent );
					att->setLevel( level );
					att->setSlice( slice );
					if ( MTL::Texture *resTex = att->resolveTexture() )
					{
						if ( MTL::Texture *resParent = resTex->parentTexture() )
							att->setResolveTexture( resParent );
					}
				}
			}
		}
	}

	float srgbWriteMode = 0.0f;
	int clipEnableMask = 0;

	MTL::RenderCommandEncoder *encoder = BeginRenderPass();
	if ( !encoder )
		goto flush_error_exit;

	if ( m_bDirtyPrograms )
	{
		m_bDirtyPrograms = false;

		CGLMShaderPair *pNewPair = m_pairCache->SelectShaderPair( m_drawingProgram[ kGLMVertexProgram ], m_drawingProgram[ kGLMFragmentProgram ], 0 );

		if ( pNewPair != m_pBoundPair )
		{
			if ( !pNewPair->m_valid && !pNewPair->ValidateProgramPair() )
				goto flush_error_exit;

			GL_BATCH_PERF( m_FlushStats.m_nTotalProgramPairChanges++; )

			if ( !m_pBoundPair )
			{
				GL_BATCH_PERF( m_FlushStats.m_nNewPS++; )
				GL_BATCH_PERF( m_FlushStats.m_nNewVS++; )
			}
			else
			{
				GL_BATCH_PERF( if ( pNewPair->m_fragmentProg != m_pBoundPair->m_fragmentProg ) m_FlushStats.m_nNewPS++; )
				GL_BATCH_PERF( if ( pNewPair->m_vertexProg != m_pBoundPair->m_vertexProg ) m_FlushStats.m_nNewVS++; )
			}

			m_pBoundPair = pNewPair;
			m_pCurrentPipeline = nullptr;
			m_fragDataMask = pNewPair->m_fragmentProg->m_fragDataMask;
		}
	}

	if ( !m_pBoundPair || !m_pBoundPair->m_valid )
		goto flush_error_exit;

	Assert( m_ViewportBox.GetData().width == (int)( m_ViewportBox.GetData().widthheight & 0xFFFF ) );
	Assert( m_ViewportBox.GetData().height == (int)( m_ViewportBox.GetData().widthheight >> 16 ) );
	m_pBoundPair->UpdateScreenUniform( m_ViewportBox.GetData().widthheight );

	// Reuse attachment metadata cached once in BeginRenderPass() (zero Obj-C calls per draw).
	{
		TomtPipelineKey key = {};
		key.sampleCount = m_passSampleCount;
		key.depthFormat = m_passDepthFormat;
		key.stencilFormat = m_passStencilFormat;
		const uint32 colorWriteMask = TomtColorWriteMask( m_ColorMaskSingle.GetData() );
		for ( unsigned i = 0; i < 4; ++i )
		{
			key.colorFormats[i] = m_passColorFormats[i];
			key.colorWriteMasks[i] = colorWriteMask;
		}

		const bool att0IsLinear = ( m_passColorFormats[0] == MTL::PixelFormatBGRA8Unorm || m_passColorFormats[0] == MTL::PixelFormatRGBA8Unorm );
		if ( wantSRGBWrite && att0IsLinear )
			srgbWriteMode = 1.0f;

		key.blendEnable = m_BlendEnable.GetData().enable != 0;
		key.blendSrcFactor = m_BlendFactor.GetData().srcfactor;
		key.blendDstFactor = m_BlendFactor.GetData().dstfactor;
		key.blendEquation = m_BlendEquation.GetData().equation;
		key.alphaToCoverage = m_AlphaToCoverageEnable.GetData().enable != 0;
		key.alphaTestEnable = m_AlphaTestEnable.GetData().enable != 0;

		// Use programmable linear-space sRGB blending in the fragment shader (buffer(19) >= 2.0)
		// for standard GL_FUNC_ADD modes on linear views so soft alpha halos match hardware sRGB blend
		// without splitting the render pass or recompiling shaders.
		if ( srgbWriteMode == 1.0f && key.blendEnable && key.blendEquation == GL_FUNC_ADD )
		{
			if ( key.blendSrcFactor == GL_SRC_ALPHA && key.blendDstFactor == GL_ONE_MINUS_SRC_ALPHA )
				srgbWriteMode = 2.0f;
			else if ( key.blendSrcFactor == GL_SRC_ALPHA && key.blendDstFactor == GL_ONE )
				srgbWriteMode = 3.0f;
			else if ( key.blendSrcFactor == GL_ONE && key.blendDstFactor == GL_ONE )
				srgbWriteMode = 4.0f;
			else if ( key.blendSrcFactor == GL_ONE && key.blendDstFactor == GL_ONE_MINUS_SRC_ALPHA )
				srgbWriteMode = 5.0f;
			if ( srgbWriteMode >= 2.0f )
				key.blendEnable = false;
		}
		key.srgbFetch = ( srgbWriteMode > 0.5f );
		GLClipPlaneEnable_t clipEn0 = {}, clipEn1 = {};
		m_ClipPlaneEnable.ReadIndex( &clipEn0, 0, 0 );
		m_ClipPlaneEnable.ReadIndex( &clipEn1, 1, 0 );
		clipEnableMask = ( clipEn0.enable ? 1 : 0 ) | ( clipEn1.enable ? 2 : 0 );
		key.clipPlanesEnable = ( clipEnableMask != 0 );

		IDirect3DVertexDeclaration9 *pVertDecl = m_pDevice->m_pVertDecl;
		unsigned char *pVertexShaderAttribMap = m_pDevice->m_vertexShader->m_vtxAttribMap;
		const uint8 *pVertexAttribDescToStreamIndex = pVertDecl->m_VertexAttribDescToStreamIndex;
		const int nMaxVertexAttributesToCheck = MIN( m_drawingProgram[ kGLMVertexProgram ]->m_maxVertexAttrs, 16 );
		bool streamUsed[4] = { false, false, false, false };

		for ( int nIndex = 0; nIndex < nMaxVertexAttributesToCheck; ++nIndex )
		{
			const uint8 vertexShaderAttrib = pVertexShaderAttribMap[nIndex];
			const uint nDeclIndex = pVertexAttribDescToStreamIndex[vertexShaderAttrib];
			if ( nDeclIndex == 0xFF )
				continue;

			const D3DVERTEXELEMENT9_GL *pDeclElem = &pVertDecl->m_elements[nDeclIndex];
			const uint nStreamIndex = pDeclElem->m_dxdecl.Stream;
			if ( nStreamIndex >= 4 )
				continue;

			CGLMBuffer *pBuf = m_pDevice->m_vtx_buffers[nStreamIndex];
			if ( !pBuf || pBuf == m_pDevice->m_pDummy_vtx_buffer || !pBuf->GetHandle() )
				continue;

			const D3DStreamDesc *pStream = &m_pDevice->m_streams[nStreamIndex];
			const MTL::VertexFormat fmt = TomtGLToMTLVertexFormat(
				pDeclElem->m_gldecl.m_datatype,
				pDeclElem->m_gldecl.m_nCompCount,
				pDeclElem->m_gldecl.m_normalized );
			if ( fmt == MTL::VertexFormatInvalid )
				continue;

			key.vertexAttrFormat[nIndex] = static_cast<uint32>( fmt );
			key.vertexAttrOffset[nIndex] = pDeclElem->m_gldecl.m_offset;
			key.vertexAttrBuffer[nIndex] = static_cast<uint8>( nStreamIndex );
			key.vertexStride[nStreamIndex] = pStream->m_stride;
			streamUsed[nStreamIndex] = true;
		}

		MTL::RenderPipelineState *pipeline = m_pBoundPair->GetOrCreatePipelineState( key );
		if ( !pipeline )
			goto flush_error_exit;

		++g_tomtPerf.draws;
		if ( pipeline != m_pCurrentPipeline )
		{
			encoder->setRenderPipelineState( pipeline );
			m_pCurrentPipeline = pipeline;
			++g_tomtPerf.pipeBinds;
		}
		else
		{
			++g_tomtPerf.pipeSkips;
		}

		for ( uint s = 0; s < 4; ++s )
		{
			if ( !streamUsed[s] )
				continue;
			CGLMBuffer *pBuf = m_pDevice->m_vtx_buffers[s];
			const D3DStreamDesc *pStream = &m_pDevice->m_streams[s];
			NS::UInteger offset = pStream->m_offset;
			if ( pBuf->m_bUsingPersistentBuffer )
				offset += pBuf->m_nPersistentBufferStartOffset;
			MTL::Buffer *handle = pBuf->GetHandle();
			if ( m_lastVertexBuffers[s] != handle || m_lastVertexBufferOffsets[s] != offset )
			{
				encoder->setVertexBuffer( handle, offset, s );
				m_lastVertexBuffers[s] = handle;
				m_lastVertexBufferOffsets[s] = offset;
			}
		}
	}

	// Upload shader constants to the fixed Metal buffer slots expected by Tomt::TranslateShaderToMetal.
	{
		GLMProgramParamsF &vsFloatParams = m_programParamsF[kGLMVertexProgram];
		const int vsNonBoneCount = MIN( MAX( m_drawingProgram[kGLMVertexProgram]->m_descs[kGLMMSL].m_highWater, 1 ), kGLMProgramParamFloat4Limit );
		if ( !m_bVSFloatUploaded || m_lastVSFloatRevision != vsFloatParams.m_revision || m_lastVSFloatCount < vsNonBoneCount )
		{
			encoder->setVertexBytes( &vsFloatParams.m_values[0][0], vsNonBoneCount * 4 * sizeof( float ), 16 );
			m_bVSFloatUploaded = true;
			m_lastVSFloatRevision = vsFloatParams.m_revision;
			m_lastVSFloatCount = vsNonBoneCount;
		}

		if ( m_bUseBoneUniformBuffers )
		{
			const int boneCount = MIN( m_drawingProgram[kGLMVertexProgram]->m_descs[kGLMMSL].m_VSHighWaterBone,
				( DXABSTRACT_VS_LAST_BONE_SLOT + 1 ) - DXABSTRACT_VS_FIRST_BONE_SLOT );
			if ( boneCount > 0 && ( !m_bVSBoneUploaded || m_lastVSBoneRevision != vsFloatParams.m_revision || m_lastVSBoneCount < boneCount ) )
			{
				encoder->setVertexBytes( &vsFloatParams.m_values[DXABSTRACT_VS_FIRST_BONE_SLOT][0],
					boneCount * 4 * sizeof( float ), 17 );
				m_bVSBoneUploaded = true;
				m_lastVSBoneRevision = vsFloatParams.m_revision;
				m_lastVSBoneCount = boneCount;
			}
		}

		const uint32 screenWidthHeight = m_ViewportBox.GetData().widthheight;
		if ( !m_bScreenUniformUploaded || m_lastScreenWidthHeight != screenWidthHeight )
		{
			encoder->setVertexBytes( m_pBoundPair->m_screenUniform, 4 * sizeof( float ), 18 );
			m_bScreenUniformUploaded = true;
			m_lastScreenWidthHeight = screenWidthHeight;
		}

		struct TomtScalarRegisters
		{
			int i[16];
			int b[16];
		};
		GLMProgramParamsB &vsBoolParams = m_programParamsB[kGLMVertexProgram];
		GLMProgramParamsI &vsIntParams = m_programParamsI[kGLMVertexProgram];
		if ( !m_bVSScalarUploaded || m_lastVSScalarBRevision != vsBoolParams.m_revision || m_lastVSScalarIRevision != vsIntParams.m_revision )
		{
			TomtScalarRegisters vsScalars = {};
			for ( int k = 0; k < 16; ++k )
			{
				vsScalars.i[k] = vsIntParams.m_values[k][0];
				vsScalars.b[k] = vsBoolParams.m_values[k];
			}
			encoder->setVertexBytes( &vsScalars, sizeof( vsScalars ), 20 );
			m_bVSScalarUploaded = true;
			m_lastVSScalarBRevision = vsBoolParams.m_revision;
			m_lastVSScalarIRevision = vsIntParams.m_revision;
		}

		if ( clipEnableMask != 0 )
		{
			TomtClipPlanesState clipPlanes = {};
			clipPlanes.enableMask = clipEnableMask;
			if ( clipEnableMask & 1 )
			{
				GLClipPlaneEquation_t eq = {};
				m_ClipPlaneEquation.ReadIndex( &eq, 0, 0 );
				clipPlanes.plane[0][0] = eq.x;
				clipPlanes.plane[0][1] = eq.y;
				clipPlanes.plane[0][2] = eq.z;
				clipPlanes.plane[0][3] = eq.w;
			}
			if ( clipEnableMask & 2 )
			{
				GLClipPlaneEquation_t eq = {};
				m_ClipPlaneEquation.ReadIndex( &eq, 1, 0 );
				clipPlanes.plane[1][0] = eq.x;
				clipPlanes.plane[1][1] = eq.y;
				clipPlanes.plane[1][2] = eq.z;
				clipPlanes.plane[1][3] = eq.w;
			}
			if ( !m_bClipPlanesUploaded || memcmp( &m_lastClipPlanes, &clipPlanes, sizeof( clipPlanes ) ) != 0 )
			{
				encoder->setVertexBytes( &clipPlanes, sizeof( clipPlanes ), 21 );
				m_bClipPlanesUploaded = true;
				m_lastClipPlanes = clipPlanes;
			}
		}

		GLMProgramParamsF &psFloatParams = m_programParamsF[kGLMFragmentProgram];
		const int psCount = MIN( MAX( m_drawingProgram[kGLMFragmentProgram]->m_descs[kGLMMSL].m_highWater, 1 ), kGLMProgramParamFloat4Limit );
		if ( !m_bPSFloatUploaded || m_lastPSFloatRevision != psFloatParams.m_revision || m_lastPSFloatCount < psCount )
		{
			encoder->setFragmentBytes( &psFloatParams.m_values[0][0], psCount * 4 * sizeof( float ), 16 );
			m_bPSFloatUploaded = true;
			m_lastPSFloatRevision = psFloatParams.m_revision;
			m_lastPSFloatCount = psCount;
		}

		if ( !m_bSrgbWriteUploaded || m_lastSrgbWrite != srgbWriteMode )
		{
			encoder->setFragmentBytes( &srgbWriteMode, sizeof( float ), 19 );
			m_bSrgbWriteUploaded = true;
			m_lastSrgbWrite = srgbWriteMode;
		}

		GLMProgramParamsB &psBoolParams = m_programParamsB[kGLMFragmentProgram];
		GLMProgramParamsI &psIntParams = m_programParamsI[kGLMFragmentProgram];
		if ( !m_bPSScalarUploaded || m_lastPSScalarBRevision != psBoolParams.m_revision || m_lastPSScalarIRevision != psIntParams.m_revision )
		{
			TomtScalarRegisters psScalars = {};
			for ( int k = 0; k < 16; ++k )
			{
				psScalars.i[k] = psIntParams.m_values[k][0];
				psScalars.b[k] = psBoolParams.m_values[k];
			}
			encoder->setFragmentBytes( &psScalars, sizeof( psScalars ), 20 );
			m_bPSScalarUploaded = true;
			m_lastPSScalarBRevision = psBoolParams.m_revision;
			m_lastPSScalarIRevision = psIntParams.m_revision;
		}

		TomtAlphaTestState alphaTest = {
			m_AlphaTestEnable.GetData().enable ? 1 : 0,
			static_cast<int>( m_AlphaTestFunc.GetData().func ),
			m_AlphaTestFunc.GetData().ref,
			0.0f
		};
		if ( !m_bAlphaTestUploaded ||
			m_lastAlphaTest.enable != alphaTest.enable ||
			m_lastAlphaTest.func != alphaTest.func ||
			m_lastAlphaTest.ref != alphaTest.ref )
		{
			encoder->setFragmentBytes( &alphaTest, sizeof( alphaTest ), 21 );
			m_bAlphaTestUploaded = true;
			m_lastAlphaTest = alphaTest;
		}

		m_programParamsF[kGLMVertexProgram].m_firstDirtySlotNonBone = 256;
		m_programParamsF[kGLMVertexProgram].m_dirtySlotHighWaterNonBone = 0;
		m_programParamsF[kGLMVertexProgram].m_dirtySlotHighWaterBone = 0;
		m_programParamsF[kGLMFragmentProgram].m_firstDirtySlotNonBone = 256;
		m_programParamsF[kGLMFragmentProgram].m_dirtySlotHighWaterNonBone = 0;
		m_programParamsB[kGLMVertexProgram].m_dirtySlotCount = 0;
		m_programParamsB[kGLMFragmentProgram].m_dirtySlotCount = 0;
		m_programParamsI[kGLMVertexProgram].m_dirtySlotCount = 0;
	}

	// Bind textures and sampler states.
	{
		uint activeSamplers = m_drawingProgram[kGLMFragmentProgram]->m_samplerMask & ( ( 1u << GLM_SAMPLER_COUNT ) - 1u );
		while ( activeSamplers )
		{
			const uint s = static_cast<uint>( __builtin_ctz( activeSamplers ) );
			activeSamplers &= activeSamplers - 1u;
			CGLMTex *pTex = m_samplers[s].m_pBoundTex;
			if ( pTex && pTex->m_texName )
			{
				extern MTL::Texture *TomtGetTexSRGBView( MTL::Texture *tex, bool wantSRGB );
				extern MTL::Texture *TomtGetTexView( MTL::Texture *tex, bool wantSRGB, int minMip, int maxMip );
				const bool wantSRGBTex = ( m_samplers[s].m_samp.m_packed.m_srgb != 0 );
				const int minMip = pTex->m_minActiveMip;
				const int maxMip = pTex->m_maxActiveMip;
				TomtTextureSlotCache &texCache = m_textureSlotCache[s];
				MTL::Texture *baseTex = pTex->m_texName;
				if ( logSRGB && tomt_log_srgb.GetInt() >= 2 )
				{
					static char s_seenTex[256][64];
					static uint32 s_seenTexCount = 0;
					const char *fsRaw = m_drawingProgram[kGLMFragmentProgram] ? m_drawingProgram[kGLMFragmentProgram]->m_shaderName : "?";
					char fsBase[48] = "?";
					if ( fsRaw )
					{
						const char *p = strstr( fsRaw, "ps-file " );
						p = p ? ( p + 8 ) : fsRaw;
						size_t len = 0;
						while ( p[len] && p[len] != ' ' && len < sizeof( fsBase ) - 1 )
						{
							fsBase[len] = p[len];
							++len;
						}
						fsBase[len] = '\0';
					}
					const char *label = pTex->m_debugLabel ? pTex->m_debugLabel : "?";
					char key[64];
					Q_snprintf( key, sizeof( key ), "%s:%s:%d:%d", fsBase, label, (int)s, wantSRGBTex ? 1 : 0 );
					bool seen = false;
					for ( uint32 k = 0; k < s_seenTexCount; ++k )
					{
						if ( strcmp( s_seenTex[k], key ) == 0 )
						{
							seen = true;
							break;
						}
					}
					if ( !seen && s_seenTexCount < 256 )
					{
						Q_strncpy( s_seenTex[s_seenTexCount++], key, sizeof( s_seenTex[0] ) - 1 );
						MTL::Texture *v = TomtGetTexSRGBView( baseTex, wantSRGBTex );
						Msg( "TOMT TEXBIND [%u]: fs=%s s=%d label=%s baseFmt=%d flags=%u wantSRGB=%d viewFmt=%d\n",
							s_seenTexCount - 1, fsBase, (int)s, label, (int)baseTex->pixelFormat(),
							(unsigned)pTex->m_layout->m_key.m_texFlags, wantSRGBTex ? 1 : 0,
							v ? (int)v->pixelFormat() : 0 );
					}
				}
				MTL::Texture *bindTex;
				if ( texCache.base == baseTex && texCache.srgb == wantSRGBTex &&
					 texCache.minMip == minMip && texCache.maxMip == maxMip && texCache.view )
				{
					bindTex = texCache.view;
				}
				else
				{
					bindTex = TomtGetTexView( baseTex, wantSRGBTex, minMip, maxMip );
					texCache.base = baseTex;
					texCache.srgb = wantSRGBTex;
					texCache.minMip = minMip;
					texCache.maxMip = maxMip;
					texCache.view = bindTex;
				}
				if ( m_lastFragmentTextures[s] != bindTex )
				{
					encoder->setFragmentTexture( bindTex, s );
					m_lastFragmentTextures[s] = bindTex;
				}
				TomtSamplerSlotCache &samplerCache = m_samplerSlotCache[s];
				GLMTexSamplingParams &sampParams = m_samplers[s].m_samp;
				MTL::SamplerState *samp;
				if ( samplerCache.paramsValid && samplerCache.params == sampParams )
				{
					samp = samplerCache.state;
				}
				else
				{
					samp = GetOrCreateSamplerState( sampParams );
					samplerCache.state = samp;
					samplerCache.params = sampParams;
					samplerCache.paramsValid = ( samp != nullptr );
				}
				if ( samp && m_lastFragmentSamplers[s] != samp )
				{
					encoder->setFragmentSamplerState( samp, s );
					m_lastFragmentSamplers[s] = samp;
				}
			}
		}
		m_nNumDirtySamplers = 0;
	}

	// Push dynamic rasterizer, depth-stencil, and blend states only when changed.
	{
		const GLViewportBox_t &vp = m_ViewportBox.GetData();
		const GLViewportDepthRange_t &dr = m_ViewportDepthRange.GetData();
		const double vpW = static_cast<double>( MAX( vp.width, 1 ) );
		const double vpH = static_cast<double>( MAX( vp.height, 1 ) );
		if ( !m_bViewportValid ||
			m_lastViewportX != static_cast<double>( vp.x ) || m_lastViewportY != static_cast<double>( vp.y ) ||
			m_lastViewportW != vpW || m_lastViewportH != vpH ||
			m_lastViewportNear != dr.flNear || m_lastViewportFar != dr.flFar )
		{
			MTL::Viewport mtlVP = {
				static_cast<double>( vp.x ),
				static_cast<double>( vp.y ),
				vpW,
				vpH,
				dr.flNear,
				dr.flFar
			};
			encoder->setViewport( mtlVP );
			m_bViewportValid = true;
			m_lastViewportX = static_cast<double>( vp.x );
			m_lastViewportY = static_cast<double>( vp.y );
			m_lastViewportW = vpW;
			m_lastViewportH = vpH;
			m_lastViewportNear = dr.flNear;
			m_lastViewportFar = dr.flFar;
		}

		if ( m_ScissorEnable.GetData().enable )
		{
			const GLScissorBox_t &sc = m_ScissorBox.GetData();
			NS::UInteger rtWidth = m_passRTWidth ? m_passRTWidth : static_cast<NS::UInteger>( MAX( vp.width, 1 ) );
			NS::UInteger rtHeight = m_passRTHeight ? m_passRTHeight : static_cast<NS::UInteger>( MAX( vp.height, 1 ) );
			NS::UInteger sx = static_cast<NS::UInteger>( MAX( sc.x, 0 ) );
			NS::UInteger sy = static_cast<NS::UInteger>( MAX( sc.y, 0 ) );
			NS::UInteger sw = static_cast<NS::UInteger>( MAX( sc.width, 0 ) );
			NS::UInteger sh = static_cast<NS::UInteger>( MAX( sc.height, 0 ) );
			if ( sx > rtWidth ) sx = rtWidth;
			if ( sy > rtHeight ) sy = rtHeight;
			if ( sx + sw > rtWidth ) sw = rtWidth - sx;
			if ( sy + sh > rtHeight ) sh = rtHeight - sy;
			if ( !m_bScissorValid || m_lastScissorX != sx || m_lastScissorY != sy || m_lastScissorW != sw || m_lastScissorH != sh )
			{
				MTL::ScissorRect rect = { sx, sy, sw, sh };
				encoder->setScissorRect( rect );
				m_bScissorValid = true;
				m_lastScissorX = sx;
				m_lastScissorY = sy;
				m_lastScissorW = sw;
				m_lastScissorH = sh;
			}
		}

		const bool cullEnabled = m_CullFaceEnable.GetData().enable != 0;
		const MTL::CullMode cullMode = cullEnabled ? MTL::CullModeBack : MTL::CullModeNone;
		if ( !m_bCullModeValid || m_lastCullMode != cullMode )
		{
			encoder->setCullMode( cullMode );
			m_bCullModeValid = true;
			m_lastCullMode = cullMode;
		}
		if ( cullEnabled )
		{
			// Tomt::TranslateShaderToMetal strips ToGL's OpenGL Y-flip (vTempPos.y = -vTempPos.y),
			// which inverts screen-space triangle winding relative to m_CullFrontFace.
			const MTL::Winding winding = m_CullFrontFace.GetData().value == GL_CW ? MTL::WindingCounterClockwise : MTL::WindingClockwise;
			if ( !m_bWindingValid || m_lastWinding != winding )
			{
				encoder->setFrontFacingWinding( winding );
				m_bWindingValid = true;
				m_lastWinding = winding;
			}
		}

		const MTL::TriangleFillMode fillMode = m_PolygonMode.GetData().values[0] == GL_LINE ? MTL::TriangleFillModeLines : MTL::TriangleFillModeFill;
		if ( !m_bFillModeValid || m_lastFillMode != fillMode )
		{
			encoder->setTriangleFillMode( fillMode );
			m_bFillModeValid = true;
			m_lastFillMode = fillMode;
		}

		const GLDepthBias_t &depthBias = m_DepthBias.GetData();
		if ( !m_bDepthBiasValid || m_lastDepthBiasUnits != depthBias.units || m_lastDepthBiasFactor != depthBias.factor )
		{
			encoder->setDepthBias( depthBias.units, depthBias.factor, 0.0f );
			m_bDepthBiasValid = true;
			m_lastDepthBiasUnits = depthBias.units;
			m_lastDepthBiasFactor = depthBias.factor;
		}

		if ( MTL::DepthStencilState *ds = GetOrCreateDepthStencilState() )
		{
			if ( ds != m_pCurrentDepthStencil )
			{
				encoder->setDepthStencilState( ds );
				m_pCurrentDepthStencil = ds;
			}
		}

		const uint32 stencilRef = static_cast<uint32>( m_StencilFunc.GetData().ref );
		if ( !m_bStencilRefValid || m_lastStencilRef != stencilRef )
		{
			encoder->setStencilReferenceValue( stencilRef );
			m_bStencilRefValid = true;
			m_lastStencilRef = stencilRef;
		}

		const GLBlendColor_t &bc = m_BlendColor.GetData();
		if ( !m_bBlendColorValid ||
			m_lastBlendColor[0] != bc.r || m_lastBlendColor[1] != bc.g ||
			m_lastBlendColor[2] != bc.b || m_lastBlendColor[3] != bc.a )
		{
			encoder->setBlendColor( bc.r, bc.g, bc.b, bc.a );
			m_bBlendColorValid = true;
			m_lastBlendColor[0] = bc.r;
			m_lastBlendColor[1] = bc.g;
			m_lastBlendColor[2] = bc.b;
			m_lastBlendColor[3] = bc.a;
		}
	}

	return;

flush_error_exit:
	m_pBoundPair = NULL;
	m_pCurrentPipeline = nullptr;
	m_bDirtyPrograms = true;
	return;
}
