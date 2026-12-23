//========= Copyright © 1996-2004, Valve LLC, All rights reserved. ============
//
//	Weapons.
//
//=============================================================================
#include "cbase.h"
#include "in_buttons.h"
#include "takedamageinfo.h"
#include "cs_weaponbase.h"
#include "ammodef.h"
#include "cs_gamerules.h"
#include "eventlist.h"
#include "persistent_item_system.h"
#include "..\server\ndebugoverlay.h"
#include "imaterialproxydict.h"

#include <vgui/ISurface.h>

// Server specific.
#if !defined( CLIENT_DLL )
#include "cs_player.h"
// Client specific.
#else
#include "vgui/ISurface.h"
#include "vgui_controls/controls.h"
#include "c_cs_player.h"
#include "cs_viewmodel.h"
#include "hud_crosshair.h"
#include "c_cs_playerresource.h"
#include "clientmode_csnormal.h"
#include "r_efx.h"
#include "dlight.h"
#include "effect_dispatch_data.h"
#include "c_te_effect_dispatch.h"
#include "toolframework_client.h"

// for spy material proxy
#include "ProxyEntity.h"
#include "materialsystem/IMaterial.h"
#include "materialsystem/IMaterialVar.h"

extern CCSWeaponInfo *GetCSWeaponInfo( int iWeapon );
#endif

extern ConVar cs_useparticletracers;
extern ConVar sv_maxspeed;

//--------------------------------------------------------------------------------------------------------
static const char * s_WeaponAliasInfo[] = 
{
	"none",					//CS_WEAPON_NONE,
	//// Melee
	"knife",				//CS_WEAPON_KNIFE,
	// Pistols
	"deagle",				//CS_WEAPON_DEAGLE,
	"elite",				//CS_WEAPON_ELITE,
	"fiveseven",			//CS_WEAPON_FIVESEVEN,
	"glock",				//CS_WEAPON_GLOCK,
	"p228",					//CS_WEAPON_P228,
	"usp",					//CS_WEAPON_USP,
	// SMGs
	"mac10",				//CS_WEAPON_MAC10,
	"mp5navy",				//CS_WEAPON_MP5,
	"p90",					//CS_WEAPON_P90,
	"tmp",					//CS_WEAPON_TMP,
	"ump45",				//CS_WEAPON_UMP45,
	// Rifles
	"ak47",					//CS_WEAPON_AK47,
	"aug",					//CS_WEAPON_AUG,
	"famas",				//CS_WEAPON_FAMAS,
	"galil",				//CS_WEAPON_GALIL,
	"m4a1",					//CS_WEAPON_M4A1,
	"sg552",				//CS_WEAPON_SG552,
	// Shotguns
	"m3",					//CS_WEAPON_M3,
	"xm1014",				//CS_WEAPON_XM1014,
	// Snipers
	"awp",					//CS_WEAPON_AWP,
	"g3sg1",				//CS_WEAPON_G3SG1,
	"scout",				//CS_WEAPON_SCOUT,
	"sg550",				//CS_WEAPON_SG550,
	// Machine guns
	"m249",					//CS_WEAPON_M249,
	// Grenades
	"flash",				//CS_WEAPON_GRENADE_FLASH,
	"hegren",				//CS_WEAPON_GRENADE_FRAG,
	"sgren",				//CS_WEAPON_GRENADE_SMOKE,
	//// Other
	"c4",					//CS_WEAPON_C4,
	// Equipment
	"shield",	// WEAPON_SHIELDGUN 
	"kevlar",
	"assaultsuit",
	"nightvision",

	"testsmg",				//CS_WEAPON_SMG // test weapon, remove when finished integrating weapons

	NULL,		// WEAPON_NONE
};

struct WeaponAliasTranslationInfoStruct
{
	char *m_alias;
	char *m_translatedAlias;
};

static const WeaponAliasTranslationInfoStruct s_WeaponAliasTranslationInfo[] = 
{
	{ "cv47", "ak47" },
	{ "defender", "galil" },
	{ "krieg552", "sg552" },
	{ "magnum", "awp" },
	{ "d3au1", "g3sg1" },
	{ "clarion", "famas" },
	{ "bullpup", "aug" },
	{ "krieg550", "sg550" },
	{ "9x19mm", "glock" },
	{ "km45", "usp" },
	{ "228compact", "p228" },
	{ "nighthawk", "deagle" },
	{ "elites", "elite" },
	{ "fn57", "fiveseven" },
	{ "12gauge", "m3" },
	{ "autoshotgun", "xm1014" },
	{ "mp", "tmp" },
	{ "smg", "mp5navy" },
	{ "mp5", "mp5navy" },
	{ "c90", "p90" },
	{ "vest", "kevlar" },
	{ "vesthelm", "assaultsuit" },
	{ "smokegrenade", "sgren" },
	{ "smokegrenade", "sgren" },
	{ "nvgs", "nightvision" },

	{ "", "" } // this needs to be last
};

//=============================================================================
//
// Global functions.
//

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool IsAmmoType( int iAmmoType, const char *pAmmoName )
{
	return GetAmmoDef()->Index( pAmmoName ) == iAmmoType;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void FindHullIntersection( const Vector &vecSrc, trace_t &tr, const Vector &mins, const Vector &maxs, CBaseEntity *pEntity )
{
	int	i, j, k;
	trace_t tmpTrace;
	Vector vecEnd;
	float distance = 1e6f;
	Vector minmaxs[2] = {mins, maxs};
	Vector vecHullEnd = tr.endpos;

	vecHullEnd = vecSrc + ((vecHullEnd - vecSrc)*2);
	UTIL_TraceLine( vecSrc, vecHullEnd, MASK_SOLID, pEntity, COLLISION_GROUP_NONE, &tmpTrace );
	if ( tmpTrace.fraction < 1.0 )
	{
		tr = tmpTrace;
		return;
	}

	for ( i = 0; i < 2; i++ )
	{
		for ( j = 0; j < 2; j++ )
		{
			for ( k = 0; k < 2; k++ )
			{
				vecEnd.x = vecHullEnd.x + minmaxs[i][0];
				vecEnd.y = vecHullEnd.y + minmaxs[j][1];
				vecEnd.z = vecHullEnd.z + minmaxs[k][2];

				UTIL_TraceLine( vecSrc, vecEnd, MASK_SOLID, pEntity, COLLISION_GROUP_NONE, &tmpTrace );
				if ( tmpTrace.fraction < 1.0 )
				{
					float thisDistance = (tmpTrace.endpos - vecSrc).Length();
					if ( thisDistance < distance )
					{
						tr = tmpTrace;
						distance = thisDistance;
					}
				}
			}
		}
	}
}

//=============================================================================
//
// CSWeaponBase tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( CSWeaponBase, DT_CSWeaponBase )

BEGIN_NETWORK_TABLE( CCSWeaponBase, DT_CSWeaponBase )
// Client specific.
#ifdef CLIENT_DLL
	RecvPropFloat( RECVINFO( m_flGunKickUpAmt) ),
	RecvPropBool( RECVINFO( m_bLowered ) ),
	RecvPropInt( RECVINFO( m_iReloadMode ) ),
	RecvPropBool( RECVINFO( m_bResetParity ) ), 
	RecvPropBool( RECVINFO( m_bReloadedThroughAnimEvent ) ),
// Server specific.
#else
	SendPropFloat( SENDINFO( m_flGunKickUpAmt ), 0, SPROP_ROUNDDOWN, 0.0, 8.0f ),
	SendPropBool( SENDINFO( m_bLowered ) ),
	SendPropBool( SENDINFO( m_bResetParity ) ),
	SendPropInt( SENDINFO( m_iReloadMode ), 4, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bReloadedThroughAnimEvent ) ),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CCSWeaponBase ) 
#ifdef CLIENT_DLL
	DEFINE_PRED_FIELD( m_flGunKickUpAmt, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bLowered, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_iReloadMode, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bReloadedThroughAnimEvent, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
#endif
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( tf_weapon_base, CCSWeaponBase );

// Server specific.
#if !defined( CLIENT_DLL )

BEGIN_DATADESC( CCSWeaponBase )
DEFINE_THINKFUNC( FallThink )
END_DATADESC()

// Client specific
#else

ConVar cl_crosshaircolor( "cl_crosshaircolor", "0", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_dynamiccrosshair( "cl_dynamiccrosshair", "1", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_scalecrosshair( "cl_scalecrosshair", "1", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_crosshairscale( "cl_crosshairscale", "0", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_crosshairalpha( "cl_crosshairalpha", "128", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_crosshairusealpha( "cl_crosshairusealpha", "1", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );

ConVar cl_crosshairtype( "cl_crosshairtype", "1", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );

int g_iScopeTextureID = 0;
int g_iScopeDustTextureID = 0;

#endif

//=============================================================================
//
// CSWeaponBase shared functions.
//

// -----------------------------------------------------------------------------
// Purpose: Constructor.
// -----------------------------------------------------------------------------
CCSWeaponBase::CCSWeaponBase()
{
	SetPredictionEligible( true );

	// Nothing collides with these, but they get touch calls.
	AddSolidFlags( FSOLID_TRIGGER );

	// Weapons can fire underwater.
	m_bFiresUnderwater = true;
	m_bAltFiresUnderwater = true;

	// Initialize the weapon modes.
	m_iWeaponMode = CS_WEAPON_PRIMARY_MODE;
	m_iReloadMode.Set( CS_RELOAD_START );

	m_iAltFireHint = 0;
	m_bInAttack = false;
	m_bInAttack2 = false;
	m_flCritTime = 0;
	m_flLastCritCheckTime = 0;
	m_iLastCritCheckFrame = 0;
	m_bCurrentAttackIsCrit = false;
	m_iCurrentSeed = -1;

	m_flGunKickUpAmt = 0.0f;

	m_nextPrevOwnerTouchTime = 0.0;
	m_prevOwner = NULL;

	m_bBarrelSmokeSpawned = false;
}

bool CCSWeaponBase::IsPistol() const
{
	return GetCSWpnData().m_iWeaponType == CS_WPN_TYPE_PISTOL;
}

bool CCSWeaponBase::IsShotgun() const
{
	return GetCSWpnData().m_iWeaponType == CS_WPN_TYPE_SHOTGUN;
}

bool CCSWeaponBase::IsSniperRifle() const
{
	return GetCSWpnData().m_iWeaponType == CS_WPN_TYPE_SNIPER_RIFLE;
}



// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::Spawn()
{
	// Called manually, because CBaseCombatWeapon::Spawn doesn't call back.
	InitializeAttributes();

	// Base class spawn.
	BaseClass::Spawn();

	// Set this here to allow players to shoot dropped weapons.
	SetCollisionGroup( COLLISION_GROUP_WEAPON );

	// Get the weapon information.
	WEAPON_FILE_INFO_HANDLE	hWpnInfo = LookupWeaponInfoSlot( GetClassname() );
	Assert( hWpnInfo != GetInvalidWeaponInfoHandle() );
	CCSWeaponInfo *pWeaponInfo = dynamic_cast<CCSWeaponInfo*>( GetFileWeaponInfoFromHandle( hWpnInfo ) );
	Assert( pWeaponInfo && "Failed to get CCSWeaponInfo in weapon spawn" );
	m_pWeaponInfo = pWeaponInfo;

	if ( GetPlayerOwner() )
	{
		ChangeTeam( GetPlayerOwner()->GetTeamNumber() );
	}

	// Override the bloat that our base class sets as it's a little bit bigger than we want.
	// If it's too big, you drop a weapon and its box is so big that you're still touching it
	// when it falls and you pick it up again right away.
	CollisionProp()->UseTriggerBounds( true, 30 );

	// Set this here to allow players to shoot dropped weapons
	SetCollisionGroup( COLLISION_GROUP_WEAPON );
	
	SetExtraAmmoCount( m_iDefaultExtraAmmo );	//Start with no additional ammo

	m_nextPrevOwnerTouchTime = 0.0;
	m_prevOwner = NULL;

#ifdef CLIENT_DLL
	m_bInReloadAnimation = false;
	m_iCrosshairTextureID = 0;
#endif

#ifdef GAME_DLL
	// Move it up a little bit, otherwise it'll be at the guy's feet, and its sound origin 
	// will be in the ground so its EmitSound calls won't do anything.
	Vector vecOrigin = GetAbsOrigin();
	SetAbsOrigin( Vector( vecOrigin.x, vecOrigin.y, vecOrigin.z + 5.0f ) );
#endif

	m_flAccuracy = 0.2;
	// CSTODO: the m4a1 has unique settings for m_bDelayFire
	m_bDelayFire = false;
	m_zoomFullyActiveTime = -1.0f;

	m_szTracerName[0] = '\0';
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::Activate( void )
{
	BaseClass::Activate();

	// Reset our clip, in case we've had it modified
	GiveDefaultAmmo();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::UpdateOnRemove( void )
{
	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
	}

	BaseClass::UpdateOnRemove();
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::FallInit( void )
{

}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CCSWeaponBase::Precache()
{
	BaseClass::Precache();

	if ( GetMuzzleFlashModel() )
	{
		PrecacheModel( GetMuzzleFlashModel() );
	}

	const CCSWeaponInfo *pCSInfo = &GetCSWpnData();

	if ( pCSInfo->m_szExplosionSound && pCSInfo->m_szExplosionSound[0] )
	{
		CBaseEntity::PrecacheScriptSound( pCSInfo->m_szExplosionSound );
	}

	if ( pCSInfo->m_szBrassModel[0] )
	{
		PrecacheModel( pCSInfo->m_szBrassModel );
	}

	if ( pCSInfo->m_szMuzzleFlashParticleEffect && pCSInfo->m_szMuzzleFlashParticleEffect[0] )
	{
		PrecacheParticleSystem( pCSInfo->m_szMuzzleFlashParticleEffect );
	}

	if ( pCSInfo->m_szExplosionEffect && pCSInfo->m_szExplosionEffect[0] )
	{
		PrecacheParticleSystem( pCSInfo->m_szExplosionEffect );
	}

	if ( pCSInfo->m_szExplosionPlayerEffect && pCSInfo->m_szExplosionPlayerEffect[0] )
	{
		PrecacheParticleSystem( pCSInfo->m_szExplosionPlayerEffect );
	}

	if ( pCSInfo->m_szExplosionWaterEffect && pCSInfo->m_szExplosionWaterEffect[0] )
	{
		PrecacheParticleSystem( pCSInfo->m_szExplosionWaterEffect );
	}

	if ( pCSInfo->m_szTracerEffect && pCSInfo->m_szTracerEffect[0] )
	{
		char pTracerEffect[128];
		char pTracerEffectCrit[128];

		Q_strncpy( pTracerEffect, pCSInfo->m_szTracerEffect, sizeof( pTracerEffect ) );
		PrecacheParticleSystem( pTracerEffect );

		Q_snprintf( pTracerEffect, sizeof(pTracerEffect), "%s_red", pCSInfo->m_szTracerEffect );
		Q_snprintf( pTracerEffectCrit, sizeof(pTracerEffectCrit), "%s_red_crit", pCSInfo->m_szTracerEffect );
		PrecacheParticleSystem( pTracerEffect );
		PrecacheParticleSystem( pTracerEffectCrit );

		Q_snprintf( pTracerEffect, sizeof(pTracerEffect), "%s_blue", pCSInfo->m_szTracerEffect );
		Q_snprintf( pTracerEffectCrit, sizeof(pTracerEffectCrit), "%s_blue_crit", pCSInfo->m_szTracerEffect );
		PrecacheParticleSystem( pTracerEffect );
		PrecacheParticleSystem( pTracerEffectCrit );

		PrecacheParticleSystem( "barrel_smoke" );
	}

	PrecacheEffect( "CS_EjectBrass" );
	const char *pEffect = GetMuzzleFlashEffectName_1st();
	if ( pEffect )
	{
		PrecacheEffect( pEffect );
	}
	pEffect = GetMuzzleFlashEffectName_3rd();
	if ( pEffect )
	{
		PrecacheEffect( pEffect );
	}
}

//--------------------------------------------------------------------------------------------------------
//
// Given a classname, return the associated weapon ID
//
int ClassnameToWeaponID( const char *classname )
{
	if ( classname )
	{
		for( int i=0; s_WeaponAliasInfo[i] != NULL; ++i )
			if ( Q_stristr( classname, s_WeaponAliasInfo[i] ) )
				return i;
	}

	return CS_WEAPON_NONE;
}

//--------------------------------------------------------------------------------------------------------
//
// Given an alias, return the associated weapon ID
//
int AliasToWeaponID( const char *alias )
{
	if (alias)
	{
		for( int i=0; s_WeaponAliasInfo[i] != NULL; ++i )
			if (!Q_stricmp( s_WeaponAliasInfo[i], alias ))
				return i;
	}

	return CS_WEAPON_NONE;
}

//--------------------------------------------------------------------------------------------------------
//
// Given a weapon ID, return its alias
//
const char *WeaponIDToAlias( int id )
{
	if ( (id >= CS_WEAPON_COUNT) || (id < 0) )
		return NULL;

	return s_WeaponAliasInfo[id];
}

//--------------------------------------------------------------------------------------------------------
//
// Given an alias, return the translated alias.
//
const char *GetTranslatedWeaponAlias(const char *alias)
{
	int i = 0;
	const WeaponAliasTranslationInfoStruct *info = &(s_WeaponAliasTranslationInfo[i]);

	while (info->m_alias[0] != 0)
	{
		if (Q_stricmp(alias, info->m_alias) == 0)
		{
			return info->m_translatedAlias;
		}
		info = &(s_WeaponAliasTranslationInfo[++i]);
	}

	return alias;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
const CCSWeaponInfo &CCSWeaponBase::GetCSWpnData() const
{
	const FileWeaponInfo_t *pWeaponInfo = &GetWpnData();
	const CCSWeaponInfo *pCSInfo = dynamic_cast< const CCSWeaponInfo* >( pWeaponInfo );
	Assert( pCSInfo );
	return *pCSInfo;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
int CCSWeaponBase::GetWeaponID( void ) const
{
	Assert( false ); 
	return CS_WEAPON_NONE; 
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
bool CCSWeaponBase::IsWeapon( int iWeapon ) const
{ 
	return GetWeaponID() == iWeapon; 
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
int	CCSWeaponBase::GetMaxClip1( void ) const
{
	float flClip = BaseClass::GetMaxClip1();
	CALL_ATTRIB_HOOK_INT( flClip, mod_clipsize );
	return flClip;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
int	CCSWeaponBase::GetDefaultClip1( void ) const
{
	int iMaxClip = GetMaxClip1();
	if ( iMaxClip == -1 )
	{
		// grenades don't have a max clip defined, just a default_clip
		return BaseClass::GetDefaultClip1();
	}
	return iMaxClip;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
const char *CCSWeaponBase::GetViewModel( int iViewModel ) const
{
	if ( GetPlayerOwner() == NULL )
	{
		return BaseClass::GetViewModel();
	}

	return GetCSWpnData().szViewModel;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CCSWeaponBase::GetWorldModel( void ) const
{
	CScriptCreatedItem *pItem = ( (CCSWeaponBase *)this )->GetAttributeContainer()->GetItem();
	if ( pItem->GetGlobalIndex() != INVALID_ITEM_INDEX )
		return pItem->GetStaticData()->m_pszPlayerDisplayModel;
	return BaseClass::GetWorldModel();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::Equip( CBaseCombatCharacter *pOwner )
{
	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( pOwner );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->AddProvider( this );
	}

	BaseClass::Equip( pOwner );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::Drop( const Vector &vecVelocity )
{
#ifndef CLIENT_DLL
	if ( m_iAltFireHint )
	{
		CBasePlayer *pPlayer = GetPlayerOwner();
		if ( pPlayer )
		{
			pPlayer->StopHintTimer( m_iAltFireHint );
		}
	}
#endif

	IHasAttributes *pOwnerAttribInterface = dynamic_cast<IHasAttributes *>( GetOwnerEntity() );
	if ( pOwnerAttribInterface )
	{
		pOwnerAttribInterface->GetAttributeManager()->RemoveProvider( this );
	}

	m_iState = WEAPON_NOT_CARRIED;
	RemoveEffects( EF_NODRAW );
	FallInit();
	SetGroundEntity( NULL );

	m_bInReload = false; // stop reloading 

	m_nextPrevOwnerTouchTime = gpGlobals->curtime + 0.8f;
	m_prevOwner = GetCSPlayerOwner();

	SetTouch(&CCSWeaponBase::DefaultTouch);

	BaseClass::Drop( vecVelocity );
}

// whats going on here is that if the player drops this weapon, they shouldn't take it back themselves
// for a little while.  But if they throw it at someone else, the other player should get it immediately.
void CCSWeaponBase::DefaultTouch(CBaseEntity *pOther)
{
	if ((m_prevOwner != NULL) && (pOther == m_prevOwner) && (gpGlobals->curtime < m_nextPrevOwnerTouchTime))
	{
		return;
	}

	BaseClass::DefaultTouch(pOther);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CCSWeaponBase::Holster( CBaseCombatWeapon *pSwitchingTo )
{
#ifndef CLIENT_DLL
	if ( m_iAltFireHint )
	{
		CBasePlayer *pPlayer = GetPlayerOwner();
		if ( pPlayer )
		{
			pPlayer->StopHintTimer( m_iAltFireHint );
		}
	}
#endif

	return BaseClass::Holster( pSwitchingTo );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CCSWeaponBase::Deploy( void )
{
#ifdef CLIENT_DLL
	m_iCrossHairAlpha =  80;
#endif

#ifndef CLIENT_DLL
	if ( m_iAltFireHint )
	{
		CBasePlayer *pPlayer = GetPlayerOwner();
		if ( pPlayer )
		{
			pPlayer->StartHintTimer( m_iAltFireHint );
		}
	}
	m_flDecreaseShotsFired = gpGlobals->curtime;
#endif

	float flOriginalPrimaryAttack = m_flNextPrimaryAttack;

	bool bDeploy = BaseClass::Deploy();

	if ( bDeploy )
	{
		// Overrides the anim length for calculating ready time.
		// Don't override primary attacks that are already further out than this. This prevents
		// people exploiting weapon switches to allow weapons to fire faster.
		float flDeployTime = 0.67;
		m_flNextPrimaryAttack = MAX( flOriginalPrimaryAttack, gpGlobals->curtime + flDeployTime );

		CCSPlayer *pPlayer = ToCSPlayer( GetOwner() );
		if (!pPlayer)
			return false;

		pPlayer->SetNextAttack( m_flNextPrimaryAttack );
	}

	return bDeploy;
}

// in CS, you can always select a weapon even if it doesn't have ammo
bool CCSWeaponBase::CanBeSelected( void )
{
	if ( !VisibleInWeaponSelection() )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : 
//-----------------------------------------------------------------------------
void CCSWeaponBase::PrimaryAttack( void )
{
	// Set the weapon mode.
	m_iWeaponMode = CS_WEAPON_PRIMARY_MODE;

	if ( !CanAttack() )
		return;

	BaseClass::PrimaryAttack();

	if ( m_bReloadsSingly )
	{
		m_iReloadMode.Set( CS_RELOAD_START );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
void CCSWeaponBase::SecondaryAttack( void )
{
	// Set the weapon mode.
	m_iWeaponMode = CS_WEAPON_SECONDARY_MODE;

	// Don't hook secondary for now.
	return;
}

//-----------------------------------------------------------------------------
// Purpose: Most calls use the prediction seed
//-----------------------------------------------------------------------------
void CCSWeaponBase::CalcIsAttackCritical( void)
{
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	if ( gpGlobals->framecount == m_iLastCritCheckFrame )
		return;
	m_iLastCritCheckFrame = gpGlobals->framecount;

	// if base entity seed has changed since last calculation, reseed with new seed
	int iSeed = CBaseEntity::GetPredictionRandomSeed();
	if ( iSeed != m_iCurrentSeed )
	{
		m_iCurrentSeed = iSeed;
		RandomSeed( m_iCurrentSeed );
	}
	
// TF specific stuff here
/*
	if ( ( CSGameRules()->State_Get() == GR_STATE_TEAM_WIN ) && ( CSGameRules()->GetWinningTeam() == pPlayer->GetTeamNumber() ) )
	{
		m_bCurrentAttackIsCrit = true;
	}
	else
	{
		// call the weapon-specific helper method
		m_bCurrentAttackIsCrit = CalcIsAttackCriticalHelper();
	}
*/
}

//-----------------------------------------------------------------------------
// Purpose: Weapon-specific helper method to calculate if attack is crit
//-----------------------------------------------------------------------------
bool CCSWeaponBase::CalcIsAttackCriticalHelper()
{
	// ignore TF's criticals for now
	return false;
/*
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return false;

	float flPlayerCritMult = pPlayer->GetCritMult();

	if ( !CanFireCriticalShot() )
		return false;

	if ( m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_bUseRapidFireCrits )
	{
		if ( m_flCritTime > gpGlobals->curtime )
			return true;
		// only perform one crit check per second for rapid fire weapons
		if ( gpGlobals->curtime < m_flLastCritCheckTime + 1.0f )
			return false;
		m_flLastCritCheckTime = gpGlobals->curtime;

		// get the total crit chance (ratio of total shots fired we want to be crits)
		float flTotalCritChance = clamp( CS_DAMAGE_CRIT_CHANCE_RAPID * flPlayerCritMult, 0.01f, 0.99f );
		// get the fixed amount of time that we start firing crit shots for	
		float flCritDuration = CS_DAMAGE_CRIT_DURATION_RAPID;
		// calculate the amount of time, on average, that we want to NOT fire crit shots for in order to achive the total crit chance we want
		float flNonCritDuration = ( flCritDuration / flTotalCritChance ) - flCritDuration;
		// calculate the chance per second of non-crit fire that we should transition into critting such that on average we achieve the total crit chance we want
		float flStartCritChance = 1 / flNonCritDuration;

		CALL_ATTRIB_HOOK_FLOAT( flStartCritChance, mod_crit_chance );

		// see if we should start firing crit shots
		int iRandom = RandomInt( 0, WEAPON_RANDOM_RANGE-1 );
		if ( iRandom <= flStartCritChance * WEAPON_RANDOM_RANGE )
		{
			m_flCritTime = gpGlobals->curtime + CS_DAMAGE_CRIT_DURATION_RAPID;
			return true;
		}
		
		return false;
	}
	else
	{
		// single-shot weapon, just use random pct per shot
		float flCritChance = CS_DAMAGE_CRIT_CHANCE * flPlayerCritMult;
		CALL_ATTRIB_HOOK_FLOAT( flCritChance, mod_crit_chance );
		return ( RandomInt( 0.0, WEAPON_RANDOM_RANGE-1 ) < ( flCritChance ) * WEAPON_RANDOM_RANGE );
	}
*/
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CCSWeaponBase::Reload( void )
{
	// If we're not already reloading, check to see if we have ammo to reload and check to see if we are max ammo.
	if ( m_iReloadMode == CS_RELOAD_START ) 
	{
		// If I don't have any spare ammo, I can't reload
		if ( GetOwner()->GetAmmoCount(m_iPrimaryAmmoType) <= 0 )
			return false;

		if ( Clip1() >= GetMaxClip1())
			return false;
	}

	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( !pPlayer )
		return false;

	pPlayer->m_iShotsFired = 0;

	// Reload one object at a time.
	if ( m_bReloadsSingly )
		return ReloadSingly();

	// Normal reload.
	DefaultReload( GetMaxClip1(), GetMaxClip2(), ACT_VM_RELOAD );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::AbortReload( void )
{
	BaseClass::AbortReload();

	m_iReloadMode.Set( CS_RELOAD_START );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CCSWeaponBase::ReloadSingly( void )
{
	// Don't reload.
	if ( m_flNextPrimaryAttack > gpGlobals->curtime )
		return false;

	// Get the current player.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return false;

	// check to see if we're ready to reload
	switch ( m_iReloadMode )
	{
	case CS_RELOAD_START:
		{
			// Play weapon and player animations.
			if ( SendWeaponAnim( ACT_RELOAD_START ) )
			{
				SetReloadTimer( SequenceDuration() );
			}
			else
			{
				// Update the reload timers with script values.
				UpdateReloadTimers( true );
			}

			// Next reload the shells.
			m_iReloadMode.Set( CS_RELOADING );

			m_iReloadStartClipAmount = Clip1();

			return true;
		}
	case CS_RELOADING:
		{
			// Did we finish the reload start?  Now we can reload a rocket.
			if ( m_flTimeWeaponIdle > gpGlobals->curtime )
				return false;

			// Play weapon reload animations and sound.
			if ( Clip1() == m_iReloadStartClipAmount )
			{
				pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD );
			}
			else
			{
				pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD_LOOP );
			}

			m_bReloadedThroughAnimEvent = false;

			if ( SendWeaponAnim( ACT_VM_RELOAD ) )
			{
				// no grenade launcher
				//if ( GetWeaponID() == CS_WEAPON_GRENADELAUNCHER )
				//{
				//	SetReloadTimer( GetCSWpnData().m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReload );
				//}
				//else
				//{
					SetReloadTimer( SequenceDuration() );
				//}
			}
			else
			{
				// Update the reload timers.
				UpdateReloadTimers( false );
			}

#ifndef CLIENT_DLL
			WeaponSound( RELOAD );
#endif

			// Next continue to reload shells?
			m_iReloadMode.Set( CS_RELOADING_CONTINUE );

			return true;
		}
	case CS_RELOADING_CONTINUE:
		{
			// Did we finish the reload start?  Now we can finish reloading the rocket.
			if ( m_flTimeWeaponIdle > gpGlobals->curtime )
				return false;

			// If we have ammo, remove ammo and add it to clip
			if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) > 0 && !m_bReloadedThroughAnimEvent )
			{
				m_iClip1 = MIN( ( m_iClip1 + 1 ), GetMaxClip1() );
				pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
			}

			if ( Clip1() == GetMaxClip1() || pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
			{
				m_iReloadMode.Set( CS_RELOAD_FINISH );
			}
			else
			{
				m_iReloadMode.Set( CS_RELOADING );
			}

			return true;
		}

	case CS_RELOAD_FINISH:
	default:
		{
			if ( SendWeaponAnim( ACT_RELOAD_FINISH ) )
			{
				// We're done, allow primary attack as soon as we like
				//SetReloadTimer( SequenceDuration() );
			}

			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD_END );

			m_iReloadMode.Set( CS_RELOAD_START );
			return true;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pEvent - 
//			*pOperator - 
//-----------------------------------------------------------------------------
void CCSWeaponBase::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	if ( (pEvent->type & AE_TYPE_NEWEVENTSYSTEM) /*&& (pEvent->type & AE_TYPE_SERVER)*/ )
	{
		if ( pEvent->event == AE_WPN_INCREMENTAMMO )
		{
			if ( pOperator->GetAmmoCount( m_iPrimaryAmmoType ) > 0 && !m_bReloadedThroughAnimEvent )
			{
				m_iClip1 = MIN( ( m_iClip1 + 1 ), GetMaxClip1() );
				pOperator->RemoveAmmo( 1, m_iPrimaryAmmoType );
			}

			m_bReloadedThroughAnimEvent = true;
			return;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CCSWeaponBase::GetInventoryModel( void )
{
	// Return the world model when displaying this item in the inventory
	const model_t *pWorldModel = modelinfo->GetModel( m_iWorldModelIndex );
	if ( pWorldModel )
		return modelinfo->GetModelName( pWorldModel );

	return NULL;//BaseClass::GetInventoryModel();
}

//-----------------------------------------------------------------------------
// Purpose: Return the slot that this item must be placed within in the loadout
//-----------------------------------------------------------------------------
int	CCSWeaponBase::GetLoadoutSlot( void )
{
	return GetCSWpnData().m_iWeaponType;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
bool CCSWeaponBase::DefaultReload( int iClipSize1, int iClipSize2, int iActivity )
{
	// The the owning local player.
	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( !pPlayer )
		return false;

	// Setup and check for reload.
	bool bReloadPrimary = false;
	bool bReloadSecondary = false;

	// If you don't have clips, then don't try to reload them.
	if ( UsesClipsForAmmo1() )
	{
		// need to reload primary clip?
		int primary	= MIN( iClipSize1 - m_iClip1, pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) );
		if ( primary != 0 )
		{
			bReloadPrimary = true;
		}
	}

	if ( UsesClipsForAmmo2() )
	{
		// need to reload secondary clip?
		int secondary = MIN( iClipSize2 - m_iClip2, pPlayer->GetAmmoCount( m_iSecondaryAmmoType ) );
		if ( secondary != 0 )
		{
			bReloadSecondary = true;
		}
	}

	// We didn't reload.
	if ( !( bReloadPrimary || bReloadSecondary )  )
		return false;

#ifndef CLIENT_DLL
	// Play reload
	WeaponSound( RELOAD );
#endif

	//SetCycle( 0.0f ); // GetSequenceCycleRate( GetSequence() ) * 0.1;

	// Play the player's reload animation
	pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD );

	float flReloadTime;
	// First, see if we have a reload animation
	if ( SendWeaponAnim( iActivity ) )
	{
		flReloadTime = SequenceDuration();
	}
	else
	{
		// No reload animation. Use the script time.
		flReloadTime = GetCSWpnData().m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_flTimeReload;  
		if ( bReloadSecondary )
		{
			flReloadTime = GetCSWpnData().m_WeaponData[CS_WEAPON_SECONDARY_MODE].m_flTimeReload;  
		}
	}

	SetReloadTimer( flReloadTime );

	m_bInReload = true;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::UpdateReloadTimers( bool bStart )
{
	// Starting a reload?
	if ( bStart )
	{
		// Get the reload start time.
		SetReloadTimer( m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flTimeReloadStart );
	}
	// In reload.
	else
	{
		SetReloadTimer( m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flTimeReload );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::SetReloadTimer( float flReloadTime )
{
	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( !pPlayer )
		return;

	float flTime = gpGlobals->curtime + flReloadTime;

	// Set next player attack time (weapon independent).
	pPlayer->m_flNextAttack = flTime;

	// Set next weapon attack times (based on reloading).
	m_flNextPrimaryAttack = flTime;

	// Don't push out secondary attack, because our secondary fire
	// systems are all separate from primary fire (sniper zooming, demoman pipebomb detonating, etc)
	//m_flNextSecondaryAttack = flTime;

	// Set next idle time (based on reloading).
	SetWeaponIdleTime( flTime );
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
bool CCSWeaponBase::PlayEmptySound()
{
	CPASAttenuationFilter filter( this );
	filter.UsePredictionRules();

	// CSTODO: Add default empty sound here!
//	EmitSound( filter, entindex(), "Default.ClipEmpty_Rifle" );

	return false;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::SendReloadEvents()
{
	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( !pPlayer )
		return;

	// Make the player play his reload animation.
	pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD );
}

// -----------------------------------------------------------------------------
// Purpose: Returns the max spped a player can run with this weapon equipped
//	CSTODO: make this work for whole inventory?  also define in script file
// -----------------------------------------------------------------------------
float CCSWeaponBase::GetMaxSpeed() const
{
	CCSPlayer *pPlayer = GetCSPlayerOwner();

	if (!pPlayer)
	{
		Assert(pPlayer != NULL);
		return 0;
	}

	// The weapon should have set this in its constructor.
	float flRet = GetCSWpnData().m_flMaxSpeed;
	Assert( flRet > 1 );
	
	if ( pPlayer->m_bIsZoomed )
	{
		// Slower speed when zoomed in.
		// undo scripted zoom speeds, we're just going to reduce by a percentage
		//return GetCSWpnData().m_flMaxSpeedZoomed;
		return flRet * 0.85;
	}
	else
	{
		return flRet;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::ItemBusyFrame( void )
{
	// Call into the base ItemBusyFrame.
	BaseClass::ItemBusyFrame();

	CCSPlayer *pOwner = ToCSPlayer( GetOwner() );
	if ( !pOwner )
	{
		return;
	}
	
	if ( (pOwner->m_nButtons & IN_ATTACK2) && m_bInReload == false && m_bInAttack2 == false )
	{
		// TF specific
		/*
		if ( pOwner->DoClassSpecialSkill() )
		{
			m_flNextSecondaryAttack = gpGlobals->curtime + 0.5;
		}
		*/
		m_bInAttack2 = true;
	
	}
	else
	{
		m_bInAttack2 = false;
	}

	// Interrupt a reload on reload singly weapons.
	if ( m_bReloadsSingly )
	{
		CCSPlayer *pPlayer = GetCSPlayerOwner();
		if ( pPlayer )
		{
			if ( pPlayer->m_nButtons & IN_ATTACK )
			{
				if ( ( m_iReloadMode != CS_RELOAD_START ) && Clip1() > 0 )
				{
					m_iReloadMode.Set( CS_RELOAD_START );
					m_bInReload = false;

					pPlayer->m_flNextAttack = gpGlobals->curtime;
					m_flNextPrimaryAttack = gpGlobals->curtime;

					SetWeaponIdleTime( gpGlobals->curtime + m_pWeaponInfo->GetWeaponData( m_iWeaponMode ).m_flTimeIdle );
				}
			}
		}
	}

	// if the gun is kicking and we're not firing...
	// we do this here so the gun can lower even when reloading
	if ( m_flGunKickUpAmt > 0.0f && (m_flDecreaseShotsFired - 0.03f) < gpGlobals->curtime)
	{
		// decay the viewmodel position back down to the default position
		m_flGunKickUpAmt = Approach( 0.0f, m_flGunKickUpAmt, 0.75f );
		if ( m_flGunKickUpAmt < 0.0f )
			m_flGunKickUpAmt = 0.0f;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::ItemPostFrame( void )
{
	CCSPlayer *pOwner = ToCSPlayer( GetOwner() );
	if ( !pOwner )
	{
		return;
	}

	// debounce InAttack flags
	if ( m_bInAttack && !( pOwner->m_nButtons & IN_ATTACK ) )
	{
		m_bInAttack = false;
	}

	if ( m_bInAttack2 && !( pOwner->m_nButtons & IN_ATTACK2 ) )
	{
		m_bInAttack2 = false;
	}
	// Original CS code to keep track of the number shots fire with the attack button down
	// don't need to check for IN_ATTACK2 here yet
	if ( !(pOwner->m_nButtons & IN_ATTACK ) )
	{
		// no fire buttons down

		// The following code prevents the player from tapping the firebutton repeatedly 
		// to simulate full auto and retaining the single shot accuracy of single fire
		if ( m_bDelayFire )
		{
			m_bDelayFire = false;

			if (pOwner->m_iShotsFired > 15)
				pOwner->m_iShotsFired = 15;
			
			m_flDecreaseShotsFired = gpGlobals->curtime + 0.4;
		}

		m_bFireOnEmpty = FALSE;

		// UNDONE: if it's a pistol then set the shots fired to 0 after the player releases a button
		// pOwner->m_iShotsFired was set to 0 if IsPistol() was true, we're testing without this now
		if ( (pOwner->m_iShotsFired > 0) && (m_flDecreaseShotsFired < gpGlobals->curtime)	)
		{
			m_flDecreaseShotsFired = gpGlobals->curtime + 0.0225;
			pOwner->m_iShotsFired--;
		}

		#ifdef CLIENT_DLL	
		// spawn the barrel smoke
		if ( m_bBarrelSmokeSpawned == false && (m_flDecreaseShotsFired < gpGlobals->curtime) )
		{
			m_bBarrelSmokeSpawned = true;
		
			DispatchParticleEffect( "barrel_smoke", PATTACH_POINT_FOLLOW, pOwner->GetViewModel(), "1" );
			//CNewParticleEffect *pEffect = ParticleProp()->Create( "barrel_smoke", PATTACH_POINT_FOLLOW, iAttachment );
		}
		#endif	
	}

	// if the gun is kicking and we're not firing...
	if ( m_flGunKickUpAmt > 0.0f && (m_flDecreaseShotsFired - 0.03f) < gpGlobals->curtime)
	{
		// decay the viewmodel position back down to the default position
		m_flGunKickUpAmt = Approach( 0.0f, m_flGunKickUpAmt, 0.5f );
		if ( m_flGunKickUpAmt < 0.0f )
			m_flGunKickUpAmt = 0.0f;
	}

	// If we're lowered, we're not allowed to fire
	if ( m_bLowered )
		return;

	// Call the base item post frame.
	BaseClass::ItemPostFrame();

	// Check for reload singly interrupts.
	if ( m_bReloadsSingly )
	{
		ReloadSinglyPostFrame();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCSWeaponBase::ReloadSinglyPostFrame( void )
{
	if ( m_flTimeWeaponIdle > gpGlobals->curtime )
		return;

	// if the clip is empty and we have ammo remaining, 
	if ( ( ( Clip1() == 0 ) && ( GetOwner()->GetAmmoCount(m_iPrimaryAmmoType) > 0 ) ) ||
		// or we are already in the process of reloading but not finished
		( m_iReloadMode != CS_RELOAD_START ) )
	{
		// reload/continue reloading
		Reload();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CCSWeaponBase::WeaponShouldBeLowered( void )
{
	// Can't be in the middle of another animation
	if ( GetIdealActivity() != ACT_VM_IDLE_LOWERED && GetIdealActivity() != ACT_VM_IDLE &&
		GetIdealActivity() != ACT_VM_IDLE_TO_LOWERED && GetIdealActivity() != ACT_VM_LOWERED_TO_IDLE )
		return false;

	if ( m_bLowered )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CCSWeaponBase::Ready( void )
{
	CCSPlayer *pPlayer = GetCSPlayerOwner();


	// If we don't have the anim, just hide for now
	if ( SelectWeightedSequence( ACT_VM_IDLE_LOWERED ) == ACTIVITY_NOT_AVAILABLE )
	{
		SetWeaponVisible( true );
	}
	else
	{
		pPlayer->m_flNextAttack = gpGlobals->curtime + SequenceDuration();
	}

	m_bLowered = false;	
	SendWeaponAnim( ACT_VM_IDLE );

	// Prevent firing until our weapon is back up
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CCSWeaponBase::Lower( void )
{
	AbortReload();

	// If we don't have the anim, just hide for now
	if ( SelectWeightedSequence( ACT_VM_IDLE_LOWERED ) == ACTIVITY_NOT_AVAILABLE )
	{
		SetWeaponVisible( false );
	}

	m_bLowered = true;
	SendWeaponAnim( ACT_VM_IDLE_LOWERED );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Show/hide weapon and corresponding view model if any
// Input  : visible - 
//-----------------------------------------------------------------------------
void CCSWeaponBase::SetWeaponVisible( bool visible )
{
	if ( visible )
	{
		RemoveEffects( EF_NODRAW );
	}
	else
	{
		AddEffects( EF_NODRAW );
	}
	
#ifdef CLIENT_DLL
	UpdateVisibility();
#endif

}

//-----------------------------------------------------------------------------
// Purpose: Allows the weapon to choose proper weapon idle animation
//-----------------------------------------------------------------------------
void CCSWeaponBase::WeaponIdle( void )
{
	// The the owning player.
	CCSPlayer *pPlayer = ToCSPlayer( GetPlayerOwner() );
	if ( !pPlayer )
		return;

	///See if we should idle high or low
	if ( WeaponShouldBeLowered() )
	{
		// Move to lowered position if we're not there yet
		if ( GetActivity() != ACT_VM_IDLE_LOWERED && GetActivity() != ACT_VM_IDLE_TO_LOWERED && GetActivity() != ACT_TRANSITION )
		{
			SendWeaponAnim( ACT_VM_IDLE_LOWERED );
		}
		else if ( HasWeaponIdleTimeElapsed() )
		{
			// Keep idling low
			SendWeaponAnim( ACT_VM_IDLE_LOWERED );
		}
	}
	else
	{
		// See if we need to raise immediately
		if ( GetActivity() == ACT_VM_IDLE_LOWERED ) 
		{
			SendWeaponAnim( ACT_VM_IDLE );
		}
		else if ( HasWeaponIdleTimeElapsed() ) 
		{
			if ( !( m_bReloadsSingly && m_iReloadMode != CS_RELOAD_START ) )
			{
				if ( pPlayer->m_bIsZoomed )
				{
					SendWeaponAnim( ACT_VM_IS_IDLE );
				}
				else
				{
					SendWeaponAnim( ACT_VM_IDLE );
				}
				m_flTimeWeaponIdle = gpGlobals->curtime + SequenceDuration();
			}
		}
	}
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
const char *CCSWeaponBase::GetMuzzleFlashModel( void )
{ 
	const char *pszModel = GetCSWpnData().m_szMuzzleFlashModel;

	if ( Q_strlen( pszModel ) > 0 )
	{
		return pszModel;
	}

	return NULL;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
const char *CCSWeaponBase::GetMuzzleFlashParticleEffect( void )
{ 
	const char *pszPEffect = GetCSWpnData().m_szMuzzleFlashParticleEffect;

	if ( Q_strlen( pszPEffect ) > 0 )
	{
		return pszPEffect;
	}

	return NULL;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
float CCSWeaponBase::GetMuzzleFlashModelLifetime( void )
{ 
	return GetCSWpnData().m_flMuzzleFlashModelDuration;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CCSWeaponBase::GetTracerType( void )
{ 

	if ( cs_useparticletracers.GetBool() && GetCSWpnData().m_szTracerEffect && GetCSWpnData().m_szTracerEffect[0] )
	{
		if ( !m_szTracerName[0] )
		{
			Q_strncpy( m_szTracerName, GetCSWpnData().m_szTracerEffect, sizeof( m_szTracerName ) );
		}

		return m_szTracerName;
	}

	return BaseClass::GetTracerType();
}

//=============================================================================
//
// CSWeaponBase functions (Server specific).
//
#if !defined( CLIENT_DLL )

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::CheckRespawn()
{
	// Do not respawn.
	return;
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
CBaseEntity *CCSWeaponBase::Respawn()
{
	// make a copy of this weapon that is invisible and inaccessible to players (no touch function). The weapon spawn/respawn code
	// will decide when to make the weapon visible and touchable.
	CBaseEntity *pNewWeapon = CBaseEntity::Create( GetClassname(), g_pGameRules->VecWeaponRespawnSpot( this ), GetAbsAngles(), GetOwner() );

	if ( pNewWeapon )
	{
		pNewWeapon->AddEffects( EF_NODRAW );// invisible for now
		pNewWeapon->SetTouch( NULL );// no touch
		pNewWeapon->SetThink( &CCSWeaponBase::AttemptToMaterialize );

		UTIL_DropToFloor( this, MASK_SOLID );

		// not a typo! We want to know when the weapon the player just picked up should respawn! This new entity we created is the replacement,
		// but when it should respawn is based on conditions belonging to the weapon that was taken.
		pNewWeapon->SetNextThink( gpGlobals->curtime + g_pGameRules->FlWeaponRespawnTime( this ) );
	}
	else
	{
		Msg( "Respawn failed to create %s!\n", GetClassname() );
	}

	return pNewWeapon;
}

// -----------------------------------------------------------------------------
// Purpose: Make a weapon visible and tangible.
// -----------------------------------------------------------------------------
void CCSWeaponBase::Materialize()
{
	if ( IsEffectActive( EF_NODRAW ) )
	{
		RemoveEffects( EF_NODRAW );
		DoMuzzleFlash();
	}

	AddSolidFlags( FSOLID_TRIGGER );

	SetThink ( &CCSWeaponBase::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 1 );
}

// -----------------------------------------------------------------------------
// Purpose: The item is trying to materialize, should it do so now or wait longer?
// -----------------------------------------------------------------------------
void CCSWeaponBase::AttemptToMaterialize()
{
	float flTime = g_pGameRules->FlWeaponTryRespawn( this );

	if ( flTime == 0 )
	{
		Materialize();
		return;
	}

	SetNextThink( gpGlobals->curtime + flTime );
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::SetDieThink( bool bDie )
{
	if( bDie )
	{
		SetContextThink( &CCSWeaponBase::Die, gpGlobals->curtime + 30.0f, "DieContext" );
	}
	else
	{
		SetContextThink( NULL, gpGlobals->curtime, "DieContext" );
	}
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
void CCSWeaponBase::Die( void )
{
	UTIL_Remove( this );
}

void CCSWeaponBase::WeaponReset( void )
{
	m_iReloadMode.Set( CS_RELOAD_START );

	m_bResetParity = !m_bResetParity;
}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
const Vector &CCSWeaponBase::GetBulletSpread( void )
{
	static Vector cone = VECTOR_CONE_15DEGREES;
	return cone;
}

#else

void TE_DynamicLight( IRecipientFilter& filter, float delay,
					 const Vector* org, int r, int g, int b, int exponent, float radius, float time, float decay, int nLightIndex = LIGHT_INDEX_TE_DYNAMIC );

Vector HACK_PointOnLineNearestPoint(const Vector& vStartPos, const Vector& vEndPos, const Vector& vPoint, bool clampEnds )
{
      Vector      vEndToStart       = (vEndPos - vStartPos);
      Vector      vOrgToStart       = (vPoint  - vStartPos);
      float fNumerator        = DotProduct(vEndToStart,vOrgToStart);
      float fDenominator      = vEndToStart.Length() * vOrgToStart.Length();
      float fIntersectDist    = vOrgToStart.Length()*(fNumerator/fDenominator);
      float flLineLength      = VectorNormalize( vEndToStart ); 
      
      if ( clampEnds )
      {
            fIntersectDist = clamp( fIntersectDist, 0.0f, flLineLength );
      }
      
      Vector      vIntersectPos     = vStartPos + vEndToStart * fIntersectDist;

      return vIntersectPos;
}

//=============================================================================
//
// CSWeaponBase functions (Client specific).
//
void CCSWeaponBase::CreateMuzzleFlashEffects( C_BaseEntity *pAttachEnt, int nIndex )
{
	HACK_GETLOCALPLAYER_GUARD( "CTFWeaponBase::CreateMuzzleFlashEffects" );

	Vector vecOrigin;
	QAngle angAngles;

	int iMuzzleFlashAttachment;

	const char *pszMuzzleFlashEffect = NULL;
	const char *pszMuzzleFlashModel = GetMuzzleFlashModel();
	const char *pszMuzzleFlashParticleEffect = GetMuzzleFlashParticleEffect();
	const char *pszAttachmentName = NULL;

	// Pick the right muzzleflash (3rd / 1st person)
	CBasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pLocalPlayer && (GetOwnerEntity() == pLocalPlayer || 
		(pLocalPlayer->GetObserverMode() == OBS_MODE_IN_EYE && pLocalPlayer->GetObserverTarget() == GetOwnerEntity())) )
	{
		pszMuzzleFlashEffect = GetMuzzleFlashEffectName_1st();
		// these should be consistent, "1" is the attachment name for viewmodels in CS
		pszAttachmentName = "1";
	}
	else
	{
		pszMuzzleFlashEffect = GetMuzzleFlashEffectName_3rd();
		pszAttachmentName = "muzzle_flash";
	}
	iMuzzleFlashAttachment = pAttachEnt->LookupAttachment( pszAttachmentName );

	// If we have an attachment, then stick a light on it.
	if ( iMuzzleFlashAttachment > 0 && (pszMuzzleFlashEffect || pszMuzzleFlashModel || pszMuzzleFlashParticleEffect ) )
	{
		pAttachEnt->GetAttachment( iMuzzleFlashAttachment, vecOrigin, angAngles );

		// Muzzleflash light
/*
		CLocalPlayerFilter filter;
		TE_DynamicLight( filter, 0.0f, &vecOrigin, 255, 192, 64, 5, 70.0f, 0.05f, 70.0f / 0.05f, LIGHT_INDEX_MUZZLEFLASH );
*/
		Vector vector;
		QAngle angles;

		bool bFoundAttachment = GetAttachment( iMuzzleFlashAttachment, vector, angles );
		// If we have an attachment, then stick a light on it.
		if ( bFoundAttachment )
		{
			dlight_t *el = effects->CL_AllocDlight( LIGHT_INDEX_MUZZLEFLASH + index );
			el->origin = vector;
			el->radius = 70; 
			el->decay = el->radius / 0.05f;
			el->die = gpGlobals->curtime + 0.05f;
			el->color.r = 255;
			el->color.g = 192;
			el->color.b = 64;
			el->color.exponent = 5;
		}

		if ( pszMuzzleFlashEffect )
		{
			// Using an muzzle flash dispatch effect
			CEffectData muzzleFlashData;
			muzzleFlashData.m_vOrigin = vecOrigin;
			muzzleFlashData.m_vAngles = angAngles;
			muzzleFlashData.m_hEntity = pAttachEnt->GetRefEHandle();
			muzzleFlashData.m_nAttachmentIndex = iMuzzleFlashAttachment;
			muzzleFlashData.m_flMagnitude = 0.2;
			DispatchEffect( pszMuzzleFlashEffect, muzzleFlashData );
		}


		if ( pszMuzzleFlashModel )
		{
			float flEffectLifetime = GetMuzzleFlashModelLifetime();

			// Using a model as a muzzle flash.
			if ( m_hMuzzleFlashModel[nIndex] )
			{
				// Increase the lifetime of the muzzleflash
				m_hMuzzleFlashModel[nIndex]->SetLifetime( flEffectLifetime );
			}
			else
			{
				m_hMuzzleFlashModel[nIndex] = C_MuzzleFlashModel::CreateMuzzleFlashModel( pszMuzzleFlashModel, pAttachEnt, iMuzzleFlashAttachment, flEffectLifetime );

				// FIXME: This is an incredibly brutal hack to get muzzle flashes positioned correctly for recording
				m_hMuzzleFlashModel[nIndex]->SetIs3rdPersonFlash( nIndex == 1 );
			}
		}

		if ( pszMuzzleFlashParticleEffect ) 
		{
			DispatchParticleEffect( pszMuzzleFlashParticleEffect, PATTACH_POINT_FOLLOW, pAttachEnt, pszAttachmentName );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CCSWeaponBase::InternalDrawModel( int flags )
{
/*
	C_CSPlayer *pOwner = ToCSPlayer( GetOwnerEntity() );
	bool bNotViewModel = ( (pOwner && !pOwner->IsLocalPlayer()) || C_BasePlayer::ShouldDrawLocalPlayer() );

	bool bUseInvulnMaterial = (bNotViewModel && pOwner && pOwner->m_Shared.InCond( CS_COND_INVULNERABLE ));
	if ( bUseInvulnMaterial )
	{
		modelrender->ForcedMaterialOverride( *pOwner->GetInvulnMaterialRef() );
	}
*/
	int ret = BaseClass::InternalDrawModel( flags );
/*
	if ( bUseInvulnMaterial )
	{
		modelrender->ForcedMaterialOverride( NULL );
	}
*/
	return ret;
}

void CCSWeaponBase::ProcessMuzzleFlashEvent( void )
{
	C_BaseEntity *pAttachEnt;
	C_CSPlayer *pOwner = ToCSPlayer( GetOwnerEntity() );

	if ( pOwner == NULL )
		return;

	bool bLocalPlayer = C_BasePlayer::IsLocalPlayer( pOwner );
	bool bDrawMuzzleFlashOnViewModel = ( bLocalPlayer && !pOwner->ShouldDrawLocalPlayer() );
	
	if ( !bDrawMuzzleFlashOnViewModel )
	{
		FOR_EACH_VALID_SPLITSCREEN_PLAYER( hh )
		{
			ACTIVE_SPLITSCREEN_PLAYER_GUARD( hh );
			if ( IsLocalPlayerSpectator() && GetSpectatorMode() == OBS_MODE_IN_EYE && GetSpectatorTarget() == pOwner->entindex() )
			{
				bDrawMuzzleFlashOnViewModel = true;
			}
		}
	}

	if ( bDrawMuzzleFlashOnViewModel )
	{
		pAttachEnt = pOwner->GetViewModel();
	}
	else
	{
		pAttachEnt = this;
	}

	{
		CRecordEffectOwner recordOwner( pOwner, bDrawMuzzleFlashOnViewModel );
		CreateMuzzleFlashEffects( pAttachEnt, 0 );
	}

	// Quasi-evil
	int nModelIndex = GetModelIndex();
	int nWorldModelIndex = GetWorldModelIndex();
	bool bInToolRecordingMode = ToolsEnabled() && clienttools->IsInRecordingMode();
	if ( bInToolRecordingMode && nModelIndex != nWorldModelIndex && bLocalPlayer )
	{
		CRecordEffectOwner recordOwner( pOwner, false );

		SetModelIndex( nWorldModelIndex );
		CreateMuzzleFlashEffects( this, 1 );
		SetModelIndex( nModelIndex );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
bool CCSWeaponBase::ShouldPredict()
{
	if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) )
	{
		return true;
	}
	return BaseClass::ShouldPredict();
}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
void CCSWeaponBase::WeaponReset( void )
{
	UpdateVisibility();
}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
void CCSWeaponBase::OnPreDataChanged( DataUpdateType_t type )
{
	BaseClass::OnPreDataChanged( type );

	m_bOldResetParity = m_bResetParity;

}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
void CCSWeaponBase::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if ( GetPredictable() && !ShouldPredict() )
	{
		ShutdownPredictable();
	}

	//If its a world (held or dropped) model then set the correct skin color here.
	if ( m_nModelIndex == GetWorldModelIndex() )
	{
		m_nSkin = GetSkin();
	}

	if ( m_bResetParity != m_bOldResetParity )
	{
		WeaponReset();
	}
/*
	//Here we go...
	//Since we can't get a repro for the invisible weapon thing, I'll fix it right up here:
	CCSPlayer *pOwner = ToCSPlayer( GetOwnerEntity() );

	//Our owner is alive
	if ( pOwner && pOwner->IsAlive() == true )
	{
		//And he is NOT taunting
		if ( pOwner->m_Shared.InCond ( CS_COND_TAUNTING ) == false )
		{
			//Then why the hell am I NODRAW?
			if ( pOwner->GetActiveWeapon() == this && IsEffectActive( EF_NODRAW ) )
			{
				RemoveEffects( EF_NODRAW );
				UpdateVisibility();
			}
		}
	}
*/
	UpdateParticleSystems();
}

//-----------------------------------------------------------------------------
// Purpose:
// ----------------------------------------------------------------------------
int CCSWeaponBase::GetWorldModelIndex( void )
{
/*
	CCSPlayer *pPlayer = GetCSPlayerOwner();

	if ( pPlayer )
	{
		HACK_GETLOCALPLAYER_GUARD( "CTFWeaponBase::GetWorldModelIndex" );

		// if we're a spy and we're disguised, we also
		// want to disguise our weapon's world model

		CCSPlayer *pLocalPlayer = C_CSPlayer::GetLocalCSPlayer();
		if ( !pLocalPlayer )
			return 0;

		int iLocalTeam = pLocalPlayer->GetTeamNumber();

		// We only show disguise weapon to the enemy team when owner is disguised
		bool bUseDisguiseWeapon = ( pPlayer->GetTeamNumber() != iLocalTeam && iLocalTeam > LAST_SHARED_TEAM );

		if ( bUseDisguiseWeapon && pPlayer->m_Shared.InCond( CS_COND_DISGUISED ) )
		{
			int iModelIndex = pPlayer->m_Shared.GetDisguiseWeaponModelIndex();

			Assert( iModelIndex != -1 );

			return iModelIndex;
		}	
	}
*/
	return BaseClass::GetWorldModelIndex();
}

bool CCSWeaponBase::ShouldDrawCrosshair( void )
{
	return GetCSWpnData().m_WeaponData[CS_WEAPON_PRIMARY_MODE].m_bDrawCrosshair;
}

void CCSWeaponBase::Redraw()
{
	if ( ShouldDrawCrosshair() && GetClientMode()->ShouldDrawCrosshair() )
	{
		DrawCrosshair();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw the weapon's crosshair
//-----------------------------------------------------------------------------
void CCSWeaponBase::DrawCrosshair()
{
	CHudCrosshair *pCrosshair = GET_HUDELEMENT( CHudCrosshair );
	if ( !pCrosshair )
		return;

	// clear crosshair
	pCrosshair->SetCrosshair( 0, Color( 255, 255, 255, 255 ) );

	if ( !crosshair.GetInt() )
		return;

	CCSPlayer* pPlayer = (CCSPlayer*)C_BasePlayer::GetLocalPlayer();
	
	if ( !pPlayer )
		return;

	// localplayer must be owner if not in Spec mode
	Assert( (pPlayer == GetPlayerOwner()) || ( pPlayer->GetObserverMode()==OBS_MODE_IN_EYE) );

	// Draw the targeting zone around the pCrosshair
	if ( pPlayer->IsInVGuiInputMode() )
		return;
	
	if ( pPlayer->HasShield() && pPlayer->IsShieldDrawn() == true )
		 return;

	// no crosshair for sniper rifles
	if ( GetCSWpnData().m_iWeaponType == CS_WPN_TYPE_SNIPER_RIFLE )
		 return;

	if ( cl_crosshairtype.GetInt() == 0 )
	{

		int iDistance = GetCSWpnData().m_iCrosshairMinDistance; // The minimum distance the crosshair can achieve...
		
		if ( cl_dynamiccrosshair.GetBool() )
		{
			iDistance = MAX( (GetWeaponSpread() * 1000), 4 );
			iDistance *= MAX((float)(pPlayer->m_iShotsFired * 0.25f), 1.0f);
		}

		//scale bar size to the resolution
		int crosshairScale = cl_crosshairscale.GetInt();
		if ( crosshairScale < 1 )
		{
			if ( ScreenHeight() <= 600 )
			{
				crosshairScale = 600;
			}
			else if ( ScreenHeight() <= 768 )
			{
				crosshairScale = 768;
			}
			else
			{
				crosshairScale = 1200;
			}
		}

		float scale;
		if( cl_scalecrosshair.GetBool() == false )
		{
			scale = 1.0f;
		}
		else
		{
			scale = (float)ScreenHeight() / (float)crosshairScale;
		}

		int iCrosshairDistance = (int)ceil( iDistance * scale );

		int iBarSize = XRES(5) + (iCrosshairDistance - iDistance) / 2;
		iBarSize = MAX( 1, (int)( (float)iBarSize * scale ) );

		int iBarThickness = MAX( 1, (int)floor( scale + 0.5f ) );

		int	r, g, b;
		// if user is using nightvision, make the crosshair red.
		if (pPlayer->m_bNightVisionOn)
		{
			r = 250;
			g = 50;
			b = 50;
		}
		else
		{
			switch ( cl_crosshaircolor.GetInt() )
			{
				case 0 :	r = 50;		g = 250;	b = 50;		break;
				case 1 :	r = 250;	g = 50;		b = 50;		break;
				case 2 :	r = 50;		g = 50;		b = 250;	break;
				case 3 :	r = 250;	g = 250;	b = 50;		break;
				case 4 :	r = 50;		g = 250;	b = 250;	break;
				default :	r = 50;		g = 250;	b = 50;		break;
			}
		}

		int alpha = clamp( cl_crosshairalpha.GetInt() - (iDistance-4), 0, 255 );
		vgui::surface()->DrawSetColor( r, g, b, alpha );

		if ( !m_iCrosshairTextureID )
		{
			CHudTexture *pTexture = HudIcons().GetIcon( "whiteAdditive" );
			if ( pTexture )
			{
				m_iCrosshairTextureID = pTexture->textureId;
			}
		}

		if ( !cl_crosshairusealpha.GetBool() )
		{
			vgui::surface()->DrawSetColor( r, g, b, 200 );
			vgui::surface()->DrawSetTexture( m_iCrosshairTextureID );
		}

		int iHalfScreenWidth = ScreenWidth() / 2;
		int iHalfScreenHeight = ScreenHeight() / 2;

		int iLeft		= iHalfScreenWidth - ( iCrosshairDistance + iBarSize );
		int iRight		= iHalfScreenWidth + iCrosshairDistance + iBarThickness;
		int iFarLeft	= iLeft + iBarSize;
		int iFarRight	= iRight + iBarSize;

		if ( !cl_crosshairusealpha.GetBool() && !pPlayer->m_bNightVisionOn)
		{
			// Additive crosshair
			vgui::surface()->DrawTexturedRect( iLeft, iHalfScreenHeight, iFarLeft, iHalfScreenHeight + iBarThickness );
			vgui::surface()->DrawTexturedRect( iRight, iHalfScreenHeight, iFarRight, iHalfScreenHeight + iBarThickness );
		}
		else
		{
			// Alpha-blended crosshair
			vgui::surface()->DrawFilledRect( iLeft, iHalfScreenHeight, iFarLeft, iHalfScreenHeight + iBarThickness );
			vgui::surface()->DrawFilledRect( iRight, iHalfScreenHeight, iFarRight, iHalfScreenHeight + iBarThickness );
		}

		int iTop		= iHalfScreenHeight - ( iCrosshairDistance + iBarSize );
		int iBottom		= iHalfScreenHeight + iCrosshairDistance + iBarThickness;
		int iFarTop		= iTop + iBarSize;
		int iFarBottom	= iBottom + iBarSize;

		if ( !cl_crosshairusealpha.GetBool() && !pPlayer->m_bNightVisionOn)
		{
			// Additive crosshair
			vgui::surface()->DrawTexturedRect( iHalfScreenWidth, iTop, iHalfScreenWidth + iBarThickness, iFarTop );
			vgui::surface()->DrawTexturedRect( iHalfScreenWidth, iBottom, iHalfScreenWidth + iBarThickness, iFarBottom );
		}
		else
		{
			// Alpha-blended crosshair
			vgui::surface()->DrawFilledRect( iHalfScreenWidth, iTop, iHalfScreenWidth + iBarThickness, iFarTop );
			vgui::surface()->DrawFilledRect( iHalfScreenWidth, iBottom, iHalfScreenWidth + iBarThickness, iFarBottom );
		}
	}
	else
	{
	// debug hack (to visualize weapon position, cone, spread, etc)
		float flSpread;
		Vector vecDirShooting, vecRight, vecUp;
		QAngle angFire;
		GetBulletFireAngle( pPlayer, &angFire );
		AngleVectors( angFire, &vecDirShooting, &vecRight, &vecUp );
		flSpread = GetWeaponSpread();

		Vector vecStraight, vecOuter;
		vecStraight = vec3_origin + vecDirShooting * 10.0f;
		vecOuter = vecDirShooting + 1.0f * flSpread * vecRight + 1.0f * flSpread * vecUp;
		VectorNormalize( vecOuter );
		vecOuter = vec3_origin + vecOuter * 1200.0f;

		Vector vecIntersection = HACK_PointOnLineNearestPoint( vec3_origin, vec3_origin + vecOuter , vecStraight, false );
		float flRadius = (vecStraight - vecIntersection).Length();

		//NDebugOverlay::Circle( pPlayer->Weapon_ShootPosition() + vecDirShooting * 10.0f, flRadius, 0, 255, 0, 0, true, 0.1 );

		float x, y;
		Vector screen;

		x = ScreenWidth()/2;
		y = ScreenHeight()/2;

		int iBaseAlpha = cl_crosshairalpha.GetInt();
		// if the spread is 0 we're using something without a spread, just put it in the center (grenades, knife, etc)
		if ( flSpread > 0.0f )
		{
			ScreenTransform( (pPlayer->Weapon_ShootPosition() + vecDirShooting * 1000.0f), screen );
			x += 0.5 * screen[0] * ScreenWidth() + 0.5;
			y -= 0.5 * screen[1] * ScreenHeight() + 0.5;
		}
		else if ( IsShotgun() )
		{
			flRadius = 0.55;
		}
		else
		{
			flRadius = 0.2;
			iBaseAlpha = clamp(cl_crosshairalpha.GetInt() - 32, 4, 255);
		}

		int iRadius = flRadius*55;
		if ( iRadius < 1 )
			iRadius = 1;

//		x -= iRadius / 2; 
//		y -= iRadius / 2; 
		
		//Color	clr = GetHud().m_clrNormal;
		int alpha = clamp( iBaseAlpha - iRadius, 0, iBaseAlpha );
		Color	clr		= Color( 40, 255, 20, alpha );
		Color	clrdot	= Color( 40, 255, 20, iBaseAlpha - 32 );
		//pIcon->DrawSelf( x, y, iRadius, iRadius, clr );
		vgui::surface()->DrawSetColor( clr );
		vgui::surface()->DrawOutlinedCircle(x, y, iRadius, 64);
		vgui::surface()->DrawSetColor( clrdot );
		vgui::surface()->DrawFilledRect( x-1, y-1, x+2, y+2 );
	}
}

#endif

acttable_t CCSWeaponBase::m_acttablePrimary[] = 
{
	{ ACT_MP_STAND_IDLE,		ACT_MP_STAND_PRIMARY,				false },
	{ ACT_MP_CROUCH_IDLE,		ACT_MP_CROUCH_PRIMARY,				false },
	{ ACT_MP_DEPLOYED,			ACT_MP_DEPLOYED_PRIMARY,			false },
	{ ACT_MP_RUN,				ACT_MP_RUN_PRIMARY,					false },
	{ ACT_MP_WALK,				ACT_MP_WALK_PRIMARY,				false },
	{ ACT_MP_AIRWALK,			ACT_MP_AIRWALK_PRIMARY,				false },
	{ ACT_MP_CROUCHWALK,		ACT_MP_CROUCHWALK_PRIMARY,			false },
	{ ACT_MP_JUMP,				ACT_MP_JUMP_PRIMARY,				false },
	{ ACT_MP_JUMP_START,		ACT_MP_JUMP_START_PRIMARY,			false },
	{ ACT_MP_JUMP_FLOAT,		ACT_MP_JUMP_FLOAT_PRIMARY,			false },
	{ ACT_MP_JUMP_LAND,			ACT_MP_JUMP_LAND_PRIMARY,			false },
	{ ACT_MP_SWIM,				ACT_MP_SWIM_PRIMARY,				false },
	{ ACT_MP_SWIM_DEPLOYED,		ACT_MP_SWIM_DEPLOYED_PRIMARY,		false },

	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE,		ACT_MP_ATTACK_STAND_PRIMARY,	false },
	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE_DEPLOYED,		ACT_MP_ATTACK_STAND_PRIMARY_DEPLOYED, false },
	{ ACT_MP_ATTACK_CROUCH_PRIMARYFIRE,		ACT_MP_ATTACK_CROUCH_PRIMARY,	false },
	{ ACT_MP_ATTACK_CROUCH_PRIMARYFIRE_DEPLOYED,	ACT_MP_ATTACK_CROUCH_PRIMARY_DEPLOYED,	false },
	{ ACT_MP_ATTACK_SWIM_PRIMARYFIRE,		ACT_MP_ATTACK_SWIM_PRIMARY,		false },
	{ ACT_MP_ATTACK_AIRWALK_PRIMARYFIRE,	ACT_MP_ATTACK_AIRWALK_PRIMARY,	false },

	{ ACT_MP_RELOAD_STAND,		ACT_MP_RELOAD_STAND_PRIMARY,		false },
	{ ACT_MP_RELOAD_STAND_LOOP,	ACT_MP_RELOAD_STAND_PRIMARY_LOOP,	false },
	{ ACT_MP_RELOAD_STAND_END,	ACT_MP_RELOAD_STAND_PRIMARY_END,	false },
	{ ACT_MP_RELOAD_CROUCH,		ACT_MP_RELOAD_CROUCH_PRIMARY,		false },
	{ ACT_MP_RELOAD_CROUCH_LOOP,ACT_MP_RELOAD_CROUCH_PRIMARY_LOOP,	false },
	{ ACT_MP_RELOAD_CROUCH_END,	ACT_MP_RELOAD_CROUCH_PRIMARY_END,	false },
	{ ACT_MP_RELOAD_SWIM,		ACT_MP_RELOAD_SWIM_PRIMARY,			false },
	{ ACT_MP_RELOAD_SWIM_LOOP,	ACT_MP_RELOAD_SWIM_PRIMARY_LOOP,	false },
	{ ACT_MP_RELOAD_SWIM_END,	ACT_MP_RELOAD_SWIM_PRIMARY_END,		false },
	{ ACT_MP_RELOAD_AIRWALK,	ACT_MP_RELOAD_AIRWALK_PRIMARY,		false },
	{ ACT_MP_RELOAD_AIRWALK_LOOP,	ACT_MP_RELOAD_AIRWALK_PRIMARY_LOOP,	false },
	{ ACT_MP_RELOAD_AIRWALK_END,ACT_MP_RELOAD_AIRWALK_PRIMARY_END,	false },

	{ ACT_MP_GESTURE_FLINCH,	ACT_MP_GESTURE_FLINCH_PRIMARY, false },

	{ ACT_MP_GRENADE1_DRAW,		ACT_MP_PRIMARY_GRENADE1_DRAW,	false },
	{ ACT_MP_GRENADE1_IDLE,		ACT_MP_PRIMARY_GRENADE1_IDLE,	false },
	{ ACT_MP_GRENADE1_ATTACK,	ACT_MP_PRIMARY_GRENADE1_ATTACK,	false },
	{ ACT_MP_GRENADE2_DRAW,		ACT_MP_PRIMARY_GRENADE2_DRAW,	false },
	{ ACT_MP_GRENADE2_IDLE,		ACT_MP_PRIMARY_GRENADE2_IDLE,	false },
	{ ACT_MP_GRENADE2_ATTACK,	ACT_MP_PRIMARY_GRENADE2_ATTACK,	false },

	{ ACT_MP_ATTACK_STAND_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_CROUCH_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_SWIM_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_AIRWALK_GRENADE,	ACT_MP_ATTACK_STAND_GRENADE,	false },

	{ ACT_MP_GESTURE_VC_HANDMOUTH,	ACT_MP_GESTURE_VC_HANDMOUTH_PRIMARY,	false },
	{ ACT_MP_GESTURE_VC_FINGERPOINT,	ACT_MP_GESTURE_VC_FINGERPOINT_PRIMARY,	false },
	{ ACT_MP_GESTURE_VC_FISTPUMP,	ACT_MP_GESTURE_VC_FISTPUMP_PRIMARY,	false },
	{ ACT_MP_GESTURE_VC_THUMBSUP,	ACT_MP_GESTURE_VC_THUMBSUP_PRIMARY,	false },
	{ ACT_MP_GESTURE_VC_NODYES,	ACT_MP_GESTURE_VC_NODYES_PRIMARY,	false },
	{ ACT_MP_GESTURE_VC_NODNO,	ACT_MP_GESTURE_VC_NODNO_PRIMARY,	false },
};

acttable_t CCSWeaponBase::m_acttableSecondary[] = 
{
	{ ACT_MP_STAND_IDLE,		ACT_MP_STAND_SECONDARY,				false },
	{ ACT_MP_CROUCH_IDLE,		ACT_MP_CROUCH_SECONDARY,			false },
	{ ACT_MP_RUN,				ACT_MP_RUN_SECONDARY,				false },
	{ ACT_MP_WALK,				ACT_MP_WALK_SECONDARY,				false },
	{ ACT_MP_AIRWALK,			ACT_MP_AIRWALK_SECONDARY,			false },
	{ ACT_MP_CROUCHWALK,		ACT_MP_CROUCHWALK_SECONDARY,		false },
	{ ACT_MP_JUMP,				ACT_MP_JUMP_SECONDARY,				false },
	{ ACT_MP_JUMP_START,		ACT_MP_JUMP_START_SECONDARY,		false },
	{ ACT_MP_JUMP_FLOAT,		ACT_MP_JUMP_FLOAT_SECONDARY,		false },
	{ ACT_MP_JUMP_LAND,			ACT_MP_JUMP_LAND_SECONDARY,			false },
	{ ACT_MP_SWIM,				ACT_MP_SWIM_SECONDARY,				false },

	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE,		ACT_MP_ATTACK_STAND_SECONDARY,		false },
	{ ACT_MP_ATTACK_CROUCH_PRIMARYFIRE,		ACT_MP_ATTACK_CROUCH_SECONDARY,		false },
	{ ACT_MP_ATTACK_SWIM_PRIMARYFIRE,		ACT_MP_ATTACK_SWIM_SECONDARY,		false },
	{ ACT_MP_ATTACK_AIRWALK_PRIMARYFIRE,	ACT_MP_ATTACK_AIRWALK_SECONDARY,	false },

	{ ACT_MP_RELOAD_STAND,		ACT_MP_RELOAD_STAND_SECONDARY,		false },
	{ ACT_MP_RELOAD_STAND_LOOP,	ACT_MP_RELOAD_STAND_SECONDARY_LOOP,	false },
	{ ACT_MP_RELOAD_STAND_END,	ACT_MP_RELOAD_STAND_SECONDARY_END,	false },
	{ ACT_MP_RELOAD_CROUCH,		ACT_MP_RELOAD_CROUCH_SECONDARY,		false },
	{ ACT_MP_RELOAD_CROUCH_LOOP,ACT_MP_RELOAD_CROUCH_SECONDARY_LOOP,false },
	{ ACT_MP_RELOAD_CROUCH_END,	ACT_MP_RELOAD_CROUCH_SECONDARY_END,	false },
	{ ACT_MP_RELOAD_SWIM,		ACT_MP_RELOAD_SWIM_SECONDARY,		false },
	{ ACT_MP_RELOAD_SWIM_LOOP,	ACT_MP_RELOAD_SWIM_SECONDARY_LOOP,	false },
	{ ACT_MP_RELOAD_SWIM_END,	ACT_MP_RELOAD_SWIM_SECONDARY_END,	false },
	{ ACT_MP_RELOAD_AIRWALK,	ACT_MP_RELOAD_AIRWALK_SECONDARY,	false },
	{ ACT_MP_RELOAD_AIRWALK_LOOP,	ACT_MP_RELOAD_AIRWALK_SECONDARY_LOOP,	false },
	{ ACT_MP_RELOAD_AIRWALK_END,ACT_MP_RELOAD_AIRWALK_SECONDARY_END,false },

	{ ACT_MP_GESTURE_FLINCH,	ACT_MP_GESTURE_FLINCH_SECONDARY, false },

	{ ACT_MP_GRENADE1_DRAW,		ACT_MP_SECONDARY_GRENADE1_DRAW,	false },
	{ ACT_MP_GRENADE1_IDLE,		ACT_MP_SECONDARY_GRENADE1_IDLE,	false },
	{ ACT_MP_GRENADE1_ATTACK,	ACT_MP_SECONDARY_GRENADE1_ATTACK,	false },
	{ ACT_MP_GRENADE2_DRAW,		ACT_MP_SECONDARY_GRENADE2_DRAW,	false },
	{ ACT_MP_GRENADE2_IDLE,		ACT_MP_SECONDARY_GRENADE2_IDLE,	false },
	{ ACT_MP_GRENADE2_ATTACK,	ACT_MP_SECONDARY_GRENADE2_ATTACK,	false },

	{ ACT_MP_ATTACK_STAND_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_CROUCH_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_SWIM_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE,	false },
	{ ACT_MP_ATTACK_AIRWALK_GRENADE,	ACT_MP_ATTACK_STAND_GRENADE,	false },

	{ ACT_MP_GESTURE_VC_HANDMOUTH,	ACT_MP_GESTURE_VC_HANDMOUTH_SECONDARY,	false },
	{ ACT_MP_GESTURE_VC_FINGERPOINT,	ACT_MP_GESTURE_VC_FINGERPOINT_SECONDARY,	false },
	{ ACT_MP_GESTURE_VC_FISTPUMP,	ACT_MP_GESTURE_VC_FISTPUMP_SECONDARY,	false },
	{ ACT_MP_GESTURE_VC_THUMBSUP,	ACT_MP_GESTURE_VC_THUMBSUP_SECONDARY,	false },
	{ ACT_MP_GESTURE_VC_NODYES,	ACT_MP_GESTURE_VC_NODYES_SECONDARY,	false },
	{ ACT_MP_GESTURE_VC_NODNO,	ACT_MP_GESTURE_VC_NODNO_SECONDARY,	false },
};

acttable_t CCSWeaponBase::m_acttableMelee[] = 
{
	{ ACT_MP_STAND_IDLE,		ACT_MP_STAND_MELEE,				false },
	{ ACT_MP_CROUCH_IDLE,		ACT_MP_CROUCH_MELEE,			false },
	{ ACT_MP_RUN,				ACT_MP_RUN_MELEE,				false },
	{ ACT_MP_WALK,				ACT_MP_WALK_MELEE,				false },
	{ ACT_MP_AIRWALK,			ACT_MP_AIRWALK_MELEE,			false },
	{ ACT_MP_CROUCHWALK,		ACT_MP_CROUCHWALK_MELEE,		false },
	{ ACT_MP_JUMP,				ACT_MP_JUMP_MELEE,				false },
	{ ACT_MP_JUMP_START,		ACT_MP_JUMP_START_MELEE,		false },
	{ ACT_MP_JUMP_FLOAT,		ACT_MP_JUMP_FLOAT_MELEE,		false },
	{ ACT_MP_JUMP_LAND,			ACT_MP_JUMP_LAND_MELEE,			false },
	{ ACT_MP_SWIM,				ACT_MP_SWIM_MELEE,				false },

	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE,		ACT_MP_ATTACK_STAND_MELEE,		false },
	{ ACT_MP_ATTACK_CROUCH_PRIMARYFIRE,		ACT_MP_ATTACK_CROUCH_MELEE,		false },
	{ ACT_MP_ATTACK_SWIM_PRIMARYFIRE,		ACT_MP_ATTACK_SWIM_MELEE,		false },
	{ ACT_MP_ATTACK_AIRWALK_PRIMARYFIRE,	ACT_MP_ATTACK_AIRWALK_MELEE,	false },

	{ ACT_MP_ATTACK_STAND_SECONDARYFIRE,	ACT_MP_ATTACK_STAND_MELEE_SECONDARY, false },
	{ ACT_MP_ATTACK_CROUCH_SECONDARYFIRE,	ACT_MP_ATTACK_CROUCH_MELEE_SECONDARY,false },
	{ ACT_MP_ATTACK_SWIM_SECONDARYFIRE,		ACT_MP_ATTACK_SWIM_MELEE,		false },
	{ ACT_MP_ATTACK_AIRWALK_SECONDARYFIRE,	ACT_MP_ATTACK_AIRWALK_MELEE,	false },

	{ ACT_MP_GESTURE_FLINCH,	ACT_MP_GESTURE_FLINCH_MELEE, false },

	{ ACT_MP_GRENADE1_DRAW,		ACT_MP_MELEE_GRENADE1_DRAW,	false },
	{ ACT_MP_GRENADE1_IDLE,		ACT_MP_MELEE_GRENADE1_IDLE,	false },
	{ ACT_MP_GRENADE1_ATTACK,	ACT_MP_MELEE_GRENADE1_ATTACK,	false },
	{ ACT_MP_GRENADE2_DRAW,		ACT_MP_MELEE_GRENADE2_DRAW,	false },
	{ ACT_MP_GRENADE2_IDLE,		ACT_MP_MELEE_GRENADE2_IDLE,	false },
	{ ACT_MP_GRENADE2_ATTACK,	ACT_MP_MELEE_GRENADE2_ATTACK,	false },

	{ ACT_MP_GESTURE_VC_HANDMOUTH,	ACT_MP_GESTURE_VC_HANDMOUTH_MELEE,	false },
	{ ACT_MP_GESTURE_VC_FINGERPOINT,	ACT_MP_GESTURE_VC_FINGERPOINT_MELEE,	false },
	{ ACT_MP_GESTURE_VC_FISTPUMP,	ACT_MP_GESTURE_VC_FISTPUMP_MELEE,	false },
	{ ACT_MP_GESTURE_VC_THUMBSUP,	ACT_MP_GESTURE_VC_THUMBSUP_MELEE,	false },
	{ ACT_MP_GESTURE_VC_NODYES,	ACT_MP_GESTURE_VC_NODYES_MELEE,	false },
	{ ACT_MP_GESTURE_VC_NODNO,	ACT_MP_GESTURE_VC_NODNO_MELEE,	false },
};

acttable_t CCSWeaponBase::m_acttableBuilding[] = 
{
	{ ACT_MP_STAND_IDLE,		ACT_MP_STAND_BUILDING,			false },
	{ ACT_MP_CROUCH_IDLE,		ACT_MP_CROUCH_BUILDING,			false },
	{ ACT_MP_RUN,				ACT_MP_RUN_BUILDING,			false },
	{ ACT_MP_WALK,				ACT_MP_WALK_BUILDING,			false },
	{ ACT_MP_AIRWALK,			ACT_MP_AIRWALK_BUILDING,		false },
	{ ACT_MP_CROUCHWALK,		ACT_MP_CROUCHWALK_BUILDING,		false },
	{ ACT_MP_JUMP,				ACT_MP_JUMP_BUILDING,			false },
	{ ACT_MP_JUMP_START,		ACT_MP_JUMP_START_BUILDING,		false },
	{ ACT_MP_JUMP_FLOAT,		ACT_MP_JUMP_FLOAT_BUILDING,		false },
	{ ACT_MP_JUMP_LAND,			ACT_MP_JUMP_LAND_BUILDING,		false },
	{ ACT_MP_SWIM,				ACT_MP_SWIM_BUILDING,			false },

	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE,		ACT_MP_ATTACK_STAND_BUILDING,		false },
	{ ACT_MP_ATTACK_CROUCH_PRIMARYFIRE,		ACT_MP_ATTACK_CROUCH_BUILDING,		false },
	{ ACT_MP_ATTACK_SWIM_PRIMARYFIRE,		ACT_MP_ATTACK_SWIM_BUILDING,		false },
	{ ACT_MP_ATTACK_AIRWALK_PRIMARYFIRE,	ACT_MP_ATTACK_AIRWALK_BUILDING,	false },

	{ ACT_MP_ATTACK_STAND_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE_BUILDING,	false },
	{ ACT_MP_ATTACK_CROUCH_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE_BUILDING,	false },
	{ ACT_MP_ATTACK_SWIM_GRENADE,		ACT_MP_ATTACK_STAND_GRENADE_BUILDING,	false },
	{ ACT_MP_ATTACK_AIRWALK_GRENADE,	ACT_MP_ATTACK_STAND_GRENADE_BUILDING,	false },

	{ ACT_MP_GESTURE_VC_HANDMOUTH,	ACT_MP_GESTURE_VC_HANDMOUTH_BUILDING,	false },
	{ ACT_MP_GESTURE_VC_FINGERPOINT,	ACT_MP_GESTURE_VC_FINGERPOINT_BUILDING,	false },
	{ ACT_MP_GESTURE_VC_FISTPUMP,	ACT_MP_GESTURE_VC_FISTPUMP_BUILDING,	false },
	{ ACT_MP_GESTURE_VC_THUMBSUP,	ACT_MP_GESTURE_VC_THUMBSUP_BUILDING,	false },
	{ ACT_MP_GESTURE_VC_NODYES,	ACT_MP_GESTURE_VC_NODYES_BUILDING,	false },
	{ ACT_MP_GESTURE_VC_NODNO,	ACT_MP_GESTURE_VC_NODNO_BUILDING,	false },
};

acttable_t CCSWeaponBase::m_acttablePDA[] = 
{
	{ ACT_MP_STAND_IDLE,		ACT_MP_STAND_PDA,			false },
	{ ACT_MP_CROUCH_IDLE,		ACT_MP_CROUCH_PDA,			false },
	{ ACT_MP_RUN,				ACT_MP_RUN_PDA,				false },
	{ ACT_MP_WALK,				ACT_MP_WALK_PDA,			false },
	{ ACT_MP_AIRWALK,			ACT_MP_AIRWALK_PDA,			false },
	{ ACT_MP_CROUCHWALK,		ACT_MP_CROUCHWALK_PDA,		false },
	{ ACT_MP_JUMP,				ACT_MP_JUMP_PDA,			false },
	{ ACT_MP_JUMP_START,		ACT_MP_JUMP_START_PDA,		false },
	{ ACT_MP_JUMP_FLOAT,		ACT_MP_JUMP_FLOAT_PDA,		false },
	{ ACT_MP_JUMP_LAND,			ACT_MP_JUMP_LAND_PDA,		false },
	{ ACT_MP_SWIM,				ACT_MP_SWIM_PDA,			false },

	{ ACT_MP_ATTACK_STAND_PRIMARYFIRE, ACT_MP_ATTACK_STAND_PDA, false },
	{ ACT_MP_ATTACK_SWIM_PRIMARYFIRE, ACT_MP_ATTACK_SWIM_PDA, false },

	{ ACT_MP_GESTURE_VC_HANDMOUTH,	ACT_MP_GESTURE_VC_HANDMOUTH_PDA,	false },
	{ ACT_MP_GESTURE_VC_FINGERPOINT,	ACT_MP_GESTURE_VC_FINGERPOINT_PDA,	false },
	{ ACT_MP_GESTURE_VC_FISTPUMP,	ACT_MP_GESTURE_VC_FISTPUMP_PDA,	false },
	{ ACT_MP_GESTURE_VC_THUMBSUP,	ACT_MP_GESTURE_VC_THUMBSUP_PDA,	false },
	{ ACT_MP_GESTURE_VC_NODYES,	ACT_MP_GESTURE_VC_NODYES_PDA,	false },
	{ ACT_MP_GESTURE_VC_NODNO,	ACT_MP_GESTURE_VC_NODNO_PDA,	false },
};

ConVar mp_forceactivityset( "mp_forceactivityset", "-1", FCVAR_CHEAT|FCVAR_REPLICATED|FCVAR_DEVELOPMENTONLY );

acttable_t *CCSWeaponBase::ActivityList( void )
{
	int iWeaponRole = GetCSWpnData().m_iWeaponType;

	if ( mp_forceactivityset.GetInt() >= 0 )
	{
		iWeaponRole = mp_forceactivityset.GetInt();
	}

#ifdef CLIENT_DLL
	/*
	// If we're disguised, we always show the primary weapon
	// even though our actual weapon may not be primary 
	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( pPlayer && pPlayer->m_Shared.InCond( CS_COND_DISGUISED ) && pPlayer->IsEnemyPlayer() )
	{
		CCSWeaponInfo *pWeaponInfo = pPlayer->m_Shared.GetDisguiseWeaponInfo();
		if ( pWeaponInfo )
		{
			iWeaponRole = pWeaponInfo->m_iWeaponType;
		}
	}
	*/
#endif

	//CSWEP
	// CSTODO: convert these to CS unique tables
	acttable_t *pTable;

	switch( iWeaponRole )
	{
	case CS_WPN_TYPE_SMG:
	case CS_WPN_TYPE_SHOTGUN:
	case CS_WPN_TYPE_MACHINEGUN:
	case CS_WPN_TYPE_RIFLE:
	case CS_WPN_TYPE_SNIPER_RIFLE:
	default:
		pTable = m_acttablePrimary;
		break;
	case CS_WPN_TYPE_PISTOL:
		pTable = m_acttableSecondary;
		break;
	case CS_WPN_TYPE_MELEE:
	case CS_WPN_TYPE_GRENADE:	
		pTable = m_acttableMelee;
		break;
	//case CS_WPN_TYPE_GRENADE:
	//	pTable = m_acttableBuilding;
	//	break;
	case CS_WPN_TYPE_BOMB:
		pTable = m_acttablePDA;
		break;
	}

	return pTable;
}

int CCSWeaponBase::ActivityListCount( void )
{
	int iWeaponRole = 0;

	if ( mp_forceactivityset.GetInt() >= 0 )
	{
		iWeaponRole = mp_forceactivityset.GetInt();
	}

	int iSize = 0;

	switch( iWeaponRole )
	{
	case CS_WPN_TYPE_SMG:
	case CS_WPN_TYPE_SHOTGUN:
	case CS_WPN_TYPE_MACHINEGUN:
	case CS_WPN_TYPE_RIFLE:
	case CS_WPN_TYPE_SNIPER_RIFLE:
	default:
		iSize = ARRAYSIZE(m_acttablePrimary);
		break;
	case CS_WPN_TYPE_PISTOL:
		iSize = ARRAYSIZE(m_acttableSecondary);
		break;
	case CS_WPN_TYPE_MELEE:
	case CS_WPN_TYPE_GRENADE:
		iSize = ARRAYSIZE(m_acttableMelee);
		break;
	//case CS_WPN_TYPE_GRENADE:
	//	iSize = ARRAYSIZE(m_acttableBuilding);
	//	break;
	case CS_WPN_TYPE_BOMB:
		iSize = ARRAYSIZE(m_acttablePDA);
		break;
	}

	return iSize;
}




// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
CBasePlayer *CCSWeaponBase::GetPlayerOwner() const
{
	return dynamic_cast<CBasePlayer*>( GetOwner() );
}

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
CCSPlayer *CCSWeaponBase::GetCSPlayerOwner() const
{
	return dynamic_cast<CCSPlayer*>( GetOwner() );
}

#ifdef GAME_DLL
bool CCSWeaponBase::ShouldRemoveOnRoundRestart()
{
	if ( GetPlayerOwner() )
		return false;
	else
		return true;
}
#endif //GAME_DLL

#ifdef CLIENT_DLL
// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
C_BaseEntity *CCSWeaponBase::GetWeaponForEffect()
{
	C_CSPlayer *pLocalPlayer = C_CSPlayer::GetLocalCSPlayer();
	if ( !pLocalPlayer )
		return NULL;

#if 0
	// This causes many problems!
	if ( pLocalPlayer->GetObserverMode() == OBS_MODE_IN_EYE )
	{
		C_BasePlayer *pObserverTarget = ToBasePlayer( pLocalPlayer->GetObserverTarget() );
		if ( pObserverTarget )
			return pObserverTarget->GetViewModel();
	}
#endif

	if ( pLocalPlayer == GetCSPlayerOwner() )
		return pLocalPlayer->GetViewModel();

	return this;
}
#endif

// -----------------------------------------------------------------------------
// Purpose:
// -----------------------------------------------------------------------------
bool CCSWeaponBase::CanAttack( void )
{
	CCSPlayer *pPlayer = GetCSPlayerOwner();

	if ( pPlayer )
		return pPlayer->CanAttack();

	return false;
}


#if defined( CLIENT_DLL )

static ConVar	cl_bobamt_vert( "cl_bobamt_vert","0.32", FCVAR_ARCHIVE );
static ConVar	cl_bobamt_lat( "cl_bobamt_lat","0.75", FCVAR_ARCHIVE );
static ConVar	cl_bobcycle( "cl_bobcycle","0.26", FCVAR_ARCHIVE );
static ConVar	cl_bobup( "cl_bobup","0.5", FCVAR_ARCHIVE );

//-----------------------------------------------------------------------------
// Purpose: Helper function to calculate head bob
//-----------------------------------------------------------------------------
float CalcViewModelBobHelper( CBasePlayer *player, BobState_t *pBobState )
{
	Assert( pBobState );
	if ( !pBobState )
		return 0;

	float	cycle;

	//NOTENOTE: For now, let this cycle continue when in the air, because it snaps badly without it

	if ( ( !gpGlobals->frametime ) || ( player == NULL ) )
	{
		//NOTENOTE: We don't use this return value in our case (need to restructure the calculation function setup!)
		return 0.0f;// just use old value
	}

	//Find the speed of the player
	float speed = player->GetLocalVelocity().Length2D();

	// do the dip before speed gets clamped
	float flSpeedFactor;

	Vector vecBaseOrigins = player->GetViewOffset();

	float flDipAddAmt = 0.0f;
	float flRunAddAmt = 0.0f;

	float flOldFallVel = player->m_Local.m_flOldFallVelocity;
	// This does the dip when you land
	// m_Local.m_bInLanding gets set on the client in baseplayer_shared.cpp  -- mtw
	if ( player && player->m_Local.m_bInLanding == true )
	{
		float landseconds = MAX(gpGlobals->curtime - player->m_Local.m_flLandingTime, 0.0f);
		float landFraction = SimpleSpline( landseconds / 0.25f );
		clamp( landFraction, 0.0f, 1.0f );

		float flDipAmount = (1 / flOldFallVel) * 10.0f;

		int dipLowOffset = 63;
		int dipHighOffset = 64;
		Vector temp = player->GetViewOffset();
		temp.z = ( ( dipLowOffset - flDipAmount ) * landFraction ) +
					( dipHighOffset * ( 1 - landFraction ) );

		if ( temp.z > dipHighOffset )
		{
			temp.z = dipHighOffset;
		}
		
		flDipAddAmt = ( dipHighOffset - temp.z );
	}

	float flmaxSpeedDelta = MAX( 0, (gpGlobals->curtime - pBobState->m_flLastBobTime ) * 620.0f );//320

	// don't allow too big speed changes
	speed = clamp( speed, pBobState->m_flLastSpeed-flmaxSpeedDelta, pBobState->m_flLastSpeed+flmaxSpeedDelta );
	speed = clamp( speed, -320, 320 );

	pBobState->m_flLastSpeed = speed;

	// when the player is moving forward, the gun lowers a bit -mtw
	C_CSPlayer *pPlayer = ToCSPlayer( player );
	if ( pPlayer && !pPlayer->m_bIsZoomed )
	{
		flSpeedFactor = speed / 320; 
		clamp( flSpeedFactor, 0.0f, 1.0f );
		float flLowerAmt = 2.25f; 

		// HACK until we get 'ACT_VM_IDLE_LOWERED' anims
		if ( pPlayer->m_Shared.IsSprinting() )
			flLowerAmt *= 10.0f;     

		flRunAddAmt = ( flLowerAmt * flSpeedFactor );
	}

	//FIXME: This maximum speed value must come from the server.
	//		 MaxSpeed() is not sufficient for dealing with sprinting - jdw

	float bob_offset = RemapVal( speed, 0, 320, 0.0f, 1.0f );

	pBobState->m_flBobTime += ( gpGlobals->curtime - pBobState->m_flLastBobTime ) * bob_offset;
	pBobState->m_flLastBobTime = gpGlobals->curtime;

	//Calculate the vertical bob
	cycle = pBobState->m_flBobTime - (int)(pBobState->m_flBobTime/cl_bobcycle.GetFloat())*cl_bobcycle.GetFloat();
	cycle /= cl_bobcycle.GetFloat();

	if ( cycle < cl_bobup.GetFloat() )
	{
		cycle = M_PI * cycle / cl_bobup.GetFloat();
	}
	else
	{
		cycle = M_PI + M_PI*(cycle-cl_bobup.GetFloat())/(1.0 - cl_bobup.GetFloat());
	}
	float flBobMultiplier = 0.00625f;
	// if we're in the air, slow our bob down a bit
	if ( player->GetGroundEntity() == NULL )
		flBobMultiplier = 0.00125f;

	pBobState->m_flVerticalBob = speed*( flBobMultiplier * cl_bobamt_vert.GetFloat() );
	pBobState->m_flVerticalBob = ( pBobState->m_flVerticalBob*0.3 + pBobState->m_flVerticalBob*0.7*sin(cycle) );

	pBobState->m_flVerticalBob = clamp( ( pBobState->m_flVerticalBob - ( flRunAddAmt + flDipAddAmt ) ), -8.0f, 4.0f );
	
	//Calculate the lateral bob
	cycle = pBobState->m_flBobTime - (int)(pBobState->m_flBobTime/cl_bobcycle.GetFloat()*2)*cl_bobcycle.GetFloat()*2;
	cycle /= cl_bobcycle.GetFloat()*2;

	if ( cycle < cl_bobup.GetFloat() )
	{
		cycle = M_PI * cycle / cl_bobup.GetFloat();
	}
	else
	{
		cycle = M_PI + M_PI*(cycle-cl_bobup.GetFloat())/(1.0 - cl_bobup.GetFloat());
	}

	pBobState->m_flLateralBob = speed*( flBobMultiplier * cl_bobamt_lat.GetFloat() );
	pBobState->m_flLateralBob = pBobState->m_flLateralBob*0.3 + pBobState->m_flLateralBob*0.7*sin(cycle);
	pBobState->m_flLateralBob = clamp( pBobState->m_flLateralBob, -7.0f, 4.0f );

	//NOTENOTE: We don't use this return value in our case (need to restructure the calculation function setup!)
	return 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Helper function to add head bob
//-----------------------------------------------------------------------------
void AddViewModelBobHelper( Vector &origin, QAngle &angles, BobState_t *pBobState )
{
	Assert( pBobState );
	if ( !pBobState )
		return;

	Vector	forward, right;
	AngleVectors( angles, &forward, &right, NULL );

	// Apply bob, but scaled down to 40%
	VectorMA( origin, pBobState->m_flVerticalBob * 0.4f, forward, origin );

	// Z bob a bit more
	origin[2] += pBobState->m_flVerticalBob * 0.1f;

	// bob the angles
	angles[ ROLL ]	+= pBobState->m_flVerticalBob * 0.5f;
	angles[ PITCH ]	-= pBobState->m_flVerticalBob * 0.4f;
	angles[ YAW ]	-= pBobState->m_flLateralBob  * 0.3f;

	VectorMA( origin, pBobState->m_flLateralBob * 0.2f, right, origin );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CCSWeaponBase::CalcViewmodelBob( void )
{
	CBasePlayer *player = ToBasePlayer( GetOwner() );
	//Assert( player );
	BobState_t *pBobState = GetBobState();
	if ( pBobState )
		return ::CalcViewModelBobHelper( player, pBobState );
	else
		return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &origin - 
//			&angles - 
//			viewmodelindex - 
//-----------------------------------------------------------------------------
void CCSWeaponBase::AddViewmodelBob( CBaseViewModel *viewmodel, Vector &origin, QAngle &angles )
{
	// call helper functions to do the calculation
	BobState_t *pBobState = GetBobState();
	if ( pBobState )
	{
		CalcViewmodelBob();
		::AddViewModelBobHelper( origin, angles, pBobState );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns the head bob state for this weapon, which is stored
//			in the view model.  Note that this this function can return
//			NULL if the player is dead or the view model is otherwise not present.
//-----------------------------------------------------------------------------
BobState_t *CCSWeaponBase::GetBobState()
{
	// get the view model for this weapon
	CBasePlayer *pOwner = ToBasePlayer( GetOwner() );
	if ( pOwner == NULL )
		return NULL;
	CBaseViewModel *baseViewModel = pOwner->GetViewModel( m_nViewModelIndex );
	if ( baseViewModel == NULL )
		return NULL;
	CCSViewModel *viewModel = dynamic_cast<CCSViewModel *>(baseViewModel);
	Assert( viewModel );

	// get the bob state out of the view model
	return &( viewModel->GetBobState() );
}

//-----------------------------------------------------------------------------
// Purpose: Used for spy invisiblity material
//-----------------------------------------------------------------------------
int CCSWeaponBase::GetSkin()
{
	int nSkin = 0;
/*
	CCSPlayer *pPlayer = GetCSPlayerOwner();
	if ( pPlayer )
	{
		HACK_GETLOCALPLAYER_GUARD( "CCSWeaponBase::GetSkin" );

		CCSPlayer *pLocalPlayer = C_CSPlayer::GetLocalCSPlayer();
		if ( !pLocalPlayer )
			return 0;

		int iLocalTeam = pLocalPlayer->GetTeamNumber();
		int iTeamNumber = pPlayer->GetTeamNumber();

		bool bHasTeamSkins = false;

		// We only show disguise weapon to the enemy team when owner is disguised
		bool bUseDisguiseWeapon = ( iTeamNumber != iLocalTeam && iLocalTeam > LAST_SHARED_TEAM );

		if ( bUseDisguiseWeapon && pPlayer->m_Shared.InCond( CS_COND_DISGUISED ) )
		{
			CCSWeaponInfo *pInfo = pPlayer->m_Shared.GetDisguiseWeaponInfo();

			if ( pInfo )
			{
				bHasTeamSkins = pInfo->m_bHasTeamSkins_Worldmodel;
			}				

			if ( pLocalPlayer != pPlayer )
			{
				iTeamNumber = pPlayer->m_Shared.GetDisguiseTeam();
			}
		}
		else
		{
			 bHasTeamSkins = GetCSWpnData().m_bHasTeamSkins_Worldmodel;
		}

		if ( bHasTeamSkins )
		{
			switch( iTeamNumber )
			{
			case CS_TEAM_RED:
				nSkin = 0;
				break;
			case CS_TEAM_BLUE:
				nSkin = 1;
				break;
			}
		}
	}
*/
	return nSkin;
}

bool CCSWeaponBase::OnFireEvent( C_BaseViewModel *pViewModel, const Vector& origin, const QAngle& angles, int event, const char *options )
{
	if( event == 6002 )
	{
		CEffectData data;
		pViewModel->GetAttachment( atoi(options), data.m_vOrigin, data.m_vAngles );
		data.m_nHitBox = GetWeaponID();
		DispatchEffect( "CS_EjectBrass", data );
		return true;
	}
	if ( event == AE_WPN_INCREMENTAMMO )
	{
		CCSPlayer *pPlayer = GetCSPlayerOwner();

		if ( pPlayer && pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) > 0 && !m_bReloadedThroughAnimEvent )
		{
			m_iClip1 = MIN( ( m_iClip1 + 1 ), GetMaxClip1() );
			pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
		}

		m_bReloadedThroughAnimEvent = true;

		return true;
	}

	return BaseClass::OnFireEvent( pViewModel, origin, angles, event, options );
}

//-----------------------------------------------------------------------------
// Purpose: Used for spy invisiblity material
//-----------------------------------------------------------------------------
class CWeaponInvisProxy : public CEntityMaterialProxy
{
public:

	CWeaponInvisProxy( void );
	virtual ~CWeaponInvisProxy( void );
	virtual bool Init( IMaterial *pMaterial, KeyValues* pKeyValues );
	virtual void OnBind( C_BaseEntity *pC_BaseEntity );
	virtual IMaterial * GetMaterial();

private:
	IMaterialVar *m_pPercentInvisible;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CWeaponInvisProxy::CWeaponInvisProxy( void )
{
	m_pPercentInvisible = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CWeaponInvisProxy::~CWeaponInvisProxy( void )
{

}

//-----------------------------------------------------------------------------
// Purpose: Get pointer to the color value
// Input : *pMaterial - 
//-----------------------------------------------------------------------------
bool CWeaponInvisProxy::Init( IMaterial *pMaterial, KeyValues* pKeyValues )
{
	Assert( pMaterial );

	// Need to get the material var
	bool bFound;
	m_pPercentInvisible = pMaterial->FindVar( "$cloakfactor", &bFound );

	return bFound;
}

extern ConVar tf_teammate_max_invis;
//-----------------------------------------------------------------------------
// Purpose: 
// Input :
//-----------------------------------------------------------------------------
void CWeaponInvisProxy::OnBind( C_BaseEntity *pEnt )
{
	return;
	/*
	if( !m_pPercentInvisible )
		return;

	if ( !pEnt )
		return;

	C_BaseEntity *pMoveParent = pEnt->GetMoveParent();
	if ( !pMoveParent || !pMoveParent->IsPlayer() )
	{
		m_pPercentInvisible->SetFloatValue( 0.0f );
		return;
	}

	CCSPlayer *pPlayer = ToCSPlayer( pMoveParent );
	Assert( pPlayer );

	m_pPercentInvisible->SetFloatValue( pPlayer->GetEffectiveInvisibilityLevel() );
	*/
}

IMaterial *CWeaponInvisProxy::GetMaterial()
{
	if ( !m_pPercentInvisible )
		return NULL;

	return m_pPercentInvisible->GetOwningMaterial();
}

EXPOSE_MATERIAL_PROXY( CWeaponInvisProxy, weapon_invis );

#endif // CLIENT_DLL
