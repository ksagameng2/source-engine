//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "c_portal_player.h"
#include "functionproxy.h"
#include "imaterialproxydict.h"
#include "dlight.h"
#include "iefx.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



float MouthDecay( float mouthopen, float &flInvDim, float flBaseLight )
{
	float flOpenAmount = clamp( mouthopen / 64.0f, 0.0f, 1.0f );
	if (flOpenAmount < 0.2f)
		flOpenAmount = 0.0f;

	float flDarken = MIN( flOpenAmount * 3.0f, 1.0f );;

	if ( flDarken > flInvDim )
	{
		flInvDim = flDarken;
	}
	else
	{
		flInvDim = flInvDim * ExponentialDecay( 0.98f, 0.033f, gpGlobals->frametime );
	}
	return MAX( flOpenAmount, (1.0f - flInvDim) * flBaseLight );
}


class C_NPC_Personality_Core : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Personality_Core, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	//-----------------------------------------------------------------------------
	// Purpose: 
	//-----------------------------------------------------------------------------
	virtual void UpdateOnRemove( void )
	{
		if ( m_pFlashlightEffect )
		{
			ParticleProp()->StopEmissionAndDestroyImmediately( m_pFlashlightEffect );
			m_pFlashlightEffect = NULL;
		}

		if ( m_pELight )
		{
			m_pELight->die = gpGlobals->curtime;
			m_pELight = NULL;
		}

		BaseClass::UpdateOnRemove();
	}

	//-----------------------------------------------------------------------------
	// Purpose: 
	//-----------------------------------------------------------------------------
	virtual void ControlMouth( CStudioHdr *pStudioHdr )
	{
		BaseClass::ControlMouth( pStudioHdr );
		
		if ( !MouthInfo().NeedsEnvelope() )
			return;
		
		if ( !pStudioHdr )
			return;

		m_flMouthAmount = MouthDecay( GetMouth()->mouthopen, m_flInvDim, 0.8f );
	}

	//-----------------------------------------------------------------------------
	// Purpose: 
	//-----------------------------------------------------------------------------
	virtual void OnDataChanged( DataUpdateType_t updateType )
	{
		BaseClass::OnDataChanged( updateType );

		if ( updateType == DATA_UPDATE_CREATED )
		{
			SetNextClientThink( CLIENT_THINK_ALWAYS );
			
			MouthInfo().ActivateEnvelope();

			m_flMouthAmount = 0.0f;
			m_flInvDim = 0.0f;
		}
	}

	//-----------------------------------------------------------------------------
	// Purpose: Update various light states
	//-----------------------------------------------------------------------------
	virtual void ClientThink( void )
	{
		if ( m_bFlashlightEnabled )
		{
			// Update our flashlight if it's on
			Vector vecOrigin;
			QAngle angles;
			int iAttachment = LookupAttachment( "eyes" );

			GetAttachment( iAttachment, vecOrigin, angles );

			Vector vForward;
			Vector vRight;
			Vector vUp;
			AngleVectors( angles, &vForward, &vRight, &vUp );

			trace_t tr;
			UTIL_TraceLine( vecOrigin, vecOrigin + (vForward * 256 ), MASK_SHOT & (~CONTENTS_HITBOX), this, COLLISION_GROUP_NONE, &tr );
			// NDebugOverlay::Line( tr.startpos, tr.endpos, 0, 0, 255, true, 0.1f );

			// Create the 3rd person flashlight particle system if it doesn't exist
			if ( !m_pFlashlightEffect )
			{
				m_pFlashlightEffect = ParticleProp()->Create( "flashlight_thirdperson", PATTACH_POINT_FOLLOW, iAttachment );
				ParticleProp()->AddControlPoint( m_pFlashlightEffect, 1, this, PATTACH_CUSTOMORIGIN );
				ParticleProp()->AddControlPoint( m_pFlashlightEffect, 2, this, PATTACH_CUSTOMORIGIN );
				ParticleProp()->AddControlPoint( m_pFlashlightEffect, 3, C_BasePlayer::GetLocalPlayer(), PATTACH_EYES_FOLLOW );
			}
			
			if ( m_pFlashlightEffect )
			{
				m_pFlashlightEffect->SetControlPoint( 1, vecOrigin );
				m_pFlashlightEffect->SetControlPoint( 2, tr.endpos );
				m_pFlashlightEffect->SetControlPointForwardVector ( 1, vForward );
			}

			// Create an elight near our eyes to help give us backlighting
			if ( m_pELight == NULL )
			{
				m_pELight = effects->CL_AllocElight( LIGHT_INDEX_MUZZLEFLASH + entindex() );
			}

			// Turn on our elight
			if ( m_pELight )
			{
				m_pELight->die = gpGlobals->curtime + 1e10;
				m_pELight->flags = DLIGHT_NO_WORLD_ILLUMINATION;
				m_pELight->radius = 64.0f;
				m_pELight->style = 0;
				m_pELight->m_pExclusiveLightReceiver = this;

				m_pELight->color.r = 225;
				m_pELight->color.g = 225;
				m_pELight->color.b = 255;
				m_pELight->color.exponent = 0.0f;
				
				m_pELight->origin = vecOrigin + ( vForward * 2.0f );

				render->TouchLight( m_pELight );
			}
		}
		else
		{
			if ( m_pFlashlightEffect )
			{
				ParticleProp()->StopEmissionAndDestroyImmediately( m_pFlashlightEffect );
				m_pFlashlightEffect = NULL;
			}

			if ( m_pELight )
			{
				m_pELight->die = gpGlobals->curtime;
				m_pELight = NULL;
			}
		}

		// Always think
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}

	float GetMouthAmount( void ) const { return m_flMouthAmount; }

private:
	float m_flMouthAmount;
	float m_flInvDim;

	bool	m_bFlashlightEnabled;

	CUtlReference<CNewParticleEffect>	m_pFlashlightEffect;
	dlight_t							*m_pELight;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Personality_Core, DT_NPC_Personality_Core, CNPC_PersonalityCore )
	RecvPropBool( RECVINFO( m_bFlashlightEnabled ) ),
END_RECV_TABLE()


//--------------------------------------------------------------------------------------------------------

class C_NPC_Wheatley_Boss : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Wheatley_Boss, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	//-----------------------------------------------------------------------------
	// Purpose: 
	//-----------------------------------------------------------------------------
	virtual void ControlMouth( CStudioHdr *pStudioHdr )
	{
		BaseClass::ControlMouth( pStudioHdr );
		
		if ( !MouthInfo().NeedsEnvelope() )
			return;
		
		if ( !pStudioHdr )
			return;

		m_flMouthAmount = MouthDecay( GetMouth()->mouthopen, m_flInvDim, 0.8f );
	}

	//-----------------------------------------------------------------------------
	// Purpose: 
	//-----------------------------------------------------------------------------
	virtual void OnDataChanged( DataUpdateType_t updateType )
	{
		BaseClass::OnDataChanged( updateType );

		if ( updateType == DATA_UPDATE_CREATED )
		{
			SetNextClientThink( CLIENT_THINK_ALWAYS );
			
			MouthInfo().ActivateEnvelope();

			m_flMouthAmount = 0.0f;
			m_flInvDim = 0.0f;
		}
	}

	float GetMouthAmount( void ) const { return m_flMouthAmount; }

private:
	float m_flMouthAmount;
	float m_flInvDim;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Wheatley_Boss, DT_NPC_Wheatley_Boss, CNPC_Wheatley_Boss )
END_RECV_TABLE()


//--------------------------------------------------------------------------------------------------------
class CLightedMouthProxy : public CResultProxy
{
public:
	bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	void OnBind( void *pC_BaseEntity );
};

//--------------------------------------------------------------------------------------------------------
bool CLightedMouthProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	if (!CResultProxy::Init( pMaterial, pKeyValues ))
		return false;

	return true;
}

extern C_BaseAnimating *GetGLaDOSActor( void );

static float s_GLaDOS_flDimmer = 0.0f;

//--------------------------------------------------------------------------------------------------------
void CLightedMouthProxy::OnBind( void *pC_BaseEntity )
{
	if (!pC_BaseEntity)
		return;

	Assert( m_pResult );

	C_BaseEntity *pEntity = BindArgToEntity( pC_BaseEntity );

	// FIXME: this needs a fast lookup, entities through here should be matched to one of these 3 types.
	float flLightAmount = 1.0f;
	C_NPC_Personality_Core *pCore = dynamic_cast< C_NPC_Personality_Core * >( pEntity );
	if ( pCore )
	{
		flLightAmount = pCore->GetMouthAmount();
	}
	else 
	{
		C_NPC_Wheatley_Boss *pBoss = dynamic_cast< C_NPC_Wheatley_Boss * >( pEntity );

		if ( pBoss )
		{
			flLightAmount = pBoss->GetMouthAmount();
		}
		else
		{
			if ( GetGLaDOSActor() )
			{
				C_BaseAnimating *pBaseAnim = GetGLaDOSActor()->GetBaseAnimating();

				if ( pBaseAnim )
				{
					float flBaseLight = 0.2f;
					CPortal_Player *pPlayer = C_Portal_Player::GetLocalPortalPlayer();
					if ( pPlayer && !pPlayer->IsPotatosOn() )
						flBaseLight = 0.0f;

					flLightAmount = MouthDecay( pBaseAnim->GetMouth()->mouthopen, s_GLaDOS_flDimmer, flBaseLight );
				}
			}
		}
	}

	SetFloatResult( flLightAmount );
}

//--------------------------------------------------------------------------------------------------------
EXPOSE_MATERIAL_PROXY( CLightedMouthProxy, LightedMouth );
