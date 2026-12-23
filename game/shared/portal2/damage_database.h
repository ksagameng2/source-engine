//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Manages damage information.
//
//=============================================================================//
#ifndef DAMAGE_DATABASE_H
#define DAMAGE_DATABASE_H

#include "igamesystem.h"

const unsigned MAX_DAMAGE_HITBOXES = 8;				// max number of hitboxes that can trigger a single wound
const unsigned MAX_EXCLUDED_DAMAGE_EFFECTS = 16;	// max number of effects that a single effect can be mutually-exclusive with
const unsigned MAX_GIBS = 16;						// max number of gibs a wound can cause
const unsigned MAX_PARTICLE_EFFECTS = 8;			// max number of particle effects that can be selected one for a wound
const unsigned MAX_DAMAGE_STRING_LENGTH = 64;		// max length of a statically allocated string in the hitbox damage system

enum DamageType
{
	DAMAGE_NONE			= 0x00000000,		// Nothing
	DAMAGE_HEAT			= DMG_BURN,			// Lasers
	DAMAGE_EXPLOSION	= DMG_BLAST,		// Explosions
	DAMAGE_FIZZLER		= DMG_DISSOLVE,		// Fizzlers
	DAMAGE_CORROSIVE	= DMG_ACID,			// Toxic goo
	DAMAGE_SLICE		= DMG_SLASH,		// Bridges, lasers
	DAMAGE_CRUSH		= DMG_CRUSH,		// Crushers
	DAMAGE_IMPACT		= DMG_FALL			// Any kind of impact besides crushers
};

// Note: Keep g_DamageScripts up-to-date with this enum...or else!
enum DamagedEntityType
{
	DAMAGED_TURRET,
	//DAMAGED_CAMERA,

	DAMAGED_ENTITY_TYPE_COUNT
};

struct DamageInfo
{
	char	damageEffectName[MAX_DAMAGE_STRING_LENGTH];

	int		hitBoxIndices[MAX_DAMAGE_HITBOXES];
	int		hitBoxCount;

	char	exclusionListStrings[MAX_EXCLUDED_DAMAGE_EFFECTS][MAX_DAMAGE_STRING_LENGTH];
	int		exclusionListIndices[MAX_EXCLUDED_DAMAGE_EFFECTS];
	int		exclusionCount;

	char	deathThroesAnimation[MAX_DAMAGE_STRING_LENGTH];

	int		damageType;

	char	gibModels[MAX_GIBS][MAX_DAMAGE_STRING_LENGTH];
	int		gibCount;
	float	gibSeparationSpeed;
	float	gibLifeTime;

	char	particleAttachment[MAX_DAMAGE_STRING_LENGTH];
	int		particleAttachmentHitbox;
	char	particleEffects[MAX_PARTICLE_EFFECTS][MAX_DAMAGE_STRING_LENGTH];
	int		particleEffectsChance[MAX_PARTICLE_EFFECTS];
	int		particleEffectTotalChance;
	int		particleEffectCount;

	bool	isFatalDamage;

	char	swapModelName[MAX_DAMAGE_STRING_LENGTH];
};

typedef CUtlVector<DamageInfo> DamageInfoVector;

class DamageDatabase : public CAutoGameSystem
{
public:
	DamageDatabase();

	virtual void LevelInitPreEntity();

	const DamageInfoVector& GetDamageInfoVector( DamagedEntityType entityType ) const;
	int FindPotentialDamageEffects( int *pPotentialDamageEffects, int maxDamageEffects, DamagedEntityType entityType, int damageType, int hitbox ) const;

private:
	DamageInfoVector m_DamageInfo[DAMAGED_ENTITY_TYPE_COUNT];

#ifdef GAME_DLL
	void PrecacheAssets() const;
#endif
};

extern DamageDatabase g_DamageDatabase;

#endif // ifndef DAMAGE_DATABASE_H
