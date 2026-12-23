//=========== Copyright © Valve Corporation, All rights reserved. =============//
//
//=============================================================================//
#include "cbase.h"
#include "dota_shareddefs.h"

extern const char *g_aHeroesNames[DOTA_HEROES_COUNT] =
{
	"Unknown",
	"Anti-Mage",
	"Bane",
	"Beastmaster",
	"Crystal Maiden",
	"Earthshaker",
	"Juggernaut",
	"Kunkka",
	"Leoric",
	"Lina",
	"Lion",
	"Mirana",
	"Puck",
	"Pudge",
	"Rhasta",
	"Slardar",
	"Tidehunter",
	"Vengeful Spirit",
	"Windrunner",
	"Witch Doctor",
	"Zeus"
};

const char *g_DOTAInvalidOrderText[ DOTA_INVALID_ORDER_COUNT ] =
{
	"Unit is not controllable by the ordering player.",
	"Unit is not an NPC.",
	"Specified ability is not actually an ability.",
	"Unrecognized order identifier.",
	"Order requires an ability but none was specified.",
	"Order requires an NPC target, but specified target is not an NPC.",
	"Target tree's index is out of range.",
	"Target entity index is out of range.",
	"Order requires an item ability, but specified ability is not an item.",
	"Order requires a physical item target, but specified target is not a physical item.",
	"Ability is not owned by specified unit.",
	"Ability cannot be upgraded.",
	"Hero does not have any ability points to upgrade the ability.",
	"Unit does not have enough mana to cast ability.",
	"Ability's cooldown has not expired.",
	"Ability can't be cast before it is learned.",
	"Passive abilities cannot be cast.",
};

