#include "cbase.h"
#include "asw_buff_explode_on_death.h"
#include "persistent_items.h"
#include "persistent_item_system.h"
#include "utldict.h"
#include "filesystem.h"
#include "asw_buff_class_map.h"
#ifdef CLIENT_DLL
#include "c_asw_marine.h"
#else
#include "asw_marine.h"
#include "asw_npc_data.h"
#include "asw_alien.h"
#endif
#include "particle_parse.h"
#include "asw_util_shared.h"
#include "asw_gamerules.h"
#include "asw_marine_skills.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------

LINK_BUFF_TO_CLASS( asw_buff_explode_on_death, CASW_Buff_Explode_On_Death );

#ifdef GAME_DLL

/// We scale the radius and damage of the volatile injection explosion
/// proportionally to the ratio of the exploding alien's max hitpoints 
/// to that of a drone of the same level.
/// This is so that bigger aliens make bigger bangs.
static float ComputeExplosionScaling( const CASW_Alien *pKaboomed )
{
	// compute our health as relative to a drone of same level
	static CASW_Alien_Health_Curve referenceHealthPerLevel("asw_drone");

	if (!pKaboomed) 
		return 1.0f;

	// everything is compared to a drone 

	// hit points of a drone of this level
	float flReferenceHP = referenceHealthPerLevel.ComputeHealthForLevel( pKaboomed->GetLevel() );

	const float flKboomMaxHealth = pKaboomed->GetMaxHealth();
	float flRatio = flKboomMaxHealth / flReferenceHP;

	// from a ratio of 0 to 1, return a value 0.5 .. 1, biased towards one (so that 
	// there is a high slope at the beginning, tapering off.) Above that, scale linearly
	// with ratio.
	return fsel( flKboomMaxHealth - flReferenceHP,  // maxhealth >= flReferenceHP ?
				 1 + 0.5f * (flRatio - 1),			 // flRatio :  // slopes up at 1/2 after hitting 1
				 0.5f * ( 1 + Bias( flRatio, 0.75f ) ) // a number 0.5, 1]
				);

}

void CASW_Buff_Explode_On_Death::OnOuterEvent_Killed( const CTakeDamageInfo& info )
{
	BaseClass::OnOuterEvent_Killed( info );

	if ( !GetOuter() )
		return;

	float flRadius = 300.0f;
	float flDamage = 100;

	CASW_Skill_Details *pSkill = GetSkillDetails();
	if ( pSkill )
	{
		flRadius = pSkill->GetValue( CASW_Skill_Details::Radius, GetSkillPoints() );
		flDamage = pSkill->GetValue( CASW_Skill_Details::Damage, GetSkillPoints() );
	}	

	float flScale = 1.0f;
	CASW_Alien *pOuterCC = assert_cast< CASW_Alien * >(GetOuter());
	if ( pOuterCC )
	{
		flScale = ComputeExplosionScaling( pOuterCC );
	}

	DispatchParticleEffect( "explosion_grenade", GetOuter()->GetAbsOrigin(), QAngle( 0, 0, 0 ) );
	GetOuter()->EmitSound( "ASWGrenade.Explode" );
	UTIL_ASW_ScreenShake( GetOuter()->GetAbsOrigin(), 25.0, 150.0, 1.0, 750, SHAKE_START );

	ASWGameRules()->RadiusDamage( CTakeDamageInfo( GetOuter(), GetBuffSource(), flScale * flDamage, DMG_BLAST ),
		GetOuter()->GetAbsOrigin(), flScale * flRadius, CLASS_NONE, NULL, true );
}




// this function doesn't compile to anything, it's just to throw a warning
// if you break the size assumption of CASW_Alien_Health_Curve::tuple_t
static void CT_Assert_Health_Curve_Data_Sizes()
{
	COMPILE_TIME_ASSERT( sizeof(CASW_Alien_Health_Curve::tuple_t) == 4 );
};

// quadratic interpolation via Lagrange's method. 
// there's probably a more efficient way to compute this.
static float QuadraticInterpolateLagrange( const float x0, const float y0,  // three 
										   const float x1, const float y1,  // input 
										   const float x2, const float y2,  // points
										   const float t ) // x value assumed > x0 and < x2
{
	// calculate coefficients Q, R, S (just arbitrarily named to reduce computational congestion)
	const float Q = ( ( t - x1 ) * ( t - x2 ) ) / ( ( x0 - x1 ) * ( x0 - x2 ) );
	const float R = ( ( t - x0 ) * ( t - x2 ) ) / ( ( x1 - x0 ) * ( x1 - x2 ) );
	const float S = ( ( t - x0 ) * ( t - x1 ) ) / ( ( x2 - x0 ) * ( x2 - x1 ) );
	return Q * y0 + R * y1 + S * y2;
}

float CASW_Alien_Health_Curve::ComputeHealthForLevel( unsigned int nlevel )
{
	const int nPoints = CountPoints();
	int nlbIdx;
	if ( nPoints == 0 || !IsValid() )
	{
		// argh!
		AssertMsg( false, "Tried to compute health from uninitialized CASW_Alien_Health_Curve\n" );
		Warning( "Tried to compute health from uninitialized CASW_Alien_Health_Curve\n" );
		return -1;
	}
	else if ( nlevel <= m_DataPoints[0].nLevel )
	{
		// below min point, return the min
		return m_DataPoints[0].nMaxHealth;
	}
	else if ( nlevel >= m_DataPoints[nPoints - 1].nLevel )
	{
		// below min point, return the min
		return m_DataPoints[nPoints - 1].nMaxHealth;
	}
	else
	{
		nlbIdx = FindLastPointLessThan( nlevel );
		if ( m_DataPoints[nlbIdx].nLevel == nlevel )
		{
			return m_DataPoints[nlbIdx].nMaxHealth;
		}
	}

	// else the given level is within the range of our data set, but not a given point...
	// should have at least two points, since any one-point data set would
	// have been caught above.
	Assert( nPoints > 1 );

	switch ( nPoints )
	{
		/* these are can't-happens: 
	case 0:  // AAAIIIEEEEE!
	{
		AssertMsg( false, "Tried to compute health from uninitialized CASW_Alien_Health_Curve\n" );
		Warning( "Tried to compute health from uninitialized CASW_Alien_Health_Curve\n" );
		return -1;
	}
	case 1: // only one point, return that
		{
			return m_DataPoints[0].nMaxHealth;
		}
		*/

	case 2: // linear interpolation
		{
			const tuple_t &bottom = m_DataPoints[0];
			const tuple_t &top = m_DataPoints[1];
			return Lerp( ( nlevel - bottom.nLevel ) / ( top.nLevel - bottom.nLevel ),
						 bottom.nMaxHealth, top.nMaxHealth );
			break;
		}
	case 3: // quadratic interpolation
		{
			return QuadraticInterpolateLagrange( m_DataPoints[0].nLevel, m_DataPoints[0].nMaxHealth,
				m_DataPoints[1].nLevel, m_DataPoints[1].nMaxHealth,
				m_DataPoints[2].nLevel, m_DataPoints[2].nMaxHealth,
				nlevel );
			break;
		}
	default: // cubic interpolation from the four closest points.
		{
			Assert( nlbIdx + 1 < nPoints );
			const int idx0 = MAX( 0, nlbIdx - 1 );
			const int idx1 = nlbIdx;
			const int idx2 = nlbIdx+1;
			const int idx3 = MIN( nlbIdx+2, nPoints - 1 );
			// cubicspline expects a t value in [0,1], where 0 corresponds to idx1 and 1 corresponds to idx2
			float t = RemapVal( nlevel, m_DataPoints[idx1].nLevel, m_DataPoints[idx2].nLevel, 0, 1 );
			Vector result;
			Cubic_Spline_NormalizeX( m_DataPoints[idx0], m_DataPoints[idx1], m_DataPoints[idx2], m_DataPoints[idx3], t, result );
			Assert( ((int)(nlevel)) == RoundFloatToInt( result.x ) );
			return result.y;
		}
	}
}

int CASW_Alien_Health_Curve::FindLastPointLessThan( unsigned int nQueryLevel )
{
	Assert( IsValid() );
	const int ct = m_DataPoints.Count();
	for ( int i = ct ; --i >= 0 ; ) // loop backwards starting at count and ending at zero
	{
		if ( m_DataPoints[i].nLevel <= nQueryLevel )
			return i;
	}
	return 0;
}

CASW_Alien_Health_Curve::CASW_Alien_Health_Curve( const string_t &pszClassName )
{
	Init( pszClassName );
}

CASW_Alien_Health_Curve::CASW_Alien_Health_Curve( const char *    pszClassName )
{
	Init( AllocPooledString(pszClassName) );
}

void CASW_Alien_Health_Curve::Init( const string_t &pszClassName )
{
	if ( IsValid() )
	{
		AssertMsg( false, "Re-initializing already initalized CASW_Alien_Health_Curve\n" );
		m_DataPoints.RemoveAll();
	}

	Assert( !!pszClassName );
	m_sClassName = pszClassName;

	CASW_NPC_Tier_Table *pTable = ASWNPCData()->GetTierTable( m_sClassName.ToCStr() );
	Assert ( pTable );
	int numTiers = pTable ? pTable->GetNumTiers() : 0; // number of tiers for this alien
	if ( numTiers < 1 )
	{
		m_DataPoints.Purge();
		Warning( "No health point-per-tier information for %s\n", pszClassName.ToCStr() );
		Assert(false);
		return;
	}

	m_DataPoints.EnsureCapacity( numTiers );
	for ( int i = 0 ; i < numTiers ; ++i )
	{
		CASW_NPC_Tier * RESTRICT pTier = pTable->GetTier(i);
		m_DataPoints.InsertNoSort( tuple_t( pTier->m_iLevel, pTier->m_iHealth ) );
	}
	// delay sorting until after all are inserted
	m_DataPoints.RedoSort();
}

#endif 
