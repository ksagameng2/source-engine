#ifndef _INCLUDED_ASW_BUFF_BIFURCATE_H
#define _INCLUDED_ASW_BUFF_BIFURCATE_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Bifurcate C_ASW_Buff_Bifurcate
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"
#include "utlsortvector.h"

	// really a debuff: after a few seconds, the alien splits in twain
class CASW_Buff_Bifurcate : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Bifurcate, CASW_Buff );
public:	

#ifdef GAME_DLL
	// virtual void			OnOuterEvent_Killed( const CTakeDamageInfo& info );
	virtual void			Update( float flFrameTime );

protected:

	/// bifurcate the alien that owns me.
	void BifurcateAlien();
#endif
};



#endif // _INCLUDED_ASW_BUFF_BIFURCATE_H