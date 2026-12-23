#include "cbase.h"
#include "props.h"
#include "asw_prop_physics.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// This is a physics prop that can only be damaged effectively with the mining laser
// (used for the rocks in Timor Station)

class CASW_Prop_Laserable : public CASW_Prop_Physics
{
	DECLARE_CLASS( CASW_Prop_Laserable, CASW_Prop_Physics );
public:
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
};

LINK_ENTITY_TO_CLASS( asw_prop_laserable, CASW_Prop_Laserable );	

int CASW_Prop_Laserable::OnTakeDamage(const CTakeDamageInfo &info)
{
	CTakeDamageInfo newInfo(info);

	// reduce damage of everything except energy beam (mining laser) damage
	if (newInfo.GetDamageType() & DMG_BUCKSHOT)
	{
		newInfo.ScaleDamage(0.1f);
	}
	else if (!(newInfo.GetDamageType() & DMG_ENERGYBEAM))
	{
		newInfo.ScaleDamage(0.5f);
	}
	if (newInfo.GetDamageType() & DMG_CLUB)
	{
		return 0;
	}

	return BaseClass::OnTakeDamage(newInfo);
}