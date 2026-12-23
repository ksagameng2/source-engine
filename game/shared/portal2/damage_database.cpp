//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: Manages damage information.
//
//=============================================================================//

#include "cbase.h"
#include "damage_database.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar max_hitbox_damage_effects_per_entity("max_hitbox_damage_effects_per_entity", "2", FCVAR_DEVELOPMENTONLY | FCVAR_REPLICATED, "Maximum number of damage effects an entity can have.");
ConVar hitbox_damage_enabled("hitbox_damage_enabled", "0", FCVAR_DEVELOPMENTONLY | FCVAR_REPLICATED, "Enable/disable hitbox damage.");

char const *const g_DamageScripts[DAMAGED_ENTITY_TYPE_COUNT] =
{
	"scripts/damageinfo_turret",
	//"scripts/damageinfo_camera"
};

DamageDatabase g_DamageDatabase;

bool ReadDamageCutoutDataFromFile( DamageInfoVector &damageCutoutInfoArray, IFileSystem* filesystem, const char* szCutoutDataFilename, const unsigned char* pICEKey );
int ParseStringToIntArray( const char* pString, int* pIntArray, int nMaxArray );
int ParseStringToExclusionArray( const char* pString, char ppStringArray[MAX_EXCLUDED_DAMAGE_EFFECTS][MAX_DAMAGE_STRING_LENGTH], int nMaxArray );
int ParseStringToGibArray( const char* pString, const char* modelPath, char ppStringArray[MAX_GIBS][MAX_DAMAGE_STRING_LENGTH], int nMaxArray );
int ParseStringToEffectArray( const char* pString, char ppEffectArray[MAX_PARTICLE_EFFECTS][MAX_DAMAGE_STRING_LENGTH], int pChanceArray[MAX_PARTICLE_EFFECTS], int nMaxArray );
void ReadMaterialValues( KeyValues* pKeyValues, int index, DamageInfo &newInfo );
void ParseStringToVector( const char* pString, Vector &vector );

DamageDatabase::DamageDatabase()
	: CAutoGameSystem( "DamageDatabase" )
{
}

void DamageDatabase::LevelInitPreEntity()
{
	for( int i = 0; i < ARRAYSIZE(g_DamageScripts); ++i )
	{
		AssertMsg( g_DamageScripts[i] != NULL, "Missing damage script." );
		if( g_DamageScripts[i] )
			ReadDamageCutoutDataFromFile(m_DamageInfo[i], filesystem, g_DamageScripts[i], g_pGameRules->GetEncryptionKey() );
	}

#ifdef GAME_DLL
	PrecacheAssets();
#endif
}

const DamageInfoVector& DamageDatabase::GetDamageInfoVector( DamagedEntityType entityType ) const
{
	AssertMsg( entityType < DAMAGED_ENTITY_TYPE_COUNT, "Damaged entity type is invalid and will cause an out-of-bounds array index." );
	return m_DamageInfo[entityType];
}

int DamageDatabase::FindPotentialDamageEffects( int *pPotentialDamageEffects, int maxDamageEffects, DamagedEntityType entityType, int damageType, int hitbox ) const
{
	const DamageInfoVector& damageInfo = GetDamageInfoVector( entityType );

	int potentialDamageEffectCount = 0;
	for( int damageIndex = 0;
		 damageIndex < damageInfo.Count() && potentialDamageEffectCount < maxDamageEffects;
		 ++damageIndex )
	{
		// Ignore wounds with the wrong type
		if( ( damageInfo[damageIndex].damageType & damageType ) == 0 )
			continue;

		if( hitbox != -1 )
		{
			for( int hitboxIndex = 0;
				 hitboxIndex < damageInfo[damageIndex].hitBoxCount && potentialDamageEffectCount < maxDamageEffects;
				 ++hitboxIndex )
			{
				if( ( damageInfo[damageIndex].hitBoxIndices[hitboxIndex] >= 0 ) &&
					( damageInfo[damageIndex].hitBoxIndices[hitboxIndex] == hitbox ) )
				{
					pPotentialDamageEffects[potentialDamageEffectCount++] = damageIndex;
				}
			}
		}
		else
		{
			pPotentialDamageEffects[potentialDamageEffectCount++] = damageIndex;
		}
	}

	return potentialDamageEffectCount;
}

#ifdef GAME_DLL
void DamageDatabase::PrecacheAssets() const
{
	// Precache all gibs and swap models
	for( int damageInfoIndex = 0; damageInfoIndex < DAMAGED_ENTITY_TYPE_COUNT; ++damageInfoIndex )
	{
		const DamageInfoVector& damageInfo = m_DamageInfo[damageInfoIndex];
		for( int i = 0; i < damageInfo.Count(); ++i )
		{
			// Swap Model
			CBaseEntity::PrecacheModel( damageInfo[i].swapModelName );

			// Gibs
			for( int j = 0; j < damageInfo[i].gibCount; ++j )
			{
				CBaseEntity::PrecacheModel( damageInfo[i].gibModels[j] );
			}

			// Particles
			for( int j = 0; j < damageInfo[i].particleEffectCount; ++j )
			{
				PrecacheParticleSystem( damageInfo[i].particleEffects[j] );
			}
		}
	}
}
#endif

bool ReadDamageCutoutDataFromFile( DamageInfoVector &damageInfoArray, IFileSystem* filesystem, const char *szCutoutDataFilename, const unsigned char *pICEKey )
{
	if( damageInfoArray.Count() > 0 )
		return false;

	MEM_ALLOC_CREDIT();
	KeyValues *pKV = ReadEncryptedKVFile( filesystem, szCutoutDataFilename, pICEKey );
	if ( !pKV )
		return false;

	char const* modelPath = "";
	{
		KeyValues* pKey = pKV->FindKey( "ModelPath", false );
		if( pKey )
			modelPath = pKey->GetString();
	}

	for( KeyValues* pMainDamageKeyValues = pKV->GetFirstTrueSubKey();
		 pMainDamageKeyValues != NULL;
		 pMainDamageKeyValues = pMainDamageKeyValues->GetNextTrueSubKey() )
	{
		DamageInfo newInfo;

		// Swap model name
		KeyValues* pKey = pMainDamageKeyValues->FindKey( "SwapModel", false );
		if ( pKey )
			V_snprintf( newInfo.swapModelName, MAX_DAMAGE_STRING_LENGTH, "%s/%s.mdl", modelPath, pKey->GetString() );
		else
			newInfo.swapModelName[0] = 0;

		// Hit Boxes
		pKey = pMainDamageKeyValues->FindKey( "HitBoxes", false );
		newInfo.hitBoxCount = pKey ? ParseStringToIntArray( pKey->GetString(), newInfo.hitBoxIndices, MAX_DAMAGE_HITBOXES ) : 0;

		// Exclusion List
		pKey = pMainDamageKeyValues->FindKey( "ExclusionList", false );
		newInfo.exclusionCount = pKey ? ParseStringToExclusionArray( pKey->GetString(), newInfo.exclusionListStrings, MAX_EXCLUDED_DAMAGE_EFFECTS ) : 0;

		// Death Throes Animations
		newInfo.deathThroesAnimation[0] = 0;
		pKey = pMainDamageKeyValues->FindKey( "DeathThroes", false );
		if ( pKey  )
		{
			V_strncpy( newInfo.deathThroesAnimation, pKey->GetString(), MAX_DAMAGE_STRING_LENGTH );
		}

		// Damage Type
		pKey = pMainDamageKeyValues->FindKey( "Type", false );
		if ( !pKey ) continue;
		newInfo.damageType = DAMAGE_NONE;
		if ( V_stristr( pKey->GetString(), "heat" ) != 0 )
			newInfo.damageType |= DAMAGE_HEAT;
		if ( V_stristr( pKey->GetString(), "explosion") != 0 )
			newInfo.damageType |= DAMAGE_EXPLOSION;
		if ( V_stristr( pKey->GetString(), "fizzler") != 0 )
			newInfo.damageType |= DAMAGE_FIZZLER;
		if ( V_stristr( pKey->GetString(), "corrosive") != 0 )
			newInfo.damageType |= DAMAGE_CORROSIVE;
		if ( V_stristr( pKey->GetString(), "slice") != 0 )
			newInfo.damageType |= DAMAGE_SLICE;
		if ( V_stristr( pKey->GetString(), "crush") != 0 )
			newInfo.damageType |= DAMAGE_CRUSH;
		if ( V_stristr( pKey->GetString(), "impact") != 0 )
			newInfo.damageType |= DAMAGE_IMPACT;

		// If the damage is fatal
		pKey = pMainDamageKeyValues->FindKey( "Fatal", false );
		newInfo.isFatalDamage = pKey ? pKey->GetBool() : false;

		// Gibs this wound generates
		pKey = pMainDamageKeyValues->FindKey( "Gibs", false );
		newInfo.gibCount = ParseStringToGibArray( pKey->GetString(), modelPath, newInfo.gibModels, MAX_GIBS );

		// Gib Lifetime
		pKey = pMainDamageKeyValues->FindKey( "Gib Lifetime", false );
		newInfo.gibLifeTime = pKey ? pKey->GetFloat() : 0.0f;

		// Gib Separation Speed
		pKey = pMainDamageKeyValues->FindKey( "Gib Speed", false );
		newInfo.gibSeparationSpeed = pKey ? pKey->GetFloat() : 0.0f;

		// Attachment point for the particle effect
		pKey = pMainDamageKeyValues->FindKey( "ParticleAttach", false );
		newInfo.particleAttachment[0] = 0;
		if ( pKey )  // ParticleAttach is optional
		{
			V_strncpy( newInfo.particleAttachment, pKey->GetString(), MAX_DAMAGE_STRING_LENGTH );
		}

		// Attachment hitbox for the particle effect
		pKey = pMainDamageKeyValues->FindKey( "ParticleAttachHitbox", false );
		newInfo.particleAttachmentHitbox = -1;
		if ( pKey )  // ParticleAttach is optional
		{
			newInfo.particleAttachmentHitbox = pKey->GetInt();
		}

		// Particle effects
		pKey = pMainDamageKeyValues->FindKey( "ParticleEffect", false );
		newInfo.particleEffectCount = ParseStringToEffectArray( pKey->GetString(), newInfo.particleEffects, newInfo.particleEffectsChance, MAX_PARTICLE_EFFECTS );
		newInfo.particleEffectTotalChance = 0;
		for ( int j = 0; j < newInfo.particleEffectCount; ++j )
		{
			newInfo.particleEffectTotalChance += newInfo.particleEffectsChance[j];
		}

		V_snprintf( newInfo.damageEffectName, MAX_DAMAGE_STRING_LENGTH, "%s", pMainDamageKeyValues->GetName() );
		damageInfoArray.AddToTail( newInfo );
	}

	/*
	// Convert exclusion lists to indices
	for( int i = 0; i < damageInfoArray.Count(); ++i )
	{
		for( int j = 0; j < damageInfoArray[i].exclusionCount; ++j )
		{
			damageInfoArray[i].exclusionListIndices[j] = -1;

			for( int k = 0; k < damageInfoArray.Count(); ++k )
			{
				char szExcludedModelName[MAX_DAMAGE_STRING_LENGTH];
				V_snprintf( szExcludedModelName, MAX_DAMAGE_STRING_LENGTH, "%s/%s.mdl", modelPath, damageInfoArray[i].exclusionListStrings[j] );

				if ( V_stricmp(szExcludedModelName, damageInfoArray[k].swapModelName ) == 0 )
				{
					damageInfoArray[i].exclusionListIndices[j] = k;
					break;
				}
			}

			if( damageInfoArray[i].exclusionListIndices[j] == -1 )
			{
				Warning( "Unable to find cutout model for '%s' on wound exclusion list!", damageInfoArray[i].exclusionListStrings[j] );
			}
		}
	}
	*/

	// ****
	// Convert exclusion lists to indices
	for( int i = 0; i < damageInfoArray.Count(); ++i )
	{
		for( int j = 0; j < damageInfoArray[i].exclusionCount; ++j )
		{
			damageInfoArray[i].exclusionListIndices[j] = -1;

			for( int k = 0; k < damageInfoArray.Count(); ++k )
			{
				if( V_stricmp( damageInfoArray[i].exclusionListStrings[j], damageInfoArray[k].damageEffectName ) == 0 )
				{
					damageInfoArray[i].exclusionListIndices[j] = k;
					break;
				}
			}

			if( damageInfoArray[i].exclusionListIndices[j] == -1 )
			{
				Warning( "Unable to find exclusion %s for damage effect %s.\n", damageInfoArray[i].exclusionListStrings[j], damageInfoArray[i].damageEffectName );
			}
		}
	}
	// ****

	pKV->deleteThis();
	return true;
}

int ParseStringToIntArray( const char *pString, int *pIntArray, int nMaxArray )
{
	int nInts = 0;

	char buffer[1024];
	V_strncpy( buffer, pString, 1024 );

	char *pBuffer = buffer;
	char *pSpace = V_stristr( pBuffer, " " );

	while ( pSpace && ( nInts < ( nMaxArray - 1) ) )
	{
		*pSpace = '\0';
		pIntArray[nInts++] = V_atoi( pBuffer );

		pBuffer = pSpace + 1;
		pSpace = V_stristr( pBuffer, " " );
	}

	if ( *pBuffer )
	{
		pIntArray[nInts++] = V_atoi( pBuffer );
	}
	return nInts;
}

int ParseStringToExclusionArray( const char *pString, char ppStringArray[MAX_EXCLUDED_DAMAGE_EFFECTS][MAX_DAMAGE_STRING_LENGTH], int nMaxArray )
{
	int nStrings = 0;

	if ( V_strlen( pString ) )
	{
		char buffer[1024];
		V_strncpy( buffer, pString, 1024 );

		char *pBuffer = buffer;
		char *pSpace = V_stristr( pBuffer, " " );

		while ( pSpace && ( nStrings < ( nMaxArray - 1) ) )
		{
			*pSpace = '\0';
			V_strncpy( ppStringArray[nStrings++], pBuffer, MAX_DAMAGE_STRING_LENGTH );

			pBuffer = pSpace + 1;
			pSpace = V_stristr( pBuffer, " " );
		}

		V_strcpy(ppStringArray[nStrings++], pBuffer);
	}

	return nStrings;
}

int ParseStringToGibArray( const char* pString, const char* modelPath, char ppStringArray[MAX_GIBS][MAX_DAMAGE_STRING_LENGTH], int nMaxArray )
{
	int nStrings = 0;

	if( V_strlen( pString ) )
	{
		char buffer[1024];
		V_strncpy( buffer, pString, 1024 );

		char *pBuffer = buffer;
		char *pSpace = V_stristr( pBuffer, " " );

		while( pSpace && ( nStrings < ( nMaxArray - 1) ) )
		{
			*pSpace = '\0';
			V_snprintf( ppStringArray[nStrings++], MAX_DAMAGE_STRING_LENGTH, "%s/%s.mdl", modelPath, pBuffer );

			pBuffer = pSpace + 1;
			pSpace = V_stristr( pBuffer, " " );
		}

		V_snprintf( ppStringArray[nStrings++], MAX_DAMAGE_STRING_LENGTH, "%s/%s.mdl", modelPath, pBuffer );
	}

	return nStrings;
}

int ParseStringToEffectArray( const char *pString, char ppEffectArray[MAX_PARTICLE_EFFECTS][MAX_DAMAGE_STRING_LENGTH], int pChanceArray[MAX_PARTICLE_EFFECTS], int nMaxArray )
{
	int nStrings = 0;

	if ( V_strlen( pString ) )
	{
		char buffer[1024];
		V_strncpy( buffer, pString, 1024 );

		char *pBuffer = buffer;
		char *pSpace = V_stristr( pBuffer, " " );

		while ( pSpace && ( nStrings < ( nMaxArray - 1) ) )
		{
			*pSpace = '\0';
			V_strncpy( ppEffectArray[nStrings], pBuffer, MAX_DAMAGE_STRING_LENGTH );

			pBuffer = pSpace + 1;
			pSpace = V_stristr( pBuffer, " " );

			if ( pSpace )
			{
				*pSpace = '\0';
				pChanceArray[nStrings] = V_atoi( pBuffer );

				pBuffer = pSpace + 1;
				pSpace = V_stristr( pBuffer, " " );
			}
			else
			{
				pChanceArray[nStrings] = V_atoi( pBuffer );
			}

			nStrings++;
		}
	}

	return nStrings;
}

//void ReadMaterialValues( KeyValues *pKeyValues, int index, DamageInfo &newInfo )
//{
//	KeyValues *pMatValue;
//
//	// center
//	pMatValue = pKeyValues->FindKey( "Center", false );
//	if ( pMatValue )
//	{
//		ParseStringToVector( pMatValue->GetString(), newInfo.m_MatData[index].m_vCenter );
//	}
//
//	// scale
//	pMatValue = pKeyValues->FindKey( "Scale", false );
//	if ( pMatValue )
//	{
//		ParseStringToVector( pMatValue->GetString(), newInfo.m_MatData[index].m_vScale );
//	}
//
//	// lookat
//	pMatValue = pKeyValues->FindKey( "Lookat", false );
//	if ( pMatValue )
//	{
//		ParseStringToVector( pMatValue->GetString(), newInfo.m_MatData[index].m_vLookat );
//	}
//	// up
//	pMatValue = pKeyValues->FindKey( "Up", false );
//	if ( pMatValue )
//	{
//		ParseStringToVector( pMatValue->GetString(), newInfo.m_MatData[index].m_vUp );
//	}
//}

void ParseStringToVector( const char *pString, Vector &vector )
{
	char buffer[1024];
	V_strncpy( buffer, pString, 1024 );

	char *pBuffer = buffer;
	char *pSpace = V_stristr( pBuffer, " " );

	if ( pSpace )
	{
		*pSpace = '\0';
		vector.x = V_atof( pBuffer );

		pBuffer = pSpace + 1;
		pSpace = V_stristr( pBuffer, " " );

		if ( pSpace )
		{
			*pSpace = '\0';
			vector.y = V_atof( pBuffer );

			pBuffer = pSpace + 1;
			vector.z = V_atof( pBuffer );
		}
	}
}
