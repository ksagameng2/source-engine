//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================


#include "filesystem.h"
#include "tier1/strtools.h"
#include "tier1/utllinkedlist.h"
#include "tier1/KeyValues.h"
#include "tier1/convar.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "materialsystem/itexture.h"
#include "vtf/vtf.h"
#include "pixelwriter.h"
#include "tier3/tier3.h"
#include "platform.h"
#include "bink_material.h"
#include "tier0/memdbgon.h"

extern "C" {
#include "yuv_rgb.h"
}


// makes a copy of a string
char *COPY_STRING( const char *pString )
{
	if ( pString == nullptr )
		return nullptr;

	size_t strLen = V_strlen( pString );

	char *pNewStr = new char[ strLen+ 1 ];
	if ( strLen > 0 )
		V_memcpy( pNewStr, pString, strLen );

	pNewStr[strLen] = nullchar;

	return pNewStr;
}

int open_codec_context(int *stream_idx, AVCodecContext **dec_ctx, AVFormatContext *fmt_ctx, enum AVMediaType type)
{
	int ret, stream_index;
	AVStream *st;
	const AVCodec *dec = NULL;

	ret = av_find_best_stream(fmt_ctx, type, -1, -1, NULL, 0);
	if (ret < 0)
	{
		Warning("Could not find %s stream\n",
				av_get_media_type_string(type));
		return ret;
	}
	else
	{
		stream_index = ret;
		st = fmt_ctx->streams[stream_index];

		/* find decoder for the stream */
		dec = avcodec_find_decoder(st->codecpar->codec_id);
		if (!dec)
		{
			Warning("Failed to find %s codec\n",
					av_get_media_type_string(type));
			return AVERROR(EINVAL);
		}

		/* Allocate a codec context for the decoder */
		*dec_ctx = avcodec_alloc_context3(dec);
		if (!*dec_ctx)
		{
			Warning("Failed to allocate the %s codec context\n",
					av_get_media_type_string(type));
			return AVERROR(ENOMEM);
		}

		/* Copy codec parameters from input stream to output codec context */
		if ((ret = avcodec_parameters_to_context(*dec_ctx, st->codecpar)) < 0)
		{
			Warning("Failed to copy %s codec parameters to decoder context\n",
					av_get_media_type_string(type));
			return ret;
		}

		/* Init the decoders */
		if ((ret = avcodec_open2(*dec_ctx, dec, NULL)) < 0)
		{
			Warning("Failed to open %s codec\n",
					av_get_media_type_string(type));
			return ret;
		}

		*stream_idx = stream_index;
	}

	return 0;
}

// ===========================================================================
// CBinkMaterialRGBTextureRegenerator - Inherited from ITextureRegenerator
//	Copies and converts the buffer bits to texture bits
//	Currently only supports 32-bit BGR
// ===========================================================================
CBinkMaterialRGBTextureRegenerator::CBinkMaterialRGBTextureRegenerator() :
	m_nSourceWidth( 0 ),
	m_nSourceHeight( 0 )
{
}


CBinkMaterialRGBTextureRegenerator::~CBinkMaterialRGBTextureRegenerator() 
{
	// nothing to do
}

void CBinkMaterialRGBTextureRegenerator::SetSourceImage( uint8_t *SrcImage, int nWidth, int nHeight )
{
	m_SrcImage = SrcImage;
	m_nSourceWidth	= nWidth;
	m_nSourceHeight = nHeight;
}

void CBinkMaterialRGBTextureRegenerator::RegenerateTextureBits( ITexture *pTexture, IVTFTexture *pVTFTexture, Rect_t *pRect )
{
	AssertExit( pVTFTexture != nullptr );

	// Error condition, should only have 1 frame, 1 face, 1 mip level
	if ( ( pVTFTexture->FrameCount() > 1 ) || ( pVTFTexture->FaceCount() > 1 ) || ( pVTFTexture->MipCount() > 1 ) || ( pVTFTexture->Depth() > 1 ) )
	{
		WarningAssert( "Texture Properties Incorrect ");
		memset( pVTFTexture->ImageData(), 0xAA, pVTFTexture->ComputeTotalSize() );
		return;
	}

	// Make sure we have a valid video image source	
/*	if ( m_SrcGWorld == nullptr )
	{
		WarningAssert( "Video texture source not set" );
		memset( pVTFTexture->ImageData(), 0xCC, pVTFTexture->ComputeTotalSize() );
		return;
	}*/

	// Verify the destination texture is set up correctly
	Assert( pVTFTexture->Format() == IMAGE_FORMAT_RGB888 );
	Assert( pVTFTexture->RowSizeInBytes( 0 ) >= pVTFTexture->Width() * 3 );
	Assert( pVTFTexture->Width() >= m_nSourceWidth );
	Assert( pVTFTexture->Height() >= m_nSourceHeight );

	// Copy the decoded RGB rows into the texture.
	BYTE   *pImageData	= pVTFTexture->ImageData();
	int dstStride = pVTFTexture->RowSizeInBytes( 0 );

	BYTE *pSrcData = m_SrcImage;

	for (int y = 0; y < m_nSourceHeight; y++ )
	{
		memcpy( pImageData, pSrcData, m_nSourceWidth*3 );

		pImageData += dstStride;
		pSrcData += m_nSourceWidth*3;
	}
}


void CBinkMaterialRGBTextureRegenerator::Release()
{
	// we don't invoke the destructor here, we're not using the no-release extensions
}



// ===========================================================================
// CBinkMaterial class - creates a material, opens a QuickTime movie
//		   and plays the movie onto the material
// ===========================================================================

//-----------------------------------------------------------------------------
// CBinkMaterial Constructor
//-----------------------------------------------------------------------------
CBinkMaterial::CBinkMaterial() :
	m_pFileName( nullptr ),
	m_bInitCalled( false ),
	m_AVFrame( nullptr ),
	m_AVPkt( nullptr ),
	m_AVFmtCtx( nullptr ),
	m_AVVideoStreamID( -1 ),
	m_AVAudioStreamID( -1 ),
	m_AVVideoDecCtx( nullptr ),
	m_AVAudioDecCtx( nullptr ),
	m_AVVideoStream( nullptr ),
	m_AVAudioStream( nullptr ),
	m_bDemuxEOF( false ),
	m_pSwrCtx( nullptr ),
	m_pAudioFrame( nullptr ),
	m_nAudioSampleRate( 44100 ),
	m_pResampleBuf( nullptr ),
	m_nResampleBufSize( 0 ),
	m_pAudioRing( nullptr ),
	m_nAudioRingCap( 0 ),
	m_nAudioRingRead( 0 ),
	m_nAudioRingWrite( 0 ),
	m_nAudioRingCount( 0 ),
#if defined( POSIX )
	m_bAudioMutexInit( false ),
#endif
	m_RGBData( nullptr )
{
	Reset();
}


//-----------------------------------------------------------------------------
// CBinkMaterial Destructor
//-----------------------------------------------------------------------------
CBinkMaterial::~CBinkMaterial()
{
	SetFileName( nullptr );

	DestroyProceduralTexture();
	DestroyProceduralMaterial();

	av_frame_free( &m_AVFrame );
	av_packet_free( &m_AVPkt );

	CloseFile();
}


void CBinkMaterial::Reset()
{
	SetFileName( nullptr );

	DestroyProceduralTexture();
	DestroyProceduralMaterial();

	m_TexCordU = 0.0f;
	m_TexCordV = 0.0f;

	m_VideoFrameWidth = 0;
	m_VideoFrameHeight = 0;

	m_PlaybackFlags = VideoPlaybackFlags::NO_PLAYBACK_OPTIONS;

	m_bMovieInitialized = false;
	m_bMoviePlaying = false;
	m_bMovieFinishedPlaying = false;
	m_bMoviePaused = false;
	m_bLoopMovie = false;

	m_bHasAudio = false;
	m_bMuted = false;

	m_CurrentVolume = 1.0f;

	m_QTMovieTimeScale = 0;
	m_QTMovieDuration = 0;
	m_QTMovieDurationinSec = 0.0f;
	m_QTMovieFrameRate.SetFPS( 0, false );

	if( !m_AVFrame )
		m_AVFrame = av_frame_alloc();
	if( !m_AVPkt)
		m_AVPkt = av_packet_alloc();

	CloseFile();
	m_AVAudioStream = nullptr;
	m_AVVideoStream = nullptr;

	AssertMsg( m_AVFrame, "av_frame_alloc return nullptr\n" );
	AssertMsg( m_AVPkt, "av_packet_alloc return nullptr\n"  );

	m_LastResult = VideoResult::SUCCESS;
}


void CBinkMaterial::SetFileName( const char *theMovieFileName )
{
	SAFE_DELETE_ARRAY( m_pFileName );

	if ( theMovieFileName != nullptr )
	{
		AssertMsg( V_strlen( theQTMovieFileName ) <= MAX_FILENAME_LEN, "Bad Quicktime Movie Filename" );
		m_pFileName = COPY_STRING( theMovieFileName );
	}
}


VideoResult_t CBinkMaterial::SetResult( VideoResult_t status )
{
	m_LastResult = status;
	return status;
}


//-----------------------------------------------------------------------------
// Video information functions
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// Returns the resolved filename of the video, as it might differ from
// what the user supplied, (also with absolute path)
//-----------------------------------------------------------------------------
const char *CBinkMaterial::GetVideoFileName()
{
	return m_pFileName;
}


VideoFrameRate_t &CBinkMaterial::GetVideoFrameRate()
{
	return m_QTMovieFrameRate;
}


VideoResult_t CBinkMaterial::GetLastResult()
{
	return m_LastResult;
}


//-----------------------------------------------------------------------------
// Audio Functions
//-----------------------------------------------------------------------------
bool CBinkMaterial::HasAudio()
{
	return m_bHasAudio;
}


void CBinkMaterial::ClearVideoPacketQueue()
{
	for ( int i = 0; i < m_VideoPackets.Count(); ++i )
	{
		av_packet_free( &m_VideoPackets[i] );
	}
	m_VideoPackets.RemoveAll();
}

void CBinkMaterial::InitAudio()
{
	if ( BITFLAGS_SET( m_PlaybackFlags, VideoPlaybackFlags::NO_AUDIO ) || !m_AVFmtCtx )
	{
		m_bHasAudio = false;
		return;
	}

	if ( open_codec_context( &m_AVAudioStreamID, &m_AVAudioDecCtx, m_AVFmtCtx, AVMEDIA_TYPE_AUDIO ) < 0 )
	{
		m_bHasAudio = false;
		return;
	}

	m_AVAudioStream = m_AVFmtCtx->streams[m_AVAudioStreamID];
	m_pAudioFrame = av_frame_alloc();
	if ( !m_pAudioFrame )
	{
		ShutdownAudio();
		return;
	}

	// Match CAudioDeviceAudioQueue (SOUND_DMA_SPEED = 44100 Hz, stereo, 16-bit signed PCM).
	m_nAudioSampleRate = 44100;
	int nInRate = ( m_AVAudioDecCtx->sample_rate > 0 ) ? m_AVAudioDecCtx->sample_rate : 44100;

	AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
	AVChannelLayout inLayout;
	memset( &inLayout, 0, sizeof( inLayout ) );
	if ( m_AVAudioDecCtx->ch_layout.nb_channels > 0 )
	{
		av_channel_layout_copy( &inLayout, &m_AVAudioDecCtx->ch_layout );
	}
	else
	{
		av_channel_layout_default( &inLayout, 2 );
	}

	int ret = swr_alloc_set_opts2(
		&m_pSwrCtx,
		&outLayout,
		AV_SAMPLE_FMT_S16,
		m_nAudioSampleRate,
		&inLayout,
		m_AVAudioDecCtx->sample_fmt,
		nInRate,
		0,
		nullptr );
	av_channel_layout_uninit( &inLayout );
	av_channel_layout_uninit( &outLayout );

	if ( ret < 0 || !m_pSwrCtx || swr_init( m_pSwrCtx ) < 0 )
	{
		Warning( "CBinkMaterial: failed to initialize swresample for audio stream %d\n", m_AVAudioStreamID );
		ShutdownAudio();
		return;
	}

	// 2 seconds of interleaved 16-bit stereo PCM
	m_nAudioRingCap = m_nAudioSampleRate * 4 * 2;
	m_pAudioRing = static_cast< uint8_t * >( av_malloc( m_nAudioRingCap ) );
	if ( !m_pAudioRing )
	{
		ShutdownAudio();
		return;
	}
	m_nAudioRingRead = 0;
	m_nAudioRingWrite = 0;
	m_nAudioRingCount = 0;

#if defined( POSIX )
	if ( pthread_mutex_init( &m_AudioMutex, nullptr ) != 0 )
	{
		ShutdownAudio();
		return;
	}
	m_bAudioMutexInit = true;
#endif

	m_bHasAudio = true;
	DevMsg( "CBinkMaterial: audio enabled (stream=%d in=%d Hz -> %d Hz stereo S16)\n", m_AVAudioStreamID, nInRate, m_nAudioSampleRate );
}

void CBinkMaterial::ShutdownAudio()
{
	m_bHasAudio = false;
#if defined( POSIX )
	if ( m_bAudioMutexInit )
	{
		pthread_mutex_destroy( &m_AudioMutex );
		m_bAudioMutexInit = false;
	}
#endif

	av_freep( &m_pAudioRing );
	m_nAudioRingCap = 0;
	m_nAudioRingRead = 0;
	m_nAudioRingWrite = 0;
	m_nAudioRingCount = 0;

	av_freep( &m_pResampleBuf );
	m_nResampleBufSize = 0;

	av_frame_free( &m_pAudioFrame );
	swr_free( &m_pSwrCtx );
	avcodec_free_context( &m_AVAudioDecCtx );
	m_AVAudioStream = nullptr;
	m_AVAudioStreamID = -1;
}

int CBinkMaterial::AudioRingAvailable()
{
#if defined( POSIX )
	if ( !m_bAudioMutexInit )
		return 0;

	pthread_mutex_lock( &m_AudioMutex );
	int nCount = m_nAudioRingCount;
	pthread_mutex_unlock( &m_AudioMutex );
	return nCount;
#else
	return m_nAudioRingCount;
#endif
}

void CBinkMaterial::ClearAudioRing()
{
#if defined( POSIX )
	if ( !m_bAudioMutexInit )
		return;

	pthread_mutex_lock( &m_AudioMutex );
	m_nAudioRingRead = 0;
	m_nAudioRingWrite = 0;
	m_nAudioRingCount = 0;
	pthread_mutex_unlock( &m_AudioMutex );
#else
	m_nAudioRingRead = 0;
	m_nAudioRingWrite = 0;
	m_nAudioRingCount = 0;
#endif
}

void CBinkMaterial::WriteAudioPCM( const uint8_t *pData, int nBytes )
{
	if ( !m_pAudioRing || !pData || nBytes <= 0 )
		return;

#if defined( POSIX )
	if ( !m_bAudioMutexInit )
		return;
	pthread_mutex_lock( &m_AudioMutex );
#endif
	const int nFree = m_nAudioRingCap - m_nAudioRingCount;
	const int nToWrite = ( nBytes < nFree ) ? nBytes : nFree;
	if ( nToWrite > 0 )
	{
		const int nFirst = m_nAudioRingCap - m_nAudioRingWrite;
		if ( nToWrite <= nFirst )
		{
			memcpy( m_pAudioRing + m_nAudioRingWrite, pData, nToWrite );
		}
		else
		{
			memcpy( m_pAudioRing + m_nAudioRingWrite, pData, nFirst );
			memcpy( m_pAudioRing, pData + nFirst, nToWrite - nFirst );
		}
		m_nAudioRingWrite = ( m_nAudioRingWrite + nToWrite ) % m_nAudioRingCap;
		m_nAudioRingCount += nToWrite;
	}
#if defined( POSIX )
	pthread_mutex_unlock( &m_AudioMutex );
#endif
}

void CBinkMaterial::DecodeAudioPacket( AVPacket *pPkt )
{
	if ( !m_AVAudioDecCtx || !m_pSwrCtx || !m_pAudioFrame || !pPkt )
		return;

	if ( avcodec_send_packet( m_AVAudioDecCtx, pPkt ) < 0 )
		return;

	while ( avcodec_receive_frame( m_AVAudioDecCtx, m_pAudioFrame ) >= 0 )
	{
		const int nOutSamples = swr_get_out_samples( m_pSwrCtx, m_pAudioFrame->nb_samples );
		if ( nOutSamples <= 0 )
		{
			av_frame_unref( m_pAudioFrame );
			continue;
		}

		const int nNeededBytes = av_samples_get_buffer_size( nullptr, 2, nOutSamples, AV_SAMPLE_FMT_S16, 1 );
		if ( nNeededBytes > m_nResampleBufSize )
		{
			uint8_t *pNewBuf = static_cast< uint8_t * >( av_realloc( m_pResampleBuf, nNeededBytes ) );
			if ( !pNewBuf )
			{
				av_frame_unref( m_pAudioFrame );
				continue;
			}
			m_pResampleBuf = pNewBuf;
			m_nResampleBufSize = nNeededBytes;
		}

		uint8_t *outPlanes[1] = { m_pResampleBuf };
		const int nConverted = swr_convert(
			m_pSwrCtx,
			outPlanes,
			nOutSamples,
			const_cast< const uint8_t ** >( m_pAudioFrame->extended_data ),
			m_pAudioFrame->nb_samples );
		if ( nConverted > 0 )
		{
			WriteAudioPCM( m_pResampleBuf, nConverted * 4 );
		}

		av_frame_unref( m_pAudioFrame );
	}
}

void CBinkMaterial::FillAudioBuffer()
{
	if ( !m_AVFmtCtx || !m_AVAudioDecCtx || !m_AVPkt || m_bDemuxEOF )
		return;

	// Keep ~0.5s of audio buffered without queueing too many video packets.
	const int nTargetBytes = m_nAudioSampleRate * 2;
	while ( AudioRingAvailable() < nTargetBytes && m_VideoPackets.Count() < 120 )
	{
		int ret = av_read_frame( m_AVFmtCtx, m_AVPkt );
		if ( ret == AVERROR_EOF )
		{
			m_bDemuxEOF = true;
			break;
		}
		if ( ret < 0 )
			break;

		if ( m_AVPkt->stream_index == m_AVAudioStreamID )
		{
			DecodeAudioPacket( m_AVPkt );
			av_packet_unref( m_AVPkt );
		}
		else if ( m_AVPkt->stream_index == m_AVVideoStreamID )
		{
			AVPacket *pQueued = av_packet_alloc();
			if ( pQueued )
			{
				av_packet_move_ref( pQueued, m_AVPkt );
				m_VideoPackets.AddToTail( pQueued );
			}
			else
			{
				av_packet_unref( m_AVPkt );
			}
		}
		else
		{
			av_packet_unref( m_AVPkt );
		}
	}
}

bool CBinkMaterial::MixAudio( uint8_t *pStream, int nLen )
{
	if ( !pStream || nLen <= 0 || !m_bHasAudio || !m_bMoviePlaying || m_bMoviePaused || m_bMuted )
		return false;

	static ConVarRef volumeConVar( "volume" );
	static ConVarRef movieVolumeScaleConVar( "movie_volume_scale" );
	float flGain = m_CurrentVolume
		* ( volumeConVar.IsValid() ? volumeConVar.GetFloat() : 1.0f )
		* ( movieVolumeScaleConVar.IsValid() ? movieVolumeScaleConVar.GetFloat() : 1.0f );
	if ( flGain <= 0.0f )
		return false;
	if ( flGain > 1.0f )
		flGain = 1.0f;

	uint8_t tempBuf[4096];
	int nOffset = 0;
	bool bMixed = false;
	while ( nOffset < nLen )
	{
		int nChunk = nLen - nOffset;
		if ( nChunk > static_cast< int >( sizeof( tempBuf ) ) )
			nChunk = static_cast< int >( sizeof( tempBuf ) );

		int nCopied = 0;
#if defined( POSIX )
		if ( !m_bAudioMutexInit )
			break;
		pthread_mutex_lock( &m_AudioMutex );
#endif
		if ( m_pAudioRing && m_nAudioRingCount > 0 )
		{
			const int nToCopy = ( m_nAudioRingCount < nChunk ) ? m_nAudioRingCount : nChunk;
			const int nFirst = m_nAudioRingCap - m_nAudioRingRead;
			if ( nToCopy <= nFirst )
			{
				memcpy( tempBuf, m_pAudioRing + m_nAudioRingRead, nToCopy );
			}
			else
			{
				memcpy( tempBuf, m_pAudioRing + m_nAudioRingRead, nFirst );
				memcpy( tempBuf + nFirst, m_pAudioRing, nToCopy - nFirst );
			}
			m_nAudioRingRead = ( m_nAudioRingRead + nToCopy ) % m_nAudioRingCap;
			m_nAudioRingCount -= nToCopy;
			nCopied = nToCopy;
		}
#if defined( POSIX )
		pthread_mutex_unlock( &m_AudioMutex );
#endif

		if ( nCopied <= 0 )
			break;

		const int nSamples = nCopied / static_cast< int >( sizeof( int16_t ) );
		const int16_t *pSrc = reinterpret_cast< const int16_t * >( tempBuf );
		int16_t *pDst = reinterpret_cast< int16_t * >( pStream + nOffset );
		for ( int i = 0; i < nSamples; ++i )
		{
			int nMixed = static_cast< int >( pDst[i] ) + static_cast< int >( pSrc[i] * flGain );
			if ( nMixed > 32767 ) nMixed = 32767;
			else if ( nMixed < -32768 ) nMixed = -32768;
			pDst[i] = static_cast< int16_t >( nMixed );
		}

		nOffset += nCopied;
		bMixed = true;
	}

	return bMixed;
}

bool CBinkMaterial::SetVolume( float fVolume )
{
	clamp( fVolume, 0.0f, 1.0f );

	m_CurrentVolume = fVolume;

	SetResult( VideoResult::SUCCESS );
	return true;
}


float CBinkMaterial::GetVolume()
{
	return m_CurrentVolume;
}


void CBinkMaterial::SetMuted( bool bMuteState )
{
	AssertExitFunc( m_bMoviePlaying, SetResult( VideoResult::OPERATION_OUT_OF_SEQUENCE) );

	SetResult( VideoResult::SUCCESS );

	if ( bMuteState == m_bMuted  )		// no change?
	{
		return;
	}

	m_bMuted = bMuteState;
	SetResult( VideoResult::SUCCESS );
}


bool CBinkMaterial::IsMuted()
{
	return m_bMuted;
}


VideoResult_t CBinkMaterial::SoundDeviceCommand( VideoSoundDeviceOperation_t operation, void *pDevice, void *pData )
{
	AssertExitV( m_bMovieInitialized || m_bMoviePlaying, VideoResult::OPERATION_OUT_OF_SEQUENCE );

	switch( operation )
	{
		case VideoSoundDeviceOperation::SDLMIXER_CALLBACK:
		{
			if ( !pDevice || !pData )
				return SetResult( VideoResult::BAD_INPUT_PARAMETERS );
			int nLen = *static_cast< int * >( pData );
			return MixAudio( static_cast< uint8_t * >( pDevice ), nLen ) ? SetResult( VideoResult::SUCCESS ) : SetResult( VideoResult::OPERATION_NOT_SUPPORTED );
		}
		case VideoSoundDeviceOperation::SET_DIRECT_SOUND_DEVICE:
		case VideoSoundDeviceOperation::SET_SOUND_MANAGER_DEVICE:
		case VideoSoundDeviceOperation::SET_LIB_AUDIO_DEVICE:
		case VideoSoundDeviceOperation::HOOK_X_AUDIO:
		case VideoSoundDeviceOperation::SET_MILES_SOUND_DEVICE:
		{
			return SetResult( VideoResult::OPERATION_NOT_SUPPORTED );
		}
		default:
		{
			return SetResult( VideoResult::BAD_INPUT_PARAMETERS );
		}
	}

}


//-----------------------------------------------------------------------------
// Initializes the video material
//-----------------------------------------------------------------------------
bool CBinkMaterial::Init( const char *pMaterialName, const char *pFileName, VideoPlaybackFlags_t flags )
{
	SetResult( VideoResult::BAD_INPUT_PARAMETERS );
	AssertExitF( IS_NOT_EMPTY( pFileName ) );
	AssertExitF( m_bInitCalled == false );

	m_PlaybackFlags	= flags;
	m_bLoopMovie = BITFLAGS_SET( flags, VideoPlaybackFlags::LOOP_VIDEO );

	OpenMovie( pFileName );

	if ( !m_bMovieInitialized || !m_AVFrame || !m_AVPkt )
	{
		return false;
	}

	CreateProceduralTexture( pMaterialName );
	CreateProceduralMaterial( pMaterialName );

	// Start movie playback
	if ( !BITFLAGS_SET( m_PlaybackFlags, VideoPlaybackFlags::DONT_AUTO_START_VIDEO ) )
	{
		if ( !StartVideo() )
			return false;
	}

	m_bInitCalled = true;				// Look, if you only got one shot...

	return true;
}


void CBinkMaterial::Shutdown( void )
{
	StopVideo();
	Reset();
}


//-----------------------------------------------------------------------------
// Video playback state functions
//-----------------------------------------------------------------------------
bool CBinkMaterial::IsVideoReadyToPlay()
{
	return m_bMovieInitialized;
}


bool CBinkMaterial::IsVideoPlaying()
{
	return m_bMoviePlaying;
}


//-----------------------------------------------------------------------------
// Checks to see if the video has a new frame ready to be rendered and 
// downloaded into the texture and eventually display
//-----------------------------------------------------------------------------
bool CBinkMaterial::IsNewFrameReady( void )
{
	// Are we waiting to start playing the first frame? if so, tell them we are ready!
	if ( m_bMovieInitialized == true  )
	{
		return true;
	}

	// paused?
	if ( m_bMoviePaused )
	{
		return false;
	}

//	float curMovieTime;
	// Enough time passed to get to next frame??
/*	if ( curMovieTime < m_NextInterestingTimeToPlay )
	{
		// nope.. use the previous frame
		return false;
	}*/

	// we have a new frame we want then..
	return true;
}


bool CBinkMaterial::IsFinishedPlaying()
{
	return m_bMovieFinishedPlaying;
}


void CBinkMaterial::SetLooping( bool bLoopVideo )
{
	m_bLoopMovie = bLoopVideo;
}


bool CBinkMaterial::IsLooping()
{
	return m_bLoopMovie;
}


void CBinkMaterial::SetPaused( bool bPauseState )
{
	if ( !m_bMoviePlaying || m_bMoviePaused == bPauseState )
	{
		Assert( m_bMoviePlaying );
		return;
	}

	if ( bPauseState )			// Pausing the movie?
	{
		// Save off current time and set paused state
//		m_MoviePauseTime = GetMovieTime( m_QTMovie, nullptr );
//		StopMovie( m_QTMovie );
	}
	else  // unpausing the movie
	{
		// Reset the movie to the paused time
//		SetMovieTimeValue( m_QTMovie, m_MoviePauseTime );
//		StartMovie( m_QTMovie );
//		Assert( GetMoviesError() == noErr );
	}

	m_bMoviePaused = bPauseState;
}


bool CBinkMaterial::IsPaused()
{
	return ( m_bMoviePlaying ) ? m_bMoviePaused : false;
}


// Begins playback of the movie
bool CBinkMaterial::StartVideo()
{
	if ( !m_bMovieInitialized )
	{
		Assert( false );
		SetResult( VideoResult::OPERATION_ALREADY_PERFORMED );
		return false;
	}

	m_NextInterestingTimeToPlay = Plat_FloatTime();
	FillAudioBuffer();

	// Transition to playing state
	m_bMovieInitialized = false;
	m_bMoviePlaying = true;
	return Update();
}


// stops movie for good, frees resources, but retains texture & material of last frame rendered
bool CBinkMaterial::StopVideo()
{
	if ( !m_bMoviePlaying )
	{
		SetResult( VideoResult::OPERATION_OUT_OF_SEQUENCE );
		return false;
	}

	m_bMoviePlaying = false;
	m_bMoviePaused = false;
	m_bMovieFinishedPlaying = true;

	// free resources
	CloseFile();

	SetResult( VideoResult::SUCCESS );
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Updates our scene
// Output : true = movie playing ok, false = time to end movie
// supposed to be: Returns true on a new frame of video being downloaded into the texture
//-----------------------------------------------------------------------------
bool CBinkMaterial::Update( void )
{
	AssertExitF( m_bMoviePlaying );


	// are we paused? can't update if so...
	if ( m_bMoviePaused )
		return true;			// reuse the last frame

	FillAudioBuffer();

	if ( m_NextInterestingTimeToPlay > Plat_FloatTime() )
		return true;

	m_NextInterestingTimeToPlay += m_MovieFrameDuration;
	int ret = AVERROR( EAGAIN );
	while ( true )
	{
		if ( m_VideoPackets.Count() > 0 )
		{
			AVPacket *pVidPkt = m_VideoPackets[0];
			m_VideoPackets.Remove( 0 );
			ret = avcodec_send_packet( m_AVVideoDecCtx, pVidPkt );
			av_packet_free( &pVidPkt );
			if ( ret < 0 )
				break;
			ret = avcodec_receive_frame( m_AVVideoDecCtx, m_AVFrame );
			if ( ret != AVERROR( EAGAIN ) )
				break;
			continue;
		}
		if ( m_bDemuxEOF )
		{
			ret = AVERROR_EOF;
			break;
		}
		ret = av_read_frame( m_AVFmtCtx, m_AVPkt );
		if ( ret == AVERROR_EOF )
		{
			m_bDemuxEOF = true;
			break;
		}
		if ( ret < 0 )
			break;

		if ( m_AVPkt->stream_index == m_AVAudioStreamID )
		{
			DecodeAudioPacket( m_AVPkt );
			av_packet_unref( m_AVPkt );
			continue;
		}
		if ( m_AVPkt->stream_index != m_AVVideoStreamID )
		{
			av_packet_unref( m_AVPkt );
			continue;
		}

		ret = avcodec_send_packet( m_AVVideoDecCtx, m_AVPkt );
		av_packet_unref( m_AVPkt );
		if ( ret < 0 )
			break;
		ret = avcodec_receive_frame( m_AVVideoDecCtx, m_AVFrame );
		if ( ret != AVERROR( EAGAIN ) )
			break;
	}

	if ( ret == AVERROR_EOF && m_bLoopMovie &&
		av_seek_frame( m_AVFmtCtx, m_AVVideoStreamID, 0, AVSEEK_FLAG_BACKWARD ) >= 0 )
	{
		ClearVideoPacketQueue();
		ClearAudioRing();
		avcodec_flush_buffers( m_AVVideoDecCtx );
		if ( m_AVAudioDecCtx )
			avcodec_flush_buffers( m_AVAudioDecCtx );
		m_bDemuxEOF = false;
		m_NextInterestingTimeToPlay = Plat_FloatTime();
		FillAudioBuffer();
		return true;
	}

	if ( ret < 0 || m_AVFrame->format != AV_PIX_FMT_YUV420P ||
		m_AVFrame->linesize[0] <= 0 || m_AVFrame->linesize[1] <= 0 || m_AVFrame->linesize[1] != m_AVFrame->linesize[2] ||
		m_AVFrame->width != m_VideoFrameWidth || m_AVFrame->height != m_VideoFrameHeight )
	{
		Warning( "CBinkMaterial::Update: stopping '%s' (ret=%d fmt=%d size=%dx%d expected=%dx%d ls=[%d,%d,%d])\n",
			m_pFileName ? m_pFileName : "(null)", ret, m_AVFrame->format,
			m_AVFrame->width, m_AVFrame->height, m_VideoFrameWidth, m_VideoFrameHeight,
			m_AVFrame->linesize[0], m_AVFrame->linesize[1], m_AVFrame->linesize[2] );
		StopVideo();
		return false;
	}

	yuv420_rgb24_std( m_VideoFrameWidth, m_VideoFrameHeight,
		m_AVFrame->data[0], m_AVFrame->data[1], m_AVFrame->data[2],
		m_AVFrame->linesize[0], m_AVFrame->linesize[1], m_RGBData, m_VideoFrameWidth * 3, YCBCR_601 );
	av_frame_unref( m_AVFrame );
	m_Texture->Download();

	SetResult( VideoResult::SUCCESS );
	return true;
}


//-----------------------------------------------------------------------------
// Returns the material
//-----------------------------------------------------------------------------
IMaterial *CBinkMaterial::GetMaterial()
{
	return m_Material;
}


//-----------------------------------------------------------------------------
// Returns the texcoord range
//-----------------------------------------------------------------------------
void CBinkMaterial::GetVideoTexCoordRange( float *pMaxU, float *pMaxV )
{
	AssertExit( pMaxU != nullptr && pMaxV != nullptr );

	if ( m_Texture == nullptr )		// no texture?
	{
		*pMaxU = *pMaxV = 1.0f;
		return;
	}

	*pMaxU = m_TexCordU;
	*pMaxV = m_TexCordV;
}


//-----------------------------------------------------------------------------
// Returns the frame size of the QuickTime Video in pixels 
//-----------------------------------------------------------------------------
void CBinkMaterial::GetVideoImageSize( int *pWidth, int *pHeight )
{
	Assert( pWidth != nullptr && pHeight != nullptr );

	*pWidth  = m_VideoFrameWidth;
	*pHeight = m_VideoFrameHeight;
}


float CBinkMaterial::GetVideoDuration()
{
	return m_QTMovieDurationinSec;
}


int CBinkMaterial::GetFrameCount()
{
	return m_QTMovieFrameCount;
}


//-----------------------------------------------------------------------------
// Sets the frame for an QuickTime  Material (use instead of SetTime)
//-----------------------------------------------------------------------------
bool CBinkMaterial::SetFrame( int FrameNum )
{
	if ( !m_bMoviePlaying )
	{
		Assert( false );
		SetResult( VideoResult::OPERATION_OUT_OF_SEQUENCE );
		return false;
	}

	float	theTime = (float) FrameNum * m_QTMovieFrameRate.GetFPS();
	return SetTime( theTime );
}


int CBinkMaterial::GetCurrentFrame()
{
	AssertExitV( m_bMoviePlaying, -1 );

	float curTime; // = m_bMoviePaused ? m_MoviePauseTime : GetMovieTime( m_QTMovie, nullptr );

	return curTime / m_QTMovieFrameRate.GetUnitsPerFrame();
}


float CBinkMaterial::GetCurrentVideoTime()
{
	AssertExitV( m_bMoviePlaying, -1.0f );

	float curTime; // = m_bMoviePaused ? m_MoviePauseTime : GetMovieTime( m_QTMovie, nullptr );

	return curTime / m_QTMovieFrameRate.GetUnitsPerSecond();
}


bool CBinkMaterial::SetTime( float flTime )
{
	AssertExitF( m_bMoviePlaying );
	AssertExitF( flTime >= 0 && flTime < m_QTMovieDurationinSec );

	float newTime = ( flTime * m_QTMovieFrameRate.GetUnitsPerSecond() + 0.5f) ;

	clamp( newTime,  m_MovieFirstFrameTime, m_QTMovieDuration ); 

	// Are we paused?
	if ( m_bMoviePaused )
	{
		m_MoviePauseTime = newTime;
		return true;
	}

	float curMovieTime; // = GetMovieTime( m_QTMovie, nullptr );

	// Don't stop and reset movie if we are within 1 frame of the requested time
	if ( newTime <= curMovieTime - m_QTMovieFrameRate.GetUnitsPerFrame() || newTime >= curMovieTime + m_QTMovieFrameRate.GetUnitsPerFrame() )
	{
		// Reset the movie to the requested time
/*		StopMovie( m_QTMovie );
		SetMovieTimeValue( m_QTMovie, newTime );
		StartMovie( m_QTMovie );

		Assert( GetMoviesError() == noErr );*/
	}

	return true;
}


//-----------------------------------------------------------------------------
// Initializes, shuts down the procedural texture
//-----------------------------------------------------------------------------
void CBinkMaterial::CreateProceduralTexture( const char *pTextureName )
{
	AssertIncRange( m_VideoFrameWidth, cMinVideoFrameWidth, cMaxVideoFrameWidth );
	AssertIncRange( m_VideoFrameHeight, cMinVideoFrameHeight, cMaxVideoFrameHeight );
	AssertStr( pTextureName );

	// Either make the texture the same dimensions as the video,
	// or choose power-of-two textures which are at least as big as the video
	bool actualSizeTexture = BITFLAGS_SET( m_PlaybackFlags, VideoPlaybackFlags::TEXTURES_ACTUAL_SIZE );

	int nWidth  = ( actualSizeTexture ) ? ALIGN_VALUE( m_VideoFrameWidth, TEXTURE_SIZE_ALIGNMENT ) : ComputeGreaterPowerOfTwo( m_VideoFrameWidth ); 
	int nHeight = ( actualSizeTexture ) ? ALIGN_VALUE( m_VideoFrameHeight, TEXTURE_SIZE_ALIGNMENT ) : ComputeGreaterPowerOfTwo( m_VideoFrameHeight ); 

	// initialize the procedural texture as 32-it RGBA, w/o mipmaps
	m_Texture.InitProceduralTexture( pTextureName, "VideoCacheTextures", nWidth, nHeight, 
				IMAGE_FORMAT_RGB888, TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT | TEXTUREFLAGS_NOMIP |
				TEXTUREFLAGS_PROCEDURAL | TEXTUREFLAGS_SINGLECOPY | TEXTUREFLAGS_NOLOD );

	// Use this to get the updated frame from the remote connection	
	m_Texture->SetTextureRegenerator( &m_TextureRegen /* , false */ );

	// compute the texcoords
	int nTextureWidth = m_Texture->GetActualWidth();
	int nTextureHeight = m_Texture->GetActualHeight();

	m_TexCordU = ( nTextureWidth > 0 ) ? (float) m_VideoFrameWidth / (float) nTextureWidth : 0.0f;
	m_TexCordV = ( nTextureHeight > 0 ) ? (float) m_VideoFrameHeight / (float) nTextureHeight : 0.0f;
}


void CBinkMaterial::DestroyProceduralTexture()
{
	if ( m_Texture != nullptr )
	{
		// DO NOT Call release on the Texture Regenerator, as it will destroy this object!  bad bad bad
		// instead we tell it to assign a NULL regenerator and flag it to not call release
		m_Texture->SetTextureRegenerator( nullptr /*, false */ );
		// Texture, texture go away...
		m_Texture.Shutdown( true );
	}
}


//-----------------------------------------------------------------------------
// Initializes, shuts down the procedural material
//-----------------------------------------------------------------------------
void CBinkMaterial::CreateProceduralMaterial( const char *pMaterialName )
{
	// create keyvalues if necessary
	KeyValues *pVMTKeyValues = new KeyValues( "UnlitGeneric" );
	{
		pVMTKeyValues->SetString( "$basetexture", m_Texture->GetName() );
		pVMTKeyValues->SetInt( "$nobasetexture", 1 );
		pVMTKeyValues->SetInt( "$nofog", 1 );
		pVMTKeyValues->SetInt( "$spriteorientation", 3 );
		pVMTKeyValues->SetInt( "$translucent", 1 );
		pVMTKeyValues->SetInt( "$nolod", 1 );
		pVMTKeyValues->SetInt( "$nomip", 1 );
		pVMTKeyValues->SetInt( "$gammacolorread", 0 );
	}

	// FIXME: gak, this is backwards.  Why doesn't the material just see that it has a funky basetexture?
	m_Material.Init( pMaterialName, pVMTKeyValues );
	m_Material->Refresh();
}


void CBinkMaterial::DestroyProceduralMaterial()
{
	// Store the internal material pointer for later use
	IMaterial *pMaterial = m_Material;
	m_Material.Shutdown();
	materials->UncacheUnusedMaterials();

	// Now be sure to free that material because we don't want to reference it again later, we'll recreate it!
	if ( pMaterial != nullptr )
	{
		pMaterial->DeleteIfUnreferenced();
	}
}



//-----------------------------------------------------------------------------
// Opens a movie file using quicktime
//-----------------------------------------------------------------------------
void CBinkMaterial::OpenMovie( const char *theMovieFileName )
{
	AssertExit( IS_NOT_EMPTY( theMovieFileName ) );
/*
	// Set graphics port 
#if defined ( WIN32 )
	SetGWorld ( (CGrafPtr) GetNativeWindowPort( nil ), nil ); 
#elif defined ( OSX		)
	SetGWorld( nil, nil );
#endif
*/

	SetFileName( theMovieFileName );
	printf("CBinkMaterial::OpenMovie( \"%s\" )\n", theMovieFileName);

	if (avformat_open_input(&m_AVFmtCtx, theMovieFileName, NULL, NULL) < 0)
 	{
		Warning("Could not open source file %s\n", theMovieFileName);
 		SetResult( VideoResult::FILE_ERROR_OCCURED ) ;
		Reset();
		return;
	}

	if (avformat_find_stream_info(m_AVFmtCtx, NULL) < 0)
	{
		Warning("Could not find stream information for %s\n", theMovieFileName);
 		SetResult( VideoResult::FILE_ERROR_OCCURED ) ;
		Reset();
		return;
	}

	if (open_codec_context(&m_AVVideoStreamID, &m_AVVideoDecCtx, m_AVFmtCtx, AVMEDIA_TYPE_VIDEO) == 0)
	{
		m_AVVideoStream = m_AVFmtCtx->streams[m_AVVideoStreamID];

		/* allocate image where the decoded image will be put */
		m_VideoFrameWidth = m_AVVideoDecCtx->width;
		m_VideoFrameHeight = m_AVVideoDecCtx->height;
		m_RGBData = static_cast<uint8_t *>( av_calloc( m_VideoFrameHeight, size_t( m_VideoFrameWidth ) * 3 ) );
		if ( !m_RGBData )
		{
			Warning("Could not allocate raw video buffer for %s\n", theMovieFileName);
 			SetResult( VideoResult::SYSTEM_ERROR_OCCURED ) ;
			Reset();
 			return;
		}
	}
	else
	{
			Warning("open_codec_context failed for %s\n", theMovieFileName);
 			SetResult( VideoResult::SYSTEM_ERROR_OCCURED ) ;
			Reset();
			return;
	}

	AVRational fps = av_guess_frame_rate( m_AVFmtCtx, m_AVVideoStream, NULL );
	m_MovieFrameDuration = fps.num > 0 && fps.den > 0 ? av_q2d( av_inv_q( fps ) ) : 1.0 / 30.0;
	m_TextureRegen.SetSourceImage( m_RGBData, m_VideoFrameWidth, m_VideoFrameHeight );
	m_bDemuxEOF = false;
	InitAudio();
#if 0
	Handle	MovieFileDataRef = nullptr;
	OSType	MovieFileDataRefType = 0;

	CFStringRef	imageStrRef = CFStringCreateWithCString ( NULL,  theQTMovieFileName, 0 ); 
	AssertExitFunc( imageStrRef != nullptr, SetResult( VideoResult::SYSTEM_ERROR_OCCURED ) );

	OSErr status = QTNewDataReferenceFromFullPathCFString( imageStrRef, (QTPathStyle) kQTNativeDefaultPathStyle, 0, &MovieFileDataRef, &MovieFileDataRefType );
	AssertExitFunc( status == noErr, SetResult( VideoResult::FILE_ERROR_OCCURED ) );

	CFRelease( imageStrRef );

//	status = NewMovieFromDataRef( &m_QTMovie, newMovieActive, nil, MovieFileDataRef, MovieFileDataRefType );
//	SAFE_DISPOSE_HANDLE( MovieFileDataRef );

	if ( status != noErr )
	{
		Assert( false );
		Reset();
		SetResult( VideoResult::VIDEO_ERROR_OCCURED );
		return;
	}

	// disabling audio?
	if ( BITFLAGS_SET( m_PlaybackFlags, VideoPlaybackFlags::NO_AUDIO ) )
	{
		m_bHasAudio = false;
	}
	else
	{
		// does movie have audio?
//		Track audioTrack = GetMovieIndTrackType( m_QTMovie, 1, SoundMediaType, movieTrackMediaType );
//		m_bHasAudio = ( audioTrack != nullptr );
	}

	// Now we need to extract the time info from the QT Movie 
//	m_QTMovieTimeScale	= GetMovieTimeScale( m_QTMovie );
//	m_QTMovieDuration	= GetMovieDuration( m_QTMovie );

	// compute movie duration	
/*	m_QTMovieDurationinSec = float ( double( m_QTMovieDuration ) / double( m_QTMovieTimeScale ) );
	if ( !MovieGetStaticFrameRate( m_QTMovie, m_QTMovieFrameRate ) )
	{
		WarningAssert( "Couldn't Get Frame Rate" );
	}*/
	
	// and get an estimated frame count
	m_QTMovieFrameCount = m_QTMovieDuration / m_QTMovieTimeScale;
	
	if ( m_QTMovieFrameRate.GetUnitsPerSecond() == m_QTMovieTimeScale )
	{
		m_QTMovieFrameCount = m_QTMovieDuration / m_QTMovieFrameRate.GetUnitsPerFrame();
	}
	else
	{
		m_QTMovieFrameCount = (int) ( (float) m_QTMovieDurationinSec * m_QTMovieFrameRate.GetFPS() + 0.5f );
	}
	
	// what size do we set the output rect to?
//	GetMovieNaturalBoundsRect(m_QTMovie, &m_QTMovieRect);
	
	m_VideoFrameWidth = m_QTMovieRect.right;
	m_VideoFrameHeight = m_QTMovieRect.bottom;
	
	// Sanity check...
	AssertExitFunc( m_QTMovieRect.top == 0 && m_QTMovieRect.left == 0 &&
					m_QTMovieRect.right >= cMinVideoFrameWidth && m_QTMovieRect.right <= cMaxVideoFrameWidth && 
					m_QTMovieRect.bottom >= cMinVideoFrameHeight && m_QTMovieRect.bottom <= cMaxVideoFrameHeight &&
					m_QTMovieRect.right % 4 == 0,
					SetResult( VideoResult::VIDEO_ERROR_OCCURED ) );

	// Setup the QuiuckTime Graphics World for the Movie
/*	status = QTNewGWorld( &m_MovieGWorld, k32BGRAPixelFormat, &m_QTMovieRect, nil, nil, 0 );
	AssertExit( status == noErr );

	// Setup the playback gamma according to the convar
	SetGWorldDecodeGamma( m_MovieGWorld, VideoPlaybackGamma::USE_GAMMA_CONVAR );

	// Assign the GWorld to this movie
	SetMovieGWorld( m_QTMovie, m_MovieGWorld, nil );

	// Setup Movie Audio, unless suppressed
	if ( !CreateMovieAudioContext( m_bHasAudio, m_QTMovie, &m_AudioContext, true, &m_CurrentVolume ) )
	{
		SetResult( VideoResult::AUDIO_ERROR_OCCURED );
		WarningAssert( "Couldn't Set Audio" );
	}
	
	// Get the time of the first frame
	OSType	qTypes[1] = { VisualMediaCharacteristic };
	short	qFlags = nextTimeStep | nextTimeEdgeOK;			// use nextTimeStep instead of nextTimeMediaSample for MPEG 1-2 compatibility
		
	GetMovieNextInterestingTime( m_QTMovie, qFlags, 1, qTypes, (TimeValue) 0, fixed1, &m_MovieFirstFrameTime, NULL );
	AssertExitFunc( GetMoviesError() == noErr, SetResult( VideoResult::VIDEO_ERROR_OCCURED ) );

	// Preroll the movie
	if ( BITFLAGS_SET( m_PlaybackFlags, VideoPlaybackFlags::PRELOAD_VIDEO ) )
	{
		Fixed playRate = GetMoviePreferredRate( m_QTMovie );
		status = PrerollMovie( m_QTMovie, m_MovieFirstFrameTime, playRate );
		AssertExitFunc( status == noErr, SetResult( VideoResult::VIDEO_ERROR_OCCURED ) );
	}*/
	
#endif
	m_bMovieInitialized = true;
}


void CBinkMaterial::CloseFile()
{
	ShutdownAudio();
	ClearVideoPacketQueue();
	avcodec_free_context( &m_AVVideoDecCtx );
	avformat_close_input( &m_AVFmtCtx );
	m_TextureRegen.SetSourceImage( nullptr, 0, 0 );
	av_freep( &m_RGBData );
	m_bDemuxEOF = false;
	SetFileName( nullptr );
}


