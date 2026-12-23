#include "cbase.h"
#include "asw_ammo_quest_item_shared.h"
#include "asw_ammodef.h"
#include "persistent_item_system.h"
#include "item_creation.h"

#ifndef CLIENT_DLL
	#include "asw_game_resource.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#ifndef CLIENT_DLL
	int CASW_Ammo_Quest_Item::m_nTotalQuestItems = 0;
#endif


IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Ammo_Quest_Item, DT_ASW_Ammo_Quest_Item )

BEGIN_NETWORK_TABLE( CASW_Ammo_Quest_Item, DT_ASW_Ammo_Quest_Item )
#ifndef CLIENT_DLL
// sendprops
	SendPropString( SENDINFO( m_IconTextureName ) ),
	SendPropString( SENDINFO( m_PrintName ) ),
	SendPropBool( SENDINFO( m_bDisabled ) ),
#else
// recvprops
	RecvPropString( RECVINFO( m_IconTextureName ) ),
	RecvPropString( RECVINFO( m_PrintName ) ),
	RecvPropBool( RECVINFO( m_bDisabled ) ),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Ammo_Quest_Item )

END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( asw_ammo_quest_item, CASW_Ammo_Quest_Item );
PRECACHE_WEAPON_REGISTER(asw_ammo_quest_item);


#ifndef CLIENT_DLL

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Ammo_Quest_Item )
	DEFINE_AUTO_ARRAY_KEYFIELD( m_IconTextureName, FIELD_CHARACTER, "icontexturename" ),
	DEFINE_AUTO_ARRAY_KEYFIELD( m_PrintName, FIELD_CHARACTER, "printname" ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
END_DATADESC()

#endif


CASW_Ammo_Quest_Item::CASW_Ammo_Quest_Item()
{
#ifndef CLIENT_DLL
	Q_strcpy( m_IconTextureName.GetForModify(), "" );
	Q_strcpy( m_PrintName.GetForModify(), "" );

	m_nTotalQuestItems++;
#else
	Q_snprintf(m_szUseIconText, sizeof(m_szUseIconText), "#asw_take_quest_item_ammo");
	Q_snprintf(m_szNoGunText, sizeof(m_szNoGunText), "");
	Q_snprintf(m_szAmmoFullText, sizeof(m_szAmmoFullText), "#asw_quest_item_ammo_full");	
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_QUEST_ITEM");
	Q_snprintf(m_szIconTexture, sizeof(m_szIconTexture), "vgui/swarm/UseIcons/UseIconTakeFlares");
#endif
}

CASW_Ammo_Quest_Item::~CASW_Ammo_Quest_Item()
{
#ifndef CLIENT_DLL
	m_nTotalQuestItems--;
#endif
}


#ifndef CLIENT_DLL

void CASW_Ammo_Quest_Item::Spawn( void )
{
	Precache();	

	CScriptCreatedItem *pItem = GetAttributeContainer()->GetItem();
	if ( pItem->IsValid() )
	{	
		BaseClass::Spawn();
		SetIdentified( true );
		m_iAmmoIndex = GetAmmoDef()->Index("ASW_QUEST_ITEM");
		m_iMaxClipCount = 250;
	}
	else
	{
		//Msg( "m_iItemDefinitionIndex is equal to -1!!!" );
		ConvertAmmoPickupToAmmoItem();
	}
}

bool CASW_Ammo_Quest_Item::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "icontexturename" ) )
	{
		if ( StringHasPrefix( szValue, "vgui/" ) )
		{
			// Skip the "vgui/" prefix
			szValue += 5;
		}

		Q_strcpy( m_IconTextureName.GetForModify(), szValue );
	}
	else if ( FStrEq( szKeyName, "printname" ) )
	{
		Q_strcpy( m_PrintName.GetForModify(), szValue );
	}
	else
	{
		return BaseClass::KeyValue( szKeyName, szValue );
	}

	return true;
}

// changes a mapper placed pickup into a item system generated one
void CASW_Ammo_Quest_Item::ConvertAmmoPickupToAmmoItem( void )
{
	randomitemcriteria_t pCriteria;
	pCriteria.iItemLevel = 1;
	pCriteria.pszItemName = GetClassname();
	pCriteria.iItemQuality = AE_RARITY1;
	pCriteria.vecAbsOrigin = GetAbsOrigin();
	pCriteria.vecAbsAngles = GetAbsAngles();
	CASW_Ammo *pAmmo = dynamic_cast<CASW_Ammo*>( ItemGeneration()->GenerateRandomItem( &pCriteria ) );
	if ( pAmmo )
	{
		pAmmo->CopyInfoFromOther( this );
		UTIL_Remove( this );
	}
}

void CASW_Ammo_Quest_Item::CopyInfoFromOther( CASW_Ammo *otherAmmo )
{
	BaseClass::CopyInfoFromOther( otherAmmo );

	const CASW_Ammo_Quest_Item *pOtherAmmo = dynamic_cast<const CASW_Ammo_Quest_Item *>( otherAmmo );
	Q_strcpy( m_IconTextureName.GetForModify(), pOtherAmmo->m_IconTextureName.Get() );
	Q_strcpy( m_PrintName.GetForModify(), pOtherAmmo->m_PrintName.Get() );
	m_bDisabled = pOtherAmmo->m_bDisabled;

	CScriptCreatedItem *pItem = ( GetAttributeContainer() ? GetAttributeContainer()->GetItem() : NULL );

	if ( pItem )
	{
		pItem->SetItemName( GetPrintName() );
	}
}

void CASW_Ammo_Quest_Item::InputEnable( inputdata_t &inputdata )
{
	m_bDisabled = false;
}

void CASW_Ammo_Quest_Item::InputDisable( inputdata_t &inputdata )
{
	m_bDisabled = true;
}

#else

void CASW_Ammo_Quest_Item::OnDataChanged( DataUpdateType_t type )
{	
	BaseClass::OnDataChanged( type );

	if ( type == DATA_UPDATE_CREATED )
	{
		if ( *m_PrintName )
		{
			CScriptCreatedItem *pItem = ( GetAttributeContainer() ? GetAttributeContainer()->GetItem() : NULL );

			if ( pItem )
			{
				pItem->SetItemName( GetPrintName() );
			}
		}
	}
}

const char *CASW_Ammo_Quest_Item::GetSparkleEffectName( void )
{
	return "quest_item_sparkle";
}

#endif


bool CASW_Ammo_Quest_Item::AllowedToPickup( CASW_Marine *pMarine )
{
	return ( !m_bDisabled && BaseClass::AllowedToPickup( pMarine ) );
}


const char *CASW_Ammo_Quest_Item::GetViewModel( int viewmodelindex ) const
{
	char *szModel = (char *)STRING( GetModelName() );
	if ( szModel && *szModel )
	{
		return szModel;
	}

	return BaseClass::GetViewModel( viewmodelindex );
}

const char *CASW_Ammo_Quest_Item::GetWorldModel( void ) const
{
	char *szModel = (char *)STRING( GetModelName() );
	if ( szModel && *szModel )
	{
		return szModel;
	}

	return BaseClass::GetWorldModel();
}

const char *CASW_Ammo_Quest_Item::GetPrintName( void ) const
{
	if ( *m_PrintName )
	{
		return m_PrintName;
	}

	return BaseClass::GetPrintName();
}

const char *CASW_Ammo_Quest_Item::GetEquipIconName( void )
{
	if ( *m_IconTextureName )
	{
		return m_IconTextureName;
	}

	return BaseClass::GetEquipIconName();
}
