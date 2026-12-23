#include "cbase.h"
#include "dota_npc_hero.h"
#include "dota_base_ability.h"
#include "particle_parse.h"
#include "dota_npc_spawner.h"
#include "dota_modifier_manager.h"
#include "dota_utils.h"
#include "dota_item.h"
#include "coordsize.h"
#include "dota_player_resource.h"
#include "filesystem.h"
#include "dota_dicts.h"
#include "dota_gamerules.h"

#define DOTA_HERO_RESPAWN_THINK_CONTEXT "DOTA_HERO_RESPAWN_THINK_CONTEXT"

//This is the amount of XP people get for killing a hero of this level
int g_iEarlyLevelsXPounty[5] = 
{
	0, // 0
	100, // level 1
	120, // level 2
	160, // level 3
	220 // level 4
};

ConVar dota_experience_deny_melee( "dota_experience_deny_melee", "36", FCVAR_CHEAT );
ConVar dota_experience_deny_ranged( "dota_experience_deny_ranged", "18", FCVAR_CHEAT );

LINK_ENTITY_TO_CLASS( info_player_start_goodguys, CPointEntity );
LINK_ENTITY_TO_CLASS( info_player_start_badguys, CPointEntity );

CDOTAHeroList g_HeroList;

CDOTA_BaseNPC **CDOTAHeroList::AccessHero()
{
	if ( m_hHeroList.Count() )
		return &m_hHeroList[0];

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Distributes XP and gold for kills
//-----------------------------------------------------------------------------
void CDOTAHeroList::DistributeRewardsForKill( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller, bool bHandOfMidas )
{
	CUtlVector < CDOTA_BaseNPC_Hero * > heroespresent;

	float fXPForKill = pVictim->GetXPBounty();
	int   iGoldForKill = pVictim->GetGoldBounty( bHandOfMidas );

	CDOTAPlayer *pVictimPlayer = ToDOTAPlayer( pVictim->GetOwnerEntity() );
	CDOTAPlayer *pKillerPlayer = pKiller ? ToDOTAPlayer( pKiller->GetOwnerEntity() ) : NULL;

	CDOTA_BaseNPC_Hero *pVictimHero = pVictim->IsHero() && pVictimPlayer ?  pVictimPlayer->GetAssignedHero() : NULL;
	CDOTA_BaseNPC_Hero *pKillerHero = pKiller->IsHero() && pKillerPlayer ? pKillerPlayer->GetAssignedHero() : NULL;

	if ( pVictim == pKiller )
	{
		// @TODO: Do something for a suicide
		return;
	}

	bool bDeny = false;

	// First find all heroes nearby
	for ( int i = 0; i < m_hHeroList.Count(); i++ )
	{
		CDOTA_BaseNPC_Hero *pHero = ToDOTABaseNPCHero( m_hHeroList[i] );
		if ( pHero == NULL )
			continue;

		// Don't give dead heroes XP (HACK GENERALIZE THIS! unless they have a bloodstone)
		if ( ( pHero->IsAlive() == false ) && !pHero->HasItemInInventory( "item_bloodstone" ) )
			continue;

		// Don't give teammates XP for my death
		if ( pVictim->GetTeamNumber() == pHero->GetTeamNumber() )
			continue;

		// Don't count heroes that are out of range
		float flDistance = (pVictim->GetAbsOrigin() - pHero->GetAbsOrigin()).Length2DSqr();
		if ( flDistance <= DOTA_DEFAULT_XP_RECEIVE_DISTANCE_SQR )
		{
			heroespresent.AddToTail( pHero );
		}
	}

	 // If the killer isn't a player, and the victim is, and there's only one assist on the kill...
	if ( ( pKillerPlayer == NULL ) && ( pVictimHero != NULL ) && ( pVictimHero->GetNumAttackers() == 1 ) )
	{
		// ...give that lone assist full credit for the kill
		pKillerPlayer = ToDOTAPlayer( pVictimPlayer->GetAssignedHero()->GetAttacker( 0 )->GetOwnerEntity() );
		pKillerHero = pKillerPlayer ? pKillerPlayer->GetAssignedHero() : NULL;
	}
	
	// If we have a player killer, reward them
	if ( pKillerPlayer && pKillerHero)
	{
		// Update streak and kills if they killed a hero
		if ( pVictimHero )
		{
			pKillerHero->IncrementStreak();
			pKillerHero->IncrementKills();
		}

		// Give gold to killer hero
		pKillerHero->ModifyGoldPurse( iGoldForKill );

		// Do messaging events for the kill
		if ( pVictimHero )
		{
			// Victim is a hero, tell everyone about it
			CBroadcastRecipientFilter filterbroadcast;
			SendEventMessage(&filterbroadcast, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), iGoldForKill, pKillerPlayer->GetUserID(), pVictimPlayer->GetUserID() );
		}
		else
		{
			if ( pVictim->IsTower() )
			{
				if ( pKiller->GetTeamNumber() == pVictim->GetTeamNumber() )
				{
					// Send deny message event
					CBroadcastRecipientFilter filterbroadcast;			
					SendEventMessage(&filterbroadcast, MESSAGE_TYPE_TOWERDENY, pVictim->WorldSpaceCenter(), 0, pKillerPlayer->GetUserID() );

				}
				else
				{
					// Give the killing hero the gold bounty and all other heroes on your team 200g
					CBroadcastRecipientFilter filterbroadcast;
					SendEventMessage(&filterbroadcast, MESSAGE_TYPE_TOWERKILL, pVictim->WorldSpaceCenter(), 0, pKillerPlayer->GetUserID() );

					for ( int i = 1; i <= gpGlobals->maxClients; i++ )
					{
						CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_PlayerByIndex( i ) );
						if ( pPlayer != NULL )
						{
							if ( pPlayer == pKillerPlayer )
							{
								CSingleUserRecipientFilter filtersingle( pKillerPlayer );
								SendEventMessage(&filtersingle, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), iGoldForKill );
							}
							else
							{
								pPlayer->ModifyGoldInPurse( 200 );

								CSingleUserRecipientFilter filtersingle( pPlayer );
								SendEventMessage(&filtersingle, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), 200 );
							}
						}
					}
				}
			}
			else
			{
				if ( pKiller->GetTeamNumber() == pVictim->GetTeamNumber() )
				{
					// Send deny message event
					CBroadcastRecipientFilter filterbroadcast;			
					SendEventMessage(&filterbroadcast, MESSAGE_TYPE_DENY, pVictim->WorldSpaceCenter() );

					bDeny = true;
				}
				else
				{
					// Send gold message event to just the killer
					CSingleUserRecipientFilter filtersingle( pKillerPlayer );
					SendEventMessage(&filtersingle, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), iGoldForKill );
				}
			}
		}
	}
	else // No player killer
	{
		// If the victim is a hero, split gold among attackers
		if ( pVictimHero )
		{
			// Victim is a hero, tell everyone about it
			CBroadcastRecipientFilter filterbroadcast;
			SendEventMessage(&filterbroadcast, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), iGoldForKill, 0, pVictimPlayer->GetUserID() );

			for ( int i = 0; i < pVictimHero->GetNumAttackers(); i++ )
			{
				pVictimHero->GetAttacker( i )->ModifyGoldPurse( iGoldForKill / pVictimHero->GetNumAttackers() );
			}
		}

		// If the victim is a tower, split gold among attackers
		if ( pVictim->IsTower() )
		{
			CBroadcastRecipientFilter filterbroadcast;
			SendEventMessage(&filterbroadcast, MESSAGE_TYPE_TOWERKILL, pVictim->WorldSpaceCenter(), pVictim->GetTeamNumber() );

			for ( int i = 1; i <= gpGlobals->maxClients; i++ )
			{
				CDOTAPlayer *pPlayer = ToDOTAPlayer( UTIL_PlayerByIndex( i ) );
				if ( pPlayer != NULL )
				{
					pPlayer->ModifyGoldInPurse( 200 );

					CSingleUserRecipientFilter filtersingle( pPlayer );
					SendEventMessage(&filtersingle, MESSAGE_TYPE_GOLD, pVictim->WorldSpaceCenter(), 200 );
				}
			}
		}
	}

	// If the victim is a hero, give non-killer heroes in range a gold bonus
	if ( pVictimHero )
	{
		for ( int i = 0; i < heroespresent.Count(); i++ )
		{
			if ( heroespresent[i] != pKillerHero )
			{
				heroespresent[i]->ModifyGoldPurse( 30 + 5 * pVictimHero->GetLevel() );

			}
		}
	}

	// Give out assists to attackers that aren't the hero killer
	if ( pVictimHero && pKillerHero )
	{
		for ( int i = 0; i < pVictimHero->GetNumAttackers(); i++ )
		{
			if ( pVictimHero->GetAttacker( i ) != pKillerHero )
			{
				pVictimHero->GetAttacker( i )->IncrementAssists();
			}
		}
	}

	// If we found some heroes then give out XP
	if ( heroespresent.Count() )
	{
		//Divide total XP by the number of heroes
		fXPForKill /= heroespresent.Count();

		//If the victim was a hero then give all heroes a bonus.
		if ( pVictimHero )
		{
			fXPForKill += ((CDOTA_BaseNPC_Hero *)pVictim)->GetLevel() * DOTA_DEFAULT_HERO_XP_BONUS;
		}

		for ( int i = 0; i < heroespresent.Count(); i++ )
		{
			CDOTA_BaseNPC_Hero *pHero = heroespresent[i];

			if ( pHero && pHero->GetOwnerEntity() )
			{
				float fXPToAward = fXPForKill;

				//DENIED!
				//If the creep was denied then we give different XP
				//if the hero is ranged they get less XP.
				if( bDeny )
				{
					if ( pHero->IsRangedAttacker() )
					{
						fXPToAward = dota_experience_deny_ranged.GetInt() / heroespresent.Count();
					}
					else
					{
						fXPToAward = dota_experience_deny_melee.GetInt() / heroespresent.Count();
					}
				}

				//Give out the XP
				pHero->AddExperience( fXPToAward );

				// Let the hero know in case they want to do anything in response
				pHero->OnUnitDiedNearby( pVictim, pKiller );
				
				CSingleUserRecipientFilter filtersingle( (CDOTAPlayer *)pHero->GetOwnerEntity() );
				SendEventMessage( &filtersingle, MESSAGE_TYPE_XP, pVictim->WorldSpaceCenter(), fXPToAward, ((CDOTAPlayer *)pHero->GetOwnerEntity())->GetUserID(), pVictimPlayer? pVictimPlayer->GetUserID() : -1 );
			}
		}
	}
}

BEGIN_DATADESC( CDOTA_BaseNPC_Hero )
	// Attributes.
	DEFINE_KEYFIELD_NOT_SAVED( m_flStrength, FIELD_FLOAT, "AttributeBaseStrength" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flStrengthGain, FIELD_FLOAT, "AttributeStrengthGain" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flAgility, FIELD_FLOAT, "AttributeBaseAgility" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flAgilityGain,	FIELD_FLOAT, "AttributeAgilityGain" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flIntellect, FIELD_FLOAT, "AttributeBaseIntelligence" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_flIntellectGain, FIELD_FLOAT, "AttributeIntelligenceGain" ),
	DEFINE_KEYFIELD_NOT_SAVED( m_iPrimaryAttribute,	FIELD_INTEGER, "AttributePrimary" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CDOTA_BaseNPC_Hero, DT_DOTA_BaseNPC_Hero )
	SendPropInt( SENDINFO(m_iCurrentLevel), 5, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO(m_flCurrentXP), -1, SPROP_NOSCALE),
	SendPropFloat( SENDINFO(m_flNeededXPToLevel), -1, SPROP_NOSCALE),		
	SendPropTime( SENDINFO( m_flRespawnTime ) ),
	SendPropInt( SENDINFO(m_iAbilityPoints), 5, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO(m_flStrengthTotal), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO(m_flAgilityTotal), -1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO(m_flIntellectTotal), -1, SPROP_UNSIGNED ),
END_SEND_TABLE()

BEGIN_ENT_SCRIPTDESC( CDOTA_BaseNPC_Hero, CDOTA_BaseNPC, "npc_dota_hero" )
	DEFINE_SCRIPTFUNC( GetStrength, "" )
	DEFINE_SCRIPTFUNC( GetAgility, "" )
	DEFINE_SCRIPTFUNC( GetIntellect, "" )
	DEFINE_SCRIPTFUNC( ModifyStrength, "" )
	DEFINE_SCRIPTFUNC( ModifyAgility, "" )
	DEFINE_SCRIPTFUNC( ModifyIntellect, "" )
	DEFINE_SCRIPTFUNC( GetRespawnTime, "" )
	DEFINE_SCRIPTFUNC( ModifyGoldPurse, "" )
	DEFINE_SCRIPTFUNC( CalculateStatBonus, "" )
END_SCRIPTDESC()

LINK_ENTITY_TO_CLASS( npc_dota_hero, CDOTA_BaseNPC_Hero );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC_Hero::CDOTA_BaseNPC_Hero()
{
	m_iPrimaryAttribute = 0;
	m_flStrength = 0.0f;
	m_flStrengthGain = 0.0f; 
	m_flIntellect = 0.0f;
	m_flIntellectGain = 0.0f;
	m_flAgility = 0.0f;
	m_flAgilityGain = 0.0f;

	m_iCurrentLevel = 1;
	m_flCurrentXP = 0;
	m_flNeededXPToLevel = DOTA_DEFAULT_XP_EXTRA_STEP;
	m_iAbilityPoints = 1;
	m_bFirstSpawn = false;
	m_flTimeUntilRespawn = 0.0;

	m_iKills = 0;
	m_iDeaths = 0;
	m_iAssists = 0;
	m_iStreak = 0;

	m_fMostRecentDamageTime = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::Spawn( void )
{
	BaseClass::Spawn();

	g_HeroList.AddHeroToList( this );

	CalculateStatBonus();

	SetMaxHealth( m_iStartingMaxHealth + (GetStrength() * DOTA_DEFAULT_HEALTH_GAIN_PER_STRENGTH ) );
	SetMaxMana( m_iStartingMaxMana + (GetIntellect() * DOTA_DEFAULT_MANA_GAIN_PER_INTELLECT ) );	

	SetHealth( GetMaxHealth() );
	SetMana( GetMaxMana() );

	EntityMessageBegin( this, true );
		WRITE_BYTE( DOTA_NPC_CREATE );
		WRITE_SHORT( m_iHealth ); 
	MessageEnd();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::InitialSpawn( void )
{
	// Load data from the hero KeyValues file(s).
	LoadHeroesFile();

	BaseClass::InitialSpawn();
}

void PrecacheParticleFileAndSystems( const char *pParticleSystemFile );
void PrecacheGameSoundsFile( const char *pSoundFile );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::Precache( void )
{
	// Call into the base precache.
	BaseClass::Precache();

	PrecacheScriptSound( "General.Death" );
	PrecacheScriptSound( "General.LevelUp" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_BaseNPC_Hero::GetBaseDamageMin( void )
{
	return ( BaseClass::GetBaseDamageMin() + GetBonusDamageFromPrimaryStat() ) ;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_BaseNPC_Hero::GetBaseDamageMax( void )
{
	return ( BaseClass::GetBaseDamageMax() + GetBonusDamageFromPrimaryStat() ) ;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetPhysicalArmorValue( void )
{
	return BaseClass::GetPhysicalArmorValue() + ((GetAgility() * DOTA_DEFAULT_ARMOR_PER_AGILITY) + 1 );
}

//-----------------------------------------------------------------------------
// Purpose: Heroes get 1:1 attack speed from their agility
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetAttackSpeedModifier( void )
{
	return BaseClass::GetAttackSpeedModifier() + GetAgility() / 100.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Heroes get 1:1 damage from their primary stats
//-----------------------------------------------------------------------------
int	CDOTA_BaseNPC_Hero::GetBonusDamageFromPrimaryStat( void )
{
	int iBonusDamage = 0;

	switch ( m_iPrimaryAttribute )
	{
	case DOTA_ATTRIBUTE_STRENGTH:
	default:
		iBonusDamage = GetStrength();
		break;
	case DOTA_ATTRIBUTE_AGILITY:
		iBonusDamage = GetAgility();
		break;
	case DOTA_ATTRIBUTE_INTELLECT:
		iBonusDamage = GetIntellect();
		break;
	}

	return iBonusDamage;
}

//-----------------------------------------------------------------------------
// Purpose: Notify abilities and items of nearby unit deaths
//-----------------------------------------------------------------------------
 void CDOTA_BaseNPC_Hero::OnUnitDiedNearby( CDOTA_BaseNPC *pVictim, CDOTA_BaseNPC *pKiller )
{
	// Let each ability know a unit died nearby in case they want to do something with that
	for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
	{
		if ( GetAbilityByIndex(i) )
		{
			GetAbilityByIndex(i)->OnUnitDiedNearby( pVictim, pKiller );
		}
	}

	// Let each ability know a unit died nearby in case they want to do something with that
	for ( int i = 0; i < DOTA_ITEM_INVENTORY_SIZE; i++ )
	{
		if ( GetInventory()->GetItemInSlot( i ) )
		{
			GetInventory()->GetItemInSlot( i )->OnUnitDiedNearby( pVictim, pKiller );
		}
	}
}

 //-----------------------------------------------------------------------------
 // Purpose: Notify abilities and items of nearby unit deaths
 //-----------------------------------------------------------------------------
 int CDOTA_BaseNPC_Hero::GetGoldBounty( bool bHandOfMidas )
 {
	 int iBounty = 200;

	if ( GetStreak() >= 3 )
	{
		if ( GetStreak() >= 10 )
		{
			iBounty += 400;
		}
		else
		{
			iBounty += ( GetStreak() - 2 ) * 50;
		}
	}

	return iBounty;
 }

//-----------------------------------------------------------------------------
// Purpose: Recalculate all stats after the hero gains stats
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::CalculateStatBonus( void )
{
	float flPercent = (float)GetHealth() / (float)GetMaxHealth();

	SetMaxHealth( m_iStartingMaxHealth + (GetStrength() * DOTA_DEFAULT_HEALTH_GAIN_PER_STRENGTH ) + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_HEALTH_BONUS ) );
	SetHealth( GetMaxHealth() * flPercent );

	flPercent = GetMana() / GetMaxMana();

	SetMaxMana( m_iStartingMaxMana + (GetIntellect() * DOTA_DEFAULT_MANA_GAIN_PER_INTELLECT ) + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_MANA_BONUS ) );	
	SetMana( GetMaxMana() * flPercent );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::ModifyStrength ( float flNewStrength )
{	
	m_flStrength += flNewStrength; 
	CalculateStatBonus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::ModifyAgility ( float flNewAgility )
{ 
	m_flAgility += flNewAgility; 
	CalculateStatBonus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::ModifyIntellect ( float flNewIntellect ) 
{ 
	m_flIntellect += flNewIntellect; 
	CalculateStatBonus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetStrength( void )
{ 
	m_flStrengthTotal = m_flStrength + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_STATS_STRENGTH_BONUS );

	return m_flStrengthTotal; 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetAgility( void )	
{ 
	m_flAgilityTotal = m_flAgility + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_STATS_AGILITY_BONUS );

	return m_flAgilityTotal; 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetIntellect( void ) 
{ 
	m_flIntellectTotal = m_flIntellect + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_STATS_INTELLECT_BONUS );

	return m_flIntellectTotal; 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetRespawnTime( void )
{
	return	(DOTA_DEFAULT_RESPAWN_TIME_PER_LEVEL * GetLevel()) + GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_RESPAWNTIME );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CDOTA_BaseNPC_Hero::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	// Heroes keep track of other heroes that have damaged them, and when, for assist-tracking
	if ( info.GetAttacker() && info.GetAttacker()->GetOwnerEntity() && info.GetAttacker()->GetOwnerEntity()->IsPlayer() )
	{
		CDOTAPlayer *pAttackingPlayer = ToDOTAPlayer( info.GetAttacker()->GetOwnerEntity() );
		CDOTA_BaseNPC_Hero *pAttackingHero = pAttackingPlayer->GetAssignedHero();

		if ( pAttackingHero != this )
		{
			int iHero = -1;
			for ( int i = 0; i < m_HeroDamageInfoArray.Count(); i++ )
			{
				if ( m_HeroDamageInfoArray[ i ].hOtherHero == pAttackingHero )
				{
					iHero = i;
					break;
				}
			}

			if ( iHero != -1 )
			{
				m_HeroDamageInfoArray[ iHero ].fTime = gpGlobals->curtime;
			}
			else
			{
				sHeroDamageInfo newInfo;
				newInfo.hOtherHero = EHANDLE( pAttackingHero );
				newInfo.fTime = gpGlobals->curtime;

				m_HeroDamageInfoArray.AddToTail( newInfo );
			}
		}
	}

	m_fMostRecentDamageTime = gpGlobals->curtime;

	return BaseClass::OnTakeDamage_Alive( info );
}

int CDOTA_BaseNPC_Hero::GetNumAttackers() 
{ 
	return m_HeroDamageInfoArray.Count(); 
}

CDOTA_BaseNPC_Hero *CDOTA_BaseNPC_Hero::GetAttacker( int iHero ) 
{ 
	return ToDOTABaseNPCHero( m_HeroDamageInfoArray[ iHero ].hOtherHero ); 
}

void CDOTA_BaseNPC_Hero::Think( void )
{
	for ( int i = 0; i < m_HeroDamageInfoArray.Count(); i++ )
	{
		if ( m_HeroDamageInfoArray[ i ].fTime < ( gpGlobals->curtime - 20.0f ) )
		{
			m_HeroDamageInfoArray.Remove( i );
			i--;
		}
	}

	m_flTimeUntilRespawn = MAX( 0.0f, m_flRespawnTime - gpGlobals->curtime );

	BaseClass::Think();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::AddExperience( float flXP )
{
	if ( m_iCurrentLevel == DOTA_DEFAULT_MAX_LEVEL )
		return;

	m_flCurrentXP += flXP;

	if ( m_flCurrentXP >= m_flNeededXPToLevel )
	{
		HeroLevelUp();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Ding!
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::HeroLevelUp( void )
{
	if ( m_iCurrentLevel == DOTA_DEFAULT_MAX_LEVEL )
		return;

	m_iCurrentLevel++;
	m_iAbilityPoints++;

	//Don't fully reset XP to 0. Leave whatever we had extra from leveling up.
	m_flCurrentXP = MAX( m_flCurrentXP - m_flNeededXPToLevel, 0 );

	m_flNeededXPToLevel += DOTA_DEFAULT_XP_EXTRA_STEP;

	DispatchParticleEffect( "hero_levelup", PATTACH_ABSORIGIN_FOLLOW, this );

	if ( GetOwnerEntity() )
	{
		CRecipientFilter filter;
		filter.AddRecipient( ToDOTAPlayer( GetOwnerEntity() ) );

		EmitSound( filter, entindex(), "General.LevelUp");
	}

	ModifyStrength( m_flStrengthGain );
	ModifyAgility( m_flAgilityGain );
	ModifyIntellect( m_flIntellectGain );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CDOTA_BaseNPC_Hero::GetXPBounty( void )
{
	// If we are under level 5 we give XP based on hardcoded values
	if ( GetLevel() < ARRAYSIZE( g_iEarlyLevelsXPounty ) )
	{
		return g_iEarlyLevelsXPounty[GetLevel()];
	}

	return ( GetLevel() - DOTA_DEFAULT_HERO_XP_SUBTRACTION ) * DOTA_DEFAULT_HERO_XP_PER_LEVEL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::DeathComplete( void )
{

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::Event_Killed( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newinfo = info;

	int iDeathCost = MAX( 0, GetLevel() * 30 + GetModifierManager()->GetModifier_Constant_Additive( MODIFIER_PROPERTY_DEATHGOLDCOST ) );
	ModifyGoldPurse( -iDeathCost );

	IncrementDeaths();

	float flReincarnateTime = GetModifierManager()->GetModifier_Constant_Highest( MODIFIER_PROPERTY_REINCARNATION );
	float flRespawnTime = GetRespawnTime();
	m_vRespawnPosition = vec3_origin;

	if ( flReincarnateTime > 0.0f )
	{
		flRespawnTime = flReincarnateTime;
		newinfo.SetDamageCustom( DOTA_DMG_REINCARNATE );
		m_vRespawnPosition = GetAbsOrigin();
	}

	// Let each ability know their unit died in case they want to do something with that
	for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
	{
		if ( GetAbilityByIndex(i) )
		{
			GetAbilityByIndex(i)->OnOwnerDied();
		}
	}

	// Let each ability know their unit died in case they want to do something with that
	for ( int i = 0; i < DOTA_ITEM_INVENTORY_SIZE; i++ )
	{
		if ( GetInventory()->GetItemInSlot( i ) )
		{
			GetInventory()->GetItemInSlot( i )->OnOwnerDied();
		}
	}


	BaseClass::Event_Killed( newinfo );

	m_flRespawnTime = gpGlobals->curtime + flRespawnTime;

	ClearStreak();

	SetContextThink( &CDOTA_BaseNPC_Hero::RespawnHero, m_flRespawnTime , DOTA_HERO_RESPAWN_THINK_CONTEXT );

	EmitSound( "General.Death" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::RespawnHero( void )
{
	m_fFlags = 0;
	Spawn();

	SetMana( MIN ( GetMaxMana(), 200 ) );

	if ( m_vRespawnPosition == vec3_origin )
	{
		const char *spawnname = "info_player_start_goodguys";

		if ( GetTeamNumber() == DOTA_TEAM_BADGUYS )
		{
			spawnname = "info_player_start_badguys";
		}

		CBaseEntity *pSpot = gEntList.FindEntityByClassname( NULL, spawnname );

		if ( pSpot )
		{
			Vector vNewPosition;
			if ( FindClearSpaceForUnitAroundEntity( pSpot, this, vNewPosition ) )
			{
				Teleport( &vNewPosition, &pSpot->GetAbsAngles(), &vec3_origin );
			}
		}
	}
	else
	{
		Vector vNewPosition;
		if ( FindClearSpaceForUnit( this, m_vRespawnPosition, vNewPosition ) )
		{
			Teleport( &vNewPosition, &GetAbsAngles(), &vec3_origin );
		}
	}
	

	for ( int i = 0; i < DOTA_DEFAULT_MAX_NUMBER_ABILITIES; i++ )
	{
		if ( GetAbilityByIndex(i) )
		{
			GetAbilityByIndex(i)->OwnerRespawned();
		}
	}

	for ( int i = 0; i < DOTA_ITEM_INVENTORY_SIZE; i++ )
	{
		if ( GetInventory()->GetItemInSlot(i) )
		{
			GetInventory()->GetItemInSlot(i)->OwnerRespawned();
		}
	}

	CalculateStatBonus();

	SetContextThink( NULL, 0, DOTA_HERO_RESPAWN_THINK_CONTEXT );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDOTA_BaseNPC_Hero::GetHealthRegen( void )
{
	return BaseClass::GetHealthRegen() + GetStrength() * DOTA_DEFAULT_REGEN_PER_STRENGTH;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::UpgradeAbility( CDOTABaseAbility *pAbility )
{
	Assert( pAbility );
	Assert( m_iAbilityPoints > 0 );

	pAbility->UpgradeAbility();
	m_iAbilityPoints--;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::ModifyGoldPurse( int iGold )
{
	CDOTAPlayer *pPlayer = ToDOTAPlayer( GetOwnerEntity() );

	if ( pPlayer )
	{
		pPlayer->ModifyGoldInPurse( iGold );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::LostModifier( CDOTA_Buff *pBuff )
{
	BaseClass::LostModifier( pBuff );

	CalculateStatBonus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::GainedModifier( CDOTA_Buff *pBuff )
{
	BaseClass::GainedModifier( pBuff );

	CalculateStatBonus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_BaseNPC *DOTA_Hero_Spawn( const char *pszScriptName, CDOTAPlayer *pPlayer )
{
	CDOTA_BaseNPC *pDOTANPC = static_cast< CDOTA_BaseNPC * >( CreateEntityByName( pszScriptName ) );

	if ( pDOTANPC )
	{
		const char *spawnname = "info_player_start_goodguys";

		if ( pPlayer->GetTeamNumber() == DOTA_TEAM_BADGUYS )
		{
			spawnname = "info_player_start_badguys";
		}

		char filename[ 512 ];
		//Q_strncpy( filename, pszScriptName, sizeof( filename ) );
		Q_StripExtension( pszScriptName, filename, sizeof( filename ) );

		// Strip out the unit name.
		char szUnitName[256];
		char *pszUnitNameStart = V_stristr( filename, "npc_" );
		V_strncpy( szUnitName, pszUnitNameStart, 256 );
	
		pDOTANPC->ChangeTeam( pPlayer->GetTeamNumber() );
		pDOTANPC->SetUnitName( szUnitName );

		pPlayer->SetAssignedHero( pDOTANPC );

		pDOTANPC->SetOwnerEntity( pPlayer );
		pDOTANPC->ResetPlayerControls();
		pDOTANPC->SetControllableByPlayer( pPlayer->entindex() );

		DispatchSpawn( pDOTANPC );

		pPlayer->UpdateBotExistence();

		Vector vSpawnPosition;
		FindClearSpaceForUnitAroundEntity( gEntList.FindEntityByClassname( NULL, spawnname ), pDOTANPC, vSpawnPosition );

		pDOTANPC->SetAbsOrigin( vSpawnPosition );
		g_pDOTAPlayerResource->SetSelectedHero( pPlayer->entindex(), szUnitName );

		IGameEvent * event = gameeventmanager->CreateEvent( "dota_player_pick_hero" );
		if ( event )
		{
			event->SetInt( "player", pPlayer->entindex() );
			event->SetInt( "heroindex", pDOTANPC->entindex() );
			event->SetString( "hero", filename );

			gameeventmanager->FireEvent( event );
		}
	}

	return pDOTANPC;
}

int CDOTA_BaseNPC_Hero::DrawDebugTextOverlays(void) 
{
	int text_offset = BaseClass::DrawDebugTextOverlays();

	if (m_debugOverlays & OVERLAY_TEXT_BIT) 
	{
		char tempstr[512];
		int r = 255;
		int g = 255;
		int b = 255;

		Q_snprintf(tempstr, sizeof(tempstr),"Strength: %f - Agility: %f - Intellect: %f\n", GetStrength(), GetAgility(), GetIntellect());
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;

		Q_snprintf(tempstr, sizeof(tempstr),"Hero Level: %d", GetLevel());
		EntityText( text_offset, tempstr, 0,r,g,b);	
		text_offset++;
	}
	return text_offset;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CDOTA_BaseNPC_Hero::LoadHeroesFile()
{
	// Create a key values buffer and load the heroes file.
	KeyValues *pKV = DOTAGameRules()->GetHeroesKeyValues();
	if ( !pKV )
		return false;

	// Debug.
	DevMsg( 2, "Loading hero...%s\n", GetUnitName() );

	// Get the file version.
	int nVersion = pKV->GetInt( "Version", 0 );

	// Load the base hero data.
	LoadNPCData( nVersion, pKV->FindKey( "npc_dota_hero_base" ), NULL );

	// Load the specific hero data.
//	CDotaDict *pDict = DotaDictMgr()->CreateDictionary( GetUnitName() );
	CDotaDict *pDict = NULL;
	LoadNPCData( nVersion, pKV->FindKey( GetUnitName() ), pDict );

	// Successful.
	DevMsg( 2, "...done!\n" );
	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
// Input  : nVersion - 
//			*pKV - 
//			*pDict - 
// Output : Returns true on success, false on failure
//-----------------------------------------------------------------------------
void CDOTA_BaseNPC_Hero::LoadNPCData( int nVersion, KeyValues *pKV, CDotaDict *pDict )
{
	// Check the version.
	if ( nVersion != DOTA_HERO_HEROES_FILE_VERSION )
	{
		Warning( "Failed to load %s, incorrect version number(%n != %n)!\n", DOTA_HERO_HEROES_FILE, nVersion, DOTA_HERO_HEROES_FILE_VERSION );
		return;
	}

	// Load the shared NPC and hero data.
	BaseClass::LoadNPCData( nVersion, pKV, pDict );
}
