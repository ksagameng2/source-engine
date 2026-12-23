#include "cbase.h"
#include "props.h"
#include "asw_sentry_base.h"
#include "asw_sentry_top_machinegun.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_marine_skills.h"
#include "ammodef.h"
#include "asw_gamerules.h"
#include "beam_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SENTRY_TOP_MODEL "models/swarm/SentryGun/sentryguntop.mdl"

LINK_ENTITY_TO_CLASS( asw_sentry_top_machinegun, CASW_Sentry_Top_Machinegun );
PRECACHE_REGISTER( asw_sentry_top_machinegun );

/*
IMPLEMENT_SERVERCLASS_ST(CASW_Sentry_Top_Machinegun, DT_ASW_Sentry_Top_Machinegun )
END_SEND_TABLE()
*/

BEGIN_DATADESC( CASW_Sentry_Top_Machinegun )
END_DATADESC()

void CASW_Sentry_Top_Machinegun::Fire()
{
	if (!m_hEnemy.IsValid() || !m_hEnemy.Get() || !HasAmmo() || !GetSentryBase())
		return;
	Vector diff = m_hEnemy->WorldSpaceCenter() - GetFiringPosition();
	FireBulletsInfo_t info(1, GetFiringPosition(), diff, GetBulletSpread(),
		GetRange(), m_iAmmoType);
	info.m_pAttacker =GetSentryBase()->m_hDeployer.Get();
	info.m_iTracerFreq = 1;
	info.m_pAdditionalIgnoreEnt = GetSentryBase();	
	info.m_flDamage = GetSentryDamage();
	FireBullets(info);
	EmitSound("ASW_Sentry.Fire");

	float flInterval = 0.06f;
	CASW_Skill_Details *pSkill = GetSentryBase()->GetSkillDetails();
	if ( pSkill )
	{
		flInterval = pSkill->GetValue( CASW_Skill_Details::Interval, GetSentryBase()->GetSkillPoints() );
	}

	m_fNextFireTime = gpGlobals->curtime + flInterval;
	if (GetAmmo() == 1)
		EmitSound("ASW_Sentry.OutOfAmmo");
	else if (GetAmmo() == 30)
		EmitSound("ASW_Sentry.AmmoWarning");
	// use ammo
	if (GetSentryBase())
		GetSentryBase()->OnFiredShot();
}
