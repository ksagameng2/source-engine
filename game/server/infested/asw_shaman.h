#ifndef _INCLUDED_ASW_SHAMAN_H
#define _INCLUDED_ASW_SHAMAN_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_alien.h"
#include "ai_blended_movement.h"
#include "util_shared.h"
#include "ai_speech.h"


class CASW_Shaman : public CAI_ExpresserHostWithData<CASW_BlendedAlien, CAI_Expresser>
{
public:

	DECLARE_CLASS( CASW_Shaman, CAI_ExpresserHostWithData  );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual	void		Spawn();
	virtual void		Precache();

	virtual float		GetMovementSpeedModifier();
	virtual float		MaxYawSpeed( void );

	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_SHAMAN; }

	virtual void		HandleAnimEvent( animevent_t *pEvent );

	// sounds
	virtual void PainSound( const CTakeDamageInfo &info );
	virtual void DeathSound( const CTakeDamageInfo &info );

protected:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_SHAMAN_H
