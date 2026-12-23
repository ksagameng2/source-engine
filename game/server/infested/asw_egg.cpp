#include "cbase.h"
#include "props.h"
#include "asw_egg.h"
#include "asw_shareddefs.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_fx_shared.h"
#include "asw_parasite.h"
#include "asw_gamerules.h"
#include "asw_mission_manager.h"
#include "asw_util_shared.h"
#include "EntityFlame.h"
#include "te_effect_dispatch.h"
#include "asw_marine_speech.h"
#include "asw_burning.h"
#include "asw_loot_manager.h"
#include "asw_spawner.h"
#include "ai_networkmanager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#define EGG_MODEL "models/props/egg/egg.mdl"
#define EGG_OPEN_ANIM "opening"
#define EGG_CLOSED_ANIM "closed"
#define EGG_CLOSING_ANIM "closing"
#define EGG_JIGGLE_ANIM "jiggle"

#define ASW_EGG_HATCH_DELAY 1.5f
#define ASW_EGG_RESET_DELAY 20.0f
#define ASW_EGG_ANIM_THINK_RATE 0.1f


LINK_ENTITY_TO_CLASS( asw_egg, CASW_Egg );

extern ConVar asw_egg_health_base;
extern ConVar asw_egg_health_growth;
ConVar asw_egg_melee_damage_scale( "asw_egg_melee_damage_scale", "1.0", FCVAR_CHEAT, "Damage scale applied when melee attacking eggs" );
ConVar asw_egg_regeneration_rate( "asw_egg_regeneration_rate", "0.25", FCVAR_CHEAT, "Percentage per second (0.1 = tenth max health per second)" );
ConVar asw_egg_regeneration_delay( "asw_egg_regeneration_delay", "2.5", FCVAR_CHEAT, "Seconds after being hurt before regeneration starts" );
ConVar asw_egg_as_spawner( "asw_egg_as_spawner", "1", FCVAR_CHEAT, "Egg spawns drones." );
ConVar asw_egg_open( "asw_egg_open", "1", FCVAR_CHEAT, "All eggs open when the map loads" );

IMPLEMENT_SERVERCLASS_ST(CASW_Egg, DT_ASW_Egg)
	SendPropBool( SENDINFO( m_bOnFire ) ),
	SendPropFloat( SENDINFO( m_fEggAwake ) ),
	SendPropInt( SENDINFO( m_iHealth ), 16 ),			// Todo: Look into making this unsigned.
	SendPropInt( SENDINFO( m_iMaxHealth ), 16 ),
END_SEND_TABLE()

//---------------------------------------------------------
// Save/Restore
//---------------------------------------------------------
BEGIN_DATADESC( CASW_Egg )
	DEFINE_THINKFUNC( AnimThink ),
	DEFINE_THINKFUNC( SetupParasiteThink ),	
	DEFINE_FUNCTION( EggTouch ),
	DEFINE_KEYFIELD( m_bFixedJumpDirection, FIELD_BOOLEAN, "FixedJumpDir" ),	
	DEFINE_KEYFIELD( m_bSkipEggChatter, FIELD_BOOLEAN, "SkipEggChatter" ),
	DEFINE_KEYFIELD( m_bEmptyEgg, FIELD_BOOLEAN, "EmptyEgg" ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_KEYFIELD( m_bRequiresLosToOpen, FIELD_BOOLEAN, "RequiresLosToOpen" ),

	DEFINE_SPAWNER_KEYFIELD( m_SpawnerParams ),

	DEFINE_FIELD(m_fNextMarineCheckTime, FIELD_TIME),
	DEFINE_FIELD(m_fNextRegenerationTime, FIELD_TIME),
	DEFINE_FIELD(m_bOpen, FIELD_BOOLEAN),
	DEFINE_FIELD(m_bHatched, FIELD_BOOLEAN),
	DEFINE_FIELD(m_fHatchTime, FIELD_TIME),
	DEFINE_FIELD(m_bStoredEggSize, FIELD_BOOLEAN),
	DEFINE_FIELD(m_vecStartSurroundMins, FIELD_VECTOR),
	DEFINE_FIELD(m_vecStartSurroundMaxs, FIELD_VECTOR),
	DEFINE_FIELD(m_bMadeParasiteVisible, FIELD_BOOLEAN),
	DEFINE_FIELD(m_hHatchedCreature, FIELD_EHANDLE),
	DEFINE_FIELD(m_hBurner, FIELD_EHANDLE),
	DEFINE_FIELD(m_fEggAwake, FIELD_FLOAT),
	DEFINE_FIELD(m_bOnFire, FIELD_BOOLEAN),
	DEFINE_FIELD(m_fEggResetTime, FIELD_TIME),
	DEFINE_FIELD(m_fEggCloseTime, FIELD_TIME),

	DEFINE_INPUTFUNC( FIELD_VOID,	"EggOpen",	InputOpen ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"EggHatch",	InputHatch ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"Disable",	InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID,	"Enable",	InputEnable ),

	DEFINE_OUTPUT( m_OnOpened,		"OnEggOpened" ),
	DEFINE_OUTPUT( m_OnHatched,		"OnEggHatched" ),
	DEFINE_OUTPUT( m_OnDestroyed,	"OnEggDestroyed" ),
	DEFINE_OUTPUT( m_OnEggReset,    "OnEggReset" ),
END_DATADESC()

float CASW_Egg::s_fNextSpottedChatterTime = 0;


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
CASW_Egg::CASW_Egg()
{
	m_bOpen = false;
	m_bHatched = false;
	m_bMadeParasiteVisible = false;
	m_hBurner = NULL;
	m_fEggAwake = 0;
	m_hHatchedCreature = NULL;
	m_flEggChatterRadius = 500.0f;
	m_bDoneEggChatter = false;
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
CASW_Egg::~CASW_Egg()
{
	CASW_Parasite *pParasite = GetParasite();
	if ( pParasite )
		pParasite->SetEgg(NULL);
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Spawn( void )
{
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_BBOX );
	//SetSolid( SOLID_VPHYSICS );
	CreateVPhysics();
	SetCollisionGroup( ASW_COLLISION_GROUP_EGG );

	Precache();

	char *szModel;// = (char *)STRING( GetModelName() );
	//if (!szModel || !*szModel)
	{
		szModel = EGG_MODEL;
	}

	SetModel( szModel );
	ResetSequence( LookupSequence( EGG_CLOSED_ANIM ) );
	m_bStoredEggSize = false;	

	BaseClass::Spawn();

	AddEFlags( EFL_NO_DISSOLVE | EFL_NO_MEGAPHYSCANNON_RAGDOLL | EFL_NO_PHYSCANNON_INTERACTION );

	//SetCollisionBounds( Vector(-26,-26,0), Vector(26,26,60));
	SetThink( &CASW_Egg::SetupParasiteThink );
	SetNextThink( gpGlobals->curtime + 0.3f );
	SetTouch( &CASW_Egg::EggTouch );

	AddFlag( FL_AIMTARGET );

	// create our parasite to sit inside and await a hapless marine
	QAngle angParasiteFacing = GetAbsAngles();

	if ( !m_bFixedJumpDirection )
	{
		angParasiteFacing.y = random->RandomInt(0,360);
	}

	m_iszAlienClassName = GetAlienClassName( m_SpawnerParams.nAlienClassNum );

	if ( asw_egg_as_spawner.GetBool() )
	{
		// Create spawner
		CASW_Spawner *pSpawner = static_cast<CASW_Spawner*>( CreateEntityByName( "asw_spawner" ) );
		pSpawner->SetAbsOrigin( GetAbsOrigin() + Vector( 0.0f, 0.0f, 5.0f ) );
		pSpawner->SetAbsAngles( GetAbsAngles() );

		pSpawner->m_SpawnerParams = m_SpawnerParams;
		pSpawner->m_nSpawnerState = CASW_Spawner::SST_WaitForInputs;
		pSpawner->m_hEggSpawner = this;
		pSpawner->m_bSpawnIfMarinesAreNear = true;

		DispatchSpawn( pSpawner );

		m_hSpawner = pSpawner;
	}

	m_takedamage = DAMAGE_YES;
	InitHealth();
	m_fNextMarineCheckTime = gpGlobals->curtime + random->RandomFloat( 5.0f, 10.0f );
}

void CASW_Egg::UpdateOnRemove( void )
{
	CASW_Spawner *pSpawner = m_hSpawner.Get();

	if ( pSpawner )
	{
		pSpawner->SetThink( &CBaseEntity::SUB_Remove );
		pSpawner->SetNextThink( gpGlobals->curtime );
		m_hSpawner = NULL;
	}

	CBaseEntity::UpdateOnRemove();
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::OnDifficultyChanged( int iDifficulty )
{
	InitHealth();
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::InitHealth()
{
	m_iHealth = asw_egg_health_base.GetInt();
	const float flHealthGrowth = asw_egg_health_growth.GetFloat();
	m_iHealth = m_iHealth + m_iHealth * flHealthGrowth * ( ASWGameRules()->GetMissionDifficulty() - 1 );
	SetMaxHealth( m_iHealth );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
bool CASW_Egg::CreateVPhysics()
{
	VPhysicsInitStatic();
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Precache()
{
	char *szModel;// = (char *)STRING( GetModelName() );
	//if (!szModel || !*szModel)
	{
		szModel = EGG_MODEL;
	}

	PrecacheModel(szModel);

	PrecacheModel( "models/swarm/Egg/eggtop7.mdl" );
	PrecacheModel( "models/swarm/Egg/eggtop6.mdl" );
	PrecacheModel( "models/swarm/Egg/eggtop4.mdl" );
	PrecacheModel( "models/swarm/Egg/eggmiddle7.mdl" );
	PrecacheModel( "models/swarm/Egg/eggmiddle6.mdl" );
	PrecacheModel( "models/swarm/Egg/eggmiddle5.mdl" );
	PrecacheModel( "models/swarm/Egg/eggmiddle2.mdl" );
	PrecacheModel( "models/swarm/Egg/eggmiddle4.mdl" );

	PrecacheScriptSound("ASW_Parasite.EggBurst");
	BaseClass::Precache();
	UTIL_PrecacheOther( "asw_parasite" );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
int CASW_Egg::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
int CASW_Egg::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::SetupParasiteThink()
{
	CASW_Parasite *pParasite = GetParasite();

	if ( pParasite && pParasite->IsEffectActive(EF_NODRAW))
	{
		pParasite->RemoveEffects(EF_NODRAW);
		pParasite->SetActivity(ACT_IDLE);
		m_bMadeParasiteVisible = true;
		SetNextThink( gpGlobals->curtime + 0.5f );
		return;
	}

	// if we're done setting up the parasite, turn thinking over to the normal egg processing
	SetThink(&CASW_Egg::AnimThink);
	SetNextThink( gpGlobals->curtime + 0.1f );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::AnimThink( void )
{
	if ( m_bDisabled && ( m_bOpen || m_bHatched ) )
	{
		ResetEgg();
	}

	if ( m_bOpen && !m_bHatched && gpGlobals->curtime >= m_fHatchTime )
	{
		Hatch( NULL );
	}

	if ( !m_bStoredEggSize )
	{
		m_bStoredEggSize = true;
		m_vecStartSurroundMins = CollisionProp()->OBBMins();
		m_vecStartSurroundMaxs = CollisionProp()->OBBMaxs();
		//CollisionProp()->WorldSpaceSurroundingBounds( &m_vecStartSurroundMins, &m_vecStartSurroundMaxs );
		//Msg("Storing %f and %f, %f\n", m_vecStartSurroundMaxs.x, m_vecStartSurroundMaxs.y, m_vecStartSurroundMaxs.z);
	}

	// periodically find the nearest marine and check if we should burst open

	if ( ( !m_bOpen || ( !m_bDoneEggChatter && !m_bSkipEggChatter ) ) && gpGlobals->curtime >= m_fNextMarineCheckTime )
	{

		float flNearestMarineDist = -1;
		CBaseEntity *pNearestMarine = ( m_bRequiresLosToOpen ? UTIL_ASW_NearestLOSMarine( this, WorldSpaceCenter(), flNearestMarineDist ) : UTIL_ASW_NearestMarine( WorldSpaceCenter(), flNearestMarineDist ) );
		if ( !m_bSkipEggChatter && !m_bDoneEggChatter && pNearestMarine && flNearestMarineDist < m_flEggChatterRadius && gpGlobals->curtime > s_fNextSpottedChatterTime )
		{
			CASW_Marine *pSpottedMarine = UTIL_ASW_Marine_Can_Chatter_Spot( this, m_flEggChatterRadius );
			if (pSpottedMarine)
			{
				m_bDoneEggChatter = true;
				pSpottedMarine->GetMarineSpeech()->Chatter( CHATTER_EGGS );
				s_fNextSpottedChatterTime = gpGlobals->curtime + 30.0f;
			}
			else
			{
				s_fNextSpottedChatterTime = gpGlobals->curtime + 1.0f;		
			}
		}

		if ( !m_bOpen && CAI_NetworkManager::NetworksLoaded() )
		{
			if ( asw_egg_open.GetBool() || ( pNearestMarine && flNearestMarineDist <= m_SpawnerParams.flNearDistance ) )	// returns the nearest marine to this point
			{
				Open( pNearestMarine );
			}
		}

		// rethink interval based on how near the marines are
		if ( flNearestMarineDist == -1 || flNearestMarineDist > 4096.0f )
			m_fNextMarineCheckTime = gpGlobals->curtime + 5.0f;
		else if ( flNearestMarineDist > 1024.0f )
			m_fNextMarineCheckTime = gpGlobals->curtime + 2.0f;
		else
			m_fNextMarineCheckTime = gpGlobals->curtime + 1.0f;
	}

	if ( gpGlobals->curtime > m_fNextRegenerationTime )
	{
		// Regenerate health
		if ( GetHealth() < GetMaxHealth() )
		{
			SetHealth( GetHealth() + MAX( 1, GetMaxHealth() * asw_egg_regeneration_rate.GetFloat() * ASW_EGG_ANIM_THINK_RATE ) );
		}
	}

	// fade in the green lines if we're about to wake up
	if ( m_bOpen && !m_bHatched )
	{
		m_fEggAwake = MIN( 1.0f, m_fEggAwake.Get() + gpGlobals->frametime * 3.0f );		
	}
	else
	{
		m_fEggAwake = MAX( 0, m_fEggAwake.Get() - gpGlobals->frametime * 0.5f );		// slow power down

		if ( m_bHatched && gpGlobals->curtime > m_fEggResetTime )
		{
			float marine_distance = -1;
			CBaseEntity *pMarine = UTIL_ASW_NearestMarine( GetAbsOrigin(), marine_distance );
			if ( !asw_egg_as_spawner.GetBool() || ( pMarine && marine_distance > MAX( m_SpawnerParams.flNearDistance, 1400.0f ) ) )
			{
				ResetEgg();
			}
		}

		if ( m_bHatched )
		{
			if ( m_fEggCloseTime == 0.0f )
			{
				if ( IsSequenceFinished() && GetSequence() == LookupSequence( EGG_CLOSING_ANIM ) )
				{
					ResetSequence( LookupSequence( EGG_JIGGLE_ANIM ) );
				}
			}
			else if ( gpGlobals->curtime > m_fEggCloseTime )
			{
				m_fEggCloseTime = 0.0f;
				ResetSequence( LookupSequence( EGG_CLOSING_ANIM ) );
			}
		}
	}

	SetNextThink( gpGlobals->curtime + 0.1f );
	
	StudioFrameAdvance();
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::SpawnCreature( bool bDoParasites, bool bDoNonParasites )
{
	if ( m_bEmptyEgg )
	{
		return;
	}

	const char *pszParasiteClass = STRING( m_iszAlienClassName );

	bool	bIsParasite = ( V_stricmp( pszParasiteClass, "asw_parasite" ) == 0 );
	if ( ( !bIsParasite && bDoParasites ) && ( bIsParasite && !bDoNonParasites ) )
	{
		return;
	}

	CASW_Parasite *pParasite = GetParasite();
	if ( pParasite )
	{	// if we have already spawned a creature and reset, then untie the egg from the previously spawned guy
		pParasite->SetEgg( NULL );
	}

	// spawn a new parasite
	QAngle angParasiteFacing = GetAbsAngles();
	if ( !m_bFixedJumpDirection )
	{
		angParasiteFacing.y = random->RandomInt( 0, 360 );
	}

	if ( pszParasiteClass && pszParasiteClass[0] )
	{
		m_hHatchedCreature = CreateNoSpawn( pszParasiteClass, GetAbsOrigin() + Vector( 0, 0, 30 ), angParasiteFacing, this );
	}

	CBaseEntity		*pAnyParasite = m_hHatchedCreature.Get();
	pParasite = dynamic_cast< CASW_Parasite * >( pAnyParasite );

	if ( pParasite )
	{
		pParasite->IdleInEgg( true );
	}

	if ( pAnyParasite )
	{
		DispatchSpawn( pAnyParasite );
	}

	if ( pParasite )
	{
		pParasite->SetSleepState( AISS_WAITING_FOR_INPUT );
		pParasite->SetEgg( this );
	}
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::ResetEgg()
{
	CASW_Parasite *pParasite = GetParasite();
	if ( pParasite )
	{	// if we have already spawned a creature and reset, then untie the egg from the previously spawned guy
		pParasite->SetEgg( NULL );
	}

	// reset the egg so it can open and hatch again
	m_bOpen = false;
	m_bHatched = false;
	ResetSequence( LookupSequence( EGG_CLOSING_ANIM ) );

	CASW_Spawner *pSpawner = m_hSpawner.Get();
	if ( pSpawner )
	{
		pSpawner->SetSpawnerState( CASW_Spawner::SST_WaitForInputs );
	}

	m_OnEggReset.FireOutput(this, this);
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Open( CBaseEntity* pOther )
{
	if ( m_bDisabled )
	{
		// Can't open while disabled
		return;
	}

	if ( !m_bOpen && !m_bHatched )
	{
		SpawnFragments(EGG_FLAG_TOP);

		m_bOpen = true;

		ResetSequence( LookupSequence( EGG_JIGGLE_ANIM ) );

		CheckEggSize();
		RemoveSolidFlags( FSOLID_NOT_SOLID );		
		//UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,50), Vector(0,0,1), BLOOD_COLOR_GREEN, 4 );
		m_fHatchTime = gpGlobals->curtime + (ASW_EGG_HATCH_DELAY * random->RandomFloat(1.0f, 2.0f));
		m_OnOpened.FireOutput(pOther, this);
		EmitSound("ASW_Parasite.EggBurst");		
	}
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Hatch( CBaseEntity* pOther )
{
	if ( m_bDisabled )
	{
		// Can't hatch while disabled
		return;
	}

	if ( !m_bHatched && m_bOpen )
	{
		SpawnFragments(EGG_FLAG_MIDDLE);

		m_bHatched = true;

		CheckEggSize();
		RemoveSolidFlags( FSOLID_NOT_SOLID );
		// todo: make some green goo spurt out
		//UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,30), Vector(0,0,1), BLOOD_COLOR_GREEN, 4 );
		// todo: spawn the parasite		
		m_OnHatched.FireOutput(pOther, this);
		EmitSound( "ASW_Parasite.EggBurst" );

		if ( asw_egg_as_spawner.GetBool() && IsAlive() )
		{
			CASW_Spawner *pSpawner = m_hSpawner.Get();

			if ( pSpawner )
			{
				pSpawner->SetSpawnerState( CASW_Spawner::SST_Spawning );
			}

			m_fEggResetTime = gpGlobals->curtime + 1.0f;
		}
		else
		{
			ResetSequence( LookupSequence( EGG_OPEN_ANIM ) );

			SpawnCreature( true, true );
			CASW_Alien *pCreature = dynamic_cast< CASW_Alien * >( m_hHatchedCreature.Get() );
			if ( pCreature )
			{
				if ( IsOnFire() )
				{
					CBaseEntity *pBurner = m_hBurner.Get();
					if ( !pBurner )
					{
						pBurner = this;
					}

					pCreature->ASW_Ignite( 10, GetHealth()/15, pBurner );
				}
				CASW_Parasite *pParasite = GetParasite();
				if ( pParasite )
				{
					pParasite->SetJumpFromEgg(true);
					pParasite->IdleInEgg(false);
				}
				pCreature->Wake();
			}

			m_fEggResetTime = gpGlobals->curtime + ASW_EGG_RESET_DELAY * random->RandomFloat(1.0f, 2.0f);
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::EggTouch(CBaseEntity* pOther)
{
	// egg will open if touched by a marine
	CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>(pOther);
	if ( pMarine )
	{
		if ( !m_bOpen )
		{
			Open( pOther );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::InputOpen( inputdata_t &inputdata )
{
	if ( !m_bOpen )
		Open( inputdata.pActivator );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::InputHatch( inputdata_t &inputdata )
{
	if (!m_bHatched)
	{
		m_bOpen = true; 
		Hatch(inputdata.pActivator);
	}
}

void CASW_Egg::InputEnable( inputdata_t &inputdata )
{
	m_bDisabled = false;
}

void CASW_Egg::InputDisable( inputdata_t &inputdata )
{
	m_bDisabled = true;
}


//-----------------------------------------------------------------------------
// Purpose:	check the egg hasn't got any bigger in size, otherwise nearby creatures could get stuck in it
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::CheckEggSize()
{
	Vector vecSurroundMins, vecSurroundMaxs;
	vecSurroundMins = CollisionProp()->OBBMins();
	vecSurroundMaxs = CollisionProp()->OBBMaxs();

	if (vecSurroundMins.x < m_vecStartSurroundMins.x)
		vecSurroundMins.x = m_vecStartSurroundMins.x;
	if (vecSurroundMins.y < m_vecStartSurroundMins.y)
		vecSurroundMins.y = m_vecStartSurroundMins.y;
	if (vecSurroundMins.z < m_vecStartSurroundMins.z)
		vecSurroundMins.z = m_vecStartSurroundMins.z;

	if (vecSurroundMaxs.x > m_vecStartSurroundMaxs.x)
		vecSurroundMaxs.x = m_vecStartSurroundMaxs.x;
	if (vecSurroundMaxs.y > m_vecStartSurroundMaxs.y)
		vecSurroundMaxs.y = m_vecStartSurroundMaxs.y;
	if (vecSurroundMaxs.z > m_vecStartSurroundMaxs.z)
		vecSurroundMaxs.z = m_vecStartSurroundMaxs.z;

	SetCollisionBounds(	vecSurroundMins, vecSurroundMaxs );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::SpawnFragments(int flags)
{
#ifndef ASW_EGG_PHYSICS_GIBS
	//Msg("CASW_Egg::SpawnFragments %d\n", flags);
	// send a client effect to spawn some egg gibs
	CEffectData	data;

	data.m_vOrigin = WorldSpaceCenter();
	data.m_vNormal = vec3_origin;		
	data.m_flScale = 1.0f;	
	data.m_fFlags = flags;
	
	DispatchEffect( "EggGibs", data );
#else
	// spawn our top fragments
	IPhysicsObject *pPhysics = VPhysicsGetObject();
	Vector velocity;
	AngularImpulse angVelocity;
	Vector origin;
	QAngle angles;
	AddSolidFlags( FSOLID_NOT_SOLID );
	if ( pPhysics )
	{
		pPhysics->GetVelocity( &velocity, &angVelocity );
		pPhysics->GetPosition( &origin, &angles );
		pPhysics->RecheckCollisionFilter();
	}
	else
	{
		velocity = GetAbsVelocity();
		QAngleToAngularImpulse( GetLocalAngularVelocity(), angVelocity );			
		origin = GetAbsOrigin();
		angles = GetAbsAngles();
	}
	angVelocity[0] = random->RandomFloat(-256,256);
	angVelocity[1] = random->RandomFloat(-256,256);
	breakablepropparams_t params( origin, angles, velocity, angVelocity );
	params.impactEnergyScale = 0.1f; //m_impactEnergyScale;
	params.defCollisionGroup = GetCollisionGroup();
	if ( params.defCollisionGroup == COLLISION_GROUP_NONE )
	{
		// don't automatically make anything COLLISION_GROUP_NONE or it will
		// collide with debris being ejected by breaking
		params.defCollisionGroup = COLLISION_GROUP_INTERACTIVE;
	}
	// no damage/damage force? set a burst of 100 for some movement
	params.defBurstScale = 100;
	PropBreakableCreateAll( GetModelIndex(), pPhysics, params, this, -1, false );
#endif
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
int CASW_Egg::OnTakeDamage( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo( info );

	// eggs take more damage from melee attacks
	if ( newInfo.GetDamageType() == DMG_SLASH || newInfo.GetDamageType() == DMG_CLUB )
	{
		newInfo.ScaleDamage( asw_egg_melee_damage_scale.GetFloat() );
	}

	int result = BaseClass::OnTakeDamage( newInfo );

	if (result > 0)
	{
		m_fNextRegenerationTime = gpGlobals->curtime + asw_egg_regeneration_delay.GetFloat();

		CASW_Marine* pMarine = dynamic_cast<CASW_Marine*>( newInfo.GetAttacker() );
		if (pMarine)
			pMarine->HurtAlien( this, newInfo );

		if ( newInfo.GetDamageType() & DMG_BURN ||
			 newInfo.GetDamageType() & DMG_BLAST )
		{
			ASW_Ignite( 10.0f, GetHealth()/10, newInfo.GetAttacker() );
		}
	}
	return result;
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Event_Killed( const CTakeDamageInfo &info )
{
	// make the egg shatter in however many stages are left
	//if (m_lifeState == LIFE_DEAD)	// already dead?
		//return;

	if ( !m_bOpen && !m_bHatched )
	{
		SpawnFragments(EGG_FLAG_TOP);	 //  | EGG_FLAG_BOTTOM  |EGG_FLAG_TOP

		m_bOpen = true;
#ifdef ASW_OLD_EGG
		SetModel(EGG_MODEL_OPEN);	
#endif
		CheckEggSize();
		RemoveSolidFlags( FSOLID_NOT_SOLID );
	}
	if (!m_bHatched && m_bOpen)
	{
		SpawnFragments(EGG_FLAG_MIDDLE);  //  | EGG_FLAG_BOTTOM

#ifdef ASW_OLD_EGG
		SetModel(EGG_MODEL_HATCHED);
#endif
		CheckEggSize();
		RemoveSolidFlags( FSOLID_NOT_SOLID );
		// make some green goo spurt out
		// not needed, the gibs have blood now
		//UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,30), Vector(0,0,1), BLOOD_COLOR_GREEN, 4 );
	}
	else
	{
		SpawnFragments(EGG_FLAG_BOTTOM);
		//UTIL_ASW_BloodDrips( GetAbsOrigin()+Vector(0,0,30), Vector(0,0,1), BLOOD_COLOR_GREEN, 4 );
	}
	
	if ( !asw_egg_as_spawner.GetBool() )
	{
		// spawn a non-parasite creature when the egg is destroyed
		SpawnCreature( false, true );
	}

	if ( ASWGameRules() && ASWGameRules()->GetMissionManager() )
	{
		ASWGameRules()->GetMissionManager()->EggKilled( this, info.GetAttacker() );
	}

	CASW_Marine *pMarine = dynamic_cast<CASW_Marine*>(info.GetAttacker());
	if (pMarine && pMarine->GetMarineResource())
	{
		pMarine->GetMarineResource()->m_iEggKills++;
	}
	

	m_OnDestroyed.FireOutput(info.GetInflictor(), this);

	BaseClass::Event_Killed(info);

	ASWLootManager()->SpawnLoot( this, info );

	SetThink(&CASW_Egg::SUB_Remove);
	SetNextThink(gpGlobals->curtime + 0.1f);
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::ParasiteDied(CASW_Parasite* pParasite)
{
	m_hHatchedCreature = NULL;
}

void CASW_Egg::OnAlienSpawn( void )
{
	ResetSequence( LookupSequence( EGG_OPEN_ANIM ) );
	m_fEggCloseTime = gpGlobals->curtime + 1.0f;
}

//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker )
{
	if( IsOnFire() )
		return;

	AddFlag( FL_ONFIRE );
	m_bOnFire = true;
	if ( ASWBurning() )
	{
		ASWBurning()->BurnEntity(this, pAttacker, flFlameLifetime, 1.0f, flBurnDamage );
	}

	m_hBurner = pAttacker;

	m_OnIgnite.FireOutput( this, this );
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
void CASW_Egg::Ignite( float flFlameLifetime, bool bNPCOnly, float flSize, bool bCalledByLevelDesigner )
{
	return;	// use ASW_Ignite instead
}


//-----------------------------------------------------------------------------
// Purpose:	 
// Input  :	
// Output :	
//-----------------------------------------------------------------------------
CASW_Parasite* CASW_Egg::GetParasite()
{
	return dynamic_cast<CASW_Parasite*>(m_hHatchedCreature.Get());
}
