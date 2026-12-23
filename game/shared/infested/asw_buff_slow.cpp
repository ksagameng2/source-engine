#include "cbase.h"
#include "asw_buff_slow.h"

#include "asw_buff_class_map.h"
#include "asw_marine_skills.h"

#include "asw_alien_shared.h"
#ifdef CLIENT_DLL
	#include "c_asw_alien.h"
#else
	#include "asw_alien.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_slow, CASW_Buff_Slow );

#ifdef GAME_DLL
void CASW_Buff_Slow::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	BaseClass::Init( iBuffID, flDuration, bGenerateAttributes );
	m_flSlowFactor = 0.75; //GetSkillDetails()->GetValue( "amount", GetSkillPoints() );	// FIXME: Arg, not as easy as I expected
	assert_cast<CASW_Alien *>(GetOuter())->SetSlowFactor( m_flSlowFactor ) ;
}

void CASW_Buff_Slow::BuffRemoved()
{
	if ( GetOuter() )
	{
		assert_cast<CASW_Alien *>(GetOuter())->SetSlowFactor( 0.0f ) ;
	}
}
#endif