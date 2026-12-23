//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef DOTA_ATTACK_RECORDS_H
#define DOTA_ATTACK_RECORDS_H
#ifdef _WIN32
#pragma once
#endif

#include "dota_animation.h"

class CDOTA_AttackRecord;

enum attackfail
{
	DOTA_ATTACK_RECORD_FAIL_NO = 0,
	DOTA_ATTACK_RECORD_FAIL_TERRAIN_MISS,
	DOTA_ATTACK_RECORD_FAIL_SOURCE_MISS,
	DOTA_ATTACK_RECORD_FAIL_TARGET_EVADED,
	DOTA_ATTACK_RECORD_FAIL_TARGET_INVULNERABLE,
};

enum
{
	DOTA_PROJECTILE_ATTACHMENT_ATTACK_1 = 0,
	DOTA_PROJECTILE_ATTACHMENT_ATTACK_2,
	DOTA_PROJECTILE_ATTACHMENT_HITLOCATION,
	DOTA_PROJECTILE_ATTACHMENT_LAST
};

enum
{
	DOTA_DAMAGE_CATEGORY_SPELL =0,
	DOTA_DAMAGE_CATEGORY_ATTACK =1,
};

class CDOTA_AttackRecordProjectile
{
public:

	CDOTA_AttackRecordProjectile()
	{
		m_bActive = false;
	}

	bool UpdatePosition( void );

	EHANDLE m_hTarget;
	int m_iMoveSpeed;
	Vector m_vOrigin;
	CDOTA_AttackRecord *m_pRecord;
	bool m_bActive;
};

class CDOTA_AttackRecord
{
public:
	CDOTA_AttackRecord()
	{
		m_iFailType = DOTA_ATTACK_RECORD_FAIL_NO;
		m_iRecord = 0;
		m_iDamage = 0;
		m_iDamageMagical = 0;
		m_iDamagePhysical = 0;
		m_iDamagePure = 0;
		m_iDamageCategory = DOTA_DAMAGE_CATEGORY_ATTACK;
		m_flCriticalBonus = 100;
		m_animation = ACT_DOTA_ATTACK;
		m_bRangedAttack = false;
	}
	~CDOTA_AttackRecord()
	{
		RemoveRangedProjectile();
	}

	bool operator==( const CDOTA_AttackRecord &val ) const 
	{ 
		return val.m_iRecord == m_iRecord; 
	}


	bool IsCritical( void ) { return m_flCriticalBonus > 100; }
	Activity GetAttackAnimation( void ) { return m_animation; }

	void CreateRangedProjectile( string_t effectname, int iMoveSpeed, Vector vSpawnOrigin = vec3_origin );
	void RemoveRangedProjectile( void );
	bool UpdateRangedProjectile( void );

	void ProjectileArrived( void );

	EHANDLE m_hSource;
	EHANDLE m_hInflictor;
	EHANDLE m_hTarget;
	int		m_iDamage;
	int		m_iDamagePhysical;
	int		m_iDamageMagical;
	int		m_iDamagePure;
	long	m_iRecord;
	int		m_iDamageCategory;
	int		m_iFailType;
	int		m_iDamageType;
	bool	m_bAttack;
	bool	m_bRangedAttack;
	Activity m_animation;

	float	m_flCriticalBonus;

	CDOTA_AttackRecordProjectile m_projectile;
};

class CDOTA_AttackRecordManager : public CAutoGameSystemPerFrame 
{
public:

	CDOTA_AttackRecordManager()
	{
		LevelInitPostEntity();
	}

	virtual void LevelInitPostEntity( void )
	{
		m_AttackRecords.PurgeAndDeleteElements();
		m_iRecordsCount = 0;
	}

	virtual void FrameUpdatePostEntityThink( void );

	CDOTA_AttackRecord *AddNewAttackRecord( void );
	CDOTA_AttackRecord *GetRecordByIndex( long iIndex );
	void RemoveRecordByIndex( long iIndex );
	void RemoveRecord( CDOTA_AttackRecord *pRecord );

	CUtlVector< CDOTA_AttackRecord * > m_AttackRecords;

	long m_iRecordsCount;
};

CDOTA_AttackRecordManager *GetAttackRecordsManager( void );
const char *GetProjectileAttachmentName( int iAttachment );


#endif // DOTA_ATTACK_RECORDS_H
