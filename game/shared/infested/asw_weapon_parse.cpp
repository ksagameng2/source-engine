#include "cbase.h"
#include <KeyValues.h>
#include "asw_weapon_parse.h"
#include "asw_util_shared.h"

FileWeaponInfo_t* CreateWeaponInfo()
{
	return new CASW_WeaponInfo;
}



CASW_WeaponInfo::CASW_WeaponInfo()
{
	flReloadTime = 0;	// asw
	m_flBaseDamage = 0;
	m_flFireRate = 0;
	m_iNumPellets = 0;
	m_bDamageAsSingle = false;
	m_bDamageAsHealth = false;
	szEquipIcon[0] = 0;
	szEquipLongName[0] = 0;
	szEquipDescription1[0] = 0;
	szEquipDescription2[0] = 0;
	szEquipDescription3[0] = 0;
	szEquipDescription4[0] = 0;
	szAmmoIcon[0] = 0;
	szAmmo2Icon[0] = 0;
	m_szPickupSound[0] = 0;
	m_szLootDropSound[0] = 0;
	szDamageString[0] = 0;
	m_bExtra = false;
	m_bAnimationFromMarine = false;
	m_szFallbackAnimation = NULL;
	/*
	m_bTech = false;
	m_bFirstAid = false;
	m_bSpecialWeapons = false;
	m_bOfficer = false;
	*/
	m_bUnique = false;
	m_bShowCharges = false;
	m_bIsConsumable = false;
	m_bSpecialAbility = false;
	m_bNonActiveItem = false;
	m_bConstantDamage = false;
	m_bHideRightHand = false;
	m_bHideHead = false;
	m_bOffhandActivate = false;
	m_iPlayerModelSkin = 0;
	m_iWorldModelSkin = 0;

	m_fFlinchChance = 0;
	m_fStoppingPowerFlinchBonus = 0;

	m_iHUDIconOffsetX = m_iHUDIconOffsetY = 0;
	m_iHUDNumberOffsetX = m_iHUDNumberOffsetY = 0;
}


void CASW_WeaponInfo::Parse( KeyValues *pKeyValuesData, const char *szWeaponName )
{
	BaseClass::Parse( pKeyValuesData, szWeaponName );

	Q_strncpy( szViewModel, pKeyValuesData->GetString( "playermodel" ), MAX_WEAPON_STRING );
	Q_strncpy( szWorldModel, pKeyValuesData->GetString( "worldmodel" ), MAX_WEAPON_STRING );
	m_iPlayerModelSkin = pKeyValuesData->GetInt( "PlayerModelSkin", 0 );
	m_iWorldModelSkin = pKeyValuesData->GetInt( "WorldModelSkin", 0 );

	// asw: alien swarm specific weapon properties
	flReloadTime = pKeyValuesData->GetFloat( "reload_time", 2.2f );

	m_flBaseDamage = pKeyValuesData->GetFloat("base_damage");
	m_iNumPellets = pKeyValuesData->GetInt("num_pellets");
	m_flFireRate = pKeyValuesData->GetFloat("fire_rate");
	m_bDamageAsSingle = !!pKeyValuesData->GetInt("DisplayDamageAsSingle", 0);
	m_bDamageAsHealth = !!pKeyValuesData->GetInt("DisplayDamageAsHealth", 0);

	Q_strncpy( szEquipIcon, pKeyValuesData->GetString( "equipicon" ), 64 );
	Q_strncpy( szEquipLongName, pKeyValuesData->GetString( "equiplongname" ), 64 );
	Q_strncpy( szEquipDescription1, pKeyValuesData->GetString( "equipdescription1" ), 256 );
	Q_strncpy( szEquipDescription2, pKeyValuesData->GetString( "equipdescription2" ), 256 );
	Q_strncpy( szEquipDescription3, pKeyValuesData->GetString( "equipdescription3" ), 256 );
	Q_strncpy( szEquipDescription4, pKeyValuesData->GetString( "equipdescription4" ), 256 );

	Q_strncpy( szAmmoIcon, pKeyValuesData->GetString( "ammoicon" ), 64 );
	Q_strncpy( szAmmo2Icon, pKeyValuesData->GetString( "ammo2icon" ), 64 );

	Q_strncpy( szDamageString, pKeyValuesData->GetString( "damage_description" ), 64 );

	m_bExtra = !!pKeyValuesData->GetInt("ExtraItem", 0);	
	/*
	m_bTech = !!pKeyValuesData->GetInt("RequiresTech", 0);	
	m_bFirstAid = !!pKeyValuesData->GetInt("RequiresFirstAid", 0);	
	m_bSpecialWeapons = !!pKeyValuesData->GetInt("RequiresSpecialWeapons", 0);
	m_bOfficer = !!pKeyValuesData->GetInt("RequiresOfficer", 0);
	m_bTechOrMedic = !!pKeyValuesData->GetInt("RequiresTechOrMedic", 0);
	m_bRequiresOfficerOrSpecialWeapons = !!pKeyValuesData->GetInt( "RequiresOfficerOrSpecialWeapons", 0 );
	*/
	m_bUnique = !!pKeyValuesData->GetInt("Unique", 0);
	m_bOffhandActivate = !!pKeyValuesData->GetInt("OffhandActivate", 0);
	m_bSpecialAbility = !!pKeyValuesData->GetInt("SpecialAbility", 0);
	m_bNonActiveItem = !!pKeyValuesData->GetInt("NonActiveItem", 0);
	m_bConstantDamage = !!pKeyValuesData->GetInt("ConstantDamage", 0);	

	m_fFlinchChance = pKeyValuesData->GetFloat("FlinchChance");
	m_fStoppingPowerFlinchBonus = pKeyValuesData->GetFloat("StoppingPowerFlinchBonus");

	m_bShowCharges = !!pKeyValuesData->GetInt("ShowCharges", 0);
	m_bIsConsumable = !!pKeyValuesData->GetInt("IsConsumable", 0);

	m_iHUDIconOffsetX = pKeyValuesData->GetInt("HUDIconOffsetX", 0);
	m_iHUDIconOffsetY = pKeyValuesData->GetInt("HUDIconOffsetY", 0);
	m_iHUDNumberOffsetX = pKeyValuesData->GetInt("HUDNumberOffsetX", 0);
	m_iHUDNumberOffsetY = pKeyValuesData->GetInt("HUDNumberOffsetY", 0);

	m_iShowBulletsOnHUD = pKeyValuesData->GetInt("ShowBulletsOnHUD", 0);
	m_iShowClipsOnHUD = pKeyValuesData->GetInt("ShowClipsOnHUD", 0);
	m_iShowGrenadesOnHUD = pKeyValuesData->GetInt("ShowGrenadesOnHUD", 0);	

	m_bHideRightHand = pKeyValuesData->GetInt("HideRightHand", 0) != 0 ;
	m_bHideHead = pKeyValuesData->GetInt("HideHead", 0) != 0 ;

	Q_strncpy( m_szPickupSound, pKeyValuesData->GetString( "pickupsound" ), 256 );
	Q_strncpy( m_szLootDropSound, pKeyValuesData->GetString( "LootDropSound" ), 256 );

	m_bAnimationFromMarine = pKeyValuesData->GetBool( "AnimationFromMarine" );
	m_szFallbackAnimation = ASW_AllocString( pKeyValuesData->GetString( "FallbackAnimation", "idle" ) );
}


