//===== Copyright c 1996-2009, Valve Corporation, All rights reserved. =====//
//
//  Purpose: 
//
//==========================================================================//

#include "cbase.h"
#include "ai_playerally.h"
#include "player_pickup.h"
#include "weapon_physcannon.h"
#include "inforemarkable.h"
#include "choreoscene.h"
#include "choreoevent.h"
#include "sceneentity.h"		

#include "explode.h"
#include "props_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// ConVars
ConVar sv_personality_core_pca_pitch( "sv_personality_core_pca_pitch", "180", FCVAR_NONE, "Pitch value for personality core perferred carry angles." );
ConVar sv_personality_core_pca_yaw( "sv_personality_core_pca_yaw", "-90", FCVAR_NONE, "Yaw value for personality core perferred carry angles." );
ConVar sv_personality_core_pca_roll( "sv_personality_core_pca_roll", "195", FCVAR_NONE, "Roll value for personality core perferred carry angles." );

// Model
#define MODEL_PERSONALITY_CORE		"models/npcs/personality_sphere/personality_sphere.mdl"
#define MODEL_PERSONALITY_CORE_ALT	"models/npcs/personality_sphere/personality_sphere_skins.mdl"
#define SCENE_ATTACH  "scenes/npc/sp_proto_sphere/sphere_plug_attach.vcd"
#define SCENE_LOCK  "scenes/npc/sp_proto_sphere/sphere_plug_lock.vcd"

#define PERSONALITY_CORE_EYE_ATTACHMENT  "eyes"

#define IDLE_ATTACHED  "sphere_plug_idle_neutral"

// Concepts
#define TLK_HELD_PHYSICS_IMPACT		"TLK_HELD_PHYSICS_IMPACT"
#define TLK_PHYSICS_IMPACT			"TLK_PHYSICS_IMPACT"
#define TLK_PLAYER_PICKUP			"TLK_PLAYER_PICKUP"
#define TLK_PLAYER_THROW			"TLK_PLAYER_THROW"
#define TLK_PLAYER_DROP				"TLK_PLAYER_DROP"
#define TLK_PORTALED				"TLK_PORTALED"
#define TLK_FIZZLED					"TLK_FIZZLED"
#define TLK_BURNED					"TLK_BURNED"

// AI Enums
enum
{
	SCHED_PERSONALITY_CORE_ = LAST_SHARED_SCHEDULE,
	LAST_PERSONALITY_CORE_SCHEDULE,
};

enum 
{
	TASK_PERSONALITY_CORE_ = LAST_SHARED_TASK,
	LAST_PERSONALITY_CORE_TASK,
};

enum
{
	COND_PERSONALITY_CORE_ = LAST_SHARED_CONDITION,
	LAST_PERSONALITY_CORE_CONDITION
};

//-----------------------------------------------------------------------------
//
// Aperture Science Personality Core
//
//-----------------------------------------------------------------------------

enum CoreType_e
{
	CORETYPE_CURIOUS,
	CORETYPE_AGGRESSIVE,
	CORETYPE_CRAZY,
	CORETYPE_RICHARD,
	CORETYPE_AQUARIUM,
	CORETYPE_NONE,
	
	NUM_CORETYPES,
};

class CNPC_PersonalityCore : public CAI_PlayerAlly, public CDefaultPlayerPickupVPhysics
{
public:
	DECLARE_CLASS( CNPC_PersonalityCore, CAI_PlayerAlly  );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	~CNPC_PersonalityCore(void);

	virtual void	Precache( void );
	virtual void	Spawn( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual bool	ShouldSavePhysics()	{ return true; }
	
	void			EnableMotion( void );
	void			InputEnableMotion( inputdata_t &inputdata );
	void			InputDisableMotion( inputdata_t &inputdata );

	void			InputEnableFlashlight( inputdata_t &inputdata );
	void			InputDisableFlashlight( inputdata_t &inputdata );

	void			InputEnablePickup( inputdata_t &inputdata );
	void			InputDisablePickup( inputdata_t &inputdata );
	void			InputForcePickup( inputdata_t &inputdata );

	void			InputPlayLock( inputdata_t &inputdata );
	void			InputPlayAttach( inputdata_t &inputdata );
	void			InputPlayDetach( inputdata_t &inputdata );

	void			InputSetIdleSequence( inputdata_t &inputdata );
	void			InputClearIdleSequence( inputdata_t &inputdata );

	void			InputExplode( inputdata_t &inputdata );
	void			InputClearParent( inputdata_t &inputdata );

	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo );
	virtual int		SelectSchedule( void );
	
	virtual bool	ShouldIgnite( const CTakeDamageInfo &info );
	virtual bool	ShouldPlayIdleSound( void );
	virtual void	IdleSound( void );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual int		TranslateSchedule( int scheduleType );
	virtual void	GatherConditions( void );
	virtual void	OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason );
	virtual void	OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t reason );
	virtual void	OnFizzled( void );
	virtual bool	CreateVPhysics( void );
	virtual int		ObjectCaps( void ) { return (BaseClass::ObjectCaps() | (FCAP_IMPULSE_USE|FCAP_USE_IN_RADIUS)); }
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual QAngle	PreferredCarryAngles( void );
	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer ) { return true; }
	virtual void	ModifyOrAppendCriteria( AI_CriteriaSet& set );
	virtual CAI_Expresser *CreateExpresser( void )
	{
		CAI_Expresser* expresser = new CAI_ExpresserWithFollowup(this);
		expresser->Connect( this );
		return expresser;
	}

	void			NotifySystemEvent(CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params );

	virtual bool	IsOkToSpeakInResponseToPlayer();

	virtual bool	StartSceneEvent( CSceneEventInfo *info, CChoreoScene *scene, CChoreoEvent *event, CChoreoActor *actor, CBaseEntity *pTarget );
	virtual void	PrescheduleThink( void );

protected:

	virtual bool TestRemarkingUpon( CInfoRemarkable * pRemarkable );
	bool			IsBeingHeldByPlayer( void );
	const char		*GetCoreTypeName( void );
	float			GetPlayerSpeed( void );
	CBasePlayer*	GetFirstPlayer( void );
	const char*		GetPlayerHeldEntityName( void );
	
	float			m_flNextIdleSoundTime;
	float			m_flLastPhysicsImpactTime;
	bool			m_bHasBeenPickedUp;
	bool			m_bPickupEnabled;
	bool			m_bAttached;
	bool			m_bUseAltModel;

	COutputEvent	m_OnPlayerPickup;
	COutputEvent	m_OnPlayerDrop;

	float			m_flAnimResetTime;

	int				m_iIdleOverrideSequence;

	CNetworkVar( bool, m_bFlashlightEnabled );

	EHANDLE			m_hProjectedTexture;

	DEFINE_CUSTOM_AI;
};

//-----------------------------------------------------------------------------
// Save/load 
//-----------------------------------------------------------------------------
BEGIN_DATADESC( CNPC_PersonalityCore )
	
	DEFINE_FIELD( m_flNextIdleSoundTime,		FIELD_TIME ),
	DEFINE_FIELD( m_flLastPhysicsImpactTime,	FIELD_FLOAT ),
	DEFINE_FIELD( m_flAnimResetTime,			FIELD_FLOAT ),
	DEFINE_FIELD( m_bHasBeenPickedUp,			FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bPickupEnabled,				FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_bAttached,					FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_bFlashlightEnabled,			FIELD_BOOLEAN ),	
	DEFINE_FIELD( m_iIdleOverrideSequence,		FIELD_INTEGER ),

	DEFINE_FIELD( m_hProjectedTexture,	FIELD_EHANDLE ),

	DEFINE_KEYFIELD( m_bUseAltModel, FIELD_BOOLEAN, "altmodel" ),

	DEFINE_OUTPUT( m_OnPlayerPickup, "OnPlayerPickup" ),
	DEFINE_OUTPUT( m_OnPlayerDrop, "OnPlayerDrop" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "EnableMotion", InputEnableMotion ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableMotion", InputDisableMotion ),

	DEFINE_INPUTFUNC( FIELD_VOID, "EnableFlashlight", InputEnableFlashlight ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableFlashlight", InputDisableFlashlight ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ForcePickup", InputForcePickup ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnablePickup", InputEnablePickup ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisablePickup", InputDisablePickup ),

	DEFINE_INPUTFUNC( FIELD_VOID, "PlayLock", InputPlayLock ),
	DEFINE_INPUTFUNC( FIELD_VOID, "PlayAttach", InputPlayAttach ),
	DEFINE_INPUTFUNC( FIELD_VOID, "PlayDetach", InputPlayDetach ),

	DEFINE_INPUTFUNC( FIELD_STRING, "SetIdleSequence", InputSetIdleSequence ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ClearIdleSequence", InputClearIdleSequence ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Explode", InputExplode ),

	DEFINE_INPUTFUNC( FIELD_VOID, "ClearParent", InputClearParent ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_personality_core, CNPC_PersonalityCore );

IMPLEMENT_SERVERCLASS_ST( CNPC_PersonalityCore, DT_NPC_Personality_Core )
	SendPropBool( SENDINFO( m_bFlashlightEnabled ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CNPC_PersonalityCore::~CNPC_PersonalityCore()
{

	if (m_hProjectedTexture)
	{
		UTIL_Remove( m_hProjectedTexture );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::Precache( void )
{
	if ( m_bUseAltModel == false )
		PrecacheModel( MODEL_PERSONALITY_CORE );
	else
		PrecacheModel( MODEL_PERSONALITY_CORE_ALT );

	PrecacheInstancedScene( SCENE_ATTACH );
	
	PrecacheParticleSystem( "flashlight_thirdperson" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::Spawn( void )
{
	Precache();

	CapabilitiesClear();
	if ( m_bUseAltModel == false )
		SetModel( MODEL_PERSONALITY_CORE );
	else
		SetModel( MODEL_PERSONALITY_CORE_ALT );
	SetHullType( HULL_SMALL_CENTERED );
	SetHullSizeNormal();
	
	SetDefaultEyeOffset();
	
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetCollisionGroup( COLLISION_GROUP_NONE );

	SetMoveType( MOVETYPE_VPHYSICS );

	AddFlag( FL_UNPAINTABLE );

	CapabilitiesAdd(  /*bits_CAP_TURN_HEAD |*/ bits_CAP_ANIMATEDFACE );

	m_NPCState = NPC_STATE_NONE;
	m_takedamage	= DAMAGE_EVENTS_ONLY;

	SetHealth( 250 );
	SetBloodColor( DONT_BLEED );

	m_flFieldOfView = VIEW_FIELD_FULL;

	EnableRemarkables(true);

	NPCInit();

	BaseClass::Spawn();

	// Internal data
	m_flLastPhysicsImpactTime = 0.0f;
	m_flAnimResetTime = 0.f;
	m_bHasBeenPickedUp = false;
	m_bPickupEnabled = true;
	m_bAttached = false;
	m_iIdleOverrideSequence = -1;
	m_bFlashlightEnabled = false;

	if ( m_bUseAltModel == false )
	{
		// create new flashlights and turn it on.
		int iAttachmentIndex = LookupAttachment( PERSONALITY_CORE_EYE_ATTACHMENT );

		Vector vecAttachOrigin;
		QAngle vecAttachAngles;
		GetAttachment( iAttachmentIndex, vecAttachOrigin, vecAttachAngles );

		variant_t emptyVariant;
		{
			m_hProjectedTexture = CreateEntityByName( "env_projectedtexture" );

			m_hProjectedTexture->KeyValue("lightfov", "85.0f" );
			m_hProjectedTexture->KeyValue("enableshadows", "1" );
			m_hProjectedTexture->KeyValue("texturename", "effects/flashlight001_improved" );
			m_hProjectedTexture->AddSpawnFlags( 2 );

			DispatchSpawn( m_hProjectedTexture );

			m_hProjectedTexture->SetAbsAngles( vecAttachAngles );
			m_hProjectedTexture->SetAbsOrigin( vecAttachOrigin );
			m_hProjectedTexture->SetParent( this, iAttachmentIndex );	

			m_hProjectedTexture->AcceptInput( "TurnOff", this, this, emptyVariant, 0 );
		}
	}

	// if we are parented then we should make ourselves not solid
	if( GetParent() )	
	{
		AddSolidFlags( FSOLID_NOT_SOLID );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::CreateVPhysics( void )
{
	VPhysicsDestroyObject();
	RemoveSolidFlags( FSOLID_NOT_SOLID );
	SetSolid( SOLID_BBOX );

	//Setup the physics controller on the roller
	IPhysicsObject *pPhysicsObject = VPhysicsInitNormal( SOLID_VPHYSICS, GetSolidFlags() , false );
	if ( pPhysicsObject == NULL )
		return false;

	// HACK!
	pPhysicsObject->SetMass( 75.0f );

	SetMoveType( MOVETYPE_VPHYSICS );
	
	return true;
}

// TEMP: This can go away once we're settled on these values.
QAngle CNPC_PersonalityCore::PreferredCarryAngles( void )
{ 
	return QAngle( sv_personality_core_pca_pitch.GetFloat(), 
					sv_personality_core_pca_yaw.GetFloat(),
					sv_personality_core_pca_roll.GetFloat() ); 
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::StartSceneEvent( CSceneEventInfo *info, CChoreoScene *scene, CChoreoEvent *event, CChoreoActor *actor, CBaseEntity *pTarget )
{
	switch ( event->GetType() )
	{
	case CChoreoEvent::SEQUENCE:
		// Get the sequence.
		info->m_nSequence = LookupSequence( event->GetParameters() );
		if ( info->m_nSequence < 0 )
		{
			return false;
		}		
		SetIdealSequence( info->m_nSequence, true );
		
		m_flAnimResetTime = MAX( m_flAnimResetTime, gpGlobals->curtime + (event->GetEndTime() - scene->GetTime()) );
		return true;
	default:
		return BaseClass::StartSceneEvent( info, scene, event, actor, pTarget );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::PrescheduleThink()
{
	if ( gpGlobals->curtime > m_flAnimResetTime && m_flAnimResetTime != 0.f )
	{
		if ( m_iIdleOverrideSequence > -1 )
		{
			SetIdealSequence( m_iIdleOverrideSequence );
		}
		else if ( m_bAttached )
		{
			SetIdealSequence( LookupSequence( IDLE_ATTACHED ) );
		}		
		else
		{
			SetIdealActivity( ACT_IDLE );
		}
		SetCycle( 0 );
		m_flAnimResetTime = 0.f;
	}
	BaseClass::PrescheduleThink();
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
bool CNPC_PersonalityCore::IsOkToSpeakInResponseToPlayer( void )
{
	return IsOkToSpeak( SPEECH_PRIORITY, true );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::StartTask( const Task_t *pTask )
{
	/*
	switch ( pTask->iTask )
	{
	default:
		BaseClass::StartTask( pTask );
		break;
	}
	*/
}

//---------------------------------------------------------
//---------------------------------------------------------

void CNPC_PersonalityCore::RunTask( const Task_t *pTask )
{
	/*
	switch( pTask->iTask )
	{
	default:
		BaseClass::RunTask( pTask );
		break;

	}
	*/
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputForcePickup( inputdata_t &inputdata )
{
	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	if ( pPlayer )
	{
		SetParent( NULL );
		CreateVPhysics();
		pPlayer->PickupObject( this );
	}	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputEnablePickup( inputdata_t &inputdata )
{
	m_bPickupEnabled = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputDisablePickup( inputdata_t &inputdata )
{
	m_bPickupEnabled = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputPlayLock( inputdata_t &inputdata )
{
	InstancedScriptedScene( NULL, SCENE_LOCK );
	AddSolidFlags( FSOLID_NOT_SOLID );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputPlayAttach( inputdata_t &inputdata )
{
	InstancedScriptedScene( NULL, SCENE_ATTACH );
	m_bAttached = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputPlayDetach( inputdata_t &inputdata )
{
	// InstancedScriptedScene( NULL, SCENE_DETACH );
	m_bAttached = false;
	m_flAnimResetTime = -1;
	RemoveSolidFlags( FSOLID_NOT_SOLID );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputSetIdleSequence( inputdata_t &inputdata )
{
	m_iIdleOverrideSequence = LookupSequence( inputdata.value.String() );
	m_flAnimResetTime = -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputClearIdleSequence( inputdata_t &inputdata )
{
	m_iIdleOverrideSequence = -1;
	m_flAnimResetTime = -1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputExplode( inputdata_t &inputdata )
{
	// Explode and shoot out some metal bits
	ExplosionCreate( WorldSpaceCenter(), vec3_angle, this, 100, 500.0f, 
		SF_ENVEXPLOSION_NODAMAGE | SF_ENVEXPLOSION_NOSPARKS | SF_ENVEXPLOSION_NODLIGHTS	|
		SF_ENVEXPLOSION_NOSMOKE  | SF_ENVEXPLOSION_NOFIREBALLSMOKE, 0 );

	UTIL_ScreenShake( WorldSpaceCenter(), 10.0, 150.0, 1.0, 750.0f, SHAKE_START );

	CPVSFilter filter( WorldSpaceCenter() );
	Vector gibVelocity = RandomVector(-15,15);
	int iModelIndex = modelinfo->GetModelIndex( g_PropDataSystem.GetRandomChunkModel( "MetalChunks" ) );	
	for ( int i = 0; i < 12; i++ )
	{
		te->BreakModel( filter, 0.0, WorldSpaceCenter(), vec3_angle, Vector(16,16,72), gibVelocity, iModelIndex, 400, 1, 2.5, BREAK_METAL );
	}

//	AddEffects( EF_NODRAW );
//	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.1f );

	return;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputClearParent( inputdata_t &inputdata )
{
	CBaseEntity::InputClearParent( inputdata );
	RemoveSolidFlags( FSOLID_NOT_SOLID );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputEnableMotion( inputdata_t &inputdata )
{
	EnableMotion();
	CreateVPhysics();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::EnableMotion()
{
	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	if ( pPhysicsObject != NULL )
	{	
		pPhysicsObject->EnableMotion( true );
		pPhysicsObject->Wake();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Disable any physics motion or collision response
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputDisableMotion( inputdata_t &inputdata )
{
	IPhysicsObject *pPhysicsObject = VPhysicsGetObject();
	if ( pPhysicsObject != NULL )
	{
		pPhysicsObject->EnableMotion( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputEnableFlashlight( inputdata_t &inputdata )
{
	variant_t emptyVariant;

	if (m_hProjectedTexture)
	{
		m_hProjectedTexture->AcceptInput( "TurnOn", this, this, emptyVariant, 0 );
		m_bFlashlightEnabled = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::InputDisableFlashlight( inputdata_t &inputdata )
{
	variant_t emptyVariant;
	if (m_hProjectedTexture)
	{
		m_hProjectedTexture->AcceptInput( "TurnOff", this, this, emptyVariant, 0 );
	}
	m_bFlashlightEnabled = false;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CNPC_PersonalityCore::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if( ( inputInfo.GetDamageType() ) & DMG_BURN )
	{
		Speak( TLK_BURNED );
	}
	
	bool bTookDamage = true;
	return bTookDamage;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CNPC_PersonalityCore::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
// Purpose: damage has been done. Should the zombie ignite?
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::ShouldIgnite( const CTakeDamageInfo &info )
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::ShouldPlayIdleSound( void )
{
	if ( ( m_NPCState == NPC_STATE_IDLE || m_NPCState == NPC_STATE_ALERT ) &&
		 ( m_flNextIdleSoundTime < gpGlobals->curtime ) && !HasSpawnFlags(SF_NPC_GAG) )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::IdleSound( void )
{
	Speak( TLK_IDLE );
	
	// FIXME: We'll need a different heuristic for this
	m_flNextIdleSoundTime = gpGlobals->curtime + 0.1f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int	CNPC_PersonalityCore::TranslateSchedule( int scheduleType )
{
	/*
	switch( scheduleType )
	{
	}
	*/

	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::GatherConditions( void )
{
	BaseClass::GatherConditions();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( m_bPickupEnabled )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pActivator );
		if ( pPlayer )
		{
			SetParent( NULL );
			CreateVPhysics();
			pPlayer->PickupObject( this );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason )
{
	if ( reason == PICKED_UP_BY_PLAYER )
	{
		Speak( TLK_PLAYER_PICKUP );
		m_bHasBeenPickedUp = true;
		
		// Tell the map we've been picked up
		m_OnPlayerPickup.FireOutput( pPhysGunUser, this );
	}

	CDefaultPlayerPickupVPhysics::OnPhysGunPickup( pPhysGunUser, reason );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t reason )
{
	if ( reason == DROPPED_BY_PLAYER )
	{
		Speak( TLK_PLAYER_DROP );
	}
	else if ( reason == THROWN_BY_PLAYER )
	{
		Speak( TLK_PLAYER_THROW );
	}

	m_OnPlayerDrop.FireOutput( pPhysGunUser, this );
	CDefaultPlayerPickupVPhysics::OnPhysGunDrop( pPhysGunUser, reason );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::OnFizzled( void )
{
	Speak( TLK_FIZZLED );
	BaseClass::OnFizzled();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::IsBeingHeldByPlayer( void )
{
	// Test all clients
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == NULL )
			continue;

		// See if they're holding us
		if ( GetPlayerHeldEntity( pPlayer ) == this )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBasePlayer* CNPC_PersonalityCore::GetFirstPlayer( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == NULL )
			continue;

		return pPlayer;
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CNPC_PersonalityCore::GetPlayerSpeed( void )
{
	CBasePlayer *pPlayer = GetFirstPlayer();
	if ( pPlayer )
	{
		return pPlayer->GetAbsVelocity().Length();
	}

	return 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char* CNPC_PersonalityCore::GetPlayerHeldEntityName( void )
{
	static const char *pDefaultHeldItemName = "None";
	
	CBasePlayer *pPlayer = GetFirstPlayer();
	if ( pPlayer )
	{
		CBaseEntity* heldItem = GetPlayerHeldEntity( pPlayer );
		if ( heldItem )
		{
			return heldItem->GetClassname();
		}
	}

	return pDefaultHeldItemName;
}

const float MIN_PHYS_IMPACT_THRESHOLD = 100.0f;
const float PHYS_IMPACT_REFIRE_TIME	= 0.1f;

//-----------------------------------------------------------------------------
// We hit something, try and talk about it.
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::VPhysicsCollision( int index, gamevcollisionevent_t *pEvent )
{
	BaseClass::VPhysicsCollision( index, pEvent );

	// Limit the amount of spammage we can do with physics impacts
	if ( ( gpGlobals->curtime - m_flLastPhysicsImpactTime ) < PHYS_IMPACT_REFIRE_TIME )
		return;

	CBaseEntity *pHitEntity = pEvent->pEntities[!index];
	if ( pHitEntity->IsWorld() )
	{
		if( IsBeingHeldByPlayer() )
		{
			Speak( TLK_HELD_PHYSICS_IMPACT );
			m_flLastPhysicsImpactTime = gpGlobals->curtime;
		}
		else
		{
			Vector vecVelocity = pEvent->preVelocity[index];
			if( vecVelocity.LengthSqr() > Square(MIN_PHYS_IMPACT_THRESHOLD) )
			{
				Speak( TLK_PHYSICS_IMPACT );
				m_flLastPhysicsImpactTime = gpGlobals->curtime;
			}
		}
	}
	else if ( pHitEntity->IsPlayer() )
	{
		// this just gets confusing. Maybe add in a check if you are jumping on the sphere?
	}
	else
	{
		Speak( TLK_PHYSICS_IMPACT );
		m_flLastPhysicsImpactTime = gpGlobals->curtime;
	}
}

//-----------------------------------------------------------------------------
// Purpose:  None.
//-----------------------------------------------------------------------------
bool CNPC_PersonalityCore::TestRemarkingUpon( CInfoRemarkable * RESTRICT pRemarkable )
{
	// The personality core, spinning as it does in all directions, cares nothing for field of view.
	return	IsLineOfSightClear( pRemarkable, IGNORE_ACTORS );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::ModifyOrAppendCriteria( AI_CriteriaSet& set )
{
	BaseClass::ModifyOrAppendCriteria( set );
	
	// Tell them which type of core we are
	set.AppendCriteria( "core_held", (IsBeingHeldByPlayer()) ? "true" : "false" );
	set.AppendCriteria( "core_picked_up", ( m_bHasBeenPickedUp ) ? "true" : "false" );
	set.AppendCriteria( "player_speed", GetPlayerSpeed() );
	set.AppendCriteria( "player_held_item", GetPlayerHeldEntityName() );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CNPC_PersonalityCore::NotifySystemEvent(CBaseEntity *pNotify, notify_system_event_t eventType, const notify_system_event_params_t &params )
{
	if ( eventType == NOTIFY_EVENT_TELEPORT )
	{
		Speak( TLK_PORTALED );
	}
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------

AI_BEGIN_CUSTOM_NPC( npc_personality_core, CNPC_PersonalityCore )

// DECLARE_TASK( TASK_PERSONALITY_CORE_ )

// DECLARE_CONDITION( COND_ANDROID_PERSONALITY_CORE_ )

// DECLARE_ANIMEVENT( AE_PERSONALITY_CORE_ )

// DECLARE_ACTIVITY( ACT_PERSONALITY_CORE_ )

/*
DEFINE_SCHEDULE
(
 SCHED_PERSONALITY_CORE_,
 "	Tasks"
 "		TASK_ANDROID_DELAY_SWAT			3"
 "		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY"
 "		TASK_ANDROID_GET_PATH_TO_PHYSOBJ	0"
 "		TASK_WALK_PATH					0"
 "		TASK_WAIT_FOR_MOVEMENT			0"
 "		TASK_FACE_ENEMY					0"
 "		TASK_ANDROID_SWAT_ITEM			0"
 "	"
 "	Interrupts"
 "		COND_ENEMY_DEAD"
 "		COND_NEW_ENEMY"
 "		COND_ANDROID_OFF_GROUND"
 )
*/

 AI_END_CUSTOM_NPC()
