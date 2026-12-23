#include "cbase.h"
#include "asw_edit_entities.h"
#include "KeyValues.h"
#include "env_projectedtexture.h"
#include "filesystem.h"
#include "fgdlib/fgdlib.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//==========================================================================================================================

GameData* g_pGameData = NULL;
GameData* GetGameData()
{
	if ( !g_pGameData )
	{
		g_pGameData = new GameData;
		static char fullpath[ 512 ];
		g_pFullFileSystem->RelativePathToFullPath( "../bin/infested.fgd", "GAME", fullpath, sizeof( fullpath ) );
		if ( !g_pGameData->Load( fullpath ) )
		{
			Warning( "Error loading infested.fgd\n" );
		}
	}
	return g_pGameData;
}

// ========================================================================================

CASW_Changed_Entity::CASW_Changed_Entity( CBaseEntity *pEnt )
{
	m_hEntity = pEnt;

	m_vecOriginalPosition = pEnt->GetAbsOrigin();
	m_angOriginalRotation = pEnt->GetAbsAngles();
	m_vecPosition = pEnt->GetAbsOrigin();
	m_angRotation = pEnt->GetAbsAngles();
	m_pChangedKeys = new KeyValues( "Changed" );
}
// ========================================================================================

void SendProxy_String_tToString( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

IMPLEMENT_SERVERCLASS_ST( CASW_Edit_Entities, DT_ASW_Edit_Entities )	
	SendPropArray( SendPropString( SENDINFO_ARRAY( m_iszKeyNames ), 0, SendProxy_String_tToString ), m_iszKeyNames ),
	SendPropArray( SendPropString( SENDINFO_ARRAY( m_iszHumanNames ), 0, SendProxy_String_tToString ), m_iszHumanNames ),
	SendPropArray( SendPropString( SENDINFO_ARRAY( m_iszValues ), 0, SendProxy_String_tToString ), m_iszValues ),
	SendPropEHandle( SENDINFO ( m_hSelectedEntity ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( asw_edit_entities, CASW_Edit_Entities );

CHandle< CASW_Edit_Entities > g_hEditEntities;

CASW_Edit_Entities *EditEntities( void )
{	
	return g_hEditEntities.Get();
}

CASW_Edit_Entities::CASW_Edit_Entities()
{
	m_szFilename[0] = 0;
	m_pMapKeys = NULL;
	ClearPropertyList();
}

CASW_Edit_Entities::~CASW_Edit_Entities()
{

}

bool CASW_Edit_Entities::ClientCommand( const CCommand &args )
{
	if ( !sv_cheats->GetBool() )
		return false;

	const char *pcmd = args[0];

	if ( FStrEq( pcmd, "cl_selectent" ) )
	{
		int iEntIndex = atoi( args[1] );
		CBaseEntity *pEnt = CBaseEntity::Instance( iEntIndex );
		if ( !pEnt )
		{
			Msg( "Couldn't start editing entity %d as couldn't find it on the server!\n", iEntIndex );
			return true;
		}
		SelectEntity( pEnt );
		return true;
	}
	else if ( FStrEq( pcmd, "cl_editent" ) )
	{
		int iEntIndex = atoi( args[1] );
		CBaseEntity *pEnt = CBaseEntity::Instance( iEntIndex );
		if ( !pEnt )
		{
			Msg( "Couldn't edit entity %d as couldn't find it on the server!\n", iEntIndex );
			return true;
		}
		int iPropertyIndex = atoi( args[2] );

		CASW_Changed_Entity* pChanged = GetChanged( pEnt, true );
		if ( !pChanged )
		{
			Msg( "Couldn't create a record for entity %d\n", iEntIndex );
			return true;
		}
		Msg( "cl_edit_ent: arg without quotes is %s\n", args[3] );
		
		// update entity with new properties
		pEnt->KeyValue( STRING( m_iszKeyNames[iPropertyIndex] ), args[3] );		// TODO: fix args with spaces in
		
		pChanged->m_pChangedKeys->SetString( STRING( m_iszKeyNames[iPropertyIndex] ), args[3] );
		
		return true;
	}
	else if ( FStrEq( pcmd, "cl_moveent" ) )
	{
		int iEntIndex = atoi( args[1] );
		float x = atof( args[2] );
		float y = atof( args[3] );
		float z = atof( args[4] );

		CBaseEntity *pEnt = CBaseEntity::Instance( iEntIndex );
		if ( !pEnt )
		{
			Msg( "Couldn't move entity %d as couldn't find it on the server!\n", iEntIndex );
			return true;
		}
		CASW_Changed_Entity* pChanged = GetChanged( pEnt, true );
		if ( !pChanged )
		{
			Msg( "Couldn't create a record for entity %d\n", iEntIndex );
			return true;
		}

		// make sure dynamic lights are set to update always
		CEnvProjectedTexture *pProjectedTexture = dynamic_cast< CEnvProjectedTexture* >( pEnt );
		if ( pProjectedTexture )
		{
			variant_t emptyVariant;
			pProjectedTexture->AcceptInput( "AlwaysUpdateOn", pProjectedTexture, pProjectedTexture, emptyVariant, 0 );
		}

		Vector vecNewPos = Vector( x, y, z );
		//pEnt->SetAbsOrigin( vecNewPos );
		//Msg( "Moving ent %d %s to %f %f %f\n", pEnt->entindex(), pEnt->GetClassname(), x, y, z );
		pEnt->Teleport( &vecNewPos, &pEnt->GetAbsAngles(), &vec3_origin );

		pChanged->m_vecPosition = vecNewPos;
		return true;
	}
	else if ( FStrEq( pcmd, "cl_rotateent" ) )
	{
		int iEntIndex = atoi( args[1] );
		float x = atof( args[2] );
		float y = atof( args[3] );
		float z = atof( args[4] );

		CBaseEntity *pEnt = CBaseEntity::Instance( iEntIndex );
		if ( !pEnt )
		{
			Msg( "Couldn't move entity %d as couldn't find it on the server!\n", iEntIndex );
			return true;
		}
		CASW_Changed_Entity* pChanged = GetChanged( pEnt, true );
		if ( !pChanged )
		{
			Msg( "Couldn't create a record for entity %d\n", iEntIndex );
			return true;
		}

		// make sure dynamic lights are set to update always
		CEnvProjectedTexture *pProjectedTexture = dynamic_cast< CEnvProjectedTexture* >( pEnt );
		if ( pProjectedTexture )
		{
			variant_t emptyVariant;
			pProjectedTexture->AcceptInput( "AlwaysUpdateOn", pProjectedTexture, pProjectedTexture, emptyVariant, 0 );
		}

		QAngle vecNewAng = QAngle( x, y, z );
		//pEnt->SetAbsAngles( vecNewAng );
		//Msg( "Moving ent %d %s to %f %f %f\n", pEnt->entindex(), pEnt->GetClassname(), x, y, z );
		pEnt->Teleport( &pEnt->GetAbsOrigin(), &vecNewAng, &vec3_origin );

		pChanged->m_angRotation = vecNewAng;
		return true;
	}
	return false;
}

CASW_Changed_Entity* CASW_Edit_Entities::GetChanged( CBaseEntity *pEnt, bool bCreate )
{
	if ( !pEnt )
		return NULL;

	for ( int i = 0; i < m_Changed.Count(); i++ )
	{
		if ( m_Changed[i]->m_hEntity.Get() == pEnt )
			return m_Changed[i];
	}

	// we haven't previously changed this entity, so make a new entry for it
	CASW_Changed_Entity *pChanged = new CASW_Changed_Entity( pEnt );
	m_Changed.AddToTail( pChanged );
	return pChanged;
}

void CASW_Edit_Entities::UpdateVMF()
{
	// grab filename of VMF from launch options
	KeyValues *pLaunchOptions = engine->GetLaunchOptions();
	if ( !pLaunchOptions )
		return;

	KeyValues *pKey = pLaunchOptions->GetFirstSubKey();
	bool bFoundEdit = false;
	m_szFilename[0] = 0;
	while ( pKey )
	{
		if ( !Q_stricmp( pKey->GetString(), "edit" ) )
		{
			bFoundEdit = true;
		}
		else if ( bFoundEdit )		// VMF filename always comes after "edit" on the command line
		{
			Q_snprintf( m_szFilename, sizeof( m_szFilename ), pKey->GetString() );
			break;
		}
		pKey = pKey->GetNextKey();
	}

	if ( m_szFilename[0] == 0 )
	{
		Msg( "Couldn't update VMF as couldn't find the VMF name from the launch options\n" );
		return;
	}

	if ( !LoadVMF() )
	{
		Msg( "Failed to load VMF %s\n", m_szFilename );
		return;
	}

	// Update entries in our keys
	for ( int i = 0; i < m_Changed.Count(); i++ )
	{
		CASW_Changed_Entity *pChanged = m_Changed[i];
		if ( !pChanged || !pChanged->m_hEntity.Get() )
			continue;

		CBaseEntity *pEnt = pChanged->m_hEntity.Get();
		KeyValues *pEntityKeys = FindEntityInMapKeys( pEnt->GetClassname(), pChanged->m_vecOriginalPosition, pChanged->m_angOriginalRotation );
		if ( !pEntityKeys )
		{
			Warning( "Failed to update entity %s at %f %f %f as couldn't find an entity of that class at that position in the vmf\n", 
				pEnt->GetClassname(), VectorExpand( pEnt->GetAbsOrigin() ) );
			continue;
		}

		if ( pEnt->GetAbsOrigin() != pChanged->m_vecOriginalPosition )
		{
			pEntityKeys->SetString( "origin", UTIL_VarArgs( "%f %f %f", pEnt->GetAbsOrigin().x, pEnt->GetAbsOrigin().y, pEnt->GetAbsOrigin().z ) );
		}
		if ( pEnt->GetAbsAngles() != pChanged->m_angOriginalRotation )
		{
			pEntityKeys->SetString( "angles", UTIL_VarArgs( "%f %f %f", pEnt->GetAbsOrigin().x, pEnt->GetAbsOrigin().y, pEnt->GetAbsOrigin().z ) );
		}
		for ( KeyValues *pKey = pChanged->m_pChangedKeys->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
		{
			pEntityKeys->SetString( pKey->GetName(), pKey->GetString() );
		}
	}


	if ( !SaveVMF() )
	{
		Msg( "Failed to save VMF %s\n", m_szFilename );
		return;
	}

	m_Changed.PurgeAndDeleteElements();
}

bool CASW_Edit_Entities::LoadVMF()
{
	if ( m_szFilename[0] == 0 )
	{
		Msg( "Couldn't LoadVMF as filename is blank\n" );
		return false;
	}

	if ( m_pMapKeys )
	{
		m_pMapKeys->deleteThis();
	}
	m_pMapKeys = new KeyValues( "Map" );
	if ( !m_pMapKeys->LoadFromFile( g_pFullFileSystem, m_szFilename, "GAME" ) )
	{
		Msg( "Failed to LoadFromFile %s\n", m_szFilename );
		return false;
	}

	return true;
}

bool CASW_Edit_Entities::SaveVMF()
{
	if ( m_szFilename[0] == 0 )
	{
		Msg( "Couldn't SaveVMF as filename is blank\n" );
		return false;
	}
	if ( !m_pMapKeys )
	{
		Msg( "Couldn't SaveVMF as keys are NULL\n" );
		return false;
	}

	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	for ( KeyValues *pKey = m_pMapKeys; pKey; pKey = pKey->GetNextKey() )
	{
		pKey->RecursiveSaveToFile( buf, 0 );			
	}
	if ( !g_pFullFileSystem->WriteFile( m_szFilename, "GAME", buf ) )
	{
		Msg( "Failed to SaveToFile %s\n", m_szFilename );
		return false;
	}

	return true;
}

#define ENTITY_POS_EPSILON 0.1f
#define ENTITY_ANG_EPSILON 5
KeyValues* CASW_Edit_Entities::FindEntityInMapKeys( const char *szClassName, const Vector& vecPos, const QAngle& angRot )
{
	if ( !m_pMapKeys )
		return NULL;

	// look for entity keys
	for ( KeyValues *pKeys = m_pMapKeys; pKeys; pKeys = pKeys->GetNextKey() )
	{
		if ( !Q_stricmp( pKeys->GetName(), "entity" ) )
		{
			if ( !Q_stricmp( pKeys->GetString( "classname" ), szClassName ) )
			{
				Vector vecEntityOrigin = vec3_origin;
				QAngle vecEntityAngle = vec3_angle;
				const char *szOrigin = pKeys->GetString( "origin" );
				const char *szAngle = pKeys->GetString( "angles" );

				sscanf( szOrigin, "%f %f %f", &vecEntityOrigin.x, &vecEntityOrigin.y, &vecEntityOrigin.z );
				sscanf( szAngle, "%f %f %f", &vecEntityAngle.x, &vecEntityAngle.y, &vecEntityAngle.z );

				if ( ( vecEntityOrigin - vecPos ).Length() <= ENTITY_POS_EPSILON )
				{
					QAngle angDiff = ( vecEntityAngle - angRot );
					if ( angDiff.x <= ENTITY_ANG_EPSILON && angDiff.y <= ENTITY_ANG_EPSILON && angDiff.z <= ENTITY_ANG_EPSILON )
					{
						return pKeys;
					}
				}
			}
		}
	}
	return NULL;
}

void CASW_Edit_Entities::SelectEntity( CBaseEntity *pEnt )
{
	if ( m_hSelectedEntity.Get() == pEnt )
		return;

	m_hSelectedEntity = pEnt;
	UpdatePropertyList();
}

void CASW_Edit_Entities::UpdatePropertyList()
{
	if ( !m_hSelectedEntity.Get() || !GetGameData() )
	{
		ClearPropertyList();
		return;
	}

	CBaseEntity *pEnt = m_hSelectedEntity.Get();

	GDclass* pGDClass = GetGameData()->ClassForName( pEnt->GetClassname() );
	if ( !pGDClass )
	{
		Warning( "Couldn't update propertly list for entity %s as couldn't find it's GDclass\n", pEnt->GetClassname() );
		ClearPropertyList();
		return;
	}

	int iPropertyIndex = 0;
	for ( int iVar = 0; iVar < ASW_MAX_EDIT_PROPERTIES && iVar < pGDClass->GetVariableCount(); iVar++ )
	{
		GDinputvariable *pVar = pGDClass->GetVariableAt( iVar );
		if ( !pVar )
			continue;

		m_iszKeyNames.Set( iPropertyIndex, AllocPooledString( pVar->GetName() ) );
		m_iszHumanNames.Set( iPropertyIndex, AllocPooledString( pVar->GetLongName() ) );

		static char buffer[ASW_MAX_EDIT_PROPERTY_LENGTH];
		bool bFoundValue = false;

		if ( !Q_stricmp( pVar->GetName(), "model" ) )		// HACK: Pull model name directly.  Grabbing it from the datadesc using GetKeyValue returns corrupt data
		{
			Q_snprintf( buffer, sizeof( buffer ), "%s", STRING( pEnt->GetModelName() ) );
			bFoundValue = true;
		}
		else if ( pEnt->GetKeyValue( pVar->GetName(), buffer, ASW_MAX_EDIT_PROPERTY_LENGTH ) )
		{
			bFoundValue = true;
		}
		
		if ( !bFoundValue )
		{
			m_iszValues.Set( iPropertyIndex, AllocPooledString( "N/A" ) );
			Msg( "Failed to get keyvalue %s from ent %s\n", pVar->GetName(), pEnt->GetClassname() );
			continue;
		}

		m_iszValues.Set( iPropertyIndex, AllocPooledString( buffer ) );
		iPropertyIndex++;
	}

	// clear the remaining rows
	ClearPropertyList( iPropertyIndex );
}

void CASW_Edit_Entities::ClearPropertyList( int iStartIndex )
{
	for ( int i = iStartIndex; i < ASW_MAX_EDIT_PROPERTIES; i++ )
	{
		m_iszKeyNames.Set( i, NULL_STRING );
		m_iszHumanNames.Set( i, NULL_STRING );
		m_iszValues.Set( i, NULL_STRING );
	}	
}

// always send this info to players
int CASW_Edit_Entities::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

void cc_asw_edit_entities_save( const CCommand& args )
{
	if ( !EditEntities() )
		return;

	EditEntities()->UpdateVMF();
}

ConCommand asw_edit_entities_save( "asw_edit_entities_save", cc_asw_edit_entities_save, "Saves any entities that you have edited", FCVAR_CHEAT );

void cc_asw_edit_entities(void)
{
	// cause a CASW_Edit_Entities to be created
	if ( !g_hEditEntities.Get() )
	{
		g_hEditEntities = dynamic_cast<CASW_Edit_Entities*>( CreateEntityByName( "asw_edit_entities" ) );
		g_hEditEntities->Spawn();
	}
}
static ConCommand asw_edit_entities_start( "asw_edit_entities_start", cc_asw_edit_entities, "Start editing dynamic lights and other entities", FCVAR_CHEAT );