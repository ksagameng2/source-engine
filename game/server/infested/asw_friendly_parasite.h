#ifndef _INCLUDED_ASW_FRIENDLY_PARASITE_H
#define _INCLUDED_ASW_FRIENDLY_PARASITE_H
#ifdef _WIN32
#pragma once
#endif

#include "asw_parasite.h"


class CASW_Friendly_Parasite : public CASW_Parasite
{
	DECLARE_CLASS( CASW_Friendly_Parasite, CASW_Parasite );
public:
	// DECLARE_SERVERCLASS();
	DECLARE_DATADESC();	

	virtual void Spawn();
	virtual Class_T		Classify( void ) { return (Class_T) CLASS_ASW_FRIENDLY_ALIEN; }

	static CASW_Friendly_Parasite *CreateLovableParasite( const Vector &origin );
};


#endif // _INCLUDED_ASW_FRIENDLY_PARASITE_H
