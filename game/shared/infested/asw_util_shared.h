#ifndef _INCLUDE_ASW_UTIL_SHARED_H
#define _INCLUDE_ASW_UTIL_SHARED_H
// Misc functions used by other bits of ASW

#include "util_shared.h"

#ifdef CLIENT_DLL
#define CPointCamera C_PointCamera
#endif

class CPhysicsProp;
class C_ASW_Player;
class CASW_Marine;
class CASW_Marine_Resource;
class CPointCamera;

#ifdef CLIENT_DLL
class CNewParticleEffect;
#endif

int UTIL_ASW_GetNumPlayers();

// rotates one angle towards another, with a fixed turning rate over the time
float ASW_ClampYaw( float yawSpeedPerSec, float current, float target, float time );

// time independent movement of one angle to a fraction of the desired
float ASW_ClampYaw_Fraction( float fraction, float current, float target, float time );

float ASW_Linear_Approach( float current, float target, float delta);

bool ASW_LineCircleIntersection(
	const Vector2D &center,
	const float radius,
	const Vector2D &vLinePt,
	const Vector2D &vLineDir,
	float *fIntersection1,
	float *fIntersection2);

// is a marine nearby this spot?  i.e. can a player controlling this marine see this spot (bCorpseCanSee is set to true if a marine corpse can see this spot)
CASW_Marine* UTIL_ASW_MarineCanSee(CASW_Marine_Resource* pMR, const Vector &pos, const int padding, bool &bCorpseCanSee, const int forward_limit = -1);
CASW_Marine* UTIL_ASW_AnyMarineCanSee(const Vector &pos, const int padding, bool &bCorpseCanSee, const int forward_limit = -1);
// is a marine looking at this spot?
bool UTIL_ASW_MarineViewCone(const Vector &pos);
// default camera and dot values for the above function
#define MARINE_NEARBY_DOT_768   0.6322133
#define MARINE_NEARBY_DOT_1024  0.5335417
#define ASW_DEFAULT_CAMERA_DIR		 Vector(0,0.500000f,-0.866025f)
#define ASW_DEFAULT_CAMERA_OFFSET    Vector(0.000009f,-202.499985f,350.740306f)

//void UTIL_ASW_ValidateSoundName( string_t &name, const char *defaultStr );
void UTIL_ASW_ValidateSoundName( char *szString, int stringlength, const char *defaultStr );

float UTIL_ASW_CalcFastDoorHackTime(int iNumRows, int iNumColumns, int iNumWires, int iHackLevel, float fSpeedScale);

char* ASW_AllocString( const char *szString );

#ifdef GAME_DLL
	class CAI_Node;
	class CAI_Network;
	void UTIL_ASW_ScreenShake( const Vector &center, float amplitude, float frequency, float duration, float radius, ShakeCommand_t eCommand, bool bAirShake=false );
	void UTIL_ASW_ScreenPunch( const Vector &center, const Vector &direction, float amplitude, float frequency, float duration, float radius );
	void UTIL_ASW_ScreenPunch( const Vector &center, float radius, const ScreenShake_t &shake );
	void UTIL_ASW_PoisonBlur(CBaseEntity *pEntity, float duration);
	CBaseEntity *UTIL_ASW_NearestMarine( const Vector &pos, float &marine_distance );	// returns the nearest marine to this point
	CBaseEntity *UTIL_ASW_NearestLOSMarine( CBaseEntity *pTraceEntity, const Vector &pos, float &marine_distance );	// returns the nearest marine with line of sight
	bool UTIL_ASW_BlockingMarine( CBaseEntity *pEntity );
	CASW_Marine* UTIL_ASW_Marine_Can_Chatter_Spot( CBaseEntity *pEntity, float fDist = 500.0f );
	CAI_Node *UTIL_ASW_NearestNavNodeToPointTestHull( const CAI_Network * RESTRICT pNetwork, 
		const Vector &vCloseTo,
		const Vector &vMins,   ///< hull mins
		const Vector &vMaxs,   ///< hull maxs
		const IHandleEntity * const RESTRICT pIgnore = NULL,  ///< entity to ignore for collision (usuaully the thing you are placing)
		unsigned int nCollisionMask = MASK_PLAYERSOLID,
		Collision_Group_t nCollisionGroup = COLLISION_GROUP_NONE
		);
#else
	bool UTIL_ASW_ClientsideGib(C_BaseAnimating* pEnt);
	void ASW_ShakeAnimEvent( CASW_Marine *pMarine, const char *options );
	CNewParticleEffect *UTIL_ASW_CreateFireEffect( C_BaseEntity *pEntity );
	void TryLocalize(const char *token, wchar_t *unicode, int unicodeBufferSizeInBytes);
	void UTIL_ASW_ClientFloatingDamageNumber( const CTakeDamageInfo &info );
	void UTIL_ASW_ParticleDamageNumber( C_BaseEntity *pEnt, Vector vecPos, int iDamage, int iDmgCustom, float flScale );
#endif

void ASW_TransmitShakeEvent( CBasePlayer *pPlayer, float localAmplitude, float frequency, float duration, ShakeCommand_t eCommand, const Vector &direction = Vector(0,0,0) );
void ASW_TransmitShakeEvent( CBasePlayer *pPlayer, const ScreenShake_t &shake );

/// this is a convenience function for rapidly iterating on a screenshake. (see .cpp for details)
ScreenShake_t ASW_DefaultScreenShake( void );

/// based on the mapname, this reports if a map should show the briefing or not
bool UTIL_ASW_MissionHasBriefing(const char* mapname);

class CTraceFilterAliensEggsGoo : public CTraceFilterSimple
{
public:
	CTraceFilterAliensEggsGoo( const IHandleEntity *passentity, int collisionGroup )
		: CTraceFilterSimple( passentity, collisionGroup )
	{
	}

	virtual TraceType_t	GetTraceType() const
	{
		return TRACE_ENTITIES_ONLY;
	}

	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask );
};

bool ASW_IsSecurityCam(CPointCamera *pCameraEnt);

#endif // _INCLUDE_ASW_UTIL_SHARED_H