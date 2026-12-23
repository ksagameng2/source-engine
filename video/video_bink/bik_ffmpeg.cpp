//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: FFmpeg-backed IBik ("VBik001") implementation using the Bik shader.
//
//=============================================================================

#include "avi/ibik.h"
#include "filesystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "materialsystem/itexture.h"
#include "pixelwriter.h"
#include "vtf/vtf.h"
#include "tier1/KeyValues.h"
#include "tier1/convar.h"
#include "tier1/utldict.h"
#include "tier1/utlmemory.h"
#include "tier1/utlvector.h"
#include "tier1/strtools.h"
#include "tier2/tier2.h"
#include "appframework/IAppSystem.h"

#if defined( __APPLE__ )
#include <AudioToolbox/AudioQueue.h>
#include <pthread.h>
#endif

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/channel_layout.h>
#include <libswresample/swresample.h>
}

#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Single-plane I8 texture regenerator for Bik shader Y / Cr / Cb textures
//-----------------------------------------------------------------------------
class CBikFFmpegPlaneRegenerator : public ITextureRegenerator
{
public:
	CBikFFmpegPlaneRegenerator() :
		m_pData( nullptr ),
		m_nWidth( 0 ),
		m_nHeight( 0 )
	{
	}

	void SetSource( const uint8_t *pData, int nWidth, int nHeight )
	{
		m_pData = pData;
		m_nWidth = nWidth;
		m_nHeight = nHeight;
	}

	virtual void RegenerateTextureBits( ITexture *pTexture, IVTFTexture *pVTFTexture, Rect_t *pRect ) OVERRIDE
	{
		if ( !pVTFTexture )
			return;

		if ( ( pVTFTexture->FrameCount() > 1 ) || ( pVTFTexture->FaceCount() > 1 ) ||
			( pVTFTexture->MipCount() > 1 ) || ( pVTFTexture->Depth() > 1 ) || !m_pData )
		{
			memset( pVTFTexture->ImageData(), 0x00, pVTFTexture->ComputeTotalSize() );
			return;
		}

		Assert( pVTFTexture->Format() == IMAGE_FORMAT_I8 );
		Assert( pVTFTexture->Width() >= m_nWidth );
		Assert( pVTFTexture->Height() >= m_nHeight );

		CPixelWriter pixelWriter;
		pixelWriter.SetPixelMemory( pVTFTexture->Format(), pVTFTexture->ImageData(), pVTFTexture->RowSizeInBytes( 0 ) );

		const uint8_t *pSrc = m_pData;
		for ( int y = 0; y < m_nHeight; ++y )
		{
			pixelWriter.Seek( 0, y );
			memcpy( pixelWriter.GetCurrentPixel(), pSrc, m_nWidth );
			pSrc += m_nWidth;
		}
	}

	virtual void Release() OVERRIDE
	{
		// Owned by CBikFFmpegMaterial; do not delete here.
	}

private:
	const uint8_t *m_pData;
	int m_nWidth;
	int m_nHeight;
};

//-----------------------------------------------------------------------------
// FFmpeg-backed video material rendered with Valve's Bik Y/Cr/Cb shader
//-----------------------------------------------------------------------------
class CBikFFmpegMaterial
{
public:
	CBikFFmpegMaterial();
	~CBikFFmpegMaterial();

	bool Init( const char *pMaterialName, const char *pFullPath, int flags );
	void Shutdown();

	bool Update();
	bool IsPaused() const { return m_bPaused; }
	void SetPaused( bool bPaused );
	void UpdateVolume();

	IMaterial *GetMaterial() { return m_Material; }
	void GetTexCoordRange( float *pMaxU, float *pMaxV );
	void GetFrameSize( int *pWidth, int *pHeight );
	int GetFrameRate() const { return m_nFrameRate; }
	int GetFrameCount() const { return m_nFrameCount; }
	int GetFrame() const { return m_nCurrentFrame; }
	void SetFrame( float flFrame );

private:
	void CreateProceduralTextures( const char *pBaseName );
	void DestroyProceduralTexture( CTextureReference &texture );
	void DestroyProceduralTextures();
	void CreateProceduralMaterial( const char *pMaterialName );
	void DestroyProceduralMaterial();
	bool DecodeAndUploadNextFrame();
	void ClearVideoPacketQueue();
	bool SeekToStart();

	void InitAudio( int flags );
	void ShutdownAudio();
	void DecodeAudioPacket( AVPacket *pPkt );
	void FillAudioBuffer();
	void WriteAudioPCM( const uint8_t *pData, int nBytes );
	int AudioRingAvailable();
	void ClearAudioRing();

#if defined( __APPLE__ )
	static void AudioQueueCallback( void *pUserData, AudioQueueRef inAQ, AudioQueueBufferRef inBuffer );
	void OnAudioQueueBuffer( AudioQueueRef inAQ, AudioQueueBufferRef inBuffer );
#endif

	static void CopyPlane( const uint8_t *pSrc, int nSrcStride, uint8_t *pDst, int nWidth, int nHeight );

	CMaterialReference m_Material;
	CTextureReference m_TextureY;
	CTextureReference m_TextureCr;
	CTextureReference m_TextureCb;

	CBikFFmpegPlaneRegenerator m_YRegen;
	CBikFFmpegPlaneRegenerator m_CrRegen;
	CBikFFmpegPlaneRegenerator m_CbRegen;

	uint8_t *m_pYData;
	uint8_t *m_pCrData;
	uint8_t *m_pCbData;

	AVFormatContext *m_pFmtCtx;
	AVCodecContext *m_pDecCtx;
	AVStream *m_pVideoStream;
	AVFrame *m_pFrame;
	AVPacket *m_pPkt;
	int m_nVideoStreamIdx;
	CUtlVector< AVPacket * > m_VideoPackets;
	bool m_bDemuxEOF;

	// Audio decode / resample state
	AVCodecContext *m_pAudioDecCtx;
	SwrContext *m_pSwrCtx;
	AVFrame *m_pAudioFrame;
	int m_nAudioStreamIdx;
	int m_nAudioSampleRate;
	uint8_t *m_pResampleBuf;
	int m_nResampleBufSize;

	// Audio PCM ring buffer (16-bit signed stereo)
	uint8_t *m_pAudioRing;
	int m_nAudioRingCap;
	int m_nAudioRingRead;
	int m_nAudioRingWrite;
	int m_nAudioRingCount;
	bool m_bAudioStopping;

#if defined( __APPLE__ )
	static const int kNumAudioBuffers = 4;
	static const int kAudioBufferBytes = 16384;
	AudioQueueRef m_AudioQueue;
	AudioQueueBufferRef m_AudioBuffers[kNumAudioBuffers];
	pthread_mutex_t m_AudioMutex;
	bool m_bAudioMutexInit;
#endif

	int m_nWidth;
	int m_nHeight;
	int m_nFrameRate;
	int m_nFrameCount;
	int m_nCurrentFrame;
	double m_flFrameDuration;
	double m_flNextFrameTime;

	bool m_bLoops;
	bool m_bPaused;
	bool m_bFinished;
};

static int OpenFFmpegCodec( AVMediaType type, int *pStreamIdx, AVCodecContext **ppDecCtx, AVFormatContext *pFmtCtx )
{
	int ret = av_find_best_stream( pFmtCtx, type, -1, -1, nullptr, 0 );
	if ( ret < 0 )
		return ret;

	int streamIdx = ret;
	AVStream *st = pFmtCtx->streams[streamIdx];
	const AVCodec *dec = avcodec_find_decoder( st->codecpar->codec_id );
	if ( !dec )
		return AVERROR( EINVAL );

	AVCodecContext *decCtx = avcodec_alloc_context3( dec );
	if ( !decCtx )
		return AVERROR( ENOMEM );

	ret = avcodec_parameters_to_context( decCtx, st->codecpar );
	if ( ret < 0 )
	{
		avcodec_free_context( &decCtx );
		return ret;
	}

	ret = avcodec_open2( decCtx, dec, nullptr );
	if ( ret < 0 )
	{
		avcodec_free_context( &decCtx );
		return ret;
	}

	*pStreamIdx = streamIdx;
	*ppDecCtx = decCtx;
	return 0;
}

CBikFFmpegMaterial::CBikFFmpegMaterial() :
	m_pYData( nullptr ),
	m_pCrData( nullptr ),
	m_pCbData( nullptr ),
	m_pFmtCtx( nullptr ),
	m_pDecCtx( nullptr ),
	m_pVideoStream( nullptr ),
	m_pFrame( nullptr ),
	m_pPkt( nullptr ),
	m_nVideoStreamIdx( -1 ),
	m_bDemuxEOF( false ),
	m_pAudioDecCtx( nullptr ),
	m_pSwrCtx( nullptr ),
	m_pAudioFrame( nullptr ),
	m_nAudioStreamIdx( -1 ),
	m_nAudioSampleRate( 44100 ),
	m_pResampleBuf( nullptr ),
	m_nResampleBufSize( 0 ),
	m_pAudioRing( nullptr ),
	m_nAudioRingCap( 0 ),
	m_nAudioRingRead( 0 ),
	m_nAudioRingWrite( 0 ),
	m_nAudioRingCount( 0 ),
	m_bAudioStopping( false ),
#if defined( __APPLE__ )
	m_AudioQueue( nullptr ),
	m_bAudioMutexInit( false ),
#endif
	m_nWidth( 0 ),
	m_nHeight( 0 ),
	m_nFrameRate( 0 ),
	m_nFrameCount( 0 ),
	m_nCurrentFrame( 0 ),
	m_flFrameDuration( 1.0 / 30.0 ),
	m_flNextFrameTime( 0.0 ),
	m_bLoops( false ),
	m_bPaused( false ),
	m_bFinished( false )
{
#if defined( __APPLE__ )
	memset( m_AudioBuffers, 0, sizeof( m_AudioBuffers ) );
#endif
}

CBikFFmpegMaterial::~CBikFFmpegMaterial()
{
	Shutdown();
}

void CBikFFmpegMaterial::CopyPlane( const uint8_t *pSrc, int nSrcStride, uint8_t *pDst, int nWidth, int nHeight )
{
	for ( int y = 0; y < nHeight; ++y )
	{
		memcpy( pDst, pSrc, nWidth );
		pSrc += nSrcStride;
		pDst += nWidth;
	}
}

void CBikFFmpegMaterial::ClearVideoPacketQueue()
{
	for ( int i = 0; i < m_VideoPackets.Count(); ++i )
	{
		av_packet_free( &m_VideoPackets[i] );
	}
	m_VideoPackets.RemoveAll();
}

void CBikFFmpegMaterial::InitAudio( int flags )
{
#if defined( __APPLE__ )
	if ( ( flags & BIK_NO_AUDIO ) != 0 || !m_pFmtCtx )
		return;

	if ( OpenFFmpegCodec( AVMEDIA_TYPE_AUDIO, &m_nAudioStreamIdx, &m_pAudioDecCtx, m_pFmtCtx ) < 0 )
		return;

	m_pAudioFrame = av_frame_alloc();
	if ( !m_pAudioFrame )
	{
		ShutdownAudio();
		return;
	}

	m_nAudioSampleRate = ( m_pAudioDecCtx->sample_rate > 0 ) ? m_pAudioDecCtx->sample_rate : 44100;

	AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
	AVChannelLayout inLayout;
	memset( &inLayout, 0, sizeof( inLayout ) );
	if ( m_pAudioDecCtx->ch_layout.nb_channels > 0 )
	{
		av_channel_layout_copy( &inLayout, &m_pAudioDecCtx->ch_layout );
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
		m_pAudioDecCtx->sample_fmt,
		m_nAudioSampleRate,
		0,
		nullptr );
	av_channel_layout_uninit( &inLayout );
	av_channel_layout_uninit( &outLayout );

	if ( ret < 0 || !m_pSwrCtx || swr_init( m_pSwrCtx ) < 0 )
	{
		Warning( "CBikFFmpegMaterial: failed to initialize swresample for audio stream %d\n", m_nAudioStreamIdx );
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
	m_bAudioStopping = false;

	if ( pthread_mutex_init( &m_AudioMutex, nullptr ) != 0 )
	{
		ShutdownAudio();
		return;
	}
	m_bAudioMutexInit = true;

	// Pre-buffer audio before starting the queue
	FillAudioBuffer();

	AudioStreamBasicDescription fmt;
	memset( &fmt, 0, sizeof( fmt ) );
	fmt.mSampleRate = static_cast< Float64 >( m_nAudioSampleRate );
	fmt.mFormatID = kAudioFormatLinearPCM;
	fmt.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
	fmt.mBytesPerPacket = 4;
	fmt.mFramesPerPacket = 1;
	fmt.mBytesPerFrame = 4;
	fmt.mChannelsPerFrame = 2;
	fmt.mBitsPerChannel = 16;

	OSStatus err = AudioQueueNewOutput( &fmt, &CBikFFmpegMaterial::AudioQueueCallback, this, nullptr, nullptr, 0, &m_AudioQueue );
	if ( err != noErr || !m_AudioQueue )
	{
		Warning( "CBikFFmpegMaterial: AudioQueueNewOutput failed (err=%d)\n", static_cast< int >( err ) );
		ShutdownAudio();
		return;
	}

	for ( int i = 0; i < kNumAudioBuffers; ++i )
	{
		err = AudioQueueAllocateBuffer( m_AudioQueue, kAudioBufferBytes, &m_AudioBuffers[i] );
		if ( err != noErr || !m_AudioBuffers[i] )
		{
			Warning( "CBikFFmpegMaterial: AudioQueueAllocateBuffer failed (err=%d)\n", static_cast< int >( err ) );
			ShutdownAudio();
			return;
		}
		OnAudioQueueBuffer( m_AudioQueue, m_AudioBuffers[i] );
	}

	UpdateVolume();

	err = AudioQueueStart( m_AudioQueue, nullptr );
	if ( err != noErr )
	{
		Warning( "CBikFFmpegMaterial: AudioQueueStart failed (err=%d)\n", static_cast< int >( err ) );
		ShutdownAudio();
		return;
	}

	DevMsg( "CBikFFmpegMaterial: audio enabled (stream=%d rate=%d Hz stereo S16)\n", m_nAudioStreamIdx, m_nAudioSampleRate );
#else
	(void)flags;
#endif
}

void CBikFFmpegMaterial::ShutdownAudio()
{
#if defined( __APPLE__ )
	if ( m_bAudioMutexInit )
	{
		pthread_mutex_lock( &m_AudioMutex );
		m_bAudioStopping = true;
		pthread_mutex_unlock( &m_AudioMutex );
	}
	else
	{
		m_bAudioStopping = true;
	}

	if ( m_AudioQueue )
	{
		AudioQueueStop( m_AudioQueue, true );
		AudioQueueDispose( m_AudioQueue, true );
		m_AudioQueue = nullptr;
	}
	memset( m_AudioBuffers, 0, sizeof( m_AudioBuffers ) );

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
	avcodec_free_context( &m_pAudioDecCtx );
	m_nAudioStreamIdx = -1;
}

#if defined( __APPLE__ )
void CBikFFmpegMaterial::AudioQueueCallback( void *pUserData, AudioQueueRef inAQ, AudioQueueBufferRef inBuffer )
{
	CBikFFmpegMaterial *pSelf = static_cast< CBikFFmpegMaterial * >( pUserData );
	if ( pSelf )
	{
		pSelf->OnAudioQueueBuffer( inAQ, inBuffer );
	}
}

void CBikFFmpegMaterial::OnAudioQueueBuffer( AudioQueueRef inAQ, AudioQueueBufferRef inBuffer )
{
	if ( !inBuffer || !inBuffer->mAudioData || inBuffer->mAudioDataBytesCapacity == 0 )
		return;

	uint8_t *pDst = static_cast< uint8_t * >( inBuffer->mAudioData );
	const int nCap = static_cast< int >( inBuffer->mAudioDataBytesCapacity );
	int nCopied = 0;
	bool bStopping = false;

	pthread_mutex_lock( &m_AudioMutex );
	bStopping = m_bAudioStopping;
	if ( !bStopping && m_pAudioRing && m_nAudioRingCount > 0 )
	{
		const int nToCopy = ( m_nAudioRingCount < nCap ) ? m_nAudioRingCount : nCap;
		const int nFirst = m_nAudioRingCap - m_nAudioRingRead;
		if ( nToCopy <= nFirst )
		{
			memcpy( pDst, m_pAudioRing + m_nAudioRingRead, nToCopy );
		}
		else
		{
			memcpy( pDst, m_pAudioRing + m_nAudioRingRead, nFirst );
			memcpy( pDst + nFirst, m_pAudioRing, nToCopy - nFirst );
		}
		m_nAudioRingRead = ( m_nAudioRingRead + nToCopy ) % m_nAudioRingCap;
		m_nAudioRingCount -= nToCopy;
		nCopied = nToCopy;
	}
	pthread_mutex_unlock( &m_AudioMutex );

	if ( bStopping )
		return;

	if ( nCopied < nCap )
	{
		memset( pDst + nCopied, 0, nCap - nCopied );
	}

	inBuffer->mAudioDataByteSize = static_cast< UInt32 >( nCap );
	AudioQueueEnqueueBuffer( inAQ, inBuffer, 0, nullptr );
}
#endif

int CBikFFmpegMaterial::AudioRingAvailable()
{
#if defined( __APPLE__ )
	if ( !m_bAudioMutexInit )
		return 0;

	pthread_mutex_lock( &m_AudioMutex );
	int nCount = m_nAudioRingCount;
	pthread_mutex_unlock( &m_AudioMutex );
	return nCount;
#else
	return 0;
#endif
}

void CBikFFmpegMaterial::ClearAudioRing()
{
#if defined( __APPLE__ )
	if ( !m_bAudioMutexInit )
		return;

	pthread_mutex_lock( &m_AudioMutex );
	m_nAudioRingRead = 0;
	m_nAudioRingWrite = 0;
	m_nAudioRingCount = 0;
	pthread_mutex_unlock( &m_AudioMutex );
#endif
}

void CBikFFmpegMaterial::WriteAudioPCM( const uint8_t *pData, int nBytes )
{
#if defined( __APPLE__ )
	if ( !m_bAudioMutexInit || !m_pAudioRing || !pData || nBytes <= 0 )
		return;

	pthread_mutex_lock( &m_AudioMutex );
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
	pthread_mutex_unlock( &m_AudioMutex );
#else
	(void)pData;
	(void)nBytes;
#endif
}

void CBikFFmpegMaterial::DecodeAudioPacket( AVPacket *pPkt )
{
	if ( !m_pAudioDecCtx || !m_pSwrCtx || !m_pAudioFrame || !pPkt )
		return;

	if ( avcodec_send_packet( m_pAudioDecCtx, pPkt ) < 0 )
		return;

	while ( avcodec_receive_frame( m_pAudioDecCtx, m_pAudioFrame ) >= 0 )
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

void CBikFFmpegMaterial::FillAudioBuffer()
{
	if ( !m_pFmtCtx || !m_pAudioDecCtx || !m_pPkt || m_bDemuxEOF )
		return;

	// Keep ~0.5s of audio buffered without queueing too many video packets.
	const int nTargetBytes = m_nAudioSampleRate * 2;
	while ( AudioRingAvailable() < nTargetBytes && m_VideoPackets.Count() < 120 )
	{
		int ret = av_read_frame( m_pFmtCtx, m_pPkt );
		if ( ret == AVERROR_EOF )
		{
			m_bDemuxEOF = true;
			break;
		}
		if ( ret < 0 )
			break;

		if ( m_pPkt->stream_index == m_nAudioStreamIdx )
		{
			DecodeAudioPacket( m_pPkt );
			av_packet_unref( m_pPkt );
		}
		else if ( m_pPkt->stream_index == m_nVideoStreamIdx )
		{
			AVPacket *pQueued = av_packet_alloc();
			if ( pQueued )
			{
				av_packet_move_ref( pQueued, m_pPkt );
				m_VideoPackets.AddToTail( pQueued );
			}
			else
			{
				av_packet_unref( m_pPkt );
			}
		}
		else
		{
			av_packet_unref( m_pPkt );
		}
	}
}

void CBikFFmpegMaterial::SetPaused( bool bPaused )
{
	if ( m_bPaused == bPaused )
		return;

	m_bPaused = bPaused;

#if defined( __APPLE__ )
	if ( m_AudioQueue )
	{
		if ( bPaused )
		{
			AudioQueuePause( m_AudioQueue );
		}
		else
		{
			AudioQueueStart( m_AudioQueue, nullptr );
		}
	}
#endif
}

void CBikFFmpegMaterial::UpdateVolume()
{
#if defined( __APPLE__ )
	if ( !m_AudioQueue )
		return;

	static ConVarRef volumeConVar( "volume" );
	static ConVarRef movieVolumeScaleConVar( "movie_volume_scale" );

	float flVol = ( volumeConVar.IsValid() ? volumeConVar.GetFloat() : 1.0f ) *
		( movieVolumeScaleConVar.IsValid() ? movieVolumeScaleConVar.GetFloat() : 1.0f );
	if ( flVol < 0.0f ) flVol = 0.0f;
	if ( flVol > 1.0f ) flVol = 1.0f;

	AudioQueueSetParameter( m_AudioQueue, kAudioQueueParam_Volume, flVol );
#endif
}

bool CBikFFmpegMaterial::Init( const char *pMaterialName, const char *pFullPath, int flags )
{
	m_bLoops = ( flags & BIK_LOOP ) != 0;
	m_bPaused = false;
	m_bFinished = false;
	m_bDemuxEOF = false;
	m_nCurrentFrame = 0;

	m_pFrame = av_frame_alloc();
	m_pPkt = av_packet_alloc();
	if ( !m_pFrame || !m_pPkt )
	{
		Shutdown();
		return false;
	}

	if ( avformat_open_input( &m_pFmtCtx, pFullPath, nullptr, nullptr ) < 0 )
	{
		Warning( "CBikFFmpegMaterial: avformat_open_input failed for '%s'\n", pFullPath );
		Shutdown();
		return false;
	}

	if ( avformat_find_stream_info( m_pFmtCtx, nullptr ) < 0 )
	{
		Warning( "CBikFFmpegMaterial: avformat_find_stream_info failed for '%s'\n", pFullPath );
		Shutdown();
		return false;
	}

	if ( OpenFFmpegCodec( AVMEDIA_TYPE_VIDEO, &m_nVideoStreamIdx, &m_pDecCtx, m_pFmtCtx ) < 0 )
	{
		Warning( "CBikFFmpegMaterial: failed to open video codec for '%s'\n", pFullPath );
		Shutdown();
		return false;
	}

	m_pVideoStream = m_pFmtCtx->streams[m_nVideoStreamIdx];
	m_nWidth = m_pDecCtx->width;
	m_nHeight = m_pDecCtx->height;

	if ( m_nWidth <= 0 || m_nHeight <= 0 )
	{
		Warning( "CBikFFmpegMaterial: invalid dimensions %dx%d for '%s'\n", m_nWidth, m_nHeight, pFullPath );
		Shutdown();
		return false;
	}

	AVRational fps = av_guess_frame_rate( m_pFmtCtx, m_pVideoStream, nullptr );
	if ( fps.num > 0 && fps.den > 0 )
	{
		m_flFrameDuration = av_q2d( av_inv_q( fps ) );
		m_nFrameRate = static_cast< int >( av_q2d( fps ) + 0.5 );
	}
	else
	{
		m_flFrameDuration = 1.0 / 30.0;
		m_nFrameRate = 30;
	}

	m_nFrameCount = ( m_pVideoStream->nb_frames > 0 ) ? static_cast< int >( m_pVideoStream->nb_frames ) : 0;

	const int nChromaW = m_nWidth >> 1;
	const int nChromaH = m_nHeight >> 1;
	m_pYData = static_cast< uint8_t * >( av_calloc( size_t( m_nWidth ) * size_t( m_nHeight ), 1 ) );
	m_pCrData = static_cast< uint8_t * >( av_calloc( size_t( nChromaW ) * size_t( nChromaH ), 1 ) );
	m_pCbData = static_cast< uint8_t * >( av_calloc( size_t( nChromaW ) * size_t( nChromaH ), 1 ) );
	if ( !m_pYData || !m_pCrData || !m_pCbData )
	{
		Warning( "CBikFFmpegMaterial: plane allocation failed for '%s'\n", pFullPath );
		Shutdown();
		return false;
	}

	m_YRegen.SetSource( m_pYData, m_nWidth, m_nHeight );
	m_CrRegen.SetSource( m_pCrData, nChromaW, nChromaH );
	m_CbRegen.SetSource( m_pCbData, nChromaW, nChromaH );

	CreateProceduralTextures( pMaterialName );
	CreateProceduralMaterial( pMaterialName );

	m_flNextFrameTime = Plat_FloatTime();
	InitAudio( flags );
	DecodeAndUploadNextFrame();

	DevMsg( "CBikFFmpegMaterial: opened '%s' (%s) %dx%d fps=%d frames=%d flags=0x%x\n",
		pMaterialName, pFullPath, m_nWidth, m_nHeight, m_nFrameRate, m_nFrameCount, flags );

	return true;
}

void CBikFFmpegMaterial::Shutdown()
{
	ShutdownAudio();
	ClearVideoPacketQueue();

	DestroyProceduralMaterial();
	DestroyProceduralTextures();

	m_YRegen.SetSource( nullptr, 0, 0 );
	m_CrRegen.SetSource( nullptr, 0, 0 );
	m_CbRegen.SetSource( nullptr, 0, 0 );

	av_freep( &m_pYData );
	av_freep( &m_pCrData );
	av_freep( &m_pCbData );

	avcodec_free_context( &m_pDecCtx );
	avformat_close_input( &m_pFmtCtx );
	av_frame_free( &m_pFrame );
	av_packet_free( &m_pPkt );

	m_pVideoStream = nullptr;
	m_nVideoStreamIdx = -1;
	m_bDemuxEOF = false;
}

void CBikFFmpegMaterial::CreateProceduralTextures( const char *pBaseName )
{
	unsigned int nTextureFlags = TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT |
		TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_PROCEDURAL | TEXTUREFLAGS_SINGLECOPY | TEXTUREFLAGS_NOLOD;

	char szTexName[MAX_PATH];

	V_strncpy( szTexName, pBaseName, sizeof( szTexName ) );
	V_StripExtension( szTexName, szTexName, sizeof( szTexName ) );
	V_strncat( szTexName, "Y", sizeof( szTexName ) );
	m_TextureY.InitProceduralTexture( szTexName, "bik", m_nWidth, m_nHeight, IMAGE_FORMAT_I8, nTextureFlags );
	m_TextureY->SetTextureRegenerator( &m_YRegen );

	const int nChromaW = m_nWidth >> 1;
	const int nChromaH = m_nHeight >> 1;

	V_strncpy( szTexName, pBaseName, sizeof( szTexName ) );
	V_StripExtension( szTexName, szTexName, sizeof( szTexName ) );
	V_strncat( szTexName, "Cr", sizeof( szTexName ) );
	m_TextureCr.InitProceduralTexture( szTexName, "bik", nChromaW, nChromaH, IMAGE_FORMAT_I8, nTextureFlags );
	m_TextureCr->SetTextureRegenerator( &m_CrRegen );

	V_strncpy( szTexName, pBaseName, sizeof( szTexName ) );
	V_StripExtension( szTexName, szTexName, sizeof( szTexName ) );
	V_strncat( szTexName, "Cb", sizeof( szTexName ) );
	m_TextureCb.InitProceduralTexture( szTexName, "bik", nChromaW, nChromaH, IMAGE_FORMAT_I8, nTextureFlags );
	m_TextureCb->SetTextureRegenerator( &m_CbRegen );
}

void CBikFFmpegMaterial::DestroyProceduralTexture( CTextureReference &texture )
{
	if ( texture )
	{
		texture->SetTextureRegenerator( nullptr );
		texture.Shutdown( true );
	}
}

void CBikFFmpegMaterial::DestroyProceduralTextures()
{
	DestroyProceduralTexture( m_TextureY );
	DestroyProceduralTexture( m_TextureCr );
	DestroyProceduralTexture( m_TextureCb );
}

void CBikFFmpegMaterial::CreateProceduralMaterial( const char *pMaterialName )
{
	// Matches portal-2/avi/bink.cpp CBIKMaterial::CreateProceduralMaterial
	KeyValues *pVMTKeyValues = new KeyValues( "Bik" );
	pVMTKeyValues->SetString( "$ytexture", m_TextureY->GetName() );
	pVMTKeyValues->SetString( "$crtexture", m_TextureCr->GetName() );
	pVMTKeyValues->SetString( "$cbtexture", m_TextureCb->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$spriteorientation", 3 );
	pVMTKeyValues->SetInt( "$translucent", 1 );
	pVMTKeyValues->SetInt( "$vertexcolor", 1 );
	pVMTKeyValues->SetInt( "$vertexalpha", 1 );
	pVMTKeyValues->SetInt( "$nolod", 1 );
	pVMTKeyValues->SetInt( "$nomip", 1 );
	pVMTKeyValues->SetInt( "$nobasetexture", 1 );

	m_Material.Init( pMaterialName, pVMTKeyValues );
	m_Material->Refresh();
}

void CBikFFmpegMaterial::DestroyProceduralMaterial()
{
	m_Material.Shutdown( true );
}

bool CBikFFmpegMaterial::SeekToStart()
{
	if ( !m_pFmtCtx || !m_pDecCtx )
		return false;

	if ( av_seek_frame( m_pFmtCtx, m_nVideoStreamIdx, 0, AVSEEK_FLAG_BACKWARD ) < 0 )
		return false;

	ClearVideoPacketQueue();
	ClearAudioRing();
	avcodec_flush_buffers( m_pDecCtx );
	if ( m_pAudioDecCtx )
	{
		avcodec_flush_buffers( m_pAudioDecCtx );
	}
	m_bDemuxEOF = false;
	m_nCurrentFrame = 0;
	m_bFinished = false;
	m_flNextFrameTime = Plat_FloatTime();
	FillAudioBuffer();
	return true;
}

bool CBikFFmpegMaterial::DecodeAndUploadNextFrame()
{
	if ( !m_pFmtCtx || !m_pDecCtx || !m_pFrame || !m_pPkt )
		return false;

	int ret = AVERROR( EAGAIN );
	while ( true )
	{
		AVPacket *pVidPkt = nullptr;
		if ( m_VideoPackets.Count() > 0 )
		{
			pVidPkt = m_VideoPackets[0];
			m_VideoPackets.Remove( 0 );
		}
		else if ( !m_bDemuxEOF )
		{
			ret = av_read_frame( m_pFmtCtx, m_pPkt );
			if ( ret == AVERROR_EOF )
			{
				m_bDemuxEOF = true;
				break;
			}
			if ( ret < 0 )
				break;

			if ( m_pPkt->stream_index == m_nAudioStreamIdx )
			{
				DecodeAudioPacket( m_pPkt );
				av_packet_unref( m_pPkt );
				continue;
			}
			if ( m_pPkt->stream_index != m_nVideoStreamIdx )
			{
				av_packet_unref( m_pPkt );
				continue;
			}

			ret = avcodec_send_packet( m_pDecCtx, m_pPkt );
			av_packet_unref( m_pPkt );
			if ( ret < 0 )
				break;

			ret = avcodec_receive_frame( m_pDecCtx, m_pFrame );
			if ( ret != AVERROR( EAGAIN ) )
				break;
			continue;
		}
		else
		{
			ret = AVERROR_EOF;
			break;
		}

		ret = avcodec_send_packet( m_pDecCtx, pVidPkt );
		av_packet_free( &pVidPkt );
		if ( ret < 0 )
			break;

		ret = avcodec_receive_frame( m_pDecCtx, m_pFrame );
		if ( ret != AVERROR( EAGAIN ) )
			break;
	}

	if ( ret == AVERROR_EOF )
	{
		if ( m_bLoops && SeekToStart() )
			return true;

		m_bFinished = true;
		return false;
	}

	if ( ret < 0 || m_pFrame->format != AV_PIX_FMT_YUV420P ||
		m_pFrame->width != m_nWidth || m_pFrame->height != m_nHeight ||
		m_pFrame->linesize[0] <= 0 || m_pFrame->linesize[1] <= 0 || m_pFrame->linesize[2] <= 0 )
	{
		Warning( "CBikFFmpegMaterial: decode stop (ret=%d fmt=%d size=%dx%d expected=%dx%d ls=[%d,%d,%d])\n",
			ret, m_pFrame->format, m_pFrame->width, m_pFrame->height, m_nWidth, m_nHeight,
			m_pFrame->linesize[0], m_pFrame->linesize[1], m_pFrame->linesize[2] );
		m_bFinished = true;
		return false;
	}

	// FFmpeg YUV420P: data[0] = Y, data[1] = Cb (U), data[2] = Cr (V)
	const int nChromaW = m_nWidth >> 1;
	const int nChromaH = m_nHeight >> 1;
	CopyPlane( m_pFrame->data[0], m_pFrame->linesize[0], m_pYData, m_nWidth, m_nHeight );
	CopyPlane( m_pFrame->data[2], m_pFrame->linesize[2], m_pCrData, nChromaW, nChromaH );
	CopyPlane( m_pFrame->data[1], m_pFrame->linesize[1], m_pCbData, nChromaW, nChromaH );
	av_frame_unref( m_pFrame );

	m_TextureY->Download();
	m_TextureCr->Download();
	m_TextureCb->Download();

	++m_nCurrentFrame;
	return true;
}

bool CBikFFmpegMaterial::Update()
{
	if ( m_bFinished )
		return false;

	if ( m_bPaused )
		return true;

	FillAudioBuffer();

	double flNow = Plat_FloatTime();
	if ( m_flNextFrameTime > flNow )
		return true;

	m_flNextFrameTime += m_flFrameDuration;
	if ( m_flNextFrameTime < flNow )
		m_flNextFrameTime = flNow + m_flFrameDuration;

	return DecodeAndUploadNextFrame();
}

void CBikFFmpegMaterial::GetTexCoordRange( float *pMaxU, float *pMaxV )
{
	if ( m_TextureY == nullptr )
	{
		if ( pMaxU ) *pMaxU = 1.0f;
		if ( pMaxV ) *pMaxV = 1.0f;
		return;
	}

	int nTexW = m_TextureY->GetActualWidth();
	int nTexH = m_TextureY->GetActualHeight();
	if ( pMaxU ) *pMaxU = nTexW ? (float)m_nWidth / (float)nTexW : 0.0f;
	if ( pMaxV ) *pMaxV = nTexH ? (float)m_nHeight / (float)nTexH : 0.0f;
}

void CBikFFmpegMaterial::GetFrameSize( int *pWidth, int *pHeight )
{
	if ( pWidth ) *pWidth = m_nWidth;
	if ( pHeight ) *pHeight = m_nHeight;
}

void CBikFFmpegMaterial::SetFrame( float flFrame )
{
	if ( !m_pFmtCtx || !m_pDecCtx )
		return;

	int nTargetFrame = static_cast< int >( flFrame );
	if ( nTargetFrame <= 1 )
	{
		if ( SeekToStart() )
		{
			DecodeAndUploadNextFrame();
		}
	}
}

//-----------------------------------------------------------------------------
// IBik implementation
//-----------------------------------------------------------------------------
class CBikFFmpeg : public CTier2AppSystem< IBik >
{
	typedef CTier2AppSystem< IBik > BaseClass;

public:
	CBikFFmpeg();
	~CBikFFmpeg();

	// IAppSystem
	virtual bool Connect( CreateInterfaceFn factory ) OVERRIDE;
	virtual void Disconnect() OVERRIDE;
	virtual void *QueryInterface( const char *pInterfaceName ) OVERRIDE;
	virtual InitReturnVal_t Init() OVERRIDE;
	virtual void Shutdown() OVERRIDE;

	// IBik
	virtual BIKMaterial_t CreateMaterial( const char *pMaterialName, const char *pFileName, const char *pPathID, int flags = 0 ) OVERRIDE;
	virtual void DestroyMaterial( BIKMaterial_t hMaterial ) OVERRIDE;

	virtual bool Update( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual bool ReadyForSwap( BIKMaterial_t hMaterial ) OVERRIDE;

	virtual IMaterial *GetMaterial( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual void GetTexCoordRange( BIKMaterial_t hMaterial, float *pMaxU, float *pMaxV ) OVERRIDE;
	virtual void GetFrameSize( BIKMaterial_t hMaterial, int *pWidth, int *pHeight ) OVERRIDE;
	virtual int GetFrameRate( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual int GetFrameCount( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual int GetFrame( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual void SetFrame( BIKMaterial_t hMaterial, float flFrame ) OVERRIDE;

#ifdef WIN32
#if !defined( _X360 )
	virtual bool SetDirectSoundDevice( void *pDevice ) OVERRIDE { return false; }
	virtual bool SetMilesSoundDevice( void *pDevice ) OVERRIDE { return false; }
#else
	virtual bool HookXAudio( void ) OVERRIDE { return false; }
#endif
#elif defined( LINUX )
	virtual bool SetSDLDevice( int frequency, uint16 format, int nchannels ) OVERRIDE { return false; }
	virtual bool SDLMixerAudioCallback( void *stream, int len ) OVERRIDE { return false; }
#endif

#if defined( _PS3 )
	virtual bool SetPS3SoundDevice( int nChannelCount ) OVERRIDE { return false; }
#endif

	virtual void Pause( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual void Unpause( BIKMaterial_t hMaterial ) OVERRIDE;

	virtual int GetGlobalMaterialAllocationNumber( void ) OVERRIDE;

	virtual bool PrecacheMovie( const char *pFileName, const char *pPathID = NULL ) OVERRIDE;
	virtual void *GetPrecachedMovie( const char *pFileName ) OVERRIDE;
	virtual void EvictPrecachedMovie( const char *pFileName ) OVERRIDE;
	virtual void EvictAllPrecachedMovies() OVERRIDE;

	virtual void UpdateVolume( BIKMaterial_t hMaterial ) OVERRIDE;
	virtual bool IsMovieResidentInMemory( BIKMaterial_t hMaterial ) OVERRIDE;

private:
	CBikFFmpegMaterial *LookupMaterial( BIKMaterial_t hMaterial );
	bool ResolveMoviePath( const char *pFileName, const char *pPathID, char *pOutPath, int nOutSize );

	struct MaterialEntry_t
	{
		CBikFFmpegMaterial *m_pMaterial;
		bool m_bResidentInMemory;
	};

	CUtlVector< MaterialEntry_t > m_Materials;
	CUtlDict< CUtlMemory< unsigned char > *, int > m_PrecachedMovies;
	int m_nAllocationNumber;
};

static CBikFFmpeg g_BikFFmpeg;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CBikFFmpeg, IBik, BIK_INTERFACE_VERSION, g_BikFFmpeg );

CBikFFmpeg::CBikFFmpeg() :
	m_nAllocationNumber( 0 )
{
}

CBikFFmpeg::~CBikFFmpeg()
{
	Shutdown();
}

bool CBikFFmpeg::Connect( CreateInterfaceFn factory )
{
	if ( !BaseClass::Connect( factory ) )
		return false;

	if ( g_pFullFileSystem == nullptr || materials == nullptr )
	{
		Warning( "CBikFFmpeg: missing filesystem or materialsystem\n" );
		return false;
	}

	return true;
}

void CBikFFmpeg::Disconnect()
{
	BaseClass::Disconnect();
}

void *CBikFFmpeg::QueryInterface( const char *pInterfaceName )
{
	if ( pInterfaceName && V_strcmp( pInterfaceName, BIK_INTERFACE_VERSION ) == 0 )
		return static_cast< IBik * >( this );

	return nullptr;
}

InitReturnVal_t CBikFFmpeg::Init()
{
	return BaseClass::Init();
}

void CBikFFmpeg::Shutdown()
{
	for ( int i = 0; i < m_Materials.Count(); ++i )
	{
		if ( m_Materials[i].m_pMaterial )
		{
			m_Materials[i].m_pMaterial->Shutdown();
			delete m_Materials[i].m_pMaterial;
			m_Materials[i].m_pMaterial = nullptr;
		}
	}
	m_Materials.Purge();
	EvictAllPrecachedMovies();

	BaseClass::Shutdown();
}

bool CBikFFmpeg::ResolveMoviePath( const char *pFileName, const char *pPathID, char *pOutPath, int nOutSize )
{
	if ( !pFileName || !pFileName[0] || !pOutPath || nOutSize <= 0 )
		return false;

	if ( V_IsAbsolutePath( pFileName ) )
	{
		V_strncpy( pOutPath, pFileName, nOutSize );
		return g_pFullFileSystem->FileExists( pOutPath, nullptr );
	}

	const char *pSearchPath = ( pPathID && pPathID[0] ) ? pPathID : "GAME";
	if ( g_pFullFileSystem->RelativePathToFullPath( pFileName, pSearchPath, pOutPath, nOutSize ) != nullptr )
		return true;

	// If caller passed a bare movie name without media/, try media/<name>
	if ( !V_stristr( pFileName, "media/" ) && !V_stristr( pFileName, "media\\" ) )
	{
		char szMediaName[MAX_PATH];
		V_snprintf( szMediaName, sizeof( szMediaName ), "media/%s", pFileName );
		if ( g_pFullFileSystem->RelativePathToFullPath( szMediaName, pSearchPath, pOutPath, nOutSize ) != nullptr )
			return true;
	}

	return false;
}

CBikFFmpegMaterial *CBikFFmpeg::LookupMaterial( BIKMaterial_t hMaterial )
{
	if ( hMaterial == BIKMATERIAL_INVALID )
		return nullptr;

	int idx = static_cast< int >( hMaterial );
	if ( idx < 0 || idx >= m_Materials.Count() )
		return nullptr;

	return m_Materials[idx].m_pMaterial;
}

BIKMaterial_t CBikFFmpeg::CreateMaterial( const char *pMaterialName, const char *pFileName, const char *pPathID, int flags )
{
	if ( !pMaterialName || !pMaterialName[0] || !pFileName || !pFileName[0] )
		return BIKMATERIAL_INVALID;

	char szFullPath[MAX_PATH];
	if ( !ResolveMoviePath( pFileName, pPathID, szFullPath, sizeof( szFullPath ) ) )
	{
		Warning( "CBikFFmpeg::CreateMaterial: could not resolve movie '%s'\n", pFileName );
		return BIKMATERIAL_INVALID;
	}

	// Material names are expected to use forward slashes (matches portal-2/avi/bink.cpp)
	char fixedMaterialName[MAX_PATH];
	V_strncpy( fixedMaterialName, pMaterialName, sizeof( fixedMaterialName ) );
	V_FixSlashes( fixedMaterialName, '/' );

	CBikFFmpegMaterial *pMat = new CBikFFmpegMaterial();
	if ( !pMat->Init( fixedMaterialName, szFullPath, flags ) )
	{
		Warning( "CBikFFmpeg::CreateMaterial: Init failed for '%s' (%s)\n", fixedMaterialName, szFullPath );
		delete pMat;
		return BIKMATERIAL_INVALID;
	}

	const bool bResident = ( flags & BIK_PRELOAD ) != 0 || GetPrecachedMovie( pFileName ) != nullptr;

	for ( int i = 0; i < m_Materials.Count(); ++i )
	{
		if ( m_Materials[i].m_pMaterial == nullptr )
		{
			m_Materials[i].m_pMaterial = pMat;
			m_Materials[i].m_bResidentInMemory = bResident;
			return static_cast< BIKMaterial_t >( i );
		}
	}

	MaterialEntry_t entry = { pMat, bResident };
	int idx = m_Materials.AddToTail( entry );
	return static_cast< BIKMaterial_t >( idx );
}

void CBikFFmpeg::DestroyMaterial( BIKMaterial_t hMaterial )
{
	if ( hMaterial == BIKMATERIAL_INVALID )
		return;

	int idx = static_cast< int >( hMaterial );
	if ( idx < 0 || idx >= m_Materials.Count() || !m_Materials[idx].m_pMaterial )
		return;

	m_Materials[idx].m_pMaterial->Shutdown();
	delete m_Materials[idx].m_pMaterial;
	m_Materials[idx].m_pMaterial = nullptr;
	m_Materials[idx].m_bResidentInMemory = false;
}

bool CBikFFmpeg::Update( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? pMat->Update() : false;
}

bool CBikFFmpeg::ReadyForSwap( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? !pMat->IsPaused() : false;
}

IMaterial *CBikFFmpeg::GetMaterial( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? pMat->GetMaterial() : nullptr;
}

void CBikFFmpeg::GetTexCoordRange( BIKMaterial_t hMaterial, float *pMaxU, float *pMaxV )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->GetTexCoordRange( pMaxU, pMaxV );
		return;
	}
	if ( pMaxU ) *pMaxU = 1.0f;
	if ( pMaxV ) *pMaxV = 1.0f;
}

void CBikFFmpeg::GetFrameSize( BIKMaterial_t hMaterial, int *pWidth, int *pHeight )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->GetFrameSize( pWidth, pHeight );
		return;
	}
	if ( pWidth ) *pWidth = 0;
	if ( pHeight ) *pHeight = 0;
}

int CBikFFmpeg::GetFrameRate( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? pMat->GetFrameRate() : 0;
}

int CBikFFmpeg::GetFrameCount( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? pMat->GetFrameCount() : 0;
}

int CBikFFmpeg::GetFrame( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	return pMat ? pMat->GetFrame() : 0;
}

void CBikFFmpeg::SetFrame( BIKMaterial_t hMaterial, float flFrame )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->SetFrame( flFrame );
	}
}

void CBikFFmpeg::Pause( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->SetPaused( true );
	}
}

void CBikFFmpeg::Unpause( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->SetPaused( false );
	}
}

int CBikFFmpeg::GetGlobalMaterialAllocationNumber( void )
{
	return ++m_nAllocationNumber;
}

bool CBikFFmpeg::PrecacheMovie( const char *pFileName, const char *pPathID )
{
	if ( !pFileName || !pFileName[0] )
		return false;

	if ( m_PrecachedMovies.Find( pFileName ) != m_PrecachedMovies.InvalidIndex() )
		return true;

	char szFullPath[MAX_PATH];
	if ( !ResolveMoviePath( pFileName, pPathID, szFullPath, sizeof( szFullPath ) ) )
		return false;

	FileHandle_t fh = g_pFullFileSystem->Open( szFullPath, "rb", nullptr );
	if ( fh == FILESYSTEM_INVALID_HANDLE )
		return false;

	unsigned int nSize = g_pFullFileSystem->Size( fh );
	if ( nSize == 0 )
	{
		g_pFullFileSystem->Close( fh );
		return false;
	}

	CUtlMemory< unsigned char > *pBuf = new CUtlMemory< unsigned char >( 0, nSize );
	int nRead = g_pFullFileSystem->Read( pBuf->Base(), nSize, fh );
	g_pFullFileSystem->Close( fh );

	if ( nRead != static_cast< int >( nSize ) )
	{
		delete pBuf;
		return false;
	}

	m_PrecachedMovies.Insert( pFileName, pBuf );
	return true;
}

void *CBikFFmpeg::GetPrecachedMovie( const char *pFileName )
{
	if ( !pFileName || !pFileName[0] )
		return nullptr;

	int idx = m_PrecachedMovies.Find( pFileName );
	if ( idx == m_PrecachedMovies.InvalidIndex() || !m_PrecachedMovies[idx] )
		return nullptr;

	return m_PrecachedMovies[idx]->Base();
}

void CBikFFmpeg::EvictPrecachedMovie( const char *pFileName )
{
	if ( !pFileName || !pFileName[0] )
		return;

	int idx = m_PrecachedMovies.Find( pFileName );
	if ( idx != m_PrecachedMovies.InvalidIndex() )
	{
		delete m_PrecachedMovies[idx];
		m_PrecachedMovies.RemoveAt( idx );
	}
}

void CBikFFmpeg::EvictAllPrecachedMovies()
{
	for ( int i = m_PrecachedMovies.First(); i != m_PrecachedMovies.InvalidIndex(); i = m_PrecachedMovies.Next( i ) )
	{
		delete m_PrecachedMovies[i];
	}
	m_PrecachedMovies.Purge();
}

void CBikFFmpeg::UpdateVolume( BIKMaterial_t hMaterial )
{
	CBikFFmpegMaterial *pMat = LookupMaterial( hMaterial );
	if ( pMat )
	{
		pMat->UpdateVolume();
	}
}

bool CBikFFmpeg::IsMovieResidentInMemory( BIKMaterial_t hMaterial )
{
	if ( hMaterial == BIKMATERIAL_INVALID )
		return false;

	int idx = static_cast< int >( hMaterial );
	if ( idx < 0 || idx >= m_Materials.Count() )
		return false;

	return m_Materials[idx].m_bResidentInMemory;
}
