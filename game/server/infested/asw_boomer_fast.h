#ifndef _INCLUDED_ASW_BOOMER_FAST_H
#define _INCLUDED_ASW_BOOMER_FAST_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_meatbug.h"
#include "util_shared.h"

class CASW_Boomer_Fast : public CASW_Meatbug
{
public:

	DECLARE_CLASS( CASW_Boomer_Fast, CASW_Meatbug );
	DECLARE_SERVERCLASS();

	virtual void Spawn();
	virtual void SetAlienQuality( ENPCQuality_t quality );
	virtual void Precache();
	// sounds
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void AlertSound();
	virtual void DeathSound( const CTakeDamageInfo &info );
	virtual void AttackSound();
	virtual void AttackHitSound( void );
	virtual void AttackMissSound( void );
	virtual void IdleSound();
	virtual bool ShouldPlayIdleSound( void ) { return false; }
	virtual void FootstepSound( bool fRightFoot );
	virtual void FootscuffSound( bool fRightFoot );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual Activity NPC_TranslateActivity( Activity baseAct );
	void BoomerExplode( Vector vDir );
	static float s_fNextPainSoundTime;
private:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_BOOMER_FAST_H
