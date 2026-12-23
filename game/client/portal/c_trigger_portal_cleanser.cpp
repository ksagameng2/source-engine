//===== Copyright � 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "c_trigger_portal_cleanser.h"
#include "c_weapon_portalgun.h"
#include "proxyentity.h"
#include "imaterialproxydict.h"
#include "materialsystem/imaterialvar.h"
#include "debugoverlay_shared.h"
#include "soundinfo.h"

ConVar cl_portal_cleanser_default_intensity( "cl_portal_cleanser_default_intensity", "1.0f", FCVAR_DEVELOPMENTONLY, "The default intensity of the cleanser field effect." );
ConVar cl_portal_cleanser_shot_pulse_time( "cl_portal_cleanser_shot_pulse_time", "0.1f", FCVAR_DEVELOPMENTONLY, "The amount of time to pulse the cleanser field for when it is shot at." );
ConVar cl_portal_cleanser_shot_pulse_intensity( "cl_portal_cleanser_shot_pulse_intensity", "10.0f", FCVAR_DEVELOPMENTONLY, "The intensity of the cleanser field when it gets shot at." );
ConVar cl_portal_cleanser_debug_sound_location( "cl_portal_cleanser_debug_sound_location", "0", FCVAR_DEVELOPMENTONLY, "Display the location that the sound is emitting from for the fizzler." );
ConVar cl_portal_cleanser_powerup_time( "cl_portal_cleanser_powerup_time", "1.0f", FCVAR_DEVELOPMENTONLY, "The amount of time the power up sequence takes to complete." );
ConVar cl_portal_cleanser_scanline( "cl_portal_cleanser_scanline", "1", FCVAR_DEVELOPMENTONLY, "Use particle scanline." );


IMPLEMENT_CLIENTCLASS_DT( C_TriggerPortalCleanser, DT_TriggerPortalCleanser, CTriggerPortalCleanser )
	RecvPropBool( RECVINFO(m_bDisabled) ),
	RecvPropBool( RECVINFO(m_bVisible) ),
	RecvPropFloat( RECVINFO( m_flPortalShotTime ) ),
	RecvPropBool( RECVINFO( m_bObject1InRange ) ),
	RecvPropBool( RECVINFO( m_bObject2InRange ) ),
	RecvPropEHandle( RECVINFO( m_hObject1 ) ),
	RecvPropEHandle( RECVINFO( m_hObject2 ) ),
	RecvPropBool( RECVINFO(m_bUseScanline) ),
	RecvPropBool( RECVINFO(m_bPlayersPassTriggerFilters) ),
END_RECV_TABLE()

IMPLEMENT_AUTO_LIST( ITriggerPortalCleanserAutoList );

C_TriggerPortalCleanser::C_TriggerPortalCleanser()
					   : m_bObject1InRange( false ),
					     m_bObject2InRange( false ),
						 m_flLastShotTime( 0.0f ),
						 m_flPortalShotTime( 0.0f ),
						 m_flShotPulseTimer( 0.0f ),
						 m_flLastUpdateTime( 0.0f ),
						 m_flPowerUpTimer( 0.0f )
{
}

void C_TriggerPortalCleanser::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	if( type == DATA_UPDATE_CREATED )
	{
		m_flLastUpdateTime = gpGlobals->curtime;
	}
}

void C_TriggerPortalCleanser::UpdateParticles()
{
	if ( !IsEnabled() || !cl_portal_cleanser_scanline.GetBool() || !UsesScanline() )
	{
		DestroyParticles();
		return;
	}

	CCollisionProperty *pCollisionProp = CollisionProp();
	if( !pCollisionProp )
	{
		return;
	}

	if ( !m_hCleanserFX.IsValid() )
	{
		Vector vecMins, vecMaxs;

		pCollisionProp->CollisionToWorldSpace( pCollisionProp->OBBMins(), &vecMins );
		pCollisionProp->CollisionToWorldSpace( pCollisionProp->OBBMaxs(), &vecMaxs );

		// Abort out if we're not vertical or we'd have to pick an arbitrary axis
		if ( ( vecMaxs.z - vecMins.z ) < 32.0f )
			return;

		m_hCleanserFX = ParticleProp()->Create( "cleanser_scanline", PATTACH_CUSTOMORIGIN );
		if ( m_hCleanserFX.IsValid() )
		{
			Vector vecPos1, vecPos2, vecPos3;
			vecPos1 = vecMaxs;
			vecPos2 = Vector ( vecMins.x, vecMins.y, vecMaxs.z );
			vecPos3 = Vector ( vecMaxs.x, vecMaxs.y, vecMins.z );

			m_hCleanserFX->SetControlPoint( 0, vecPos1 );
			m_hCleanserFX->SetControlPoint( 1, vecPos2 );
			m_hCleanserFX->SetControlPoint( 2, vecPos3 );
		}
	}
	if ( m_hCleanserFX.IsValid() )
	{
		// If no object is nearby set position to space outside of the field
		Vector vecUnused;
		pCollisionProp->CollisionToWorldSpace( pCollisionProp->OBBMins(), &vecUnused );
		vecUnused.z -= 512;

		C_BaseEntity *pObject1 = m_hObject1;
		if( m_bObject1InRange && pObject1 )
		{
			Vector vecPosition1 = pObject1->WorldSpaceCenter();
			m_hCleanserFX->SetControlPoint( 4, vecPosition1 );
		}
		else
		{
			m_hCleanserFX->SetControlPoint( 4, vecUnused );
		}

		//Object 2
		C_BaseEntity *pObject2 = m_hObject2;
		if( m_bObject2InRange && pObject2 )
		{
			Vector vecPosition2 = pObject2->WorldSpaceCenter();
			m_hCleanserFX->SetControlPoint( 5, vecPosition2 );
		}
		else
		{
			m_hCleanserFX->SetControlPoint( 5, vecUnused );
		}
	}
}

void C_TriggerPortalCleanser::DestroyParticles()
{
	if ( m_hCleanserFX )
	{
		m_hCleanserFX->StopEmission( false, false, true, true );
		m_hCleanserFX = NULL;
	}
}

void C_TriggerPortalCleanser::Touch( C_BaseEntity *pOther )
{
	if ( !IsEnabled() || !m_bPlayersPassTriggerFilters ) //only does anything on the client for player interaction, make sure it applies to players
		return;

	bool bIsPortalGun = false;
	if ( FClassnameIs( pOther, "weapon_portalgun" ) )
	{
		bIsPortalGun = true;
	}

	if ( pOther->IsPlayer() || bIsPortalGun )
	{
		CPortal_Player *pPlayer = ToPortalPlayer( pOther );

		if( gpGlobals->maxClients > 1 && pPlayer && pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) == NULL )
		{
			return;
		}

		if ( pPlayer || bIsPortalGun )
		{
			CWeaponPortalgun *pPortalgun = NULL;
			if ( pPlayer )
			{
				pPortalgun = dynamic_cast<CWeaponPortalgun*>( pPlayer->Weapon_OwnsThisType( "weapon_portalgun" ) );
			}
			else
			{
				pPortalgun = dynamic_cast<CWeaponPortalgun*>( pOther );
			}


			if ( pPortalgun )
			{
				bool bPortal1Active = false; 
				bool bPortal2Active = false;

				//Warning( "Cleanser touching %s  %f\n", pOther->GetClassname(), gpGlobals->curtime );
				bool bFizzledPortal = false;

				if ( pPortalgun->CanFirePortal1() )
				{
					CProp_Portal *pPortal = pPortalgun->GetAssociatedPortal( false ); //CProp_Portal::FindPortal( pPortalgun->GetLinkageGroupID(), false );

					if ( pPortal && pPortal->IsActive() )
					{
						bPortal1Active = true;
						pPortal->SetActive( false );
						bFizzledPortal = true;
					}
				}

				if ( pPortalgun->CanFirePortal2() )
				{
					CProp_Portal *pPortal = pPortalgun->GetAssociatedPortal( true ); //CProp_Portal::FindPortal( pPortalgun->GetLinkageGroupID(), true );

					if ( pPortal && pPortal->IsActive() )
					{
						bPortal2Active = true;
						pPortal->SetActive( false );
						bFizzledPortal = true;
					}
				}

				if ( bFizzledPortal )
				{
					pPortalgun->SendWeaponAnim( ACT_VM_FIZZLE );

					STEAMWORKS_TESTSECRET();

					pPortalgun->DoCleanseEffect( bPortal1Active, bPortal2Active );
					pPortalgun->SetLastFiredPortal( 0 );
				}
			}
		}

		return;
	}
}


void C_TriggerPortalCleanser::UpdatePartitionListEntry() 
{
	//make this trigger touchable on the client
	::partition->RemoveAndInsert( 
		PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS,  // remove
		PARTITION_CLIENT_TRIGGER_ENTITIES,  // add
		CollisionProp()->GetPartitionHandle() );
}


void C_TriggerPortalCleanser::GetCurrentState( float &flIntensity, float &flPower )
{
	float flDeltaTime = gpGlobals->curtime - m_flLastUpdateTime;
	m_flLastUpdateTime = gpGlobals->curtime;

	flIntensity = cl_portal_cleanser_default_intensity.GetFloat();

	//If a new shot has been fired at the fizzler
	if( m_flPortalShotTime > m_flLastShotTime )
	{
		//Reset the timers
		m_flLastShotTime = m_flPortalShotTime;
		m_flShotPulseTimer = 0.0f;
	}

	//If the fizzler should be pulsing
	if( m_flPortalShotTime != 0.0f &&
		m_flShotPulseTimer <= ( cl_portal_cleanser_shot_pulse_time.GetFloat() * 2.0f ) )
	{
		m_flShotPulseTimer += flDeltaTime;

		float flPercent = 0.0f;

		if( m_flShotPulseTimer < cl_portal_cleanser_shot_pulse_time.GetFloat() )
		{
			//Increase intensity towards max
			flPercent = m_flShotPulseTimer/cl_portal_cleanser_shot_pulse_time.GetFloat();
		}
		else
		{
			//Decrease intensity towards default
			flPercent = 1.0f - ( m_flShotPulseTimer - cl_portal_cleanser_shot_pulse_time.GetFloat() )/cl_portal_cleanser_shot_pulse_time.GetFloat();

			RANDOM_CEG_TEST_SECRET()
		}

		flPercent = clamp( flPercent, 0.0f, 1.0f );

		//Get the current intensity
		flIntensity = Lerp( flPercent, cl_portal_cleanser_default_intensity.GetFloat(), cl_portal_cleanser_shot_pulse_intensity.GetFloat() );
	}

	//Power
	if( m_bDisabled ) //Powering down
	{
		if( m_flPowerUpTimer > 0.0f )
		{
			m_flPowerUpTimer -= flDeltaTime;
		}
		DestroyParticles();
	}
	else //Powering up
	{
		if( m_flPowerUpTimer < cl_portal_cleanser_powerup_time.GetFloat() )
		{
			m_flPowerUpTimer += flDeltaTime;
		}
	}

	m_flPowerUpTimer = clamp( m_flPowerUpTimer, 0.0f, cl_portal_cleanser_powerup_time.GetFloat() );
	flPower = m_flPowerUpTimer/cl_portal_cleanser_powerup_time.GetFloat();
	flPower = clamp( flPower, 0.0f, 1.0f );

	UpdateParticles();
}


bool C_TriggerPortalCleanser::GetSoundSpatialization( SpatializationInfo_t& info )
{
	//Out of PVS or not visible
	if( IsDormant() || !m_bVisible )
	{
		return false;
	}

	CCollisionProperty *pCollisionProp = CollisionProp();
	if( !pCollisionProp )
	{
		return false;
	}

	if( info.pOrigin )
	{
		//Get the point on the fizzler closest to the player
		pCollisionProp->CalcNearestPoint( info.info.vListenerOrigin, info.pOrigin );

		if( cl_portal_cleanser_debug_sound_location.GetBool() )
		{
			NDebugOverlay::Sphere( *info.pOrigin, 5.0f, 255, 0, 0, true, 0.1f );
		}
	}

	if( info.pAngles )
	{
		VectorCopy( pCollisionProp->GetCollisionAngles(), *info.pAngles );
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Sets the position of the vortex of the 1st object in the fizzler
//-----------------------------------------------------------------------------
class C_FizzlerVortexProxy : public CEntityMaterialProxy
{
public:
	C_FizzlerVortexProxy();
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( C_BaseEntity *pC_BaseEntity );
	virtual IMaterial *GetMaterial();

private:
	IMaterial *m_pMaterial;
	IMaterialVar *m_pPosition1Var;
	IMaterialVar *m_pVortex1Var;
	IMaterialVar *m_pPosition2Var;
	IMaterialVar *m_pVortex2Var;
	IMaterialVar *m_pIntensityVar;
	IMaterialVar *m_pPowerUpVar;
};

C_FizzlerVortexProxy::C_FizzlerVortexProxy()
				: m_pMaterial( NULL ),
				  m_pPosition1Var( NULL ),
				  m_pVortex1Var( NULL ),
				  m_pPosition2Var( NULL ),
				  m_pVortex2Var( NULL ),
				  m_pIntensityVar( NULL )
{
}

IMaterial* C_FizzlerVortexProxy::GetMaterial()
{
	return m_pMaterial;
}


bool C_FizzlerVortexProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_pMaterial = pMaterial;
	bool found;

	m_pPosition1Var = m_pMaterial->FindVar( "$FLOW_VORTEX_POS1", &found );
	if( !found )
	{
		m_pPosition1Var = NULL;
		return false;
	}

	m_pVortex1Var = m_pMaterial->FindVar( "$flow_vortex1", &found );
	if( !found )
	{
		m_pVortex1Var = NULL;
		return false;
	}

	m_pPosition2Var = m_pMaterial->FindVar( "$FLOW_VORTEX_POS2", &found );
	if( !found )
	{
		m_pPosition2Var = NULL;
		return false;
	}

	m_pVortex2Var = m_pMaterial->FindVar( "$flow_vortex2", &found );
	if( !found )
	{
		m_pVortex2Var = NULL;
		return false;
	}

	m_pIntensityVar = m_pMaterial->FindVar( "$flow_color_intensity", &found );
	if( !found )
	{
		m_pIntensityVar = NULL;
		return false;
	}

	m_pPowerUpVar = m_pMaterial->FindVar( "$powerup", &found );
	if( !found )
	{
		m_pPowerUpVar = NULL;
		return false;
	}

	return true;
}

void C_FizzlerVortexProxy::OnBind( C_BaseEntity *pC_BaseEntity )
{
	if (!pC_BaseEntity)
		return;

	Assert( m_pPosition1Var );
	Assert( m_pVortex1Var );
	Assert( m_pPosition2Var );
	Assert( m_pVortex2Var );

	C_TriggerPortalCleanser *pCleanser = dynamic_cast< C_TriggerPortalCleanser * >( pC_BaseEntity );
	if ( pCleanser )
	{
		//Object 1
		C_BaseEntity *pObject1 = pCleanser->m_hObject1;
		if( pCleanser->m_bObject1InRange && pObject1 )
		{
			m_pVortex1Var->SetIntValue( 1 );

			Vector vecPosition1 = pObject1->WorldSpaceCenter();
			m_pPosition1Var->SetVecValue( vecPosition1.x, vecPosition1.y, vecPosition1.z );
		}
		else
		{
			m_pVortex1Var->SetIntValue( 0 );
		}

		//Object 2
		C_BaseEntity *pObject2 = pCleanser->m_hObject2;
		if( pCleanser->m_bObject2InRange && pObject2 )
		{
			m_pVortex2Var->SetIntValue( 1 );

			Vector vecPosition2 = pObject2->WorldSpaceCenter();
			m_pPosition2Var->SetVecValue( vecPosition2.x, vecPosition2.y, vecPosition2.z );
		}
		else
		{
			m_pVortex2Var->SetIntValue( 0 );
		}

		//Portal shot intensity and fizzler power
		float flIntensity, flPower;
		pCleanser->GetCurrentState( flIntensity, flPower );
		m_pIntensityVar->SetFloatValue( flIntensity );
		m_pPowerUpVar->SetFloatValue( flPower );
	}
}

EXPOSE_MATERIAL_PROXY( C_FizzlerVortexProxy, FizzlerVortex );
