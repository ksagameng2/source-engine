#include "cbase.h"
#include "asw_buff_threat.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#endif
#include "particle_parse.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_threat, CASW_Buff_Threat );

#ifdef GAME_DLL
void CASW_Buff_Threat::OnOuterAddThreat( CBaseEntity *pThreatSource, float *pThreat )
{
	BaseClass::OnOuterAddThreat( pThreatSource, pThreat );

	if ( !GetOuter() )
		return;

	if ( pThreatSource != GetBuffSource() )
	{
		*pThreat = 0.0f;
	}
}
#endif 