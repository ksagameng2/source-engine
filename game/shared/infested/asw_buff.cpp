#include "cbase.h"
#include "asw_buff.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#include "dt_utlvector_recv.h"
#else
#include "asw_marine.h"
#include "dt_utlvector_send.h"
#endif
#include "asw_buff_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar buff_debug( "buff_debug", "0", FCVAR_REPLICATED, "Display debug info for buffs" );

//-----------------------------------------------------------------------------
// Purpose: Get at the global buff data
//-----------------------------------------------------------------------------
CASW_Buff_Data *BuffData( void )
{
	static CASW_Buff_Data *pBuffData = NULL;
	if ( !pBuffData )
	{
		pBuffData = new CASW_Buff_Data();
	}

	return pBuffData;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CASW_Buff_Data::CASW_Buff_Data( void )
{
	m_pKVBuffData = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CASW_Buff_Data::~CASW_Buff_Data( void )
{
	Shutdown();
}


//-----------------------------------------------------------------------------
// Purpose: Parse in our data files.
//-----------------------------------------------------------------------------
void CASW_Buff_Data::Init( void )
{
	Assert( m_Buffs.Count() == 0 );

	ParseBuffDataFile( "scripts/items/buffs", m_pKVBuffData );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Buff_Data::Shutdown( void )
{
	if ( m_pKVBuffData )
	{
		m_pKVBuffData->deleteThis();
		m_pKVBuffData = NULL;
	}

	m_Buffs.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: Read the specified buff data file. Add the buffs found within to our global buff list.
//-----------------------------------------------------------------------------
void CASW_Buff_Data::ParseBuffDataFile( const char *pFilename, KeyValues *pFileKV )
{
	pFileKV = new KeyValues( "BuffDatafile" );

	if ( ItemSystem()->DecryptItemFiles( pFileKV, pFilename ) == false )
	{
		pFileKV->deleteThis();
		return;
	}

	// Now parse all the buffss
	KeyValues *pKVBuff = pFileKV->GetFirstSubKey();
	while ( pKVBuff )
	{
		// Get the buff class
		const char *pszBuffClass = pKVBuff->GetString( "buff_class", NULL );
		if ( pszBuffClass )
		{
			int index = m_Buffs.AddToTail();

			m_Buffs[index].m_pszBuffName = pKVBuff->GetString( "buff_name", NULL );
			m_Buffs[index].m_pszBuffClassname = pszBuffClass;

			m_Buffs[index].m_pszParticleEffect = pKVBuff->GetString( "particle_effect", NULL );
			m_Buffs[index].m_pszParticleAttachmentName[0] = pKVBuff->GetString( "particle_attachment", NULL );
			m_Buffs[index].m_pszParticleAttachmentName[1] = pKVBuff->GetString( "particle_attachment_2", NULL );
			m_Buffs[index].m_pszParticleTracer = pKVBuff->GetString( "tracer_effect", NULL );
			m_Buffs[index].m_pszParticleTracerAttachmentName[0] = pKVBuff->GetString( "tracer_attachment_source", NULL );
			m_Buffs[index].m_pszParticleTracerAttachmentName[1] = pKVBuff->GetString( "tracer_attachment_dest", NULL );
			m_Buffs[index].m_pszStartSound = pKVBuff->GetString( "start_sound", NULL );
			m_Buffs[index].m_pszLoopSound = pKVBuff->GetString( "loop_sound", NULL );
			m_Buffs[index].m_bEnemiesOnly = pKVBuff->GetBool( "enemies_only", false );

			// Store off the keyvalue data for later instancing
			m_Buffs[index].pKVBuff = pKVBuff;

#if defined(GAME_DLL) && defined(_DEBUG)
			if ( buff_debug.GetBool() )
			{
				Msg("Parsed: %s (%s)\n", pKVBuff->GetName(), pKVBuff->GetString("buff_name", "Buff") );
			}
#endif
		}
		else
		{
			Warning("Buff \"%s\" has no specified 'buff_class'\n", pKVBuff->GetName() );
		}

		pKVBuff = pKVBuff->GetNextKey();
	}
}	

int	CASW_Buff_Data::FindBuffID( const char *szBuffName )
{
	int iElems = m_Buffs.Count();
	for ( int i = 0; i < iElems; i++ )
	{
		if ( !Q_stricmp( m_Buffs[i].m_pszBuffName, szBuffName ) )
			return i + 1;		// buff IDs start at 1
	}
	return INVALID_BUFF_ID;
}

/*
#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_ScriptCreatedAttribute );
#else
EXTERN_SEND_TABLE( DT_ScriptCreatedAttribute );
#endif

//-----------------------------------------------------------------------------

BEGIN_NETWORK_TABLE_NOBASE( CASW_Buff, DT_ASW_Buff )
#ifdef GAME_DLL
	//SendPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_BUFF, DT_ScriptCreatedAttribute ),
	SendPropDataTable( SENDINFO_DT( m_Attributes[0] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedAttribute ) ),
	SendPropDataTable( SENDINFO_DT( m_Attributes[1] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedAttribute ) ),
	SendPropDataTable( SENDINFO_DT( m_Attributes[2] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedAttribute ) ),
	SendPropDataTable( SENDINFO_DT( m_Attributes[3] ), &REFERENCE_SEND_TABLE( DT_ScriptCreatedAttribute ) ),
	SendPropInt		( SENDINFO( m_iBuffDefinitionIndex ), Q_log2( MAX_BUFF_IDS + 1) + 1, SPROP_UNSIGNED ),
#else	
	//RecvPropUtlVectorDataTable( m_Attributes, MAX_ATTRIBUTES_PER_BUFF, DT_ScriptCreatedAttribute ),
	RecvPropDataTable( RECVINFO_DT( m_Attributes[0] ), 0, &REFERENCE_RECV_TABLE( DT_ScriptCreatedAttribute ) ),
	RecvPropDataTable( RECVINFO_DT( m_Attributes[1] ), 0, &REFERENCE_RECV_TABLE( DT_ScriptCreatedAttribute ) ),
	RecvPropDataTable( RECVINFO_DT( m_Attributes[2] ), 0, &REFERENCE_RECV_TABLE( DT_ScriptCreatedAttribute ) ),
	RecvPropDataTable( RECVINFO_DT( m_Attributes[3] ), 0, &REFERENCE_RECV_TABLE( DT_ScriptCreatedAttribute ) ),
	RecvPropInt		( RECVINFO( m_iBuffDefinitionIndex ) ),
#endif
END_NETWORK_TABLE()
*/
BEGIN_DATADESC_NO_BASE( CASW_Buff )
	DEFINE_FIELD( m_iBuffDefinitionIndex, FIELD_INTEGER ),
END_DATADESC()

LINK_BUFF_TO_CLASS( asw_buff, CASW_Buff );


CASW_Buff::CASW_Buff()
{
	m_pSkillDetails = NULL;
	m_iSkillPoints = 0;
	m_iBuffDefinitionIndex = INVALID_BUFF_ID;
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		m_bAttributeUsed[i] = false;
	}
	m_bFlaggedForDeletion = false;
}

CASW_Buff::~CASW_Buff()
{
}

bool CASW_Buff::operator==( const CASW_Buff & other ) const
{
	// NOTE: Assumes you never have more than one of the same buff per manaager
	return m_iBuffDefinitionIndex == other.m_iBuffDefinitionIndex
			&& m_pBuffManager == other.m_pBuffManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Buff::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		m_bAttributeUsed[i] = false;
	}

	if ( iBuffID == INVALID_BUFF_ID )
	{
		m_iBuffDefinitionIndex = INVALID_BUFF_ID;
		return;
	}

	m_iBuffDefinitionIndex = iBuffID;
	m_flEndTime = gpGlobals->curtime + flDuration;
	m_flInitialDuration = flDuration;
	if ( buff_debug.GetBool() )
	{
		Msg( "Init buff at %f, end time is %f\n", gpGlobals->curtime, m_flEndTime );
	}

	if ( bGenerateAttributes )
	{
		GenerateAttributes();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Buff::DestroyAllAttributes( void )
{
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		m_bAttributeUsed[i] = false;
	}
	//if ( m_Attributes.Count() )
	//{
		//m_Attributes.Purge();
		//NetworkStateChanged();
	//}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CASW_Buff::AddAttribute( CScriptCreatedAttribute *pAttribute )
{
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		if ( !m_bAttributeUsed[i] )
		{
			m_Attributes[i] = *pAttribute;
			m_bAttributeUsed[i] = true;
			break;
		}
	}
	//int iIdx = m_Attributes.AddToTail();
	//m_Attributes[iIdx] = *pAttribute;
	//NetworkStateChanged();
}

//-----------------------------------------------------------------------------
// Purpose: Returns the attribute matching the specified class, carried by this entity, if it exists.
//-----------------------------------------------------------------------------
CScriptCreatedAttribute *CASW_Buff::GetAttributeByClass( const char *szAttribClass )
{
	int iAttributes = 4; //m_Attributes.Count();
	for ( int i = 0; i < iAttributes; i++ )
	{
		if ( m_bAttributeUsed[i] && !strcmp( m_Attributes[i].GetStaticData()->m_pszAttributeClass, szAttribClass ) )
			return &m_Attributes[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
buff_scriptfile_data *CASW_Buff::GetStaticData( void ) 
{ 
	buff_scriptfile_data *pRet = BuffData()->GetStaticDataForBuff( m_iBuffDefinitionIndex ); 
	return pRet;
}


//-----------------------------------------------------------------------------
// Purpose: Generate attributes on this buff
//-----------------------------------------------------------------------------
void CASW_Buff::GenerateAttributes( void )
{
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		m_bAttributeUsed[i] = false;
	}

	KeyValues *pKVData = GetStaticData()->pKVBuff;
	if ( !pKVData )
		return;

	// Generate the specific attributes specified in the keyvalues data
	KeyValues *pKVAttribKey = pKVData->FindKey( "attributes" );
	if ( pKVAttribKey )
	{
		KeyValues *pKVKey = pKVAttribKey->GetFirstSubKey();
		while ( pKVKey )
		{
			// Create the attribute & add it to the item
			CScriptCreatedAttribute *pAttribute = ItemSystem()->GenerateAttribute( pKVKey );
			if ( pAttribute )
			{
				AddAttribute( pAttribute );
				delete pAttribute;
			}

			pKVKey = pKVKey->GetNextKey();
		}
	}

	//UpdateDescription();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------

const char* CASW_Buff::GetBuffName()
{
	return GetStaticData()->m_pszBuffName;
}

void CASW_Buff::Update( float flFrameTime )
{
	if ( gpGlobals->curtime >= m_flEndTime && GetBuffManager() )
	{
		if ( buff_debug.GetBool() )
		{
			Msg( "destroying buff, end time is %f\n", m_flEndTime );
		}
		GetBuffManager()->RemoveBuff( this );
	}
}

CBaseEntity* CASW_Buff::GetOuter()
{
	return GetBuffManager() ? GetBuffManager()->GetOuter() : NULL;
}

CASW_Marine* CASW_Buff::GetMarine()
{
	return GetBuffManager() ? dynamic_cast<CASW_Marine*>( GetBuffManager()->GetOuter() ): NULL;
}

int	CASW_Buff::GetNumAttributes( void )
{
	int iCount = 0;
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_BUFF; i++ )
	{
		if ( m_bAttributeUsed[i] )
		{
			iCount++;
		}
	}
	return iCount;
}

CScriptCreatedAttribute *CASW_Buff::GetAttribute( int iIndex )
{
	Assert( iIndex >= 0 && iIndex < GetNumAttributes() );
	return &m_Attributes[iIndex];
}

void CASW_Buff::BuffRemoved()
{
#ifdef CLIENT_DLL
	RemoveEffects();
#endif
}

#ifdef CLIENT_DLL
void CASW_Buff::AddEffects()
{
	RemoveEffects();

	CBaseEntity *pEnt = GetOuter();
	if ( !pEnt )
		return;

	// send a tracer from the source of the buff to the entity being buffed
	CBaseEntity *pSource = GetBuffSource();
	if ( pSource && GetStaticData()->m_pszParticleTracer )
	{
		CNewParticleEffect *pParticleEffect = NULL;
		if ( GetStaticData()->m_pszParticleTracerAttachmentName[0] )	// source
		{	
			pParticleEffect = pSource->ParticleProp()->Create( GetStaticData()->m_pszParticleTracer, PATTACH_POINT_FOLLOW, GetStaticData()->m_pszParticleTracerAttachmentName[0] );
		}	
		else
		{
			pParticleEffect = pSource->ParticleProp()->Create( GetStaticData()->m_pszParticleTracer, PATTACH_ABSORIGIN_FOLLOW );
		}
		if ( GetStaticData()->m_pszParticleTracerAttachmentName[1] )	// dest
		{
			pSource->ParticleProp()->AddControlPoint( pParticleEffect, 1, pEnt, PATTACH_POINT_FOLLOW, GetStaticData()->m_pszParticleTracerAttachmentName[1], Vector(0,0,0) );
		}
		else
		{
			pSource->ParticleProp()->AddControlPoint( pParticleEffect, 1, pEnt, PATTACH_ABSORIGIN_FOLLOW );
		}
	}
	
	// add a constant particle effect on the entity being buffed
	if ( GetStaticData()->m_pszParticleEffect )
	{
		if ( GetStaticData()->m_pszParticleAttachmentName[0] )
		{
			m_pParticleEffect = pEnt->ParticleProp()->Create( GetStaticData()->m_pszParticleEffect, PATTACH_POINT_FOLLOW, GetStaticData()->m_pszParticleAttachmentName[0] );
			if ( GetStaticData()->m_pszParticleAttachmentName[1] )
			{
				pEnt->ParticleProp()->AddControlPoint( m_pParticleEffect, 1, pEnt, PATTACH_POINT_FOLLOW, GetStaticData()->m_pszParticleAttachmentName[1], Vector(0,0,0) );
			}
		}
		else
		{
			m_pParticleEffect = pEnt->ParticleProp()->Create( GetStaticData()->m_pszParticleEffect, PATTACH_ABSORIGIN_FOLLOW );
		}
	}

	// play start/looping sounds
	CLocalPlayerFilter filter;
	if ( GetStaticData()->m_pszStartSound )
	{
		pEnt->EmitSound( filter, pEnt->entindex(), GetStaticData()->m_pszStartSound );
	}

	if ( GetStaticData()->m_pszLoopSound )
	{
		pEnt->StopSound( GetStaticData()->m_pszLoopSound );
		pEnt->EmitSound( filter, pEnt->entindex(), GetStaticData()->m_pszLoopSound );
	}
}

void CASW_Buff::RemoveEffects()
{
	CBaseEntity *pEnt = GetOuter();
	if ( pEnt )
	{
		buff_scriptfile_data *pStaticData = GetStaticData(); 
		
		if ( pStaticData && pStaticData->m_pszLoopSound )
		{
			pEnt->StopSound( pStaticData->m_pszLoopSound );
		}

		if ( m_pParticleEffect )
		{
			pEnt->ParticleProp()->StopEmission( m_pParticleEffect );
			m_pParticleEffect = NULL;
		}
	}
}

#endif