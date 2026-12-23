#ifndef _INCLUDED_ASW_MEATBUG_Large_H
#define _INCLUDED_ASW_MEATBUG_Large_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_meatbug.h"
#include "util_shared.h"

class CASW_Meatbug_Large : public CASW_Meatbug
{
public:

	DECLARE_CLASS( CASW_Meatbug_Large, CASW_Meatbug  );
	DECLARE_SERVERCLASS();

	virtual void Spawn();
	virtual void SetAlienQuality( ENPCQuality_t quality );
	virtual void Precache();
	Activity NPC_TranslateActivity( Activity activity );
	virtual float GetMeatbugMeleeDamage();

private:
	DEFINE_CUSTOM_AI;
};

#endif	//_INCLUDED_ASW_MEATBUG_LARGE_H
