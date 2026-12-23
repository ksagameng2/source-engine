#include "cbase.h"
#include "dota_npc_building.h"
#include "dota_player.h"
#include "ai_planesolver.h"

BEGIN_DATADESC( CDOTA_BaseNPC_Building )
DEFINE_KEYFIELD( m_iszLinkedUnit,			FIELD_STRING,	"link" ),
DEFINE_KEYFIELD( m_bVulnerableOnCreepSpawn,	FIELD_BOOLEAN,	"vulnerableoncreepspawn" ),
DEFINE_KEYFIELD( m_iUpgradeIdentifier,		FIELD_INTEGER,	"upgrade_level" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_dota_building, CDOTA_BaseNPC_Building );

BEGIN_ENT_SCRIPTDESC( CDOTA_BaseNPC_Building, CDOTA_BaseNPC, "npc_dota_building" )
DEFINE_SCRIPTFUNC( IsVulnerableOnCreepSpawn, "" )
DEFINE_SCRIPTFUNC( GetLinkedTower, "" )
DEFINE_SCRIPTFUNC( GetUpgradeIdentifier, "" )
END_SCRIPTDESC()

BEGIN_NETWORK_TABLE( CDOTA_BaseNPC_Building, DT_DOTA_BaseNPC_Building )
END_SEND_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( DOTA_BaseNPC_Building, DT_DOTA_BaseNPC_Building )

LINK_ENTITY_TO_CLASS( npc_dota_tower, CDOTA_BaseNPC_Tower );


//-----------------------------------------------------------------------------------------------------
void CDOTA_BaseNPC_Building::Spawn( void )
{
	BaseClass::Spawn();

	AddObstructionProperty( DOTA_OBSTRUCTION_PROPERTY_BUILDING );
}

bool CDOTA_BaseNPC_Building::IsVulnerableOnCreepSpawn( void )
{
	return !!m_bVulnerableOnCreepSpawn;
}

int CDOTA_BaseNPC_Building::GetUpgradeIdentifier( void )
{
	return m_iUpgradeIdentifier;
}

void CDOTA_BaseNPC_Building::GetLinkedTower( HSCRIPT entities )
{
	CUtlVector<char *>szScripts;
	V_SplitString( STRING(m_iszLinkedUnit), ";", szScripts);

	for( int i = 0 ; i < szScripts.Count() ; i++ )
	{
		if ( Q_strlen( szScripts[i] ) > 0 )
		{
			CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, szScripts[i] );

			if ( pEntity )
			{
				char szEntName[256];
				V_strncpy( szEntName, STRING( pEntity->GetEntityName() ), ARRAYSIZE(szEntName) );

				char *pAmpersand = V_strrchr( szEntName, '&' );
				if ( pAmpersand )
					*pAmpersand = 0;

				g_pScriptVM->SetValue( entities, szEntName, ToHScript( pEntity ) );
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------------
void CDOTA_BaseNPC_Building::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();
}


class CDOTA_Fountain : public CDOTA_BaseNPC_Building
{
	DECLARE_CLASS( CDOTA_Fountain, CDOTA_BaseNPC_Building );
public:
	
	void Spawn( void ) 
	{
		BaseClass::Spawn();
		m_iDayTimeVisionRange = 600;
	}
};

LINK_ENTITY_TO_CLASS( ent_dota_fountain, CDOTA_Fountain );