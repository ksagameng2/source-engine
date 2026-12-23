#include "cbase.h"
#include "asw_buff_shrink.h"

#include "asw_buff_class_map.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_shrink, CASW_Buff_Shrink );

#ifdef GAME_DLL
void CASW_Buff_Shrink::Init( int iBuffID, float flDuration, bool bGenerateAttributes )
{
	BaseClass::Init( iBuffID, flDuration, bGenerateAttributes );
	m_flSizeScale = GetSkillDetails()->GetValue( "size1", GetSkillPoints() );
	assert_cast<CBaseAnimating *>(GetOuter())->SetModelScale( fsel(m_flSizeScale, m_flSizeScale, 1.0f) ) ;
}

void CASW_Buff_Shrink::BuffRemoved()
{
	if ( GetOuter() )
	{
		assert_cast<CBaseAnimating *>( GetOuter() )->SetModelScale( 1.0f ) ;
	}
}
#endif