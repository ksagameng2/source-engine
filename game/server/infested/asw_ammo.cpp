#include "cbase.h"
#include "asw_ammo.h"
#include "asw_gamerules.h"
#include "item_creation.h"
#include "items.h"
#include "asw_ammodef.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "asw_persistent_items.h"
#include "persistent_item_system.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define AMMO_PICKUP_BOX_BLOAT		44

//-------------
// Generic give ammo function
//-------------

int ASW_GiveAmmo( CASW_Player *pPlayer, float flCount, const char *pszAmmoName, bool bSuppressSound = false )
{
	int iAmmoType = GetAmmoDef()->Index(pszAmmoName);
	if (iAmmoType == -1)
	{
		Msg("ERROR: Attempting to give unknown ammo type (%s)\n",pszAmmoName);
		return 0;
	}

	CASW_Marine *pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return 0;

	//flCount *= g_pGameRules->GetAmmoQuantityScale(iAmmoType);

	// Don't give out less than 1 of anything.
//	flCount = MAX( 1.0f, flCount );

	int amount = pMarine->GiveAmmo( flCount, iAmmoType, bSuppressSound );
	if (amount == 0)
		amount = pMarine->GiveAmmoToAmmoBag( flCount, iAmmoType, bSuppressSound );

	if (amount > 0)
		pMarine->TookAmmoPickup( pszAmmoName );
	//Msg("increased ammo by %d\n", amount);

	return amount;
}

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo, DT_ASW_Ammo)
	SendPropInt(SENDINFO(m_iClipCount)),
	SendPropInt(SENDINFO(m_iMaxClipCount)),
END_SEND_TABLE()

CASW_Ammo::CASW_Ammo()
{	
	m_iClipCount = 1;
	m_iMaxClipCount = 10;
}

void CASW_Ammo::Spawn( void )
{
	BaseClass::Spawn( );

	SetSolid( SOLID_BBOX );

	// This will make them not collide with the player, but will collide
	// against other items + weapons
	SetCollisionGroup( COLLISION_GROUP_WEAPON );
	CollisionProp()->UseTriggerBounds( true, AMMO_PICKUP_BOX_BLOAT );
	SetTouch(&CASW_Ammo::DefaultTouch);
}

void CASW_Ammo::DefaultTouch( CBaseEntity *pOther )
{

	if ( CanTouchToPickup() == false )
		return;

	if ( m_bSpawnDelayDenyPickup )
		return;

	if ( !pOther || pOther->Classify() != CLASS_ASW_MARINE )
		return;

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pOther );
	if ( !pMarine || !pMarine->GetCommander() )
		return;

	if ( !ASWGameRules()->MarineCanPickupAmmo( pMarine, this ) )
		return;

	const CASW_WeaponInfo *pInfo = GetWeaponInfo();
	if ( !pInfo )
		return;

	// chunk off the world space center before it goes away
	int iAmmoGiven = pMarine->TakeAmmoPickup( this, 0 );
	if ( iAmmoGiven <= 0 )
		return;

	m_OnPickup.FireOutput( GetMarine(), GetMarine() );

	// TODO: play the sound in a centralized place, we call this too often
	if ( pInfo->m_szPickupSound && pInfo->m_szPickupSound[0] )
	{
		CRecipientFilter filter;
		filter.AddRecipientsByPAS( GetAbsOrigin() );
		filter.MakeReliable();
		filter.AddRecipient( static_cast< CBasePlayer*>( pMarine->GetCommander() ) );

		CBaseEntity::EmitSound( filter, pMarine->entindex(), pInfo->m_szPickupSound );
	}
}

void CASW_Ammo::PrimaryAttack( void )
{
	// do nothing here
}

void CASW_Ammo::ActivateUseIcon(CASW_Player* pPlayer)
{
	// this function should currently not be called
	// if we go back to the old way, we can resurrect this
	/*
	CASW_Marine* pMarine = pPlayer->GetMarine();
	if (!pMarine)
		return;

	pMarine->TakeAmmoPickup(this, m_iClipCount);
	*/
}

void CASW_Ammo::GiveClipTo(CASW_Marine *pTargetMarine, CASW_Weapon *pWeapon, bool bSuppressSound)
{
	if (!pTargetMarine || !pWeapon )
		return;

	int iAmmoPerClip = pWeapon->GetMaxClip1();	
	//Msg(" ammo per clip %d\n", iAmmoPerClip);
	if (iAmmoPerClip <= 0)
		return;

	// give ammo to the target marine
	if (pTargetMarine->GiveAmmo( iAmmoPerClip, m_iAmmoIndex, bSuppressSound ) > 0)
	{
		RemoveClips( 1 );
	}
}

int CASW_Ammo::AddClips(int iClips)
{
	if ( iClips + m_iClipCount <= m_iMaxClipCount )
		m_iClipCount += iClips;
	else
		Msg( "Can't add to clip count, exceeds max stack!" );

	return m_iClipCount;
}

int CASW_Ammo::SetClips(int iClips)
{
	if ( iClips > 0 && iClips <= m_iMaxClipCount )
		m_iClipCount = iClips;

	return m_iClipCount;
}

int CASW_Ammo::RemoveClips(int iClips)
{
	m_iClipCount -= iClips;
	//Msg( "%d clips left in %s ammo.\n", m_iClipCount, GetClassname() );
	if ( m_iClipCount <= 0 )
	{	
		Kill();
		//Msg( "No more clips left for %s!!!  Removing.\n", GetClassname() );
	}
	return m_iClipCount;
}

bool CASW_Ammo::CanGiveClipToWeapon(CASW_Weapon *pWeapon)
{
	if (!pWeapon)
		return false;

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(pWeapon->GetOwner());
	if (!pMarine)
		return false;

	// grab the ammo type of the weapon
	int iAmmoType = pWeapon->GetPrimaryAmmoType();
	// check if we have that ammo here
	if ( iAmmoType != m_iAmmoIndex )
		return false;

	return true;
}

void CASW_Ammo::CopyInfoFromOther( CASW_Ammo *otherAmmo )
{
	// copy entity name
	SetName( otherAmmo->GetEntityName() );

	// copy model
	SetModelName( otherAmmo->GetModelName() );
	SetModel( otherAmmo->GetWorldModel() );

	// Copy heirarchy
	SetParent( otherAmmo->GetParent(), GetParentAttachment() );
	TransferChildren( otherAmmo, this );

	// Copy all outputs from the old to the new
	datamap_t *dmap = otherAmmo->GetDataDescMap();
	while ( dmap )
	{
		// Look in the fields
		int fields = dmap->dataNumFields;
		for ( int i = 0; i < fields; i++ )
		{
			typedescription_t *dataDesc = &dmap->dataDesc[i];
			if ( ( dataDesc->fieldType & FIELD_CUSTOM ) && ( dataDesc->flags & FTYPEDESC_OUTPUT ) )
			{
				// Found an output field
				CBaseEntityOutput *pOutput = (CBaseEntityOutput *)((char*)otherAmmo + (int)dataDesc->fieldOffset);

				if ( !pOutput->GetFirstAction() )
				{
					// No actions to copy
					continue;
				}

				// Find the matching output in hour 
				CBaseEntityOutput *pOurOutput = NULL;

				datamap_t *ourdmap = GetDataDescMap();
				while ( ourdmap && !pOurOutput )
				{
					// Look in the fields
					int ourfields = ourdmap->dataNumFields;
					for ( int ouri = 0; ouri < ourfields; ouri++ )
					{
						typedescription_t *ourDataDesc = &ourdmap->dataDesc[ouri];
						if ( ( ourDataDesc->fieldType & FIELD_CUSTOM ) && ( ourDataDesc->flags & FTYPEDESC_OUTPUT ) && Q_strcmp( ourDataDesc->externalName, dataDesc->externalName ) == 0 )
						{
							pOurOutput = (CBaseEntityOutput *)((char*)this + (int)ourDataDesc->fieldOffset);
							break;
						}
					}

					ourdmap = ourdmap->baseMap;
				}

				if ( pOurOutput )
				{
					// Copy over all the actions
					CEventAction *pAction = pOutput->GetFirstAction();
					while ( pAction )
					{
						pOurOutput->AddEventAction( new CEventAction( *pAction ) );
						pAction = pAction->m_pNext;
					}
				}
			}
		}

		dmap = dmap->baseMap;
	}
}

CASW_Ammo* CASW_Ammo::CreateAmmoFromAmmoType( int nAmmoType )
{
	randomitemcriteria_t cCriteria;
	cCriteria.iItemLevel = 1;
	cCriteria.pszItemName = GetASWAmmoDef()->GetAmmoClassname( nAmmoType );
	cCriteria.iItemQuality = AE_NORMAL;
	return assert_cast< CASW_Ammo* >( ItemGeneration()->GenerateRandomItem( &cCriteria ) );
}

//-------------
// Rifle Ammo
//-------------

LINK_ENTITY_TO_CLASS(asw_ammo_rifle, CASW_Ammo_Rifle);

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Rifle, DT_ASW_Ammo_Rifle)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Rifle )
END_DATADESC()

PRECACHE_WEAPON_REGISTER(asw_ammo_rifle);

void CASW_Ammo_Rifle::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_R");
	m_iMaxClipCount = 1000;
}

//-------------
// Autogun Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Autogun, DT_ASW_Ammo_Autogun)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Autogun )
END_DATADESC()

LINK_ENTITY_TO_CLASS(asw_ammo_autogun, CASW_Ammo_Autogun);
PRECACHE_WEAPON_REGISTER(asw_ammo_autogun);

void CASW_Ammo_Autogun::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_AG");
	m_iMaxClipCount = 1000;
	SetClips(2);
}

//-------------
// Shotgun/Vindicator Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Shotgun, DT_ASW_Ammo_Shotgun)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Shotgun )
END_DATADESC()

LINK_ENTITY_TO_CLASS(asw_ammo_shotgun, CASW_Ammo_Shotgun);
PRECACHE_WEAPON_REGISTER(asw_ammo_shotgun);

void CASW_Ammo_Shotgun::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_SG");
	m_iMaxClipCount = 1000;
	SetClips(3);
}

//-------------
// Fuel Ammo (flamer/chainsaw/fire extinguisher)
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Fuel, DT_ASW_Ammo_Fuel)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Fuel )
END_DATADESC()

LINK_ENTITY_TO_CLASS( asw_ammo_fuel, CASW_Ammo_Fuel );
PRECACHE_WEAPON_REGISTER( asw_ammo_fuel );

void CASW_Ammo_Fuel::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_F");
	m_iMaxClipCount = 1000;
	SetClips(2);
}

//-------------
// Pistol Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Pistol, DT_ASW_Ammo_Pistol)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Pistol )
END_DATADESC()

LINK_ENTITY_TO_CLASS(asw_ammo_pistol, CASW_Ammo_Pistol);

void CASW_Ammo_Pistol::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_P");
	m_iMaxClipCount = 1000;
	SetClips(2);
}

//-------------
// Railgun Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_Railgun, DT_ASW_Ammo_Railgun)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Railgun )
END_DATADESC()

LINK_ENTITY_TO_CLASS(asw_ammo_railgun, CASW_Ammo_Railgun);
PRECACHE_WEAPON_REGISTER(asw_ammo_railgun);

void CASW_Ammo_Railgun::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_RG");
	m_iMaxClipCount = 1000;
	SetClips( 2 );
}
/*
//-------------
// PDW Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST(CASW_Ammo_PDW, DT_ASW_Ammo_PDW)
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_PDW )
END_DATADESC()

LINK_ENTITY_TO_CLASS(asw_ammo_pdw, CASW_Ammo_PDW);
PRECACHE_WEAPON_REGISTER(asw_ammo_pdw);

void CASW_Ammo_PDW::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_PDW");
	m_iMaxClipCount = 10;
}
*/
//-------------
// Explosive Ammo
//-------------

IMPLEMENT_SERVERCLASS_ST( CASW_Ammo_Explosive, DT_ASW_Ammo_Explosive )
END_SEND_TABLE()

BEGIN_DATADESC( CASW_Ammo_Explosive )
END_DATADESC()

LINK_ENTITY_TO_CLASS( asw_ammo_explosive, CASW_Ammo_Explosive );
PRECACHE_WEAPON_REGISTER( asw_ammo_explosive );

void CASW_Ammo_Explosive::Spawn( void )
{ 
	Precache( );
	BaseClass::Spawn( );
	m_iAmmoIndex = GetAmmoDef()->Index("ASW_EXP");
	m_iMaxClipCount = 1000;
	SetClips(2);
}