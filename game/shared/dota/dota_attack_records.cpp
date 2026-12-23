//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include <KeyValues.h>
#include "dota_attack_records.h"

#ifdef GAME_DLL
	#include "dota_npc_base.h"
	#include "ndebugoverlay.h"
	#include "inetchannelinfo.h"
#endif


#include "weapon_parse.h"
#include "networkvar.h"

CDOTA_AttackRecordManager g_AttackRecordManager;

const char *g_pszProjectileAttachmentNames[DOTA_PROJECTILE_ATTACHMENT_LAST] =
{
	"attach_attack1", //DOTA_PROJECTILE_ATTACHMENT_ATTACK_1
	"attach_attack2", //DOTA_PROJECTILE_ATTACHMENT_ATTACK_2
	"attach_hitloc", //DOTA_PROJECTILE_ATTACHMENT_HITLOCATION
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *GetProjectileAttachmentName( int iAttachment )
{
	return g_pszProjectileAttachmentNames[iAttachment];
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_AttackRecordManager *GetAttackRecordsManager( void )
{
	return &g_AttackRecordManager;
}

FileWeaponInfo_t* CreateWeaponInfo()
{
	return new FileWeaponInfo_t;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_AttackRecord *CDOTA_AttackRecordManager::AddNewAttackRecord( void )
{
	CDOTA_AttackRecord *pRecord = new CDOTA_AttackRecord;
	pRecord->m_iRecord = m_iRecordsCount;
	m_iRecordsCount++;

	m_AttackRecords[m_AttackRecords.AddToTail()] = pRecord;

	return pRecord;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDOTA_AttackRecord *CDOTA_AttackRecordManager::GetRecordByIndex( long iIndex )
{
	for ( int i = 0; i < m_AttackRecords.Count(); i++ )
	{
		CDOTA_AttackRecord *pRecord = m_AttackRecords[i];

		if ( pRecord && pRecord->m_iRecord == iIndex )
			return pRecord;
	}

	Warning( "CDOTA_AttackRecordManager::GetRecordByIndex - Could not find attack record (%d)!\n", iIndex );

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecordManager::RemoveRecord( CDOTA_AttackRecord *pRecord )
{
	if ( m_AttackRecords.FindAndRemove( pRecord ) == false )
	{
		Warning( "CDOTA_AttackRecordManager::RemoveRecord - Tried to remove attack record that does not exist!\n");
	}
	else
	{
		delete pRecord;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecordManager::RemoveRecordByIndex( long iIndex )
{
	for ( int i = 0; i < m_AttackRecords.Count(); i++ )
	{
		CDOTA_AttackRecord *pRecord = m_AttackRecords[i];

		if ( pRecord && pRecord->m_iRecord == iIndex )
		{
			m_AttackRecords.Remove( i );
			delete pRecord;

			return;
		}	
	}

	Warning( "CDOTA_AttackRecordManager::RemoveRecordByIndex - Tried to remove attack record that does not exist (%d)!\n", iIndex );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecordManager::FrameUpdatePostEntityThink( void )
{
	int iCount = m_AttackRecords.Count();

	//Msg( "Records: %d\n", iCount );

	for ( int i = iCount - 1; i >= 0; i-- )
	{
		CDOTA_AttackRecord *pRecord = m_AttackRecords[i];

		if ( pRecord )
		{
			if ( pRecord->UpdateRangedProjectile() == true )
				RemoveRecord( pRecord );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecord::CreateRangedProjectile( string_t effectname, int iMoveSpeed, Vector vSpawnOrigin )
{
	if ( m_hSource == NULL || m_hTarget == NULL )
		return;

#ifdef GAME_DLL

	for ( int i = 1; i < gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );

		if ( !pPlayer )
			continue;

		if ( pPlayer->IsFakeClient() )
			continue;

		CSingleUserRecipientFilter filter( pPlayer );
		filter.MakeReliable();

		INetChannelInfo *nci = engine->GetPlayerNetInfo( pPlayer->entindex() ); 
		int flLatency =  nci->GetAvgLatency( FLOW_OUTGOING );
		int iNewSpeed = iMoveSpeed + (iMoveSpeed*(flLatency/1000.0f));
		
		UserMessageBegin( filter, "ProjectileCreation" );

			if ( vSpawnOrigin == vec3_origin )
			{
				WRITE_BOOL( false );
				
			}
			else
			{
				WRITE_BOOL( true );
				WRITE_VEC3COORD( vSpawnOrigin );
			}

			WRITE_EHANDLE( m_hSource );
			WRITE_EHANDLE( m_hTarget );
			WRITE_SHORT( GetParticleSystemIndex( STRING( effectname ) ) );
			WRITE_SHORT( iNewSpeed );
			WRITE_LONG( m_iRecord );
			WRITE_SHORT( DOTA_PROJECTILE_ATTACHMENT_ATTACK_1 );
		MessageEnd();
	}
	
#endif

	Vector vOrigin;

	if ( m_hSource )
	{
		m_hSource->GetBaseAnimating()->GetAttachment( GetProjectileAttachmentName( DOTA_PROJECTILE_ATTACHMENT_ATTACK_1 ), vOrigin );
	}
	else
	{
		vOrigin = vSpawnOrigin;
	}

	m_projectile.m_vOrigin = vOrigin;
	m_projectile.m_iMoveSpeed = iMoveSpeed;
	m_projectile.m_hTarget = m_hTarget;
	m_projectile.m_pRecord = this;
	m_projectile.m_bActive = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecord::RemoveRangedProjectile( void )
{
#ifdef GAME_DLL
	if ( m_projectile.m_bActive == true )
	{
		CReliableBroadcastRecipientFilter filter;

		UserMessageBegin( filter, "ProjectileDestroy" );
		WRITE_LONG( m_iRecord );
		MessageEnd();
	}

#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDOTA_AttackRecord::UpdateRangedProjectile( void )
{
	if ( m_bRangedAttack == false )
		return false;

	if ( m_projectile.m_bActive == false )
		return false;

	return m_projectile.UpdatePosition();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDOTA_AttackRecord::ProjectileArrived( void )
{
#ifdef GAME_DLL
	CDOTA_BaseNPC *pSource = ToDOTABaseNPC( m_hSource );
	if ( pSource )
	{
		pSource->HurtTarget( this );
	}
	
#endif
}

//-----------------------------------------------------------------------------
// Purpose: returns false as long as the projectile hasn't reached its destination
//-----------------------------------------------------------------------------
bool CDOTA_AttackRecordProjectile::UpdatePosition( void )
{
	if ( m_hTarget == NULL || m_hTarget->IsAlive() == false )
		return true;

	Vector vDestination;
	m_hTarget->GetBaseAnimating()->GetAttachment( GetProjectileAttachmentName( DOTA_PROJECTILE_ATTACHMENT_HITLOCATION ), vDestination );

	Vector vPreviousPos = m_vOrigin;

	Vector vVelocity = vDestination - m_vOrigin;
	VectorNormalize( vVelocity );
	Vector vDirPrev = vVelocity;

	vVelocity = vVelocity * m_iMoveSpeed;

	Vector vNewPosition = vPreviousPos + vVelocity * gpGlobals->frametime;

	m_vOrigin = vNewPosition;

	Vector vDirPost = vDestination - vNewPosition;
	VectorNormalize( vDirPost );

	float flLength = (vNewPosition - vDestination).Length2DSqr();

	//Check to see if we've gone past the target, velocity might be too high.
	float flDot = DotProduct( vDirPrev, vDirPost );
#ifdef GAME_DLL
	//NDebugOverlay::Box( m_vOrigin, Vector( 8, 8, 8 ), -Vector( 8, 8, 8 ), 255, 255, 0, 255, 0.1 );
#endif

	if ( flLength <= m_hTarget->WorldAlignMaxs().x * m_hTarget->WorldAlignMaxs().x  || flDot < 0.0f )
	{
		m_pRecord->ProjectileArrived();
		return true;
	}

	return false;
}