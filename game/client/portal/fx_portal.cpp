//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Fizzle effects for portal.
//
//=============================================================================//

#include "cbase.h"
#include "fx.h"
#include "fx_sparks.h"
#include "iefx.h"
#include "c_te_effect_dispatch.h"
#include "particles_ez.h"
#include "decals.h"
#include "engine/ienginesound.h"
#include "fx_quad.h"
#include "engine/ivdebugoverlay.h"
#include "shareddefs.h"
#include "portal_shareddefs.h"
#include "effect_color_tables.h"
#include "c_portal_player.h"
#include "c_weapon_portalgun.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_portal_projectile_delay_mp("cl_portal_projectile_delay_mp", "0.14f", FCVAR_CHEAT);
ConVar cl_portal_projectile_delay_sp("cl_portal_projectile_delay_sp", "0.1f", FCVAR_CHEAT);

class C_PortalBlast : public C_BaseEntity
{
	DECLARE_CLASS( C_PortalBlast, C_BaseEntity );

public:

	static void		Create( ClientEntityHandle_t hOwner, bool bIsPortal2, PortalPlacedBy_t ePlacedBy, const Vector &vStart, const Vector &vEnd, const QAngle &qAngles, float fDeathTime );

	void			Init( ClientEntityHandle_t hOwner, bool bIsPortal2, PortalPlacedBy_t ePlacedBy, const Vector &vStart, const Vector &vEnd, const QAngle &qAngles, float fDeathTime );

	virtual void	ClientThink( void );

	virtual bool	ShouldDrawForSplitScreenUser( int nSlot ) { return true; }

private:

	Vector	m_ptCreationPoint;
	Vector	m_ptDeathPoint;
	Vector	m_ptAimPoint;

	float	m_fCreationTime;
	float	m_fDeathTime;
};


void C_PortalBlast::Create( ClientEntityHandle_t hOwner, bool bIsPortal2, PortalPlacedBy_t ePlacedBy, const Vector &vStart, const Vector &vEnd, const QAngle &qAngles, float fDeathTime )
{
	C_PortalBlast *pPortalBlast = new C_PortalBlast;
	pPortalBlast->Init( hOwner, bIsPortal2, ePlacedBy, vStart, vEnd, qAngles, fDeathTime );
}


void C_PortalBlast::Init( ClientEntityHandle_t hOwner, bool bIsPortal2, PortalPlacedBy_t ePlacedBy, const Vector &vStart, const Vector &vEnd, const QAngle &qAngles, float fDeathTime )
{
	ClientEntityList().AddNonNetworkableEntity( this );
	ClientThinkList()->SetNextClientThink( GetClientHandle(), CLIENT_THINK_ALWAYS );

	AddToLeafSystem( false );

	SetThink( &C_PortalBlast::ClientThink );
	SetNextClientThink( CLIENT_THINK_ALWAYS );

	m_ptCreationPoint = vStart;
	m_ptDeathPoint = vEnd;

	SetAbsOrigin( m_ptCreationPoint );

	float flDelay = cl_portal_projectile_delay_sp.GetFloat();
	if ( GameRules() && GameRules()->IsMultiplayer() )
		flDelay = cl_portal_projectile_delay_mp.GetFloat();

	m_fCreationTime = gpGlobals->curtime + flDelay;
	m_fDeathTime = fDeathTime;

	if ( m_fDeathTime - 0.1f < m_fCreationTime )
	{
		m_fDeathTime = m_fCreationTime + 0.1f;
	}

	Vector vForward, vecRight, vecUp;
	AngleVectors( qAngles, &vForward, &vecRight, &vecUp );

	m_ptAimPoint = m_ptCreationPoint + vForward * m_ptCreationPoint.DistTo( m_ptDeathPoint );

	CSmartPtr<CNewParticleEffect> pEffect;

	Vector vecShotBackward;
	VectorMultiply( vForward, -1.0f, vecShotBackward );

	// Figure out the team number
	int nTeam = -1;

	if ( ePlacedBy == PORTAL_PLACED_BY_PLAYER )
	{
		C_Portal_Player *pPlayer = dynamic_cast< C_Portal_Player* >( hOwner.Get() );
		if ( pPlayer  )
		{
			nTeam = pPlayer->GetTeamNumber();
		}
	}
	else if ( ePlacedBy == PORTAL_PLACED_BY_PEDESTAL )
	{
		C_WeaponPortalgun *pPortalgun = dynamic_cast< C_WeaponPortalgun* >( hOwner.Get() );
		if ( pPortalgun )
		{
			STEAMWORKS_SELFCHECK();

			nTeam = pPortalgun->GetTeamNumber();
		}
	}
	
	if ( nTeam != -1 )
	{
		// Colored particles
		pEffect = ParticleProp()->Create( "portal_projectile_stream", PATTACH_ABSORIGIN_FOLLOW );
		
		int nPortal = bIsPortal2 ? 2 : 1;
		
		Color colorPortal = UTIL_Portal_Color_Particles( nPortal, nTeam );

		Vector vColor;
		vColor.x = colorPortal.r();
		vColor.y = colorPortal.g();
		vColor.z = colorPortal.b();

		pEffect->SetControlPoint( 2, vColor );
	}
	else
	{
		// No usable team number
		pEffect = ParticleProp()->Create( ( ( bIsPortal2 ) ? ( "portal_2_projectile_stream_pedestal" ) : ( "portal_1_projectile_stream_pedestal" ) ), PATTACH_ABSORIGIN_FOLLOW );
	}

	pEffect->SetControlPointOrientation( 1, -vForward, vecRight, vecUp );
}

void C_PortalBlast::ClientThink( void )
{
	if ( m_fCreationTime == 0.0f && m_fDeathTime == 0.0f )
	{
		// Die!
		Remove();
		return;
	}

	float fT = clamp( ( gpGlobals->curtime - m_fCreationTime ) / ( m_fDeathTime - m_fCreationTime ), 0.0f, 1.0f );

	if ( fT >= 1.0f )
	{
		// Ready to die! But we want one more frame in the final position
		SetAbsOrigin( m_ptDeathPoint );

		m_fCreationTime = 0.0f;
		m_fDeathTime = 0.0f;

		return;
	}

	// Set the interpolated position
	Vector vTarget = m_ptAimPoint * ( 1.0f - fT ) + m_ptDeathPoint * fT;
	SetAbsOrigin( m_ptCreationPoint * ( 1.0f - fT ) + vTarget * fT );
}


void PortalBlastCallback( const CEffectData & data )
{
	C_PortalBlast::Create( data.m_hEntity, ( data.m_nColor == 1 ) ? ( false ) : ( true ), (PortalPlacedBy_t) data.m_nDamageType, data.m_vOrigin, data.m_vStart, data.m_vAngles, data.m_flScale );
}

DECLARE_CLIENT_EFFECT_BEGIN( PortalBlast, PortalBlastCallback )
	PRECACHE( PARTICLE_SYSTEM, "portal_2_projectile_stream" )
	PRECACHE( PARTICLE_SYSTEM, "portal_1_projectile_stream" )
	PRECACHE( PARTICLE_SYSTEM, "portal_2_projectile_stream_pedestal" )
	PRECACHE( PARTICLE_SYSTEM, "portal_1_projectile_stream_pedestal" )
	PRECACHE( PARTICLE_SYSTEM, "portal_projectile_stream" )
DECLARE_CLIENT_EFFECT_END()