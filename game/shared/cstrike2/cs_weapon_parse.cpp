//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include <KeyValues.h>
#include "cs_weapon_parse.h"
#include "cs_shareddefs.h"
//#include "weapon_csbase.h"
#include "cs_weaponbase.h"
#include "icvar.h"
#include "cs_gamerules.h"
#include "cs_blackmarket.h"

#pragma optimize( "", off )

//--------------------------------------------------------------------------------------------------------
struct WeaponTypeInfo
{
	int type;
	const char * name;
};


//--------------------------------------------------------------------------------------------------------
WeaponTypeInfo s_weaponTypeInfo[] =
{
	{ CS_WPN_TYPE_MELEE, "Knife" },
	{ CS_WPN_TYPE_PISTOL, "Pistol" },
	{ CS_WPN_TYPE_SMG, "Submachine Gun" },	// First match is printable
	{ CS_WPN_TYPE_SMG, "submachinegun" },
	{ CS_WPN_TYPE_SMG, "smg" },
	{ CS_WPN_TYPE_SNIPER_RIFLE, "Rifle" },
	{ CS_WPN_TYPE_SHOTGUN, "Shotgun" },
	{ CS_WPN_TYPE_SNIPER_RIFLE, "Sniper" },
	{ CS_WPN_TYPE_MACHINEGUN, "Machine Gun" },		// First match is printable
	{ CS_WPN_TYPE_MACHINEGUN, "machinegun" },
	{ CS_WPN_TYPE_MACHINEGUN, "mg" },
	{ CS_WPN_TYPE_BOMB, "C4" },
	{ CS_WPN_TYPE_GRENADE, "Grenade" },
	{ CS_WPN_TYPE_UNKNOWN, NULL },
};

//--------------------------------------------------------------------------------------------------------------
static const char *WeaponNames[CS_WEAPON_COUNT] =
{
	"weapon_none",			//CS_WEAPON_NONE = 0,
	// Melee
	"weapon_knife",			//CS_WEAPON_KNIFE,
	// Pistols
	"weapon_deagle",		//CS_WEAPON_DEAGLE,
	"weapon_elite",			//CS_WEAPON_ELITE,
	"weapon_fiveseven",		//CS_WEAPON_FIVESEVEN,
	"weapon_glock",			//CS_WEAPON_GLOCK,
	"weapon_p228",			//CS_WEAPON_P228,
	"weapon_usp",			//CS_WEAPON_USP,
	// SMGs
	"weapon_mac10",			//CS_WEAPON_MAC10,
	"weapon_mp5navy",		//CS_WEAPON_MP5,
	"weapon_p90",			//CS_WEAPON_P90,
	"weapon_tmp",			//CS_WEAPON_TMP,
	"weapon_ump45",			//CS_WEAPON_UMP45,
	// Rifles
	"weapon_ak47",			//CS_WEAPON_AK47,
	"weapon_aug",			//CS_WEAPON_AUG,
	"weapon_famas",			//CS_WEAPON_FAMAS,
	"weapon_galil",			//CS_WEAPON_GALIL,
	"weapon_m4a1",			//CS_WEAPON_M4A1,
	"weapon_sg552",			//CS_WEAPON_SG552,
	// Shotguns
	"weapon_m3",			//CS_WEAPON_M3,
	"weapon_xm1014",		//CS_WEAPON_XM1014,
	// Snipers
	"weapon_awp",			//CS_WEAPON_AWP,
	"weapon_g3sg1",			//CS_WEAPON_G3SG1,
	"weapon_scout",			//CS_WEAPON_SCOUT,
	"weapon_sg550",			//CS_WEAPON_SG550,
	// Machine guns
	"weapon_m249",			//CS_WEAPON_M249,
	// Grenades
	"weapon_flashbang",		//CS_WEAPON_GRENADE_FLASH,
	"weapon_hegrenade",		//CS_WEAPON_GRENADE_FRAG,
	"weapon_smokegrenade",	//CS_WEAPON_GRENADE_SMOKE,

	// Other
	"weapon_c4",			//CS_WEAPON_C4,

	// Equipment
	"weapon_shieldgun",		//CS_WEAPON_SHIELDGUN,	// BOTPORT: Is this still needed?		
};


CCSWeaponInfo g_EquipmentInfo[MAX_EQUIPMENT];

void PrepareEquipmentInfo( void )
{
	memset( g_EquipmentInfo, 0, ARRAYSIZE( g_EquipmentInfo ) );

	g_EquipmentInfo[2].SetWeaponPrice( CSGameRules()->GetBlackMarketPriceForWeapon( CS_WEAPON_KEVLAR ) );
	g_EquipmentInfo[2].SetDefaultPrice( KEVLAR_PRICE );
	g_EquipmentInfo[2].SetPreviousPrice( CSGameRules()->GetBlackMarketPreviousPriceForWeapon( CS_WEAPON_KEVLAR ) );
	g_EquipmentInfo[2].m_iTeam = TEAM_UNASSIGNED;
	Q_strcpy( g_EquipmentInfo[2].szClassName, "weapon_vest" );

#ifdef CLIENT_DLL
	g_EquipmentInfo[2].iconActive = new CHudTexture;
	g_EquipmentInfo[2].iconActive->cCharacterInFont = 't';
#endif

	g_EquipmentInfo[1].SetWeaponPrice( CSGameRules()->GetBlackMarketPriceForWeapon( CS_WEAPON_ASSAULTSUIT ) );
	g_EquipmentInfo[1].SetDefaultPrice( ASSAULTSUIT_PRICE );
	g_EquipmentInfo[1].SetPreviousPrice( CSGameRules()->GetBlackMarketPreviousPriceForWeapon( CS_WEAPON_ASSAULTSUIT ) );
	g_EquipmentInfo[1].m_iTeam = TEAM_UNASSIGNED;
	Q_strcpy( g_EquipmentInfo[1].szClassName, "weapon_vesthelm" );

#ifdef CLIENT_DLL
	g_EquipmentInfo[1].iconActive = new CHudTexture;
	g_EquipmentInfo[1].iconActive->cCharacterInFont = 'u';
#endif

	g_EquipmentInfo[0].SetWeaponPrice( CSGameRules()->GetBlackMarketPriceForWeapon( CS_WEAPON_NVG ) );
	g_EquipmentInfo[0].SetPreviousPrice( CSGameRules()->GetBlackMarketPreviousPriceForWeapon( CS_WEAPON_NVG ) );
	g_EquipmentInfo[0].SetDefaultPrice( NVG_PRICE );
	g_EquipmentInfo[0].m_iTeam = TEAM_UNASSIGNED;
	Q_strcpy( g_EquipmentInfo[0].szClassName, "weapon_nvgs" );

#ifdef CLIENT_DLL
	g_EquipmentInfo[0].iconActive = new CHudTexture;
	g_EquipmentInfo[0].iconActive->cCharacterInFont = 's';
#endif

}

//--------------------------------------------------------------------------------------------------------------
CCSWeaponInfo *GetWeaponInfo( int iWeaponID )
{
	if ( iWeaponID == CS_WEAPON_NONE )
		return NULL;

	if ( iWeaponID >= CS_WEAPON_KEVLAR )
	{
		//int iIndex = (CS_WEAPON_COUNT - iWeaponID) - 1;
		int iIndex = iWeaponID - CS_WEAPON_KEVLAR;
		if ( iIndex >= ARRAYSIZE( g_EquipmentInfo ) )
		{
			Warning( "Trying the access a weapon in g_EquipmentInfo that is outside the range!  ArraySize = %n, Index = %n\n", ARRAYSIZE( g_EquipmentInfo ), iIndex );
			return NULL;
		}

		return &g_EquipmentInfo[iIndex];

	}

	const char *weaponName = WeaponNames[ iWeaponID ];
	WEAPON_FILE_INFO_HANDLE	hWpnInfo = LookupWeaponInfoSlot( weaponName );
	if ( hWpnInfo == GetInvalidWeaponInfoHandle() )
	{
		return NULL;
	}

	CCSWeaponInfo *pWeaponInfo = dynamic_cast< CCSWeaponInfo* >( GetFileWeaponInfoFromHandle( hWpnInfo ) );

	return pWeaponInfo;
}

//--------------------------------------------------------------------------------------------------------
const char *WeaponClassAsString( int weaponType )
{
	WeaponTypeInfo *info = s_weaponTypeInfo;
	while ( info->name != NULL )
	{
		if ( info->type == weaponType )
		{
			return info->name;
		}
		++info;
	}

	return NULL;
}


//--------------------------------------------------------------------------------------------------------
int WeaponClassFromString( const char *weaponType )
{
	WeaponTypeInfo *info = s_weaponTypeInfo;
	while ( info->name != NULL )
	{
		if ( !Q_stricmp( info->name, weaponType ) )
		{
			return info->type;
		}
		++info;
	}

	return CS_WPN_TYPE_UNKNOWN;
}


//--------------------------------------------------------------------------------------------------------
int WeaponClassFromWeaponID( int weaponID )
{
	const char *weaponStr = WeaponIDToAlias( weaponID );
	const char *translatedAlias = GetTranslatedWeaponAlias( weaponStr );

	char wpnName[128];
	Q_snprintf( wpnName, sizeof( wpnName ), "weapon_%s", translatedAlias );
	WEAPON_FILE_INFO_HANDLE	hWpnInfo = LookupWeaponInfoSlot( wpnName );
	if ( hWpnInfo != GetInvalidWeaponInfoHandle() )
	{
		CCSWeaponInfo *pWeaponInfo = dynamic_cast< CCSWeaponInfo* >( GetFileWeaponInfoFromHandle( hWpnInfo ) );
		if ( pWeaponInfo )
		{
			return pWeaponInfo->m_iWeaponType;
		}
	}

	return CS_WPN_TYPE_UNKNOWN;
}


//--------------------------------------------------------------------------------------------------------
void ParseVector( KeyValues *keyValues, const char *keyName, Vector& vec )
{
	vec.x = vec.y = vec.z = 0.0f;

	if ( !keyValues || !keyName )
		return;

	const char *vecString = keyValues->GetString( keyName, "0 0 0" );
	if ( vecString && *vecString )
	{
		float x, y, z;
		if ( 3 == sscanf( vecString, "%f %f %f", &x, &y, &z ) )
		{
			vec.x = x;
			vec.y = y;
			vec.z = z;
		}
	}
}


FileWeaponInfo_t* CreateWeaponInfo()
{
	return new CCSWeaponInfo;
}



CCSWeaponInfo::CCSWeaponInfo()
{
	m_WeaponData[0].Init();
	m_WeaponData[1].Init();

	m_flMaxSpeed			= 1.0f; // This should always be set in the script.
	m_flMaxSpeedZoomed		= 1.0f;
	m_szAddonModel[0]		= 0;

	m_szMuzzleFlashModel[0] = '\0';
	m_flMuzzleFlashModelDuration = 0;
	m_szMuzzleFlashParticleEffect[0] = '\0';

	// merged from TF
	m_szTracerEffect[0] = '\0';

	m_szBrassModel[0] = '\0';
	m_bDoInstantEjectBrass = true;

	m_szExplosionSound[0] = '\0';
	m_szExplosionEffect[0] = '\0';
	m_szExplosionPlayerEffect[0] = '\0';
	m_szExplosionWaterEffect[0] = '\0';

	m_iWeaponType = CS_WPN_TYPE_SMG;
}

int	CCSWeaponInfo::GetWeaponPrice( void )
{
	return m_iWeaponPrice;
}

int	CCSWeaponInfo::GetDefaultPrice( void )
{
	return m_iDefaultPrice;
}

int	CCSWeaponInfo::GetPrevousPrice( void )
{
	return m_iPreviousPrice;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CCSWeaponInfo::Parse( KeyValues *pKeyValuesData, const char *szWeaponName )
{
	int i;

	BaseClass::Parse( pKeyValuesData, szWeaponName );

	// Primary fire mode.
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_nDamage				= pKeyValuesData->GetInt( "Damage", 0 );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flRange				= pKeyValuesData->GetFloat( "Range", 8192.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_nBulletsPerShot		= pKeyValuesData->GetInt( "BulletsPerShot", 0 );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flSpread				= pKeyValuesData->GetFloat( "Spread", 0.0f );
	// CS accuracy
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_bAccuracyQuadratic= pKeyValuesData->GetInt( "AccuracyQuadratic", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flAccuracyDivisor	= pKeyValuesData->GetFloat( "AccuracyDivisor", -1 ); // -1 = off
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flAccuracyOffset		= pKeyValuesData->GetFloat( "AccuracyOffset", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flMaxInaccuracy		= pKeyValuesData->GetFloat( "MaxInaccuracy", 0.0f );
	// CS view kick
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flViewKickAmt		= pKeyValuesData->GetFloat( "ViewKickAmount", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flViewKickMod		= pKeyValuesData->GetFloat( "ViewKickModifier", 0.0f );
	// CS: PunchAngle is replaced with "ViewKickAmount" and "ViewKickModifier"
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flPunchAngle			= pKeyValuesData->GetFloat( "PunchAngle", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeFireDelay		= pKeyValuesData->GetFloat( "TimeFireDelay", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeIdle			= pKeyValuesData->GetFloat( "TimeIdle", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeIdleEmpty		= pKeyValuesData->GetFloat( "TimeIdleEmpy", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReloadStart	= pKeyValuesData->GetFloat( "TimeReloadStart", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReload			= pKeyValuesData->GetFloat( "TimeReload", 0.0f );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_bDrawCrosshair		= pKeyValuesData->GetInt( "DrawCrosshair", 1 ) > 0;
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_iAmmoPerShot			= pKeyValuesData->GetInt( "AmmoPerShot", 1 );
	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_bUseRapidFireCrits	= ( pKeyValuesData->GetInt( "UseRapidFireCrits", 0 ) != 0 );

	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_iProjectile = CS_PROJECTILE_NONE;
	const char *pszProjectileType = pKeyValuesData->GetString( "ProjectileType", "projectile_none" );

	for ( i=0;i<CS_NUM_PROJECTILES;i++ )
	{
		if ( FStrEq( pszProjectileType, g_szProjectileNames[i] ) )
		{
			m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_iProjectile = i;
			break;
		}
	}	 

	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flProjectileSpeed	= pKeyValuesData->GetFloat( "ProjectileSpeed", 0.0f );

	m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flSmackDelay			= pKeyValuesData->GetFloat( "SmackDelay", 0.2f );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flSmackDelay		= pKeyValuesData->GetFloat( "Secondary_SmackDelay", 0.2f );

	m_bDoInstantEjectBrass = ( pKeyValuesData->GetInt( "DoInstantEjectBrass", 1 ) != 0 );
	const char *pszBrassModel = pKeyValuesData->GetString( "BrassModel", NULL );
	if ( pszBrassModel )
	{
		Q_strncpy( m_szBrassModel, pszBrassModel, sizeof( m_szBrassModel ) );
	}

	// Secondary fire mode.
	// Inherit from primary fire mode
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_nDamage			= pKeyValuesData->GetInt( "Secondary_Damage", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_nDamage );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flRange			= pKeyValuesData->GetFloat( "Secondary_Range", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flRange );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_nBulletsPerShot	= pKeyValuesData->GetInt( "Secondary_BulletsPerShot", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_nBulletsPerShot );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flSpread			= pKeyValuesData->GetFloat( "Secondary_Spread", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flSpread );
	// CS accuracy
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_bAccuracyQuadratic= pKeyValuesData->GetInt( "AccuracyQuadratic", 0 );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flAccuracyDivisor	= pKeyValuesData->GetFloat( "AccuracyDivisor", -1 ); // -1 = off
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flAccuracyOffset	= pKeyValuesData->GetFloat( "AccuracyOffset", 0 );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flMaxInaccuracy	= pKeyValuesData->GetFloat( "MaxInaccuracy", 0 );
	// CS view kick
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flViewKickAmt		= pKeyValuesData->GetFloat( "ViewKickAmount", 0.0f );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flViewKickMod		= pKeyValuesData->GetFloat( "ViewKickModifier", 0.0f );
	// CS: PunchAngle is replaced with "ViewKickAmount" and "ViewKickModifier"
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flPunchAngle		= pKeyValuesData->GetFloat( "Secondary_PunchAngle", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flPunchAngle );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeFireDelay	= pKeyValuesData->GetFloat( "Secondary_TimeFireDelay", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeFireDelay );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeIdle			= pKeyValuesData->GetFloat( "Secondary_TimeIdle", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeIdle );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeIdleEmpty	= pKeyValuesData->GetFloat( "Secondary_TimeIdleEmpy", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeIdleEmpty );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeReloadStart	= pKeyValuesData->GetFloat( "Secondary_TimeReloadStart", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReloadStart );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeReload		= pKeyValuesData->GetFloat( "Secondary_TimeReload", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReload );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_bDrawCrosshair		= pKeyValuesData->GetInt( "Secondary_DrawCrosshair", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_bDrawCrosshair ) > 0;
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_iAmmoPerShot		= pKeyValuesData->GetInt( "Secondary_AmmoPerShot", m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_iAmmoPerShot );
	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_bUseRapidFireCrits	= ( pKeyValuesData->GetInt( "Secondary_UseRapidFireCrits", 0 ) != 0 );

	m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_iProjectile = m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_iProjectile;
	pszProjectileType = pKeyValuesData->GetString( "Secondary_ProjectileType", "projectile_none" );

	for ( i=0;i<CS_NUM_PROJECTILES;i++ )
	{
		if ( FStrEq( pszProjectileType, g_szProjectileNames[i] ) )
		{
			m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_iProjectile = i;
			break;
		}
	}	

//CSWEP
	const char *pszWeaponType = pKeyValuesData->GetString( "WeaponType" );
/*
	CS_WPN_TYPE_SMG = 0,
	CS_WPN_TYPE_SHOTGUN,
	CS_WPN_TYPE_MACHINEGUN,
	CS_WPN_TYPE_RIFLE,
	CS_WPN_TYPE_SNIPER_RIFLE,
	CS_WPN_TYPE_PISTOL,
	CS_WPN_TYPE_MELEE,
	CS_WPN_TYPE_GRENADE,
	CS_WPN_TYPE_BOMB,
*/
	if ( !Q_strcmp( pszWeaponType, "smg" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_SMG;
	}
	else if ( !Q_strcmp( pszWeaponType, "shotgun" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_SHOTGUN;
	}
	else if ( !Q_strcmp( pszWeaponType, "machinegun" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_MACHINEGUN;
	}
	else if ( !Q_strcmp( pszWeaponType, "rifle" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_RIFLE;
	}
	else if ( !Q_strcmp( pszWeaponType, "sniperrifle" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_SNIPER_RIFLE;
	}
	else if ( !Q_strcmp( pszWeaponType, "pistol" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_PISTOL;
	}
	else if ( !Q_strcmp( pszWeaponType, "melee" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_MELEE;
	}
	else if ( !Q_strcmp( pszWeaponType, "grenade" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_GRENADE;
	}
	else if ( !Q_strcmp( pszWeaponType, "bomb" ) )
	{
		m_iWeaponType = CS_WPN_TYPE_BOMB;
	}

/*
	// Grenade data.
	m_bGrenade				= ( pKeyValuesData->GetInt( "Grenade", 0 ) != 0 );
	m_flDamageRadius		= pKeyValuesData->GetFloat( "DamageRadius", 0.0f );
	m_flPrimerTime			= pKeyValuesData->GetFloat( "PrimerTime", 0.0f );
	m_bSuppressGrenTimer	= ( pKeyValuesData->GetInt( "PlayGrenTimer", 1 ) <= 0 );

	m_bLowerWeapon			= ( pKeyValuesData->GetInt( "LowerMainWeapon", 0 ) != 0 );
	m_bHasTeamSkins_Viewmodel	= ( pKeyValuesData->GetInt( "HasTeamSkins_Viewmodel", 0 ) != 0 );
	m_bHasTeamSkins_Worldmodel	= ( pKeyValuesData->GetInt( "HasTeamSkins_Worldmodel", 0 ) != 0 );
*/
	// CS Speed
	m_flMaxSpeed			= pKeyValuesData->GetInt( "MaxPlayerSpeed", 1 );
	m_flMaxSpeedZoomed		= pKeyValuesData->GetInt( "MaxPlayerSpeedZoomed", 1 );

	// Model muzzleflash
	const char *pszMuzzleFlashModel = pKeyValuesData->GetString( "MuzzleFlashModel", NULL );

	if ( pszMuzzleFlashModel )
	{
		Q_strncpy( m_szMuzzleFlashModel, pszMuzzleFlashModel, sizeof( m_szMuzzleFlashModel ) );
	}

	m_flMuzzleFlashModelDuration = pKeyValuesData->GetFloat( "MuzzleFlashModelDuration", 0.2 );

	const char *pszMuzzleFlashParticleEffect = pKeyValuesData->GetString( "MuzzleFlashParticleEffect", NULL );

	if ( pszMuzzleFlashParticleEffect )
	{
		Q_strncpy( m_szMuzzleFlashParticleEffect, pszMuzzleFlashParticleEffect, sizeof( m_szMuzzleFlashParticleEffect ) );
	}

	// Tracer particle effect
	const char *pszTracerEffect = pKeyValuesData->GetString( "TracerEffect", NULL );

	if ( pszTracerEffect )
	{
		Q_strncpy( m_szTracerEffect, pszTracerEffect, sizeof( m_szTracerEffect ) );
	}


	// Explosion effects (used for grenades)
	const char *pszSound = pKeyValuesData->GetString( "ExplosionSound", NULL );
	if ( pszSound )
	{
		Q_strncpy( m_szExplosionSound, pszSound, sizeof( m_szExplosionSound ) );
	}

	const char *pszEffect = pKeyValuesData->GetString( "ExplosionEffect", NULL );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionEffect, pszEffect, sizeof( m_szExplosionEffect ) );
	}

	pszEffect = pKeyValuesData->GetString( "ExplosionPlayerEffect", NULL );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionPlayerEffect, pszEffect, sizeof( m_szExplosionPlayerEffect ) );
	}

	pszEffect = pKeyValuesData->GetString( "ExplosionWaterEffect", NULL );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionWaterEffect, pszEffect, sizeof( m_szExplosionWaterEffect ) );
	}

	//m_bDontDrop = ( pKeyValuesData->GetInt( "DontDrop", 0 ) > 0 );

	// old parse function, remove when new weapon code is fully integrated
	Parse_Old( pKeyValuesData, szWeaponName );
}


void CCSWeaponInfo::Parse_Old( KeyValues *pKeyValuesData, const char *szWeaponName )
{
	//BaseClass::Parse( pKeyValuesData, szWeaponName );

	m_flMaxSpeed = (float)pKeyValuesData->GetInt( "MaxPlayerSpeed", 1 );

	m_iDefaultPrice = m_iWeaponPrice = pKeyValuesData->GetInt( "WeaponPrice", -1 );
	if ( m_iWeaponPrice == -1 )
	{
		// This weapon should have the price in its script.
		Assert( false );
	}

	if ( CSGameRules()->IsBlackMarket() )
	{
		int iWeaponID = ClassnameToWeaponID( GetTranslatedWeaponAlias ( szWeaponName ) );

		m_iDefaultPrice = m_iWeaponPrice;
		m_iPreviousPrice = CSGameRules()->GetBlackMarketPreviousPriceForWeapon( iWeaponID );
		m_iWeaponPrice = CSGameRules()->GetBlackMarketPriceForWeapon( iWeaponID );
	}
		
	m_flArmorRatio				= pKeyValuesData->GetFloat( "WeaponArmorRatio", 1 );
	m_iCrosshairMinDistance		= pKeyValuesData->GetInt( "CrosshairMinDistance", 4 );
	m_iCrosshairDeltaDistance	= pKeyValuesData->GetInt( "CrosshairDeltaDistance", 3 );
	m_bCanUseWithShield			= !!pKeyValuesData->GetInt( "CanEquipWithShield", false );
	m_flMuzzleScale				= pKeyValuesData->GetFloat( "MuzzleFlashScale", 1 );

	const char *pMuzzleFlashStyle = pKeyValuesData->GetString( "MuzzleFlashStyle", "CS_MUZZLEFLASH_NORM" );
	
	if( pMuzzleFlashStyle )
	{
		if ( Q_stricmp( pMuzzleFlashStyle, "CS_MUZZLEFLASH_X" ) == 0 )
		{
			m_iMuzzleFlashStyle = CS_MUZZLEFLASH_X;
		}
		else if ( Q_stricmp( pMuzzleFlashStyle, "CS_MUZZLEFLASH_NONE" ) == 0 )
		{
			m_iMuzzleFlashStyle = CS_MUZZLEFLASH_NONE;
		}
		else
		{
			m_iMuzzleFlashStyle = CS_MUZZLEFLASH_NORM;
		}
	}
	else
	{
		Assert( false );
	}

	m_iPenetration		= pKeyValuesData->GetInt( "Penetration", 1 );
	m_iDamage			= pKeyValuesData->GetInt( "Damage", 42 ); // Douglas Adams 1952 - 2001
	m_flRange			= pKeyValuesData->GetFloat( "Range", 8192.0f );
	m_flRangeModifier	= pKeyValuesData->GetFloat( "RangeModifier", 0.98f );
	m_iBullets			= pKeyValuesData->GetInt( "Bullets", 1 );
	m_flCycleTime		= pKeyValuesData->GetFloat( "CycleTime", 0.15 );
	m_bAccuracyQuadratic= pKeyValuesData->GetInt( "AccuracyQuadratic", 0 );
	m_flAccuracyDivisor	= pKeyValuesData->GetFloat( "AccuracyDivisor", -1 ); // -1 = off
	m_flAccuracyOffset	= pKeyValuesData->GetFloat( "AccuracyOffset", 0 );
	m_flMaxInaccuracy	= pKeyValuesData->GetFloat( "MaxInaccuracy", 0 );

	m_flTimeToIdleAfterFire	= pKeyValuesData->GetFloat( "TimeToIdle", 2 );
	m_flIdleInterval	= pKeyValuesData->GetFloat( "IdleInterval", 20 );

	// Figure out what team can have this weapon.
	m_iTeam = TEAM_UNASSIGNED;
	const char *pTeam = pKeyValuesData->GetString( "Team", NULL );
	if ( pTeam )
	{
		if ( Q_stricmp( pTeam, "CT" ) == 0 )
		{
			m_iTeam = TEAM_CT;
		}
		else if ( Q_stricmp( pTeam, "TERRORIST" ) == 0 )
		{
			m_iTeam = TEAM_TERRORIST;
		}
		else if ( Q_stricmp( pTeam, "ANY" ) == 0 )
		{
			m_iTeam = TEAM_UNASSIGNED;
		}
		else
		{
			Assert( false );
		}
	}
	else
	{
		Assert( false );
	}

	
	const char *pWrongTeamMsg = pKeyValuesData->GetString( "WrongTeamMsg", "" );
	Q_strncpy( m_WrongTeamMsg, pWrongTeamMsg, sizeof( m_WrongTeamMsg ) );

	const char *pShieldViewModel = pKeyValuesData->GetString( "shieldviewmodel", "" );
	Q_strncpy( m_szShieldViewModel, pShieldViewModel, sizeof( m_szShieldViewModel ) );
	
	const char *pAnimEx = pKeyValuesData->GetString( "PlayerAnimationExtension", "m4" );
	Q_strncpy( m_szAnimExtension, pAnimEx, sizeof( m_szAnimExtension ) );

	// Default is 2000.
	m_flBotAudibleRange = pKeyValuesData->GetFloat( "BotAudibleRange", 2000.0f );
	
	const char *pTypeString = pKeyValuesData->GetString( "WeaponType", NULL );

	m_WeaponType = WEAPONTYPE_UNKNOWN;
	if ( !pTypeString )
	{
		Assert( false );
	}
	else if ( Q_stricmp( pTypeString, "Knife" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_KNIFE;
		m_iWeaponType = CS_WPN_TYPE_MELEE;
	}
	else if ( Q_stricmp( pTypeString, "Pistol" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_PISTOL;
		m_iWeaponType = CS_WPN_TYPE_PISTOL;
	}
	else if ( Q_stricmp( pTypeString, "Rifle" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_RIFLE;
		m_iWeaponType = CS_WPN_TYPE_RIFLE;
	}
	else if ( Q_stricmp( pTypeString, "Shotgun" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_SHOTGUN;
		m_iWeaponType = CS_WPN_TYPE_SHOTGUN;
	}
	else if ( Q_stricmp( pTypeString, "SniperRifle" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_SNIPER_RIFLE;
		m_iWeaponType = CS_WPN_TYPE_SNIPER_RIFLE;
	}
	else if ( Q_stricmp( pTypeString, "SubMachinegun" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_SUBMACHINEGUN;
		m_iWeaponType = CS_WPN_TYPE_SMG;
	}
	else if ( Q_stricmp( pTypeString, "Machinegun" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_MACHINEGUN;
		m_iWeaponType = CS_WPN_TYPE_MACHINEGUN;
	}
	else if ( Q_stricmp( pTypeString, "C4" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_C4;
		m_iWeaponType = CS_WPN_TYPE_BOMB;
	}
	else if ( Q_stricmp( pTypeString, "Grenade" ) == 0 )
	{
		m_WeaponType = WEAPONTYPE_GRENADE;
		m_iWeaponType = CS_WPN_TYPE_GRENADE;
	}
	else
	{
		Assert( false );
	}

	// Read the addon model.
	Q_strncpy( m_szAddonModel, pKeyValuesData->GetString( "AddonModel" ), sizeof( m_szAddonModel ) );

	// Read the dropped model.
	Q_strncpy( m_szDroppedModel, pKeyValuesData->GetString( "DroppedModel" ), sizeof( m_szDroppedModel ) );

	// Read the silencer model.
	Q_strncpy( m_szSilencerModel, pKeyValuesData->GetString( "SilencerModel" ), sizeof( m_szSilencerModel ) );

#ifndef CLIENT_DLL
	// Enforce consistency for the weapon here, since that way we don't need to save off the model bounds
	// for all time.
	engine->ForceExactFile( UTIL_VarArgs("scripts/%s.ctx", szWeaponName ) );

	// Model bounds are rounded to the nearest integer, then extended by 1
	engine->ForceModelBounds( szWorldModel, Vector( -15, -12, -18 ), Vector( 44, 16, 19 ) );
	if ( m_szAddonModel[0] )
	{
		engine->ForceModelBounds( m_szAddonModel, Vector( -5, -5, -6 ), Vector( 13, 5, 7 ) );
	}
	if ( m_szSilencerModel[0] )
	{
		engine->ForceModelBounds( m_szSilencerModel, Vector( -15, -12, -18 ), Vector( 44, 16, 19 ) );
	}
#endif // !CLIENT_DLL
}


