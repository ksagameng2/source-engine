#include "cbase.h"
#include "dota_animation.h"


void AddDOTAActivitiesToScope( void )
{
	VScriptAddEnumToRoot( ACT_DOTA_IDLE );
	VScriptAddEnumToRoot( ACT_DOTA_RUN );
	VScriptAddEnumToRoot( ACT_DOTA_ATTACK );
	VScriptAddEnumToRoot( ACT_DOTA_ATTACK_EVENT );
	VScriptAddEnumToRoot( ACT_DOTA_DIE );
	VScriptAddEnumToRoot( ACT_DOTA_FLINCH );
	VScriptAddEnumToRoot( ACT_DOTA_DISABLED );
	VScriptAddEnumToRoot( ACT_DOTA_CAST_ABILITY_1 );
	VScriptAddEnumToRoot( ACT_DOTA_CAST_ABILITY_2 );
	VScriptAddEnumToRoot( ACT_DOTA_CAST_ABILITY_3 );
	VScriptAddEnumToRoot( ACT_DOTA_CAST_ABILITY_4 );
	VScriptAddEnumToRoot( ACT_DOTA_OVERRIDE_ABILITY_1 );
	VScriptAddEnumToRoot( ACT_DOTA_OVERRIDE_ABILITY_2	);
	VScriptAddEnumToRoot( ACT_DOTA_OVERRIDE_ABILITY_3 );
	VScriptAddEnumToRoot( ACT_DOTA_OVERRIDE_ABILITY_4 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_ABILITY_1 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_ABILITY_2 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_ABILITY_3 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_ABILITY_4 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_END_ABILITY_1 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_END_ABILITY_2 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_END_ABILITY_3 );
	VScriptAddEnumToRoot( ACT_DOTA_CHANNEL_END_ABILITY_4 );
}