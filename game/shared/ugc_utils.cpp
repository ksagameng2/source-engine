//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Utility helper functions for dealing with UGC files
//
//==========================================================================//

#include "cbase.h"
#include "ugc_utils.h"
#include "logging.h"

#include "globalvars_base.h"

// FIXME: These need to be properly arranged to make this viable!
extern IFileSystem	*filesystem;

#define FILEREQUEST_IO_STALL_DELAY	45.0f // Seconds

#if !defined( NO_STEAM )
extern CSteamAPIContext	*steamapicontext; // available on game clients
#endif // !NO_STEAM

#if !defined( NO_STEAM )

Color g_WorkshopLogColor( 0, 255, 255, 255 );
BEGIN_DEFINE_LOGGING_CHANNEL( LOG_WORKSHOP, "Workshop", LCF_DO_NOT_ECHO, LS_MESSAGE, g_WorkshopLogColor );
ADD_LOGGING_CHANNEL_TAG( "UGCOperation" );
ADD_LOGGING_CHANNEL_TAG( "WorkshopOperation" );
END_DEFINE_LOGGING_CHANNEL();

//-----------------------------------------------------------------------------
// Purpose: Helper function for Steam's remote storage interface
//-----------------------------------------------------------------------------
ISteamRemoteStorage *GetISteamRemoteStorage()
{
	return ( steamapicontext != NULL ) ? steamapicontext->SteamRemoteStorage() : NULL;
}

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CUGCFileRequest::CUGCFileRequest( void ) :
	m_hCloudID( k_UGCHandleInvalid ),
	m_UGCStatus( UGCFILEREQUEST_READY ),
	m_AsyncControl( NULL ),
	m_flIOStartTime( 0 ),
	m_flDownloadProgress( 0.0f )
{
	// Start with these disabled
	m_szFileName[0] = '\0';
	m_szTargetDirectory[0] = '\0';
	m_szTargetFilename[0] = '\0';
	m_szErrorText[0] = '\0';

#ifdef FILEREQUEST_IO_STALL
	m_nIOStallType = FILEREQUEST_STALL_WRITE;
	m_flIOStallDuration = FILEREQUEST_IO_STALL_DELAY;	// seconds
#endif // FILEREQUEST_IO_STALL
}

//-----------------------------------------------------------------------------
// Destructor
//-----------------------------------------------------------------------------
CUGCFileRequest::~CUGCFileRequest( void )
{
	// Finish the file i/o
	if ( m_AsyncControl != NULL )
	{
		g_pFullFileSystem->AsyncFinish( m_AsyncControl );
		g_pFullFileSystem->AsyncRelease( m_AsyncControl );
		m_AsyncControl = NULL;
	}

	// Clear our internal buffer
	m_bufContents.Clear();
}

//-----------------------------------------------------------------------------
// Purpose: Check if the file is in sync with the cloud
//-----------------------------------------------------------------------------
bool CUGCFileRequest::FileInSync( const char *lpszTargetDirectory, const char *lpszTargetFilename, uint32 timeUpdated )
{
	if ( lpszTargetFilename == NULL )
		return false;

#ifdef FILEREQUEST_IO_STALL
	return false;
#endif // FILEREQUEST_IO_STALL

	char szFilename[MAX_PATH];
	V_SafeComposeFilename( lpszTargetDirectory, lpszTargetFilename, szFilename, ARRAYSIZE(szFilename) );

	// If the file exists, we need to check it's information
	if ( g_pFullFileSystem->FileExists( szFilename ) )
	{
		if ( timeUpdated != 0 )
		{
			uint32 fileTime = (uint32) g_pFullFileSystem->GetFileTime( szFilename, "MOD" );
			if ( timeUpdated < fileTime )
				return true;
		}
		else
		{
			// We didn't supply a time to check against, so we only cared about its existence
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Start a download by handle
//-----------------------------------------------------------------------------
UGCFileRequestStatus_t CUGCFileRequest::StartDownload(	UGCHandle_t hFileHandle, 
	const char *lpszTargetDirectory /*= NULL*/, 
	const char *lpszTargetFilename /*= NULL*/, 
	uint32 timeUpdated /*=0*/,
	bool bForceUpdate /*=false*/ )
{
	// Start with the assumption of failure
	m_UGCStatus = UGCFILEREQUEST_ERROR;

	// First, see if this file is already down on the disk (unless we're overriding the call)
	if ( bForceUpdate == false && FileInSync( lpszTargetDirectory, lpszTargetFilename, timeUpdated ) )
	{
		m_hCloudID = hFileHandle;

		// Take a target directory for the file
		if ( lpszTargetDirectory != NULL )
		{
			V_strncpy( m_szTargetDirectory, lpszTargetDirectory, MAX_PATH );
			V_FixSlashes( m_szTargetDirectory );
		}

		// Take a target filename for the file
		if ( lpszTargetFilename != NULL )
		{
			V_strncpy( m_szTargetFilename,	lpszTargetFilename, MAX_PATH );
		}

#ifdef LOG_FILEREQUEST_PROGRESS
		Log_Msg( LOG_WORKSHOP, "[UGC] File %s%c%s already in sync on client. (Duration: %f seconds)\n", lpszTargetDirectory, CORRECT_PATH_SEPARATOR, lpszTargetFilename, gpGlobals->realtime-m_flIOStartTime );
#endif // LOG_FILEREQUEST_PROGRESS

		MarkCompleteAndFree();
		return m_UGCStatus;
	}

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] Beginning download of %s%c%s. (%f)\n", lpszTargetDirectory, CORRECT_PATH_SEPARATOR, lpszTargetFilename, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	// Start the download request
	SteamAPICall_t hSteamAPICall = GetISteamRemoteStorage()->UGCDownload( hFileHandle, 0 );
	m_callbackUGCDownload.Set( hSteamAPICall, this, &CUGCFileRequest::Steam_OnUGCDownload );	

	if ( hSteamAPICall != k_uAPICallInvalid )
	{
		// Mark download as in progress
		m_UGCStatus = UGCFILEREQUEST_DOWNLOADING;
		m_hCloudID = hFileHandle;
		m_flIOStartTime = gpGlobals->realtime;

		// Take a target directory for the file
		if ( lpszTargetDirectory != NULL )
		{
			V_strncpy( m_szTargetDirectory, lpszTargetDirectory, MAX_PATH );
			V_FixSlashes( m_szTargetDirectory );
		}

		// Take a target filename for the file
		if ( lpszTargetFilename != NULL )
		{
			V_strncpy( m_szTargetFilename,	lpszTargetFilename, MAX_PATH );
		}

#ifdef FILEREQUEST_IO_STALL
		m_flIOStallStart = gpGlobals->realtime;
#endif // FILEREQUEST_IO_STALL

		// Start with an initialized value for our progress
		m_flDownloadProgress = 0.0f;

		// Done!
		return m_UGCStatus;
	}

	// We were unable to start our download through the Steam API
	return ThrowError( "[UGC] Failed to initiate download of file (%s%s%s) from cloud\n", lpszTargetDirectory, CORRECT_PATH_SEPARATOR, lpszTargetFilename );
}

//-----------------------------------------------------------------------------
// Purpose: Start an upload of a buffer by filename
//-----------------------------------------------------------------------------

UGCFileRequestStatus_t CUGCFileRequest::StartUpload( CUtlBuffer &buffer, const char *lpszFilename )
{
	// Start with the assumption of failure
	m_UGCStatus = UGCFILEREQUEST_ERROR;

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] Saving %s to user cloud. (%f)\n", lpszFilename, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	// Write the local copy of the file
	ISteamRemoteStorage *pRemoteStorage = GetISteamRemoteStorage();
	if ( !pRemoteStorage || !pRemoteStorage->FileWrite( lpszFilename, buffer.Base(), buffer.TellPut() ) )
		return ThrowError( "[UGC] Failed to write file to cloud\n" );

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] Sharing %s to user cloud. (%f)\n", lpszFilename, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	// Now share the file (uploads it to the cloud)
	SteamAPICall_t hSteamAPICall = pRemoteStorage->FileShare( lpszFilename );
	m_callbackFileShare.Set( hSteamAPICall, this, &CUGCFileRequest::Steam_OnFileShare );

#ifdef FILEREQUEST_IO_STALL
	m_flIOStallStart = gpGlobals->realtime;
#endif // FILEREQUEST_IO_STALL

	// Now, hold onto the filename
	V_ExtractFilePath( lpszFilename, m_szTargetDirectory, ARRAYSIZE( m_szTargetDirectory ) );
	V_StripTrailingSlash( m_szTargetDirectory );
	V_FixSlashes( m_szTargetDirectory );
	V_strncpy( m_szTargetFilename, V_UnqualifiedFileName( lpszFilename ), ARRAYSIZE( m_szTargetFilename ) );

	m_UGCStatus = UGCFILEREQUEST_UPLOADING;
	m_flIOStartTime = gpGlobals->realtime;

	return m_UGCStatus;
}

//-----------------------------------------------------------------------------
// Purpose: FileShare complete for a file request
//-----------------------------------------------------------------------------
void CUGCFileRequest::Steam_OnFileShare( RemoteStorageFileShareResult_t *pResult, bool bError )
{
	char szFilename[MAX_PATH];
	GetFullPath( szFilename, ARRAYSIZE(szFilename) );
	
	if ( bError )
	{
		ThrowError( "[UGC] Upload of file %s to Steam cloud failed!\n", szFilename );
		return;
	}

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] File %s shared to user cloud. UGC ID: %llu (%f)\n", szFilename, pResult->m_hFile, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	// Save the return handle
	m_hCloudID = pResult->m_hFile;

	MarkCompleteAndFree();
}

//-----------------------------------------------------------------------------
// Purpose: UGDownload complete for a file request
//-----------------------------------------------------------------------------
void CUGCFileRequest::Steam_OnUGCDownload( RemoteStorageDownloadUGCResult_t *pResult, bool bError )
{
	// Completed.  Did we succeed?
	if ( bError || pResult->m_eResult != k_EResultOK )
	{
		ThrowError( "[UGC] Download of file %s from cloud failed with result %d (%llu)\n", pResult->m_pchFileName, pResult->m_eResult, m_hCloudID );
		return;
	}

	// Make sure we got back the file we were expecting
	Assert( pResult->m_hFile == m_hCloudID );

	// Fetch file details
	AppId_t nAppID;
	char *pchName;
	int32 nFileSizeInBytes = -1;
	CSteamID steamIDOwner;
	ISteamRemoteStorage *pRemoteStorage = GetISteamRemoteStorage();
	if ( !pRemoteStorage->GetUGCDetails( m_hCloudID, &nAppID, &pchName, &nFileSizeInBytes, &steamIDOwner ) || nFileSizeInBytes <= 0 )
	{
		ThrowError( "[UGC] Unable to retrieve cloud file %s (%llu) info from Steam\n", pResult->m_pchFileName, pResult->m_hFile );
		return;
	}

	// Allocate a temporary buffer
	m_bufContents.Clear();
	m_bufContents.SeekPut( CUtlBuffer::SEEK_HEAD, nFileSizeInBytes );

	// Read in the data
	if ( pRemoteStorage->UGCRead( m_hCloudID, m_bufContents.Base(), nFileSizeInBytes, 0, k_EUGCRead_ContinueReadingUntilFinished ) != nFileSizeInBytes )
	{
		ThrowError( "[UGC] Failed call to UGCRead on cloud file %s (%llu)\n", pResult->m_pchFileName, m_hCloudID );
		return;
	}

	// Save our name
	V_strncpy( m_szFileName, pchName, sizeof(m_szFileName) );

	// Take this as our target if we haven't specified one
	if ( m_szTargetFilename[0] == '\0' )
	{		
		V_strncpy( m_szTargetFilename, V_GetFileName( pchName ), sizeof(m_szTargetFilename) );
	}

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] Read cloud file %s%c%s (%llu) (%f)\n", m_szTargetDirectory, CORRECT_PATH_SEPARATOR, m_szTargetFilename, m_hCloudID, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	char szLocalFullPath[MAX_PATH];
	GetFullPath( szLocalFullPath, sizeof(szLocalFullPath) );

	// Make sure the directory exists if we're creating one
	if ( m_szTargetDirectory != NULL )
	{
		filesystem->CreateDirHierarchy( m_szTargetDirectory, "DEFAULT_WRITE_PATH" );
	}
	else
	{
		char szDirectory[MAX_PATH];
		Q_FileBase( szLocalFullPath, szDirectory, sizeof(szDirectory) );
		filesystem->CreateDirHierarchy( szDirectory, "DEFAULT_WRITE_PATH" );
	}

	// Async write this to disc with monitoring
	if ( g_pFullFileSystem->AsyncWrite( szLocalFullPath, m_bufContents.Base(), m_bufContents.TellPut(), false, false, &m_AsyncControl ) < 0 )
	{
		// Async write failed immediately!
		ThrowError( "[UGC] Async write of downloaded file %s failed\n", szLocalFullPath );
		return;
	}				

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Msg( LOG_WORKSHOP, "[UGC] Async write started for %s (%llu) (%f)\n", szLocalFullPath, m_hCloudID, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

	// Mark us as having started out download
	m_UGCStatus = UGCFILEREQUEST_DOWNLOAD_WRITING;
}

//-----------------------------------------------------------------------------
// Purpose: Poll for status and drive the process forward
//-----------------------------------------------------------------------------

UGCFileRequestStatus_t CUGCFileRequest::Update( void )
{
	switch ( m_UGCStatus )
	{
		// Handle the async write of the file to disc
	case UGCFILEREQUEST_DOWNLOAD_WRITING:
		{
#ifdef FILEREQUEST_IO_STALL
			if ( m_nIOStallType == FILEREQUEST_STALL_WRITE )
			{
				// If we're stalling, then pretend that we're going at a uniformly slow pace through the duration of the stall time
				const float flStallTime = gpGlobals->realtime - m_flIOStallStart;
				m_flDownloadProgress = RemapValClamped( flStallTime, 0, m_flIOStallDuration, 0.0f, 1.0f );
				
				if ( flStallTime < m_flIOStallDuration )
					return UGCFILEREQUEST_DOWNLOAD_WRITING;
			}
#endif // FILEREQUEST_IO_STALL

			// Monitor the async write progress and clean up after we're done
			if ( m_AsyncControl )
			{
				FSAsyncStatus_t status = g_pFullFileSystem->AsyncStatus( m_AsyncControl );
				switch ( status )
				{
				case FSASYNC_STATUS_PENDING:
				case FSASYNC_STATUS_INPROGRESS:
				case FSASYNC_STATUS_UNSERVICED:
					return UGCFILEREQUEST_DOWNLOAD_WRITING;

				case FSASYNC_ERR_FILEOPEN:
					return ThrowError( "[UGC] Unable to write file to disc!\n" );
				}

				// Finish the read
				g_pFullFileSystem->AsyncFinish( m_AsyncControl );
				g_pFullFileSystem->AsyncRelease( m_AsyncControl );
				m_AsyncControl = NULL;

#ifdef LOG_FILEREQUEST_PROGRESS
				Log_Msg( LOG_WORKSHOP, "[UGC] Async write completed for %s%c%s (%llu) (%f)\n", m_szTargetDirectory, CORRECT_PATH_SEPARATOR, m_szTargetFilename, m_hCloudID, gpGlobals->realtime );
#endif // LOG_FILEREQUEST_PROGRESS

				MarkCompleteAndFree();
				return m_UGCStatus;
			}

			// Somehow we lost the handle to our async status or got a spurious call in here!
			return ThrowError( "[UGC] Lost handle to async handle for downloaded file write!\n" );
		}
		break;

		// Handle starting up a download
	case UGCFILEREQUEST_READY:
	case UGCFILEREQUEST_UPLOADING:
		return m_UGCStatus;
		break;

	case UGCFILEREQUEST_FINISHED:
		// Progress is complete
		m_flDownloadProgress = 1.0f;
		return m_UGCStatus;
		break;

	case UGCFILEREQUEST_DOWNLOADING:
		{
#ifdef FILEREQUEST_IO_STALL
			// If we're stalling, then pretend that we're going at a uniformly slow pace through the duration of the stall time
			m_flDownloadProgress = RemapValClamped( ( gpGlobals->realtime - m_flIOStallStart ), 0, m_flIOStallDuration, 0.0f, 1.0f );
#else
			// Find the progress of our current download
			int32 nBytesDownloaded, nBytesExpected;
			GetISteamRemoteStorage()->GetUGCDownloadProgress( m_hCloudID, &nBytesDownloaded, &nBytesExpected );
			if ( nBytesExpected != 0 )
			{
				// Store off our progress on this file
				m_flDownloadProgress = ((float)nBytesDownloaded/(float)nBytesExpected);
			}
#endif // FILEREQUEST_IO_STALL

			return m_UGCStatus;
		}
		break;

		// An error has occurred while trying to handle the user's request
	default:
	case UGCFILEREQUEST_ERROR:
		return UGCFILEREQUEST_ERROR;
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get the local file name on disk, accounting for target directories and filenames
//-----------------------------------------------------------------------------
void CUGCFileRequest::GetFullPath( char *pDest, size_t strSize ) const
{
	V_SafeComposeFilename( GetDirectory(), GetFilename(), pDest, strSize );
}

//-----------------------------------------------------------------------------
// Purpose: Name on disk if not the same as in the cloud
//-----------------------------------------------------------------------------
const char *CUGCFileRequest::GetFilename( void ) const 
{ 
	return ( m_szTargetFilename[0] == '\0' ) ? m_szFileName : m_szTargetFilename; 
}

//-----------------------------------------------------------------------------
// Purpose: Get the local directory on disk, accounting for target directories
//-----------------------------------------------------------------------------
const char *CUGCFileRequest::GetDirectory( void ) const
{
	return ( m_szTargetDirectory[0] == '\0' ) ? NULL : m_szTargetDirectory;
}

//
// Marks the file request as complete and frees its internal buffers
//

void CUGCFileRequest::MarkCompleteAndFree( void ) 
{ 
	m_bufContents.Clear();
	m_UGCStatus = UGCFILEREQUEST_FINISHED;

#ifdef LOG_FILEREQUEST_PROGRESS
	char szFilename[MAX_PATH];
	GetFullPath( szFilename, ARRAYSIZE(szFilename) );

	Log_Msg( LOG_WORKSHOP, "[UGC] File %s (%llu) finished all operations! (Duration: %f seconds)\n", szFilename, m_hCloudID, gpGlobals->realtime-m_flIOStartTime );
#endif // LOG_FILEREQUEST_PROGRESS
}

//
//  Sets the file request into an error state
//

UGCFileRequestStatus_t CUGCFileRequest::ThrowError( const char *lpszFormat, ... )
{
	va_list marker;
	va_start( marker, lpszFormat );
	Q_vsnprintf( m_szErrorText, sizeof( m_szErrorText ), lpszFormat, marker );
	va_end( marker );	

#ifdef LOG_FILEREQUEST_PROGRESS
	Log_Warning( LOG_WORKSHOP, "%s", m_szErrorText );
#endif // LOG_FILEREQUEST_PROGRESS

	m_UGCStatus = UGCFILEREQUEST_ERROR;

	return m_UGCStatus;
}

#endif // !NO_STEAM

//-----------------------------------------------------------------------------
// Purpose: Same as V_ComposeFilename but can deal with NULL pointers for the directory (meaning non-existant)
//-----------------------------------------------------------------------------
void V_SafeComposeFilename( const char *pPathIn, const char *pFilenameIn, char *pDest, size_t nDestSize )
{
	// If we've passed in a directory, then start with it
	if ( pPathIn != NULL )
	{
		V_strncpy( pDest, pPathIn, nDestSize );
		V_FixSlashes( pDest );
		V_AppendSlash( pDest, nDestSize );
	}
	else
	{
		// Make sure we're clear
		pDest[0] = '\0';
	}

	if ( pFilenameIn != NULL )
	{
		// Tack on the filename and fix slashes
		V_strncat( pDest, pFilenameIn, nDestSize, COPY_ALL_CHARACTERS );
		V_FixSlashes( pDest );
	}
}

