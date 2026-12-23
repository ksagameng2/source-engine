//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#ifndef DOTA_BASE_ABILITY_H
#define DOTA_BASE_ABILITY_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "dota_npc_base.h"
#include "dota_npc_hero.h"
#include "dota_player.h"
#include "dota_animation.h"
#include "dota_base_ability_shared.h"

//-----
//Script functions
/*enum abilityfunction
{
	ABILITY_FUNCTION_ON_SPELL_START = 0,
	ABILITY_FUNCTION_ON_SPELL_FINISH,
	ABILITY_FUNCTION_ON_SPELL_INTERRUPTED,
	ABILITY_FUNCTION_ON_UPGRADE,
	ABILITY_FUNCTION_ON_UPGRADE_INTERNAL,
	ABILITY_FUNCTION_ON_OWNER_RESPAWNED,
	ABILITY_FUNCTION_ON_TOGGLE,
	ABILITY_FUNCTION_ON_UNIT_DIED_NEARBY,
	ABILITY_FUNCTION_ON_OWNER_DIED,
	ABILITY_FUNCTION_ON_TAKE_DAMAGE,
	ABILITY_FUNCTION_GET_BACKSWING_TIME,
	ABILITY_FUNCTION_ON_ACTION_PHASE_START,
	ABILITY_FUNCTION_OVERRIDE_MANA_COST, 
	
	ABILITY_FUNCTION_LAST,
};*/

class CDOTABaseAbility : public CBaseEntity
{
public:

	DECLARE_CLASS( CDOTABaseAbility, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	// Constructor/Destructor.
	CDOTABaseAbility();
	~CDOTABaseAbility();

	// Initialization/Shutdown.
	void Spawn( void );
	void OwnerRespawned( void );
	virtual void Precache( void );
	void LoadScriptKeyValues( void );

	CDOTAPlayer *GetControllingPlayer( void );
	CDOTA_BaseNPC *GetCaster( void );
	CDOTA_BaseNPC_Hero *GetHeroOwner( void );

	void InitBaseValues( void );

	// Cursor.
	CBaseEntity *GetCursorTarget( void );
	Vector GetCursorPosition( void );

	// Level.
	int	GetLevel( void ) { return m_iLevel; }
	virtual void SetLevel( int iLevel );
	int GetEffectiveLevel();

	// Ability.
	const char *GetAbilityName( void ) { return STRING( m_iszAbilityName.Get() ); }
	void SetAbilityIndex( int iIndex );
	int	GetAbilityIndex( void ) { return m_iAbilityIndex; }
	int GetAbilityType( void ) { return m_iAbilityType; }
	void SetDefaultAbilityTypeValues( void );
	bool CanAbilityBeUpgraded( void );
	void UpgradeAbility( void );
	ScriptVariant_t GetLevelSpecialValueFor( const char *szName, int nLevel = -1 );
	ScriptVariant_t GetSpecialValueFor( const char *szName );

	// Item.
	virtual bool IsItem() const { return false; }

	// Channeling.
	float GetChannelTime( void )	{ return m_flChannelTimes[GetEffectiveLevel()]; }
	void EndChannel( void );

	// Casting.
	void CastAbility( void );
	int GetCastRange( void )		{ return m_nCastRanges[GetEffectiveLevel()]; }
	float GetCastPoint( void )		{ return m_flCastPoints[GetEffectiveLevel()]; }
	float GetCastTime( void )		{ return m_flCastTimes[GetEffectiveLevel()]; }
	void EndCasting( void );
	virtual bool ContinueCasting( void ){ return true; }
	Activity GetCastAnimation( void );
		
	// Charge.
	void SetChargeFactor( float flFactor )	{ m_flChargedFactor = flFactor; }
	float GetChargeFactor( void )			{ return m_flChargedFactor; }
	float GetChargeTime( void )				{ return m_flChargeTimes[GetEffectiveLevel()]; }
	void EndCharge( void );

	// Cooldown.
	void StartCooldown( float flCooldown = -1 );
	bool IsCooldownReady( void );
	const char *GetSharedCooldownName( void ) { return m_iszSharedCooldownName.Get() != NULL_STRING ? STRING( m_iszSharedCooldownName.Get() ) : GetAbilityName(); }
	float GetCooldownTime( void );	
	float GetCooldownTimeRemaining( void );

	// Mana.
	void UseResources( void );
	void PayManaCost( void );
	bool IsOwnersManaEnough( void );

	// Damage/Death.
	virtual int GetAbilityDamage( void )	{ return m_nDamages[GetEffectiveLevel()]; }
	float GetDamage( void )			{ Warning( "HEY YOU, CALL GetAbilityDamage INSTEAD!\n"); return 0; }
	int GetDuration( void )			{ return m_flDurations[GetEffectiveLevel()]; }
	int OnTakeDamage( const CTakeDamageInfo &info );
	
	
	// Fog of War.
	void CreateVisibilityNode( const Vector &vLocation, float fRadius, float fDuration );

	// State.
	int	UpdateTransmitState()		{ return SetTransmitState( FL_EDICT_FULLCHECK ); }
	bool GetToggleState( void ) { return m_bToggleState; }
	int GetBehavior( void )			{ return m_iAbilityBehavior; }
	int GetUnitTargetType( void )	{ return m_iUnitTargetType; }
	void Interrupted( void );

	virtual CDOTA_Buff *RefreshIntrinsicModifier( void );

	//Behavior Functions
	virtual void OnSpellStart( void ) {}
	virtual void OnSpellFinish( void ) {}
	virtual void OnSpellInterrupted( void ) {}
	virtual void OnUpgrade( void );
	virtual void OnOwnerSpawned( void );
	virtual void OnToggle( void );
	virtual void OnOwnerDied( void ) {}
	virtual float GetBackswingTime( void );
	virtual bool OnActionPhaseStart( void ) { return true; }
	virtual int GetManaCost( void );
	virtual void OnParentTakeDamage( CDOTA_BaseNPC *pAttacker, int iDamage ) {};
	virtual void OnUnitDiedNearby( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller ){};
	virtual const char *GetIntrinsicModifierName( void ){ return NULL; }

private:

	// Abilities.
	bool LoadAbilitiesFile();
	void LoadAbilityData( int nVersion, KeyValues *pKV, CDotaDict *pDict );
	void LoadAbilityDataSpecial( int nVersion, KeyValues *pKV, CDotaDict *pDict );
	void ParseAbilityData();
	fieldtype_t GetFieldType( const char *szFieldTypeName );
	void SetSpecialValue( DOTASpecialAbility_t *pSpecialAbility, int nSlot, const char *pszValue );
	void DumpSpecialAbilities();
	DOTASpecialAbility_t *GetSpecialAbility( const char *szName );
	
protected:

	//HSCRIPT		m_AbilityCalls[ABILITY_FUNCTION_LAST];
		
	// General.
	CNetworkVar( string_t, m_iszAbilityName );
	CNetworkVar( int, m_iLevel );
	CNetworkVar( int, m_iMaxLevel );
	int	m_iAbilityIndex;
	CNetworkVar( int, m_iAbilityType );
	CNetworkVar( int, m_iAbilityBehavior );
	CNetworkVar( int, m_iUnitTargetType );
	CNetworkVar( bool, m_bToggleState );

	// Casting.
	CNetworkVar( int, m_iCastRange );
	string_t m_iszCastRange;
	int m_nCastRanges[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	string_t m_iszCastPoint;
	float m_flCastPoints[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	string_t m_iszCastTime;
	float m_flCastTimes[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	int	m_nCastBehavior;

	// Time.
	float m_flChargedFactor;
	string_t m_iszChargeTime;
	float m_flChargeTimes[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	string_t m_iszChannelTime;
	float m_flChannelTimes[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	CNetworkVar( string_t, m_iszSharedCooldownName );
	CNetworkVar( float, m_flCooldown );
	CNetworkVar( int, m_iCooldownLength );
	string_t m_iszCooldown;
	float m_flCooldowns[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];
	string_t m_iszDuration;
	float m_flDurations[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];

	// Damage.
	string_t m_iszDamage;
	int m_nDamages[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];

	// Cost.
	CNetworkVar( int, m_iManaCost );
	string_t m_iszManaCost;
	int m_nManaCosts[DOTA_DEFAULT_UPGRADE_BASIC_LEVEL_MAX];

	// Specials.
	CUtlVector<DOTASpecialAbility_t> m_SpecialAbilities;
};

CDOTABaseAbility *DOTA_CreateAbility( const char *pScriptName, CBaseEntity *pOwner );

inline CDOTABaseAbility *ToDOTAAbility( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return NULL;

#ifdef _DEBUG
	Assert( dynamic_cast<CDOTABaseAbility*>( pEntity ) != 0 );
#endif
	return dynamic_cast< CDOTABaseAbility* >( pEntity );
}

#endif //DOTA_BASE_ABILITY_H
