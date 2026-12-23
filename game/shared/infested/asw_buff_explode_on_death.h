#ifndef _INCLUDED_ASW_BUFF_EXPLODE_ON_DEATH_H
#define _INCLUDED_ASW_BUFF_EXPLODE_ON_DEATH_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff_Explode_On_Death C_ASW_Buff_Explode_On_Death
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "asw_buff.h"
#include "utlsortvector.h"

class CASW_Buff_Explode_On_Death : public CASW_Buff
{
	DECLARE_CLASS( CASW_Buff_Explode_On_Death, CASW_Buff );
public:	

#ifdef GAME_DLL
	virtual void			OnOuterEvent_Killed( const CTakeDamageInfo& info );
#endif
};






#ifdef GAME_DLL
/// encapsulates info on the curve of level to health on an alien type.
/// lets you interpolate values for max health in between the levels that
/// actually exist for an alien. In theory it's redundant to copy this
/// data out into a class, but since max health values are determined by
/// calling into script, there's no other performant way to cache this info.
/// If this gets used somewhere outside CASW_Buff_Explode_On_Death, should
/// maybe make a global cache of these.
class CASW_Alien_Health_Curve
{
public:

	CASW_Alien_Health_Curve() : m_sClassName(NULL_STRING), m_DataPoints(0,0) {};
	CASW_Alien_Health_Curve( const string_t &pszClassName ); /// initialize to a class.
	CASW_Alien_Health_Curve( const char *    pszClassName ); /// initialize to a class.

	/// initialize with data from specified class, obliterating any extant data.
	void Init( const string_t &pszClassName ); 

	/// has this been initialized with valid data?
	inline bool IsValid() const { return m_DataPoints.Count() > 0; }

	/// how many data points have I?
	inline int CountPoints() const { return m_DataPoints.Count(); }

	/// Get the health-points for a given level. If the level isn't actually
	/// one of the allowed tiers for this alien, derive it via cubic interpolation.
	/// If the level is below the minimum level or above the maximum level for
	/// this alien, return the relevant endpoint. Return -1 if this instance is
	/// uninitialized.
	float ComputeHealthForLevel( unsigned int nlevel );

	struct tuple_t  // a pair of level and maxhealth. should be size of a uint.
	{
		// packing data into 32 bits (to conserve dcache)
		unsigned int nLevel : 10; // 1024 levels
		unsigned int nMaxHealth : 22; // 4 million hit points

		tuple_t() : nLevel(0), nMaxHealth(0) { Assert(false); }; // shouldn't ever be called
		tuple_t( unsigned int level, unsigned int health ) : nLevel(level), nMaxHealth(health) 
		{
			Assert( level < 1024 && health < (1 << 22) );
		};

		class LessFuncByLevel  // these are stored sorted by level (lowest to highest)
		{
		public:
			inline static bool Less( tuple_t const & lhs, tuple_t const & rhs, void *pContext );
		};

		// convenience conversion
		inline operator Vector () { return Vector(nLevel,nMaxHealth,0); }
	};
	typedef CUtlSortVector< tuple_t, tuple_t::LessFuncByLevel > list_t; // a list of level:health tuples, sorted by level from lowest to highest.

protected:
	/// return the index of the tuple_t just below (or equal to) the requested
	/// level. thus m_DataPoints[index+1] has an nLevel greater than nQueryLevel
	int FindLastPointLessThan( unsigned int nQueryLevel );

	string_t m_sClassName; //< class name of the alien this represents
	list_t m_DataPoints;   //< a list of level:health tuples, sorted by level from lowest to highest.
};

bool CASW_Alien_Health_Curve::tuple_t::LessFuncByLevel::Less( CASW_Alien_Health_Curve::tuple_t const & lhs, CASW_Alien_Health_Curve::tuple_t const & rhs, void *pContext )
{
	return lhs.nLevel < rhs.nLevel;
}


#endif

#endif // _INCLUDED_ASW_BUFF_EXPLODE_ON_DEATH_H