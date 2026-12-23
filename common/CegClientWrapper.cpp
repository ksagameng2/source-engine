#include "CegClientWrapper.h"

#if defined( CLIENT_DLL ) || defined( GAME_DLL )	// shared
#include "cbase.h"									// prerequisite for more than one of the below headers
#include "bspflags.h"								// defines SURF_NOPORTAL and SURF_NOPAINT
#include "paint_color_manager.h"					// defines SPEED_POWER, PORTAL_POWER, and NO_POWER
#include "prop_portal_shared.h"						// defines DEFAULT_PORTAL_HALF_HEIGHT
#include "portal_placement.h"						// defines PortalSurfaceType() and IsOnPortalPaint()

#if defined( GAME_DLL )								// server-only
#include "env_portal_laser.h"						// defines LASER_DAMAGE_AMOUNT
#include "npc_portal_turret_floor.h"				// defines TURRET_FLOOR_BULLET_FORCE_MULTIPLIER and TURRET_FLOOR_DAMAGE_MULTIPLIER
#endif // defined( GAME_DLL )

#endif // defined CLIENT_DLL or GAME_DLL

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( PROFILE_CEG )

CAverageCycleCounter	allCEG;
CAverageCycleCounter	allTestSecret;
CAverageCycleCounter	allSelfCheck;
CAverageCycleCounter	allProtectMember;
CAverageCycleCounter	allProtectVirtual;

#endif // defined( PROFILE_CEG )

#if defined( CLIENT_DLL ) || defined( GAME_DLL )	// shared
void Init_GCVs()
{
	// function calls to prime statics and ensure CEG init hitches happen before game is interactive
	csurface_t tempSurface;
	UTIL_IsPaintableSurface( tempSurface );
	InitSurfNoPortalFlag();
	InitPortalPaintPowerValue();
}

CEG_DEFINE_CONSTANT_FLOAT_FUNCTION( CatapultLaunchVelocityMultiplier, 1.0f );
CEG_DEFINE_CONSTANT_FUNCTION( SurfNoPortalFlag, SURF_NOPORTAL );
CEG_DEFINE_CONSTANT_FUNCTION( SurfNoPaintFlag, SURF_NOPAINT);
CEG_DEFINE_CONSTANT_FUNCTION( PaintSpeedPower, SPEED_POWER );
CEG_DEFINE_CONSTANT_FUNCTION( PaintPortalPower, PORTAL_POWER );
CEG_DEFINE_CONSTANT_FLOAT_FUNCTION( DefaultPortalHalfHeight, DEFAULT_PORTAL_HALF_HEIGHT );

#if defined( GAME_DLL )								// server-only
CEG_DEFINE_CONSTANT_FLOAT_FUNCTION( LaserDamageAmount, LASER_DAMAGE_AMOUNT );
CEG_DEFINE_CONSTANT_FLOAT_FUNCTION( TurretFloorBulletForceMultiplier, TURRET_FLOOR_BULLET_FORCE_MULTIPLIER );
CEG_DEFINE_CONSTANT_FLOAT_FUNCTION( TurretFloorDamageMultiplier, TURRET_FLOOR_DAMAGE_MULTIPLIER );
CEG_DEFINE_CONSTANT_FUNCTION( PaintNoPower, NO_POWER );
#endif // defined( GAME_DLL )

#endif // defined CLIENT_DLL or GAME_DLL
