#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_node.h"
#include "ai_hull.h"
#include "ai_hint.h"
#include "ai_squad.h"
#include "ai_senses.h"
#include "ai_navigator.h"
#include "ai_motor.h"
#include "ai_behavior.h"
#include "ai_baseactor.h"
#include "ai_behavior_lead.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_assault.h"
#include "ai_playerally.h"
#include "soundent.h"
#include "game.h"
#include "npcevent.h"
#include "entitylist.h"
#include "activitylist.h"
#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "sceneentity.h"
#include "asw_marine.h"
#include "asw_player.h"
#include "asw_marine_resource.h"
#include "asw_marine_profile.h"
#include "asw_weapon.h"
#include "asw_marine_speech.h"
//#include "asw_drone.h"
#include "asw_pickup.h"
#include "asw_pickup_weapon.h"
#include "asw_gamerules.h"
#include "asw_mission_manager.h"
#include "weapon_flaregun.h"
#include "ammodef.h"
#include "asw_shareddefs.h"
#include "asw_sentry_base.h"
#include "asw_button_area.h"
#include "asw_equipment_list.h"
#include "asw_weapon_parse.h"
#include "asw_fx_shared.h"
#include "asw_parasite.h"
#include "shareddefs.h"
#include "datacache/imdlcache.h"
#include "asw_bloodhound.h"
#include "beam_shared.h"
#include "rope.h"
#include "shot_manipulator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// anim events
int AE_MARINE_UNFREEZE;

// activities
int ACT_MARINE_GETTING_UP;
int ACT_MARINE_LAYING_ON_FLOOR;

ConVar asw_marine_aim_error_max("asw_marine_aim_error_max", "20.0f", FCVAR_CHEAT, "Maximum firing error angle for AI marines with base accuracy skill\n");
ConVar asw_marine_aim_error_min("asw_marine_aim_error_min", "5.0f", FCVAR_CHEAT, "Minimum firing error angle for AI marines with base accuracy skill\n");

extern ConVar ai_lead_time;

bool CASW_Marine::CreateBehaviors()
{
	//AddBehavior( &m_ActBusyBehavior );
	//AddBehavior( &m_AssaultBehavior );
	//AddBehavior( &m_StandoffBehavior );
	
	return true;
}

// make the view cone 
bool CASW_Marine::FInViewCone( const Vector &vecSpot )
{
	if (GetASWOrders() == ASW_ORDER_HOLD_POSITION)
	{		
		Vector los = ( vecSpot - EyePosition() );

		// do this in 2D
		los.z = 0;
		if (los.Length2D() <= GetCloseCombatSightRange())		// see 360 up close
			return true;
		VectorNormalize( los );
		
		// otherwise check if this enemy is within our holding cone
		Vector holdingDir = vec3_origin;
		QAngle holdingAng(0, m_fHoldingYaw, 0);		
		AngleVectors(holdingAng, &holdingDir);

		float flDot = DotProduct( los, holdingDir );

		if ( flDot > m_flFieldOfView )
			return true;

		return false;
	}

	// see 360 otherwise
	return true;

	//return BaseClass::FInViewCone(vecSpot);	
}

float CASW_Marine::GetFollowSightRange()
{
	if (ASWGameRules())
	{
		switch (ASWGameRules()->GetSkillLevel())
		{
		case 1: return 256.0f; break;
		case 2: return 214.0f; break;
		case 3: return 171.0f; break;
		case 4: 
		default: return 128.0f; break;
		}
	}
	return 128;
}

float CASW_Marine::GetCloseCombatSightRange()
{
	if (ASWGameRules())
	{
		switch (ASWGameRules()->GetSkillLevel())
		{
		case 1: return 256.0f; break;
		case 2: return 214.0f; break;
		case 3: return 171.0f; break;
		case 4: 
		default: return 128.0f; break;
		}
	}
	return 128;
}

bool CASW_Marine::WeaponLOSCondition(const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
{
	if (!BaseClass::WeaponLOSCondition(ownerPos, targetPos, bSetConditions))
		return false;

	if (!GetSenses())
	{
		if (bSetConditions)
			SetCondition(COND_NOT_FACING_ATTACK);
		return false;
	}

	float flDist = targetPos.DistTo(ownerPos);

	// too far away?
	if (flDist > GetSenses()->GetDistLook())
	{
		if (bSetConditions)
			SetCondition(COND_TOO_FAR_TO_ATTACK);
		return false;
	}

	// in hold mode, we can shoot if it's in our cone, or if it's very close
	if (GetASWOrders() == ASW_ORDER_HOLD_POSITION)
	{
		Vector vBodyDir = BodyDirection2D( );
		float  flDot	= DotProduct( targetPos - ownerPos, vBodyDir );
		if (flDist < GetCloseCombatSightRange() || flDot > 0.5f)
		{
			//if (bSetConditions)
				//SetCondition(COND_CAN_RANGE_ATTACK1);
			return true;
		}
		
		if (bSetConditions)
			SetCondition(COND_NOT_FACING_ATTACK);
		return false;		
	}

	if (flDist < GetFollowSightRange())
	{
		//if (bSetConditions)
			//SetCondition(COND_CAN_RANGE_ATTACK1);
		return true;
	}
	
	if (bSetConditions)
		SetCondition(COND_TOO_FAR_TO_ATTACK);
	return false;
}
/*
int CASW_Marine::RangeAttack1Conditions ( float flDot, float flDist )
{	
	if (!GetSenses())
		return COND_NOT_FACING_ATTACK;

	// too far away?
	if (flDist > GetSenses()->GetDistLook())
	{
		return COND_TOO_FAR_TO_ATTACK;
	}
	
	// in hold mode, we can shoot if it's in our cone, or if it's very close	
	if (GetASWOrders() == ASW_ORDER_HOLD_POSITION)
	{
		if (flDist < GetCloseCombatSightRange())
			return COND_CAN_RANGE_ATTACK1;

		if (flDot > 0.5f)
			return COND_CAN_RANGE_ATTACK1;
		else
			return COND_NOT_FACING_ATTACK;		
	}

	if (flDist < GetFollowSightRange())
	{
		Msg("%f in follow mode, alien is within follow range (r=%f fw=%f\n", gpGlobals->curtime, flDist, GetFollowSightRange());
		return COND_CAN_RANGE_ATTACK1;
	}
	Msg("%f in follow mode, alien IS NOT in follow range (r=%f fw=%f\n", gpGlobals->curtime, flDist, GetFollowSightRange());
	
	// must mean we're in follow mode and it's too far away
	return COND_TOO_FAR_TO_ATTACK;
}
*/

// ========== ASW Schedule Stuff =========
int CASW_Marine::SelectSchedule()
{	
	if ( (HasCondition(COND_ENEMY_DEAD) || HasCondition(COND_ENEMY_OCCLUDED) || HasCondition(COND_WEAPON_SIGHT_OCCLUDED))
		&& m_fOverkillShootTime > gpGlobals->curtime)
	{
		return SCHED_ASW_OVERKILL_SHOOT;
	}

	if (m_bWaitingToRappel && !m_bOnGround)
	{
		return SCHED_ASW_RAPPEL;
	}
	
	if (m_bPreventMovement)
		return SCHED_ASW_HOLD_POSITION;

	// if we acquire a new enemy, create our aim error offset
	if (HasCondition(COND_NEW_ENEMY))
		SetNewAimError(GetEnemy());

	ClearCondition( COND_ASW_NEW_ORDERS );

	// === following ===
	if (GetASWOrders() == ASW_ORDER_FOLLOW)
	{
		return SelectFollowSchedule();
	}

	if (GetASWOrders() == ASW_ORDER_MOVE_TO)
	{/*
		if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
		{
			//Msg("Marine's select schedule returning SCHED_RANGE_ATTACK1\n");
			CBaseEntity* pEnemy = GetEnemy();
			if (pEnemy)		// don't shoot unless we actually have an enemy
				return SCHED_RANGE_ATTACK1;
		}	*/

		// if we're already there, hold position
		float dist = GetAbsOrigin().DistTo(m_vecMoveToOrderPos);
		if (dist > 30)
		{
			return SCHED_ASW_MOVE_TO_ORDER_POS;			
		}
		SetASWOrders(ASW_ORDER_HOLD_POSITION, m_fHoldingYaw);
	}

	if (m_hUsingEntity.Get())
		return SCHED_ASW_USING_OVER_TIME;

	// === holding position ===	
	if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
	{
		//Msg("Marine's select schedule returning SCHED_RANGE_ATTACK1\n");
		CBaseEntity* pEnemy = GetEnemy();
		if (pEnemy)		// don't shoot unless we actually have an enemy
			return SCHED_RANGE_ATTACK1;
	}		
	
	//Msg("Marine's select schedule returning SCHED_ASW_HOLD_POSITION\n");
	return SCHED_ASW_HOLD_POSITION;
}

// translation of schedules
int CASW_Marine::TranslateSchedule( int scheduleType ) 
{
	Assert(scheduleType != SCHED_STANDOFF);
	Assert(scheduleType != SCHED_CHASE_ENEMY);

	int result = CAI_PlayerAlly::TranslateSchedule(scheduleType);
	if (result == SCHED_RANGE_ATTACK1)
		result = SCHED_ASW_RANGE_ATTACK1;

	return result;
}
	
void CASW_Marine::SetASWOrders(ASW_Orders NewOrders, float fHoldingYaw, const Vector *pOrderPos)
{
	Vector vecPos = vec3_origin;
	if (pOrderPos)
		vecPos = *pOrderPos;
	if (m_ASWOrders != NewOrders || m_vecMoveToOrderPos != vecPos
		|| (fHoldingYaw != -1 && fHoldingYaw != m_fHoldingYaw))
	{		
		SetCondition( COND_ASW_NEW_ORDERS );
		if (NewOrders == ASW_ORDER_HOLD_POSITION)
		{
			SetDistLook( 768.0f );		// make marines see further when holding position
		}
		else
		{
			SetDistLook( 256.0f );		// make marines rather blind when moving	// was 256
		}
	}
	if (NewOrders != ASW_ORDER_FOLLOW)
	{
		m_hMarineFollowTarget = NULL;
	}
	m_ASWOrders = NewOrders;
	m_vecMoveToOrderPos = vecPos;
	if (fHoldingYaw != -1)
		m_fHoldingYaw = fHoldingYaw;
	//Msg("Marine receives asw orders: %d\n", NewOrders);
}

void CASW_Marine::OrdersFromPlayer(CASW_Player *pPlayer, ASW_Orders NewOrders, CBaseEntity *pMarine, bool bChatter, float fHoldingYaw, Vector *pVecOrderPos)
{
	MDLCACHE_CRITICAL_SECTION();
	// asw temp - AI ignore follow orders in SP
	//if (gpGlobals->maxClients <= 1 && NewOrders == ASW_ORDER_FOLLOW)
		//return;

	if (fHoldingYaw == -1)
		fHoldingYaw = GetAbsAngles()[YAW];

	m_bDoneOrderChatter = false;

	SetASWOrders(NewOrders, fHoldingYaw, pVecOrderPos);
	if (NewOrders == ASW_ORDER_FOLLOW)
	{
		m_hMarineFollowTarget = pMarine;
		//DoEmote(2);	// make them smile on receiving orders
		// make sure his move_x/y pose parameters are at full moving fowards, so the AI follow movement will detect some sequence motion when calculating goal speed
		SetPoseParameter( "move_x", 1.0f );
		SetPoseParameter( "move_y", 0.0f );

		if (bChatter && !IsInfested())
			GetMarineSpeech()->QueueChatter(CHATTER_USE, gpGlobals->curtime + 0.1f, gpGlobals->curtime + 5.0f);
	}
	else if (NewOrders == ASW_ORDER_HOLD_POSITION)
	{		
		//m_fHoldingYaw = GetAbsAngles().y;
		if (bChatter && !IsInfested() && ( GetFlags() & FL_ONGROUND ) && !m_hUsingEntity.Get())
			GetMarineSpeech()->QueueChatter(CHATTER_HOLDING_POSITION, gpGlobals->curtime + 0.1f, gpGlobals->curtime + 5.0f);
	}
	else if (NewOrders == ASW_ORDER_MOVE_TO && pVecOrderPos != NULL)
	{
		//DoEmote(2);	// make them smile on receiving orders
		// make sure his move_x/y pose parameters are at full moving fowards, so the AI follow movement will detect some sequence motion when calculating goal speed
		SetPoseParameter( "move_x", 1.0f );
		SetPoseParameter( "move_y", 0.0f );
		
		//Msg("Recieived orders to move to %f %f %f\n",
			//pVecOrderPos[0], pVecOrderPos[1], pVecOrderPos[2]);		
		//m_vecMoveToOrderPos = *pVecOrderPos;
		//Msg("m_vecMoveToOrderPos= %f %f %f\n",
//			m_vecMoveToOrderPos[0], m_vecMoveToOrderPos[1], m_vecMoveToOrderPos[2]);
	}

	m_fCachedIdealSpeed = MaxSpeed();
}

// custom follow stuff
#define ASW_FOLLOW_DISTANCE 230
#define ASW_FOLLOW_DISTANCE_NO_LOS 100

bool CASW_Marine::NeedToFollowMove()
{
	float dist = m_hMarineFollowTarget->GetAbsOrigin().DistTo(GetAbsOrigin());
	bool bShouldMove = (dist > ASW_FOLLOW_DISTANCE);
	if (!bShouldMove && dist > ASW_FOLLOW_DISTANCE_NO_LOS)
	{
		trace_t	tr;
		UTIL_TraceLine( EyePosition(), m_hMarineFollowTarget->WorldSpaceCenter(), MASK_SOLID, this, ASW_COLLISION_GROUP_IGNORE_NPCS, &tr );
		if (tr.fraction < 1.0f && tr.m_pEnt != m_hMarineFollowTarget.Get())
			bShouldMove = true;
	}
	return bShouldMove;
}

int CASW_Marine::SelectFollowSchedule()
{
	// if we don't have anyone to follow, revert to holding position orders
	if (!m_hMarineFollowTarget.Get())
	{
		SetASWOrders(ASW_ORDER_HOLD_POSITION, GetAbsAngles()[YAW], &GetAbsOrigin());
		return SCHED_ASW_HOLD_POSITION;
	}

	if (NeedToFollowMove())
		return SCHED_ASW_FOLLOW_MOVE;

	// shoot if we need to
	if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
	{
		//Msg("Marine's select schedule returning SCHED_RANGE_ATTACK1\n");
		CBaseEntity* pEnemy = GetEnemy();
		if (pEnemy)		// don't shoot unless we actually have an enemy
			return SCHED_RANGE_ATTACK1;
	}	

	// check if we're too near another marine
	//CASW_Marine *pCloseMarine = TooCloseToAnotherMarine();
	//if (pCloseMarine)
	//{
		//Msg("marine is too close to %d\n", pCloseMarine->entindex());
		//return SCHED_ASW_FOLLOW_BACK_OFF;
	//}

	return SCHED_ASW_FOLLOW_WAIT;
}

#define ASW_MARINE_TOO_CLOSE 40
CASW_Marine* CASW_Marine::TooCloseToAnotherMarine()
{
	if ( !ASWGameResource() )
		return NULL;

	CASW_Game_Resource *pGameResource = ASWGameResource();
	for (int i=0;i<pGameResource->GetMaxMarineResources();i++)
	{
		CASW_Marine_Resource *pMR = pGameResource->GetMarineResource(i);
		if (!pMR)
			continue;

		CASW_Marine *pMarine = pMR->GetMarineEntity();
		if (!pMarine || pMarine == this)
			continue;

		float dist = pMarine->GetAbsOrigin().DistTo(GetAbsOrigin());		
		if ( dist < ASW_MARINE_TOO_CLOSE)
		{
			Msg("marine %d is %f away\n", i, dist);
			return pMarine;
		}
	}

	return NULL;
}

void CASW_Marine::StartTask(const Task_t *pTask)
{
	switch (pTask->iTask)
	{
	case TASK_ASW_ORDER_TO_DEPLOY_SPOT:
		{
			CASW_Bloodhound *pDropship = dynamic_cast<CASW_Bloodhound*>(gEntList.FindEntityByClassname( NULL, "asw_bloodhound" ));
			if (pDropship)
				pDropship->MarineLanded(this);
			TaskComplete();
			break;
		}
	case TASK_ASW_FACE_HOLDING_YAW:
	case TASK_ASW_FACE_USING_ITEM:
		{
			SetIdealActivity( ACT_IDLE );			
			break;
		}
	case TASK_ASW_CHATTER_CONFIRM:
		{
			if (!m_bDoneOrderChatter)
			{
				m_bDoneOrderChatter = true;
				if (!IsInfested() && random->RandomFloat() <= pTask->flTaskData)
					GetMarineSpeech()->QueueChatter(CHATTER_USE, gpGlobals->curtime + 0.1f, gpGlobals->curtime + 5.0f, GetCommander());
			}
			TaskComplete();
			break;
		}
	case TASK_ASW_FACE_RANDOM_WAIT:
		{
			SetWait( pTask->flTaskData );
			if (GetEnemy())
			{
				Vector vecEnemyLKP = GetEnemyLKP();			
				GetMotor()->SetIdealYawToTarget( vecEnemyLKP );
				m_fRandomFacing = UTIL_VecToYaw(vecEnemyLKP - GetAbsOrigin());
				//Msg("startask setting random facing to %f enemy\n", m_fRandomFacing);
				float fTwitch = float(GetHealth()) / float(GetMaxHealth());
				if (fTwitch < 0.2)
					fTwitch = 0.2f;
				m_fNewRandomFacingTime = gpGlobals->curtime + random->RandomFloat(5 * fTwitch, 9.0f * fTwitch);
			}
			else
			{
				if (gpGlobals->curtime > m_fNewRandomFacingTime)
				{
					m_fRandomFacing = random->RandomInt(0, 360);
					//Msg("starttask random facing randomly set to %f\n", m_fRandomFacing);
					float fTwitch = float(GetHealth()) / float(GetMaxHealth());
					if (fTwitch < 0.2)
						fTwitch = 0.2f;
					m_fNewRandomFacingTime = gpGlobals->curtime + random->RandomFloat(5 * fTwitch, 9.0f * fTwitch);
				}
				GetMotor()->SetIdealYaw( m_fRandomFacing );
			}
			SetTurnActivity();
			break;
		}
	case TASK_ASW_FACE_ENEMY_WITH_ERROR:
		{
			Vector vecEnemyLKP = GetEnemyLKP();			
			if (!FInAimCone( vecEnemyLKP ))
			{
				float fAimYaw = CalcIdealYaw(vecEnemyLKP) + m_fMarineAimError;
				GetMotor()->SetIdealYaw( fAimYaw );
				//GetMotor()->SetIdealYawToTarget( vecEnemyLKP );
				// asw
				//GetMotor()->SetIdealYaw( CalcReasonableFacing( true ) ); // CalcReasonableFacing() is based on previously set ideal yaw
				float flReasonable = CalcReasonableFacing( true );
				//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flReasonable, 64, 16, 128, 128, 255, 0, true, 1.0f );
				GetMotor()->SetIdealYaw(flReasonable);
				SetTurnActivity(); 
			}
			else
			{
				float flReasonableFacing = CalcReasonableFacing( true );
				//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flReasonableFacing, 64, 16, 128, 128, 255, 0, true, 1.0f );	// asw
				if ( fabsf( flReasonableFacing - GetMotor()->GetIdealYaw() ) < 1 )
					TaskComplete();
				else
				{
					GetMotor()->SetIdealYaw( flReasonableFacing );
					SetTurnActivity();
				}
			}
			break;
		}
	case TASK_ASW_OVERKILL_SHOOT:
		{
			m_fStartedFiringTime = gpGlobals->curtime;
			break;
		}
	case TASK_ASW_GET_PATH_TO_ORDER_POS:
		{			
			AI_NavGoal_t goal(m_vecMoveToOrderPos, ACT_RUN, AIN_HULL_TOLERANCE);			
			GetNavigator()->SetGoal( goal );
			TaskComplete();
			break;
		}
	case TASK_ASW_GET_PATH_TO_FOLLOW_TARGET:
		{
			if (!m_hMarineFollowTarget.Get())
				TaskFail("No follow target");
			else
			{
				AI_NavGoal_t goal(GetFollowPosition(), ACT_RUN, 60); // AIN_HULL_TOLERANCE
				GetNavigator()->SetGoal( goal );
				TaskComplete();
			}
		}
		break;
	case TASK_ASW_WAIT_FOR_FOLLOW_MOVEMENT:
		{
			if (GetNavigator()->GetGoalType() == GOALTYPE_NONE)
			{
				TaskComplete();
				GetNavigator()->ClearGoal();		// Clear residual state
			}
			else if (!GetNavigator()->IsGoalActive())
			{
				SetIdealActivity( GetStoppedActivity() );
			}
			else
			{
				// Check validity of goal type
				ValidateNavGoal();
			}
			break;
		}
	case TASK_ASW_GET_BACK_OFF_PATH:
		{
			CASW_Marine *pCloseMarine = TooCloseToAnotherMarine();
			if (!pCloseMarine)
				TaskFail("No marine too close");
			else
			{
				Vector diff = GetAbsOrigin() - pCloseMarine->GetAbsOrigin();
				Vector diffnorm = diff;
				VectorNormalize(diffnorm);
				Vector vecGoalPos = GetAbsOrigin() + diffnorm * 60;	// move to x units away from this marine

				AI_NavGoal_t goal(vecGoalPos, ACT_RUN, AIN_HULL_TOLERANCE);
				GetNavigator()->SetGoal( goal );
				TaskComplete();
			}
		}
		break;
	case TASK_MOVE_AWAY_PATH:
		GetMotor()->SetIdealYaw( UTIL_AngleMod( GetLocalAngles().y - 180.0f ) );
		BaseClass::StartTask( pTask );
		break;

	case TASK_ASW_RAPPEL:
		{
			CreateZipline();
			SetDescentSpeed();
		}
		break;

	case TASK_ASW_HIT_GROUND:
		m_bOnGround = true;
		TaskComplete();
		break;
	default:
		{
			return BaseClass::StartTask(pTask);
			break;
		}
	}
}

void CASW_Marine::RunTask( const Task_t *pTask )
{
	bool bOld = m_bWantsToFire;
	m_bWantsToFire = false;

	// check for firing on the move, if our enemy is in range, with LOS and we're facing him
	if (GetASWOrders() == ASW_ORDER_MOVE_TO || GetASWOrders() == ASW_ORDER_FOLLOW)
	{
		CASW_Weapon *pWeapon = GetActiveASWWeapon();
		bool bOffensiveWeapon = (pWeapon && pWeapon->IsOffensiveWeapon());

		Vector vecEnemyLKP = GetEnemyLKP();
		if (bOffensiveWeapon && GetEnemy() && FInAimCone( vecEnemyLKP ) && FacingIdeal()
			&& GetAbsOrigin().DistTo(GetEnemy()->GetAbsOrigin()) <= GetFollowSightRange() )
		{
			// check it's a valid offensive weapon
			bool bWeaponHasLOS = WeaponLOSCondition( GetAbsOrigin(), GetEnemy()->EyePosition(), true );
			if (!bWeaponHasLOS)
				bWeaponHasLOS	= WeaponLOSCondition( GetAbsOrigin(), GetEnemy()->BodyTarget( GetAbsOrigin() ), true );
			if (bWeaponHasLOS && !HasCondition(COND_ENEMY_TOO_FAR))
			{
				m_bWantsToFire = true;
				m_fMarineAimError *= 0.5f;
				if (pTask->iTask != TASK_ASW_OVERKILL_SHOOT)
					m_vecOverkillPos = vecEnemyLKP;

				m_fRandomFacing = UTIL_VecToYaw(vecEnemyLKP - GetAbsOrigin());
				float fTwitch = float(GetHealth()) / float(GetMaxHealth());
				if (fTwitch < 0.2)
					fTwitch = 0.2f;
				m_fNewRandomFacingTime = gpGlobals->curtime + random->RandomFloat(5 * fTwitch, 9.0f * fTwitch);
			}
			//else
			//{
				//Msg("Followign AI not shooting enemy as we don't have weapon LOS\n");
			//}
		}
		//else if (GetEnemy())
		//{
			//Msg("Following AI not shooting enemy: InAimcone=%d FacingIdeal=%d\n",
				//FInAimCone( vecEnemyLKP ), FacingIdeal());
		//}
	}

	switch(pTask->iTask)
	{
	case TASK_ASW_FACE_HOLDING_YAW:
		{
			GetMotor()->SetIdealYawAndUpdate( m_fHoldingYaw );
			Scan();
			break;
		}
	case TASK_ASW_FACE_USING_ITEM:
		{
			if (!m_hUsingEntity.Get())
			{
				GetMotor()->SetIdealYawAndUpdate( m_fHoldingYaw );
				TaskComplete();
			}
			else
			{
				Vector diff = m_hUsingEntity.Get()->GetAbsOrigin() - GetAbsOrigin();
				float fUsingYaw = UTIL_VecToYaw(diff);
				GetMotor()->SetIdealYawAndUpdate( fUsingYaw );
			}
			
			break;
		}
	case TASK_ASW_FACE_RANDOM_WAIT:
		{
			if (GetEnemy())
			{
				Vector vecEnemyLKP = GetEnemyLKP();			
				GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP , AI_KEEP_YAW_SPEED );

				m_fRandomFacing = UTIL_VecToYaw(vecEnemyLKP - GetAbsOrigin());
				//Msg("has enemy, setting facing to %f\n", m_fRandomFacing);
				float fTwitch = float(GetHealth()) / float(GetMaxHealth());
				if (fTwitch < 0.2)
					fTwitch = 0.2f;
				m_fNewRandomFacingTime = gpGlobals->curtime + random->RandomFloat(5 * fTwitch, 9.0f * fTwitch);
			}
			else
			{
				GetMotor()->UpdateYaw();
			}

			if ( IsWaitFinished())
			{
				TaskComplete();
			}
			break;
		}
	case TASK_ASW_WAIT_FOR_FOLLOW_MOVEMENT:
		{
			bool fTimeExpired = ( pTask->flTaskData != 0 && pTask->flTaskData < gpGlobals->curtime - GetTimeTaskStarted() );
			if (fTimeExpired || GetNavigator()->GetGoalType() == GOALTYPE_NONE)
			{
				TaskComplete();
				GetNavigator()->StopMoving();		// Stop moving
			}
			else if (!GetNavigator()->IsGoalActive())
			{
				SetIdealActivity( GetStoppedActivity() );
			}
			else
			{
				// Check validity of goal type
				ValidateNavGoal();

				if ( (GetNavigator()->GetGoalPos() - GetFollowPosition()).LengthSqr() > Square( 60 ) )
				{
					if ( GetNavigator()->GetNavType() != NAV_JUMP )
					{
						if ( !GetNavigator()->UpdateGoalPos( GetFollowPosition() ) )
						{
							TaskFail(FAIL_NO_ROUTE);
						}
					}
				}
				else if (!NeedToFollowMove())
				{					
					TaskComplete();
				}
				else
				{
					// try to keep facing towards the last known position of the enemy
					//if (GetEnemy())
					//{
						//Vector vecEnemyLKP = GetEnemyLKP();
						//AddFacingTarget( GetEnemy(), vecEnemyLKP, 1.0, 0.8 );
						//Msg("follow task adding facing target\n");
					//}
				}
			}
			break;
		}
	case TASK_ASW_FACE_ENEMY_WITH_ERROR:
		{
			// If the yaw is locked, this function will not act correctly
			Assert( GetMotor()->IsYawLocked() == false );

			Vector vecEnemyLKP = GetEnemyLKP();
			float fAimYaw = CalcIdealYaw(vecEnemyLKP) + m_fMarineAimError;
			GetMotor()->SetIdealYaw( fAimYaw );

			if (!FInAimCone( vecEnemyLKP ))
			{
				GetMotor()->SetIdealYaw( fAimYaw );
				//GetMotor()->SetIdealYawToTarget( vecEnemyLKP );
				// asw
				//GetMotor()->SetIdealYaw( CalcReasonableFacing( true ) ); // CalcReasonableFacing() is based on previously set ideal yaw
				//float flReasonable = CalcReasonableFacing( true );
				//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flReasonable, 64, 16, 128, 128, 255, 0, true, 1.0f );
			}
			else
			{
				float flReasonableFacing = CalcReasonableFacing( true );
				//NDebugOverlay::YawArrow( GetAbsOrigin() + Vector( 0, 0, 24 ), flReasonableFacing, 64, 16, 128, 128, 255, 0, true, 1.0f );
				if ( fabsf( flReasonableFacing - GetMotor()->GetIdealYaw() ) > 1 )
					GetMotor()->SetIdealYaw( flReasonableFacing );
			}

			GetMotor()->UpdateYaw();
			
			if ( FacingIdeal() )
			{
				TaskComplete();
			}
			break;
		}
	case TASK_ASW_OVERKILL_SHOOT:
		{
			RunTaskRangeAttack1(pTask);
			break;
		}
	case TASK_ASW_RAPPEL:
		{
			// If we don't do this, the beam won't show up sometimes. Ideally, all beams would update their
			// bboxes correctly, but we're close to shipping and we can't change that now.
			if ( m_hLine )
			{
				m_hLine->RelinkBeam();
			}

			//if( GetEnemy() )
			//{
				// Face the enemy if there's one.
				//Vector vecEnemyLKP = GetEnemyLKP();
				//GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP );
			//}

			SetDescentSpeed();
			if( GetFlags() & FL_ONGROUND )
			{
				//m_OnRappelTouchdown.FireOutput( GetOuter(), GetOuter(), 0 );
				RemoveFlag( FL_FLY );
				
				CutZipline();

				TaskComplete();
			}
		}
		break;
	default:
		{
		BaseClass::RunTask(pTask);
		}
	}

	if (bOld && !m_bWantsToFire)
	{
		//Msg("Stopped firing\n");
	}
}
/*
void CASW_Marine::RunMarineShootingTask()
{
	// make us aim at our enemy
	Vector vecEnemyLKP = GetEnemyLKP();

	// If our enemy was killed, but I'm not done animating, the last known position comes
	// back as the origin and makes the me face the world origin if my attack schedule
	// doesn't break when my enemy dies. (sjb)
	if( vecEnemyLKP != vec3_origin )
	{
		if ( ( pTask->iTask == SCHED_ASW_RANGE_ATTACK1 || pTask->iTask == TASK_RELOAD ) && 
			 ( CapabilitiesGet() & bits_CAP_AIM_GUN ) && 
			 FInAimCone( vecEnemyLKP ) )
		{
			// Arms will aim, so leave body yaw as is
			GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );
		}
		else
		{
			GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP, AI_KEEP_YAW_SPEED );
		}
	}

}
*/

#define ASW_OVERKILL_TIME random->RandomFloat(0.5f,1.0f)
void CASW_Marine::RunTaskRangeAttack1( const Task_t *pTask )
{
	m_bWantsToFire = true;

	AutoMovement( );

	Vector vecEnemyLKP = GetEnemyLKP();

	float fAimYaw;
	
	if (pTask->iTask != TASK_ASW_OVERKILL_SHOOT)
		fAimYaw = CalcIdealYaw(vecEnemyLKP);
	else
		fAimYaw = CalcIdealYaw(m_vecOverkillPos);

	//add in our aim error
	fAimYaw += m_fMarineAimError;
	// reduce the aim error
	//m_fMarineAimError *= 0.1;		//todo: base this rate on marine skills, distance, etc
	m_fMarineAimError *= 0.5f;

	// If our enemy was killed, but I'm not done animating, the last known position comes
	// back as the origin and makes the me face the world origin if my attack schedule
	// doesn't break when my enemy dies. (sjb)
	if( vecEnemyLKP != vec3_origin )
	{
		if ( ( pTask->iTask == TASK_RANGE_ATTACK1 || pTask->iTask == TASK_RELOAD || pTask->iTask == TASK_ASW_OVERKILL_SHOOT) && 
			 ( CapabilitiesGet() & bits_CAP_AIM_GUN ) && 
			 FInAimCone( vecEnemyLKP ) )
		{
			// Arms will aim, so leave body yaw as is
			//GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );

			//GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP, AI_KEEP_YAW_SPEED );
			GetMotor()->SetIdealYawAndUpdate( fAimYaw, AI_KEEP_YAW_SPEED );
			if (pTask->iTask != TASK_ASW_OVERKILL_SHOOT)
				m_fOverkillShootTime = gpGlobals->curtime + ASW_OVERKILL_TIME;
		}
		else
		{
			//GetMotor()->SetIdealYawToTargetAndUpdate( vecEnemyLKP, AI_KEEP_YAW_SPEED );
			GetMotor()->SetIdealYawAndUpdate( fAimYaw, AI_KEEP_YAW_SPEED );
		}
		if (pTask->iTask != TASK_ASW_OVERKILL_SHOOT)
		{
			m_vecOverkillPos = vecEnemyLKP;
		}
	}

	if (pTask->iTask != TASK_ASW_OVERKILL_SHOOT)
	{
		if (gpGlobals->curtime > m_fStartedFiringTime + 0.3f)
		{
			TaskComplete();
			return;
		}

		if (HasCondition(COND_ENEMY_DEAD)
			|| HasCondition(COND_ENEMY_OCCLUDED)
			|| HasCondition(COND_WEAPON_BLOCKED_BY_FRIEND)
			|| HasCondition(COND_WEAPON_SIGHT_OCCLUDED)
			|| HasCondition(COND_ASW_NEW_ORDERS))
		{
			m_bWantsToFire = false;
			TaskComplete();	
		}		
	}
	else
	{
		if (gpGlobals->curtime > m_fOverkillShootTime)
		{
			TaskComplete();
			return;
		}
	}
}

void CASW_Marine::StartTaskRangeAttack1( const Task_t *pTask )
{
	if (GetEnemy() == NULL)
	{
		//Msg("Started ranged attack task with no enemy!");
	}
	m_fStartedFiringTime = gpGlobals->curtime;
	BaseClass::StartTaskRangeAttack1(pTask);
}

bool CASW_Marine::SetNewAimError(CBaseEntity *pTarget)
{
	if (!pTarget)
		return false;
	// find our current yaw to the enemy
	Vector diff = pTarget->GetAbsOrigin() - GetAbsOrigin();
	diff.z = 0;
	float angle = VecToYaw(diff);
	bool bLeft = angle > 180.0f;	// if he to the left or the right of us?
	if (bLeft)
		angle -= 180.0f;

	//  create some random error amount, within our angle
	m_fMarineAimError = random->RandomFloat(MIN(asw_marine_aim_error_min.GetFloat(), angle), MIN(asw_marine_aim_error_max.GetFloat(), angle));
	//if (random->RandomFloat(0, 1) < 0.5f)
	if (bLeft)
		m_fMarineAimError *= -1;

	//m_fMarineAimError = 120;	// extreme for testing

	//Msg("Set marine's aim error to %f\n", m_fMarineAimError);

	return true;
}

// adjusts a target point by our aim error angle
void CASW_Marine::AddAimErrorToTarget(Vector &vecTarget)
{
	//vecTarget += GetAbsOrigin();

	//Vector diff = vecTarget - GetAbsOrigin();
	Vector diff = vecTarget;
	Vector diff_rotated;

	matrix3x4_t fRotateMatrix;
	AngleMatrix(QAngle(0, m_fMarineAimError, 0), fRotateMatrix);
	VectorRotate( diff, fRotateMatrix, diff_rotated);
	VectorRotate(diff, QAngle(0, m_fMarineAimError, 0), diff_rotated);
	//Msg("previous ang=%f after ang=%f error=%f\n", VecToYaw(diff), VecToYaw(diff_rotated), m_fMarineAimError);

	//NDebugOverlay::Line( GetAbsOrigin(), vecTarget, 255, 0, 0, true, 0.1f );	

	//vecTarget = GetAbsOrigin() + diff_rotated;
	vecTarget = diff_rotated;

	//NDebugOverlay::Line( GetAbsOrigin(), vecTarget, 255, 255, 0, true, 0.1f );

	return;
}

//-----------------------------------------------------------------------------
// Purpose: Return the actual position the NPC wants to fire at when it's trying
//			to hit it's current enemy.
//-----------------------------------------------------------------------------
Vector CASW_Marine::GetActualShootPosition( const Vector &shootOrigin )
{
	// Project the target's location into the future.
	Vector vecEnemyLKP = GetEnemyLKP();
	Vector vecEnemyOffset = GetEnemy()->BodyTarget( shootOrigin ) - GetEnemy()->GetAbsOrigin();
	Vector vecTargetPosition = vecEnemyOffset + vecEnemyLKP;

	// lead for some fraction of a second.
	return (vecTargetPosition + ( GetEnemy()->GetSmoothedVelocity() * ai_lead_time.GetFloat() ));
}

// potentially miss
//  asw - this is mostly copied from ai_basenpc, but with our added aim error on top
Vector CASW_Marine::GetActualShootTrajectory( const Vector &shootOrigin )
{
	const Task_t *pCurTask = GetTask();
	if ( pCurTask && pCurTask->iTask == TASK_ASW_OVERKILL_SHOOT )
	{
		// if we're overkill shooting, fire at the overkill pos
		Vector shotDir = m_vecOverkillPos+Vector(0,0,45) - shootOrigin;
		VectorNormalize( shotDir );

		CollectShotStats( shootOrigin, shotDir );
		CShotManipulator manipulator( shotDir );
		manipulator.ApplySpread( GetAttackSpread( GetActiveWeapon(), GetEnemy() ), GetSpreadBias( GetActiveWeapon(), GetEnemy() ) );
		shotDir = manipulator.GetResult();
		return shotDir;
	}
	
	Vector vecShotDir;

	if( !GetEnemy() )
	{
		vecShotDir = GetShootEnemyDir( shootOrigin );
	}
	else
	{

		Vector vecProjectedPosition = GetActualShootPosition( shootOrigin );

		vecShotDir = vecProjectedPosition - shootOrigin;
		VectorNormalize( vecShotDir );

		// NOW we have a shoot direction. Where a 100% accurate bullet should go.
		// Modify it by weapon proficiency.
		// construct a manipulator 
		CShotManipulator manipulator( vecShotDir );

		manipulator.ApplySpread( GetAttackSpread( GetActiveWeapon(), GetEnemy() ), GetSpreadBias( GetActiveWeapon(), GetEnemy() ) );
		vecShotDir = manipulator.GetResult();
	}

	AddAimErrorToTarget( vecShotDir );	// asw

	return vecShotDir;
}

void CASW_Marine::DrawDebugGeometryOverlays()
{
	if (GetASWOrders() == ASW_ORDER_MOVE_TO)
	{
		float flViewRange	= acos(0.8);
		Vector vEyeDir = EyeDirection2D( );
		Vector vLeftDir, vRightDir;
		float fSin, fCos;
		SinCos( flViewRange, &fSin, &fCos );

		vLeftDir.x			= vEyeDir.x * fCos - vEyeDir.y * fSin;
		vLeftDir.y			= vEyeDir.x * fSin + vEyeDir.y * fCos;
		vLeftDir.z			=  vEyeDir.z;
		fSin				= sin(-flViewRange);
		fCos				= cos(-flViewRange);
		vRightDir.x			= vEyeDir.x * fCos - vEyeDir.y * fSin;
		vRightDir.y			= vEyeDir.x * fSin + vEyeDir.y * fCos;
		vRightDir.z			=  vEyeDir.z;

		//NDebugOverlay::BoxDirection(m_vecMoveToOrderPos, Vector(0,0,-40), Vector(200,0,40), vLeftDir, 255, 0, 0, 50, 0 );
		//NDebugOverlay::BoxDirection(m_vecMoveToOrderPos, Vector(0,0,-40), Vector(200,0,40), vRightDir, 255, 0, 0, 50, 0 );
		//NDebugOverlay::BoxDirection(m_vecMoveToOrderPos, Vector(0,0,-40), Vector(200,0,40), vEyeDir, 0, 255, 0, 50, 0 );
		NDebugOverlay::Box(m_vecMoveToOrderPos, -Vector(2,2,2), Vector(2,2,2), 0, 255, 0, 128, 0 );
	}

	BaseClass::DrawDebugGeometryOverlays();
}

bool CASW_Marine::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
	// make him looking towards his holding direction as he moves
	/*
	if (GetASWOrders() == ASW_ORDER_MOVE_TO)
	{
		QAngle holding(0, m_fHoldingYaw,0);
		Vector vecForward;
		AngleVectors(holding, &vecForward);

		Vector vDest = GetNavigator()->GetGoalPos();
		Msg("Adding facing target..\n");
		AddFacingTarget( vDest + vecForward * 100.0f, 10.0f, 1.0f );
	}*/

	// if we're moving to a specific spot, make sure we face our enemy so we can shoot while on the move
	if (GetEnemy() && (GetASWOrders()==ASW_ORDER_MOVE_TO || GetASWOrders() == ASW_ORDER_FOLLOW))
	{
		// ASWTODO - is this move_yaw set needed? (or needs to be move_x/y?)
		//float flMoveYaw = UTIL_VecToYaw( move.dir );

		//float idealYaw = UTIL_AngleMod( flMoveYaw );
		//float flEYaw = UTIL_VecToYaw( GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter() );
		Vector vecEnemyLKP = GetEnemyLKP();
		float fAimYaw = CalcIdealYaw(vecEnemyLKP) + m_fMarineAimError;
		GetMotor()->SetIdealYawAndUpdate( fAimYaw );

		// find movement direction to compensate for not being turned far enough
		// ASWTODO - is this move_yaw set needed? (or needs to be move_x/y?)
		/*
		float fSequenceMoveYaw = GetSequenceMoveYaw( GetSequence() );
		float flDiff = UTIL_AngleDiff( flMoveYaw, GetLocalAngles().y + fSequenceMoveYaw );
		SetPoseParameter( "move_yaw", GetPoseParameter( "move_yaw" ) + flDiff );
		*/
		return true;
	}

	return BaseClass::OverrideMoveFacing( move, flInterval );
}

// check for AI changing weapon if he's getting hurt and has a non-offensive weapon equipped
bool CASW_Marine::CheckAutoWeaponSwitch()
{
	CASW_Weapon *pWeapon = GetActiveASWWeapon();
	if (pWeapon && pWeapon->IsOffensiveWeapon())
		return true;

	// marine doesn't auto switch weapons the first two times he's hurt
	m_iHurtWithoutOffensiveWeapon++;
	if (m_iHurtWithoutOffensiveWeapon <3)
		return false;

	// find best offensive weapon
	CASW_Weapon *pBestWeapon = NULL;
	for (int i=0;i<3;i++)
	{
		pWeapon = GetASWWeapon(i);
		if (pWeapon && pWeapon->IsOffensiveWeapon())
		{
			pBestWeapon = pWeapon;
			break;
		}
	}
	if (pBestWeapon)
	{
		Weapon_Switch( pWeapon );
		m_iHurtWithoutOffensiveWeapon = 0;
		return true;
	}
	return false;
}

const Vector& CASW_Marine::GetFollowPosition()
{
	if (!m_hMarineFollowTarget.Get())
		return GetAbsOrigin();
	Vector diff = m_hMarineFollowTarget->GetAbsOrigin() - GetAbsOrigin();
	Vector diffnorm = diff;
	VectorNormalize(diffnorm);
	static Vector s_vecFollowPos;
	//s_vecFollowPos = GetAbsOrigin() + diff - diffnorm * 80;	// move to 50 units away from our follow target
	s_vecFollowPos = m_hMarineFollowTarget->GetAbsOrigin();

	return s_vecFollowPos;
}
// ===== Rappeling ===================================

void CASW_Marine::BeginRappel()
{
	m_bWaitingToRappel = true;
	m_bOnGround = false;
	RemoveFlag(FL_ONGROUND);

	// Send the message to begin rappeling!
	SetCondition( COND_ASW_BEGIN_RAPPEL );

	m_vecRopeAnchor = GetAbsOrigin();
}

void CASW_Marine::CutZipline()
{
	if( m_hLine.Get() )
	{
		UTIL_Remove( m_hLine );
	}

	// create one just hanging down in its place
	CBeam *pBeam;
	pBeam = CBeam::BeamCreate( "cable/cable.vmt", 1 );
	pBeam->SetColor( 150, 150, 150 );
	pBeam->SetWidth( 1.0 );	// was 0.3
	pBeam->SetEndWidth( 1.0 );

	//pBeam->PointEntInit( GetAbsOrigin() + Vector( 0, 0, 80 ), this );

	//pBeam->SetEndAttachment( attachment );
	//pBeam->SetAbsEndPos(GetAbsOrigin());
	pBeam->PointsInit(m_vecRopeAnchor, GetAbsOrigin());

	if( m_hLine.Get() )
	{
		UTIL_Remove( m_hLine );
	}
	m_hLine.Set( pBeam );

	//CBaseEntity *pAnchor = CreateEntityByName( "asw_rope_anchor" );
	//pAnchor->SetOwnerEntity( this );
	//pAnchor->SetAbsOrigin( m_vecRopeAnchor );
	//pAnchor->Spawn();
}


void CASW_Marine::CreateZipline()
{
	if( !m_hLine )
	{
		int attachment = LookupAttachment( "zipline" );

		if( attachment != -1 )
		{
			CBeam *pBeam;
			pBeam = CBeam::BeamCreate( "cable/cable.vmt", 1 );
			pBeam->SetColor( 150, 150, 150 );
			pBeam->SetWidth( 1.0 );	// was 0.3
			pBeam->SetEndWidth( 1.0 );

			pBeam->PointEntInit( GetAbsOrigin() + Vector( 0, 0, 80 ), this );

			pBeam->SetEndAttachment( attachment );

			m_hLine.Set( pBeam );
		}
	}
}

#define RAPPEL_MAX_SPEED	600	// Go this fast if you're really high.
#define RAPPEL_MIN_SPEED	60 // Go no slower than this.
#define RAPPEL_DECEL_DIST	(20.0f * 12.0f)	// Start slowing down when you're this close to the ground.
void CASW_Marine::SetDescentSpeed()
{
	// Trace to the floor and see how close we're getting. Slow down if we're close.
	// STOP if there's an NPC under us.
	trace_t tr;
	AI_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0, 0, 8192 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

	float flDist = fabs( GetAbsOrigin().z - tr.endpos.z );

	float speed = RAPPEL_MAX_SPEED;

	if( flDist <= RAPPEL_DECEL_DIST )
	{
		float factor;
		factor = flDist / RAPPEL_DECEL_DIST;

		speed = MAX( RAPPEL_MIN_SPEED, speed * factor );
	}

	Vector vecNewVelocity = vec3_origin;
	vecNewVelocity.z = -speed;
	SetAbsVelocity( vecNewVelocity );
}

void CASW_Marine::CleanupOnDeath( CBaseEntity *pCulprit, bool bFireDeathOutput )
{
	BaseClass::CleanupOnDeath( pCulprit, bFireDeathOutput );

	//This will remove the beam and create a rope if the NPC dies while rappeling down.
	if ( m_hLine )
	{
		 CutZipline();
	}
}

//-----------------------------------------------------------------------------
// Schedules
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( asw_marine, CASW_Marine )

	DECLARE_CONDITION( COND_ASW_NEW_ORDERS )
	DECLARE_CONDITION( COND_ASW_BEGIN_RAPPEL )
	DECLARE_TASK( TASK_ASW_FACE_HOLDING_YAW )
	DECLARE_TASK( TASK_ASW_FACE_USING_ITEM )
	DECLARE_TASK( TASK_ASW_FACE_ENEMY_WITH_ERROR )
	DECLARE_TASK( TASK_ASW_OVERKILL_SHOOT )
	DECLARE_TASK( TASK_ASW_GET_PATH_TO_ORDER_POS )
	DECLARE_TASK( TASK_ASW_GET_PATH_TO_FOLLOW_TARGET )
	DECLARE_TASK( TASK_ASW_FACE_RANDOM_WAIT )
	DECLARE_TASK( TASK_ASW_GET_BACK_OFF_PATH )
	DECLARE_TASK( TASK_ASW_WAIT_FOR_FOLLOW_MOVEMENT )
	DECLARE_TASK( TASK_ASW_CHATTER_CONFIRM )
	DECLARE_TASK( TASK_ASW_RAPPEL )
	DECLARE_TASK( TASK_ASW_HIT_GROUND )	
	DECLARE_TASK( TASK_ASW_ORDER_TO_DEPLOY_SPOT )
	DECLARE_ANIMEVENT( AE_MARINE_UNFREEZE )
	DECLARE_ACTIVITY( ACT_MARINE_GETTING_UP )
	DECLARE_ACTIVITY( ACT_MARINE_LAYING_ON_FLOOR )
	
	DEFINE_SCHEDULE	
	(
		SCHED_ASW_HOLD_POSITION,		
		  
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		//"		TASK_SET_ACTIVITY			ACTIVITY:ACT_IDLE"
		"		TASK_ASW_FACE_HOLDING_YAW		0"	
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_IDLE_INTERRUPT"
		"       COND_ASW_NEW_ORDERS"
		"		COND_ASW_BEGIN_RAPPEL"
	)

	DEFINE_SCHEDULE	
	(
		SCHED_ASW_USING_OVER_TIME,		
		  
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_ASW_FACE_USING_ITEM		0"	
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_IDLE_INTERRUPT"
		"       COND_ASW_NEW_ORDERS"
		"		COND_ASW_BEGIN_RAPPEL"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_OVERKILL_SHOOT,

		"	Tasks"
		"		TASK_ASW_OVERKILL_SHOOT		0"
		""
		"	Interrupts"
		"		COND_NO_PRIMARY_AMMO"
		"       COND_ASW_NEW_ORDERS"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ASW_RANGE_ATTACK1,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_ASW_FACE_ENEMY_WITH_ERROR			0"
		"		TASK_ANNOUNCE_ATTACK	1"	// 1 = primary attack
		"		TASK_RANGE_ATTACK1		0"
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_OCCLUDED"
		"		COND_NO_PRIMARY_AMMO"
		"		COND_HEAR_DANGER"
		"		COND_WEAPON_BLOCKED_BY_FRIEND"
		"		COND_WEAPON_SIGHT_OCCLUDED"
		"		COND_LOST_ENEMY"
		"       COND_ASW_NEW_ORDERS"
	)

	DEFINE_SCHEDULE
	( 
		SCHED_ASW_MOVE_TO_ORDER_POS,

		"	Tasks"		
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_HOLD_POSITION"
		"		TASK_ASW_GET_PATH_TO_ORDER_POS		0"
		"		TASK_ASW_CHATTER_CONFIRM		0.4"
		"		TASK_RUN_PATH					0"	
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				1"		
		""
		"	Interrupts"
		"       COND_ASW_NEW_ORDERS"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
	)

	DEFINE_SCHEDULE
	( 
		SCHED_ASW_FOLLOW_MOVE,

		"	Tasks"		
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_FOLLOW_WAIT"
		"		TASK_ASW_GET_PATH_TO_FOLLOW_TARGET		0"
		"		TASK_RUN_PATH			 0"	
		"		TASK_ASW_WAIT_FOR_FOLLOW_MOVEMENT			0"
		"		TASK_STOP_MOVING				1"		
		""
		"	Interrupts"
		"       COND_ASW_NEW_ORDERS"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
	)

	DEFINE_SCHEDULE	
	(
		SCHED_ASW_FOLLOW_WAIT,		
		  
		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_ASW_FACE_RANDOM_WAIT	0.3"			
		""
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_IDLE_INTERRUPT"
		"       COND_ASW_NEW_ORDERS"
		"		COND_GIVE_WAY"
	)

	DEFINE_SCHEDULE
	( 
		SCHED_ASW_FOLLOW_BACK_OFF,

		"	Tasks"		
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_ASW_FOLLOW_WAIT"
		"		TASK_ASW_GET_BACK_OFF_PATH		0"
		"		TASK_RUN_PATH					0"	
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				1"		
		""
		"	Interrupts"
		"       COND_ASW_NEW_ORDERS"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
	)

	//===============================================
	//===============================================
	DEFINE_SCHEDULE
	(
		SCHED_ASW_RAPPEL_WAIT,

		"	Tasks"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_RAPPEL_LOOP"
		"		TASK_WAIT_INDEFINITE			0"
		""
		"	Interrupts"
		"		COND_ASW_BEGIN_RAPPEL"
	);

	//===============================================
	//===============================================
	DEFINE_SCHEDULE
	(
		SCHED_ASW_RAPPEL,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_RAPPEL_LOOP"
		"		TASK_WAIT					0.2"
		"		TASK_ASW_RAPPEL				0"
		"		TASK_ASW_HIT_GROUND			0"
		"		TASK_ASW_ORDER_TO_DEPLOY_SPOT 0"
		//"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_ASW_CLEAR_RAPPEL_POINT"
		""
		"	Interrupts"
		""
		"		COND_NEW_ENEMY"	// Only so the enemy selection code will pick an enemy!
	);

	//===============================================
	//===============================================
	DEFINE_SCHEDULE
	(
		SCHED_ASW_CLEAR_RAPPEL_POINT,

		"	Tasks"
		"		TASK_ASW_HIT_GROUND			0"
		"		TASK_MOVE_AWAY_PATH		128"	// Clear this spot for other rappellers
		"		TASK_RUN_PATH			0"
		"		TASK_WAIT_FOR_MOVEMENT	0"
		""
		"	Interrupts"
		""
	);
AI_END_CUSTOM_NPC()

//	DECLARE_TASK( TASK_ASW_TRACK_AND_FIRE )
	