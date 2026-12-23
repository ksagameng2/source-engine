//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_MODIFIER_BUFF_H
#define DOTA_MODIFIER_BUFF_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "dota_shareddefs.h"
#include "dota_modifier_manager.h"

#define DOTA_BUFF_MAX_VAR_LIST 10

#define MODIFIER_STATE_VALUE_NO_ACTION -1
#define MODIFIER_STATE_VALUE_DISABLED 0
#define MODIFIER_STATE_VALUE_ENABLED 1

#define MODIFIER_AURA_THINK_BUFFER 0.5

// Used for removing modifier
enum
{
	DOTA_BUFF_REMOVE_ALL = 0,
	DOTA_BUFF_REMOVE_ENEMY,
	DOTA_BUFF_REMOVE_ALLY,
};

// Modifier Priority
enum
{
	MODIFIER_PRIORITY_LOW = 0,
	MODIFIER_PRIORITY_NORMAL,
	MODIFIER_PRIORITY_HIGH,
};
// MODIFIER PROPERTIES
// These are bonuses a modifier might give you (like extra health regen)
enum modifierfunction
{
	MODIFIER_PROPERTY_PREATTACK_BONUS_DAMAGE = 0, // GetModifierPreAttack_BonusDamage
	MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PHYSICAL,
	MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_MAGICAL,
	MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_COMPOSITE,
	MODIFIER_PROPERTY_PROCATTACK_BONUS_DAMAGE_PURE,
	MODIFIER_PROPERTY_POST_ATTACK, // GetModifierPostAttack
	MODIFIER_PROPERTY_INVISIBILITY_LEVEL,
	MODIFIER_PROPERTY_MOVESPEED_BONUS_CONSTANT,
	MODIFIER_PROPERTY_MOVESPEED_BONUS_PERCENTAGE, // GetModifierMoveSpeedBonus_Percentage
	MODIFIER_PROPERTY_MOVESPEED_BONUS_UNIQUE, // GetModifierMoveSpeedBonus_Special_Boots
	MODIFIER_PROPERTY_MOVESPEED_ABSOLUTE,
	MODIFIER_PROPERTY_ATTACKSPEED_BONUS_CONSTANT, // GetModifierAttackSpeedBonus_Constant
	MODIFIER_PROPERTY_DAMAGEOUTGOING_PERCENTAGE, // GetModifierDamageOutgoing_Percentage
	MODIFIER_PROPERTY_BASEDAMAGEOUTGOING_PERCENTAGE, //GetModifierBaseDamageOutgoing_Percentage
	MODIFIER_PROPERTY_INCOMING_DAMAGE_PERCENTAGE,
	MODIFIER_PROPERTY_INCOMING_SPELL_DAMAGE_PERCENTAGE,
	MODIFIER_PROPERTY_EVASION_CONSTANT,
	MODIFIER_PROPERTY_PHYSICAL_ARMOR_BONUS, // GetModifierPhysicalArmorBonus
	MODIFIER_PROPERTY_MAGICAL_ARMOR_BONUS, // GetModifierMagicalArmorBonus
	MODIFIER_PROPERTY_MANA_REGEN_CONSTANT, // GetModifierConstantManaRegen
	MODIFIER_PROPERTY_MANA_REGEN_PERCENTAGE, // GetModifierPercentageManaRegen
	MODIFIER_PROPERTY_MANA_REGEN_TOTAL_PERCENTAGE,
	MODIFIER_PROPERTY_HEALTH_REGEN_CONSTANT, // GetModifierConstantHealthRegen
	MODIFIER_PROPERTY_HEALTH_REGEN_PERCENTAGE,
	MODIFIER_PROPERTY_HEALTH_BONUS,			// GetModifierHealthBonus
	MODIFIER_PROPERTY_MANA_BONUS,			// GetModifierManaBonus
	MODIFIER_PROPERTY_STATS_STRENGTH_BONUS, // GetModifierBonusStats_Strength
	MODIFIER_PROPERTY_STATS_AGILITY_BONUS, // GetModifierBonusStats_Agility
	MODIFIER_PROPERTY_STATS_INTELLECT_BONUS, // GetModifierBonusStats_Intellect
	MODIFIER_PROPERTY_REINCARNATION,
	MODIFIER_PROPERTY_RESPAWNTIME,
	MODIFIER_PROPERTY_DEATHGOLDCOST,
	MODIFIER_PROPERTY_PREATTACK_CRITICALSTRIKE,
	MODIFIER_PROPERTY_PHYSICAL_CONSTANT_BLOCK,
	MODIFIER_PROPERTY_OVERRIDE_ANIMATION, // GetOverrideAnimation
	
	MODIFIER_EVENT_ON_ATTACK,
	MODIFIER_EVENT_ON_NEW_ENEMY,
	MODIFIER_EVENT_ON_ABILITY_EXECUTED, // OnAbilityExecuted
	MODIFIER_EVENT_ON_ABILITY_END_CHANNEL, // OnAbilityEndChannel
	MODIFIER_EVENT_ON_PROCESS_UPGRADE,
	MODIFIER_EVENT_ON_REFRESH,
	MODIFIER_EVENT_ON_TAKEDAMAGE, // OnTakeDamage
	MODIFIER_EVENT_ON_STATE_CHANGED,
	MODIFIER_EVENT_ON_ORB_EFFECT,
	MODIFIER_EVENT_ON_ATTACKED,

	MODIFIER_FUNCTION_LAST,
};

#ifdef CLIENT_DLL
	#define CDOTABaseAbility C_DOTABaseAbility
	#define CDOTA_Item C_DOTA_Item
	#define CDOTA_BaseNPC C_DOTA_BaseNPC
#endif

class CDOTA_ModifierManager;
class CDOTABaseAbility;
class CDOTA_BaseNPC;
class CDOTA_Buff;
class CDOTA_Item;


typedef ScriptVariant_t (CDOTA_Buff::*MODIFIERPTR)( KeyValues *pKV );

class CDOTA_BuffParticle
{
public:

	CDOTA_BuffParticle( int iIndex = -1, bool bDestroyImmediatly = true )
	{
		m_iIndex = iIndex;
		m_bDestroyImmediatly = bDestroyImmediatly;
	}

	int m_iIndex;
	bool m_bDestroyImmediatly;
};

//-----------------------------------------------
//CDOTA_Buff: These are the buffs that do custom behaviors on units. 
//-----------------------------------------------
class CDOTA_Buff
{
	//DECLARE_ENT_SCRIPTDESC();

public:

	DECLARE_CLASS_NOBASE( CDOTA_Buff );

	CDOTA_Buff();

	bool operator==( const CDOTA_Buff &val ) const 
	{ 
		return this->m_iIndex == val.m_iIndex; 
	}

	~CDOTA_Buff();

	void	Prepare( const char *pScriptName, CBaseEntity *pParent );
	void    SaveInitialTable( KeyValues *pKV );

	const char *GetName( void ) { return STRING( m_name ); }

	void	Destroy( void );
	void	FinalDestroy( void );
		
	virtual int CheckState( modifierstate state );

	CDOTA_ModifierManager *GetManager( void );
	CDOTA_BaseNPC *GetParent( void );

	virtual int	GetPriority( void );
	virtual int	GetAttributes( void );
	
	bool	ModifierEvent( modifierfunction Event, KeyValues *pKV );

	bool	GetFunctionValue( int iFunction, ScriptVariant_t &returnvalue, KeyValues *pKV = NULL );

	bool	IsMarkedForDeletion( void ) { return m_bMarkedForDeletion; }

	void	SetIndex( int iIndex ) { m_iIndex = iIndex; }
	int		GetIndex( void ) { return m_iIndex; }

	void	PackageTable( KeyValues *pKV );

	void	SendBuffCreationToClients( void );
	void	SendBuffRefreshToClients( KeyValues *pKV );
	void	SendBuffRemovalToClients( void );

	virtual bool	IsHidden( void ) { return false; }
	virtual bool	IsDebuff( void ) { return false; }
	virtual bool	ShouldTargetParent( void ) { return true; }

	virtual float	GetDieTime( void );
	virtual float	GetDuration( void );
	virtual const char *GetTexture( void );
	virtual const char *GetTooltip( void );

	virtual bool	IsAura( void ){ return m_bIsAura; }
	virtual const char *GetModifierAura( void ) { return STRING( m_szModifierAura ); }
	virtual int GetAuraSearchPattern( void ) { return m_iAuraSearchPattern; }
	virtual int GetAuraRadius( void ) { return m_iAuraRadius; }

		
	/*HSCRIPT		m_ModifierProperties[MODIFIER_PROPERTY_LAST];
	HSCRIPT		m_ModifierFunctions[MODIFIER_FUNCTION_LAST];
	HSCRIPT		m_ModifierStates[MODIFIER_STATE_LAST];
	HSCRIPT		m_ModifierEvents[MODIFIER_EVENT_LAST];*/

	/*DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ATTACK], "OnAttack" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_NEW_ENEMY], "OnNewEnemy" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_EXECUTED], "OnAbilityExecuted" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ABILITY_END_CHANNEL], "OnAbilityEndChannel" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_PROCESS_UPGRADE], "OnProcessUpgrade" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_REFRESH], "OnRefresh" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_TAKEDAMAGE], "OnTakeDamage" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_STATE_CHANGED], "OnStateChanged" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ORB_EFFECT], "OnOrbEffect" );
	DOTA_SCRIPT_DEFINE_FUNCTION( m_ScriptScope, m_ModifierEvents[MODIFIER_EVENT_ON_ATTACKED], "OnAttacked" );*/

	/*virtual ScriptVariant_t OnAttack( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnNewEnemy( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnAbilityExecuted( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnAbilityEndChannel( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnProcessUpgrade( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnRefresh( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnTakeDamage( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnStateChanged( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnOrbEffect( KeyValues *pKV ) { return 0; }
	virtual ScriptVariant_t OnAttacked( KeyValues *pKV ) { return 0; }*/

	virtual void OnDurationExpired( void ){ }
	virtual void OnIntervalThink( void ) { }

	virtual void OnCreated( KeyValues *pKV ) {}
	virtual void OnRefresh( KeyValues *pKV ) {}
	virtual void OnUpgrade( KeyValues *pKV ) {}
	virtual void OnDestroy( void ) {}

	void StartIntervalThink( float flInterval );
	void OnThink( void );
	void OnCheckLifetime( void );
	
	virtual void SetDuration( float flDuration );
	virtual void SetDieTime( float flDieTime );

	virtual void PerformDOT( void );
	void CheckAura( void );

	CDOTABaseAbility *GetAbility( void );
	CDOTA_BaseNPC *GetCaster( void );
	void SetCaster( CBaseEntity *pEntity ) { m_hCaster = pEntity; }
	void SetAbility( CBaseEntity *pEntity ) { m_hAbility = pEntity; }

	virtual void DeclareFunctions( void ) {}

	KeyValues *GetInitialValues( void ) { return m_pInitialValues; }

	void DestroyParticles( void );
	void AddParticle( int i, bool bDestroyImmediatly = false );
	
	float GetCreationTime( void ) { return m_flCreationTime; }

private:

	void DoCreate( KeyValues *pKV );
	void DoRefresh(  KeyValues *pKV );

	CDOTA_ModifierManager		*m_pManager;
	string_t	m_name;
	bool		m_bMarkedForDeletion;
	int			m_iCachedPriority;

	int m_iIndex;
	float m_flCreationTime;


	KeyValues *m_pInitialValues;

	float m_flDuration;
	float m_flDieTime;
	
	//Unit that placed this buff on us
	EHANDLE m_hCaster;

	//Ability that placed the buff on us
	EHANDLE m_hAbility;
			
	int m_iUpgrades;
	int	m_iDOTDamageValue;
	float m_flDOTDamageInterval;

	bool m_bIsAura;
	string_t m_szModifierAura;
	int m_iAuraSearchPattern;
	int m_iAuraRadius;

	KeyValues *m_pAuraData;

	float m_flNextDotTick;

	float m_flNextIntervalThink;
	float m_flIntervalThink;

	bool m_bLocked;

	EHANDLE m_hParent;

	CUtlVector<CDOTA_BuffParticle> m_iParticles;

protected:
	MODIFIERPTR m_Functions[MODIFIER_FUNCTION_LAST];

	friend CDOTA_ModifierManager;
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_DOTA_Buff );
#else
EXTERN_SEND_TABLE( DT_DOTA_Buff );
#endif

class CDOTA_Buff_Item : public CDOTA_Buff
{
public:
	DECLARE_CLASS( CDOTA_Buff_Item, CDOTA_Buff );

	virtual int	GetAttributes( void ) { return MODIFIER_ATTRIBUTE_PERMANENT | MODIFIER_ATTRIBUTE_MULTIPLE; }
	virtual bool IsHidden( void ) { return true; }

	CDOTA_Item *GetItem( void );
};

class CModifieractoryDictionary;

CModifieractoryDictionary *ModifierFactoryDictionary();

template< class T >
T *_CreateModifierTemplate( T *newModifier )
{
	newModifier = new T; // this is the only place 'new' should be used!
	return newModifier;
}


abstract_class IModifierFactory
{
public:
	virtual CDOTA_Buff *Create( void ) = 0;
	virtual void Destroy( CDOTA_Buff *pModifier ) = 0;
	virtual bool IsSameType( CDOTA_Buff *pBuff ) = 0;
};

template <class T>
class CModifierFactory : public IModifierFactory
{
public:
	CModifierFactory( const char *pClassName )
	{
		ModifierFactoryDictionary()->InstallFactory( this, pClassName );
	}

	CDOTA_Buff *Create( void )
	{
		T* pEnt = _CreateModifierTemplate( (T*)NULL );
		return pEnt;
	}

	void Destroy( CDOTA_Buff *pModifier )
	{
		if ( pModifier )
		{
			pModifier->Destroy();
		}
	}

	virtual bool IsSameType( CDOTA_Buff *pBuff )
	{
		//T test;
		//return typeid(test) == typeid( *pBuff );

		return dynamic_cast< T *>( pBuff ) != NULL; 
	}
};

//-----------------------------------------------------------------------------
// Entity creation factory
//-----------------------------------------------------------------------------
class CModifieractoryDictionary 
{
public:
	CModifieractoryDictionary();

	virtual void InstallFactory( IModifierFactory *pFactory, const char *pClassName );
	virtual CDOTA_Buff *Create( const char *pClassName );
	virtual void Destroy( const char *pClassName, CDOTA_Buff *pFactory );
	virtual const char *GetCannonicalName( const char *pClassName );
	IModifierFactory *FindFactory( const char *pClassName );

public:
	CUtlDict< IModifierFactory *, unsigned short > m_Factories;
};

#define LINK_MODIFIER_TO_CLASS(mapClassName,DLLClassName) \
	static CModifierFactory<DLLClassName> mapClassName( #mapClassName );

//FIX WHEN WE HAVE CLIENT
#define DOTA_RETRIEVE_VALUE( variable ) if( IsServerDll() ) do { variable = GetAbility()->GetLevelSpecialValueFor( #variable ); } while (false);
#define DOTA_ABILITY_RETRIEVE_VALUE( variable ) if( IsServerDll() ) do { variable = GetLevelSpecialValueFor( #variable ); } while (false);

#endif //DOTA_MODIFIER_BUFF_H