#include "cbase.h"
#include "asw_suit_upgrade_shared.h"
#include "asw_weapon_parse.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#define CASW_Default_Head C_ASW_Default_Head
#else
#include "asw_marine.h"
#include "asw_marine_profile.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Suit_Upgrade, DT_ASW_Suit_Upgrade )

BEGIN_NETWORK_TABLE( CASW_Suit_Upgrade, DT_ASW_Suit_Upgrade )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CASW_Suit_Upgrade )
END_PREDICTION_DATA()

CASW_Suit_Upgrade::CASW_Suit_Upgrade()
{
	m_iOnlyDrawWhenSlotIsEmpty = 0;	
}


CASW_Suit_Upgrade::~CASW_Suit_Upgrade()
{

}

int CASW_Suit_Upgrade::ASW_SelectWeaponActivity(int idealActivity)
{
	// we just use the normal 'no weapon' anims for this
	return idealActivity;
}

// This is called when a weapon is equipped and when a weapon is dropped
//  It should return the same result for both of these cases.
bool CASW_Suit_Upgrade::WeaponShouldProvideAttributes()
{
	CASW_Marine *pMarine = dynamic_cast< CASW_Marine* >( GetOwner() );
	if ( pMarine )
	{
		int iInventoryPosition = pMarine->GetWeaponIndex( this );
		if ( iInventoryPosition >= GetStartInventorySuitUpgradeSlot() && iInventoryPosition <= GetEndInventorySuitUpgradeSlot() )
			return true;
	}
	return false;
}

void CASW_Suit_Upgrade::Spawn( void )
{
	BaseClass::Spawn();

	GetAttributeManager()->SetProviderType( PROVIDER_GENERIC );	// make this weapon apply attribute bonuses to other weapons
}

#ifdef CLIENT_DLL

void CASW_Suit_Upgrade::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	// If we were just created, setup from the script files
	if ( updateType == DATA_UPDATE_CREATED )
	{
		GetAttributeManager()->SetProviderType( PROVIDER_GENERIC );	// make this weapon apply attribute bonuses to other weapons
	
		/*
		// level zero suit upgrades should draw when certain slots are empty
		if ( FClassnameIs( this, "suit_default_head" ) )
		{
			m_iOnlyDrawWhenSlotIsEmpty = GetStartInventorySuitUpgradeSlot() + SLOT_OFFSET_HELMET;	// first suit slot is helmet
		}
		else if ( FClassnameIs( this, "suit_legs_officer_0" ) || 
				  FClassnameIs( this, "suit_legs_sw_0" ) || 
				  FClassnameIs( this, "suit_legs_medic_0" ) || 
				  FClassnameIs( this, "suit_legs_tech_0" ) )
		{
			m_iOnlyDrawWhenSlotIsEmpty = GetStartInventorySuitUpgradeSlot() + SLOT_OFFSET_LEGS;	// third suit slot is legs
		}
		else if ( FClassnameIs( this, "suit_shoulders_officer_0" ) || 
			FClassnameIs( this, "suit_shoulders_sw_0" ) || 
			FClassnameIs( this, "suit_shoulders_medic_0" ) || 
			FClassnameIs( this, "suit_shoulders_tech_0" ) )
		{
			m_iOnlyDrawWhenSlotIsEmpty = GetStartInventorySuitUpgradeSlot() + SLOT_OFFSET_SHOULDERS;
		}
		*/
	}
}

bool CASW_Suit_Upgrade::ShouldDraw()
{
	if ( m_iWorldModelIndex == 0 )
		return false;

	// FIXME: All weapons with owners are set to transmit in CBaseCombatWeapon::UpdateTransmitState,
	// even if they have EF_NODRAW set, so we have to check this here. Ideally they would never
	// transmit except for the weapons owned by the local player.
	if ( IsEffectActive( EF_NODRAW ) )
		return false;

	C_ASW_Marine *pMarine = dynamic_cast<C_ASW_Marine*>( GetOwner() );
	if ( pMarine && pMarine->IsEffectActive( EF_NODRAW ) )
		return false;

	if ( m_iOnlyDrawWhenSlotIsEmpty != 0 )
	{		
		if ( pMarine )
		{
			C_ASW_Weapon *pWeapon = pMarine->GetASWWeapon( m_iOnlyDrawWhenSlotIsEmpty );
			if ( !pWeapon )
			{
				return true;		// nothing in that slot, so go ahead and draw
			}
			else
			{
				if ( m_iOnlyDrawWhenSlotIsEmpty == GetStartInventorySuitUpgradeSlot() + SLOT_OFFSET_HELMET )		// helmet uses a special flag to decide whether to show or not
				{
					return pWeapon->GetWeaponInfo() ? !pWeapon->GetWeaponInfo()->m_bHideHead : true;
				}
			}
		}
		return false;
	}

	return true;
}

#define DECLARE_SUIT_UPGRADE( upgrade_name ) \
	class C_ASW_Suit_Upgrade_##upgrade_name : public CASW_Suit_Upgrade \
	{ \
		DECLARE_CLASS( C_ASW_Suit_Upgrade_##upgrade_name, CASW_Suit_Upgrade ); \
	public: \
		DECLARE_NETWORKCLASS(); \
		DECLARE_PREDICTABLE(); \
	}; \
	LINK_ENTITY_TO_CLASS( suit_##upgrade_name, C_ASW_Suit_Upgrade_##upgrade_name ); \
	PRECACHE_WEAPON_REGISTER( suit_##upgrade_name ); \
	IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Suit_Upgrade_##upgrade_name, DT_ASW_Suit_Upgrade_##upgrade_name ) \
	BEGIN_NETWORK_TABLE( C_ASW_Suit_Upgrade_##upgrade_name, DT_ASW_Suit_Upgrade_##upgrade_name ) \
	END_NETWORK_TABLE() \
	BEGIN_PREDICTION_DATA( C_ASW_Suit_Upgrade_##upgrade_name ) \
	END_PREDICTION_DATA()

#else
#define DECLARE_SUIT_UPGRADE( upgrade_name ) \
	class CASW_Suit_Upgrade_##upgrade_name : public CASW_Suit_Upgrade \
	{ \
		DECLARE_CLASS( CASW_Suit_Upgrade_##upgrade_name, CASW_Suit_Upgrade ); \
	public: \
		DECLARE_NETWORKCLASS(); \
		DECLARE_PREDICTABLE(); \
	}; \
	LINK_ENTITY_TO_CLASS( suit_##upgrade_name, CASW_Suit_Upgrade_##upgrade_name ); \
	PRECACHE_WEAPON_REGISTER( suit_##upgrade_name ); \
	IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Suit_Upgrade_##upgrade_name, DT_ASW_Suit_Upgrade_##upgrade_name ) \
	BEGIN_NETWORK_TABLE( CASW_Suit_Upgrade_##upgrade_name, DT_ASW_Suit_Upgrade_##upgrade_name ) \
	END_NETWORK_TABLE() \
	BEGIN_PREDICTION_DATA( CASW_Suit_Upgrade_##upgrade_name ) \
	END_PREDICTION_DATA()

void CASW_Suit_Upgrade::InitWeaponVisibility()
{
	BaseClass::InitWeaponVisibility();

	CASW_Marine *pMarine = dynamic_cast< CASW_Marine* >( GetOwner() );
	if ( pMarine )
	{
		// suit pieces are visible when they're in the suit slots
		int iInventoryIndex = pMarine->GetWeaponIndex( this );
		SetWeaponVisible( ( iInventoryIndex >= GetStartInventorySuitUpgradeSlot() && iInventoryIndex <= GetEndInventorySuitUpgradeSlot() )
							|| iInventoryIndex == GetLevelZeroHelmetSlot() || iInventoryIndex == GetLevelZeroLegsSlot() || iInventoryIndex == GetLevelZeroShouldersSlot() );
	}
}

#endif

// level 0 head

class CASW_Default_Head : public CASW_Suit_Upgrade
{
	DECLARE_CLASS( CASW_Default_Head, CASW_Suit_Upgrade );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
		
#ifdef GAME_DLL
	CASW_Default_Head();

	virtual void Precache();
	virtual const char		*GetViewModel( int viewmodelindex = 0 ) const;
	virtual const char		*GetWorldModel( void ) const;
	virtual void			Equip( CBaseCombatCharacter *pOwner );

	char m_szHeadModel[256];
#endif
};

LINK_ENTITY_TO_CLASS( suit_default_head, CASW_Default_Head );
PRECACHE_WEAPON_REGISTER( suit_default_head );
IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Default_Head, DT_ASW_Default_Head )
BEGIN_NETWORK_TABLE( CASW_Default_Head, DT_ASW_Default_Head )
END_NETWORK_TABLE()
BEGIN_PREDICTION_DATA( CASW_Default_Head )
END_PREDICTION_DATA()

#ifdef GAME_DLL
CASW_Default_Head::CASW_Default_Head()
{
	Q_snprintf( m_szHeadModel, sizeof( m_szHeadModel ), "models/player/shared_parts/head/blend/male_head.mdl" );
}

void CASW_Default_Head::Equip( CBaseCombatCharacter *pOwner )
{
	BaseClass::Equip( pOwner );

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>( pOwner );
	if ( pMarine && pMarine->GetMarineProfile() )
	{
		Q_snprintf( m_szHeadModel, sizeof( m_szHeadModel ), pMarine->GetMarineProfile()->GetHeadModel() );
		SetModel( m_szHeadModel );
	}
}

void CASW_Default_Head::Precache()
{
	CASW_Marine_Profile::PrecacheHeads( this );
	BaseClass::Precache();

	// would be better if we could automatically precache all armor pieces in the items.txt
	PrecacheModel( "models/player/shared_parts/armor_crate/armor_crate.mdl" );
	PrecacheModel( "models/player/officer/helmet_01.mdl" );
	PrecacheModel( "models/player/officer/helmet_02.mdl" );
	PrecacheModel( "models/player/officer/helmet_03.mdl" );
	PrecacheModel( "models/player/officer/helmet_04.mdl" );
	PrecacheModel( "models/player/officer/shoulders_01.mdl" );
	PrecacheModel( "models/player/officer/shoulders_02.mdl" );
	PrecacheModel( "models/player/officer/shoulders_03.mdl" );
	PrecacheModel( "models/player/officer/shoulders_04.mdl" );
	PrecacheModel( "models/player/officer/back_unit_01.mdl" );
	PrecacheModel( "models/player/officer/back_unit_02.mdl" );
	PrecacheModel( "models/player/officer/back_unit_03.mdl" );
	PrecacheModel( "models/player/officer/back_unit_04.mdl" );
	PrecacheModel( "models/player/officer/legs_01.mdl" );
	PrecacheModel( "models/player/officer/legs_02.mdl" );
	PrecacheModel( "models/player/officer/legs_03.mdl" );
	PrecacheModel( "models/player/officer/legs_04.mdl" );
	PrecacheModel( "models/player/officer/arms_01.mdl" );
	PrecacheModel( "models/player/officer/arms_02.mdl" );
	PrecacheModel( "models/player/officer/arms_03.mdl" );
	PrecacheModel( "models/player/officer/arms_04.mdl" );
	PrecacheModel( "models/player/officer/torso_unit_01.mdl" );
	PrecacheModel( "models/player/officer/torso_unit_02.mdl" );
	PrecacheModel( "models/player/officer/torso_unit_03.mdl" );
	PrecacheModel( "models/player/officer/torso_unit_04.mdl" );
	PrecacheModel( "models/player/shared_parts/sunglasses/sunglasses_a.mdl" );
	PrecacheModel( "models/player/shared_parts/sunglasses/sunglasses_b.mdl" );
}

const char *CASW_Default_Head::GetViewModel( int /*viewmodelindex = 0 -- this is ignored in the base class here*/ ) const
{
	return m_szHeadModel;
}

const char *CASW_Default_Head::GetWorldModel( void ) const
{
	return m_szHeadModel;
}
#endif


DECLARE_SUIT_UPGRADE( helmet_1 );
DECLARE_SUIT_UPGRADE( accessory_1 );
DECLARE_SUIT_UPGRADE( shoulders_0 );
DECLARE_SUIT_UPGRADE( shoulders_1 );
DECLARE_SUIT_UPGRADE( backunit_1 );
DECLARE_SUIT_UPGRADE( legs_0 );
DECLARE_SUIT_UPGRADE( legs_1 );
DECLARE_SUIT_UPGRADE( feet_1 );
DECLARE_SUIT_UPGRADE( arms_1 );
DECLARE_SUIT_UPGRADE( torso_1 );
