#ifndef _INCLUDED_ASW_ZOMBIE_FAST_H
#define _INCLUDED_ASW_ZOMBIE_FAST_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_zombie.h"
#include "util_shared.h"


class CASW_Zombie_Fast : public CASW_Zombie
{
public:

	DECLARE_CLASS( CASW_Zombie_Fast, CASW_Zombie  );

	void Spawn();
	void Precache();
	// sounds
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

};

#endif	//_INCLUDED_ASW_ZOMBIE_FAST_H
