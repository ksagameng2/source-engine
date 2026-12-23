// tf_bot.h
// Team Fortress NextBot
// Michael Booth, February 2009

#ifndef TF_BOT_H
#define TF_BOT_H

#include "Player/NextBotPlayer.h"
#include "Player/NextBotPlayerBody.h"
#include "Player/NextBotPlayerLocomotion.h"
#include "../nav_mesh/tf_nav_mesh.h"
#include "tf_bot_vision.h"
#include "tf_player.h"

class CTriggerAreaCapture;


//----------------------------------------------------------------------------
class CTFBot: public NextBotPlayer< CTFPlayer >, public CGameEventListener
{
public:
	DECLARE_CLASS( CTFBot, NextBotPlayer< CTFPlayer > );

	CTFBot();
	virtual ~CTFBot();

	virtual void		Spawn();
	virtual void		FireGameEvent( IGameEvent *event );
	virtual void		Event_Killed( const CTakeDamageInfo &info );
	virtual void		PhysicsSimulate( void );

	virtual CTFNavArea *GetLastKnownArea( void ) const		{ return static_cast< CTFNavArea * >( BaseClass::GetLastKnownArea() ); }		// return the last nav area the player occupied - NULL if unknown

	// NextBotPlayer
	static CBasePlayer *AllocatePlayerEntity( edict_t *pEdict, const char *playerName );

	// INextBot
	virtual PlayerLocomotion	*GetLocomotionInterface( void ) const	{ return m_locomotor; }
	virtual PlayerBody			*GetBodyInterface( void ) const			{ return m_body; }
	virtual CTFBotVision		*GetVisionInterface( void ) const		{ return m_vision; }
	DECLARE_INTENTION_INTERFACE( CTFBot );

	virtual bool IsDormantWhenDead( void ) const	{ return false; }			// should this player-bot continue to update itself when dead (respawn logic, etc)

	virtual void OnWeaponFired( CBaseCombatCharacter *whoFired, CBaseCombatWeapon *weapon );		// when someone fires their weapon

	// CTFBot specific
	CTeamControlPoint *GetContestedPoint( void ) const;				// return point we want to capture, or need to defend
	CTFNavArea *GetContestedPointArea( void ) const;				// return area near center of point we want to capture, or need to defend
	CTriggerAreaCapture *GetPointTrigger( CTeamControlPoint *point ) const;	// return the trigger associated with the given point
	CBaseEntity *FindClosestReachableObject( const char *objectName, CNavArea *from, float maxRange = 2000.0f ) const;
	bool WasPointJustLost( void ) const;							// return true if we just lost territory recently
	bool AreAllPointsUncontestedSoFar( void ) const;				// return true if no enemy has contested any point yet

	// search outwards from startSearchArea and collect all reachable objects that pass the given filter. returns true if any objects were found.
	bool CollectReachableObjects( CUtlVector< CHandle< CBaseEntity > > *objectVector, const INextBotFilter &filter, CNavArea *startSearchArea, float maxRange = 2000.0f ) const;

	CTFNavArea *GetSpawnArea( void ) const;							// get area where we spawned in

	bool IsAmmoLow( void ) const;
	bool IsAmmoFull( void ) const;

	void WatchForEnemies( void );							// update our view to keep an eye on areas where the enemy will be coming from

	const char *GetNextSpawnClassname( void ) const;

	float GetThreatDanger( CBaseCombatCharacter *who ) const;	// return perceived danger of threat (0=none, 1=immediate deadly danger)

private:
	PlayerLocomotion	*m_locomotor;
	PlayerBody			*m_body;
	CTFBotVision		*m_vision;

	CountdownTimer m_lookAtEnemyInvasionAreas;

	CTFNavArea *m_spawnArea;			// where we spawned
	CountdownTimer m_justLostPointTimer;
};

inline CTFNavArea *CTFBot::GetSpawnArea( void ) const
{
	return m_spawnArea;
}

inline bool CTFBot::WasPointJustLost( void ) const
{
	return m_justLostPointTimer.HasStarted() && !m_justLostPointTimer.IsElapsed();
}


//--------------------------------------------------------------------------------------------------------------
/**
 * Functor used with NavAreaBuildPath()
 */
class CTFBotPathCost : public IPathCost
{
public:
	CTFBotPathCost( CTFBot *me, RouteType routeType )
	{
		m_me = me;
		m_routeType = routeType;
		m_stepHeight = me->GetLocomotionInterface()->GetStepHeight();
		m_maxJumpHeight = me->GetLocomotionInterface()->GetMaxJumpHeight();
		m_maxDropHeight = me->GetLocomotionInterface()->GetDeathDropHeight();
	}

	class CAreaDanger : public IVision::IForEachKnownEntity
	{
	public:
		CAreaDanger( CTFBot *me, CTFNavArea *area )
		{
			m_me = me;
			m_area = area;
			m_knownEnemyInfluence = 0;
		}

		virtual bool Inspect( const CKnownEntity &known )
		{
			if ( m_me->IsEnemy( known.GetEntity() ) )
			{
				CBaseCombatCharacter *who = known.GetEntity()->MyCombatCharacterPointer();

				if ( who && m_area->IsPotentiallyVisibleToActor( who ) )
				{
					m_knownEnemyInfluence += m_me->GetThreatDanger( who );
				}
			}

			return true;	
		}

		CTFBot *m_me;
		CTFNavArea *m_area;
		float m_knownEnemyInfluence;
	};

	virtual float operator()( CNavArea *baseArea, CNavArea *fromArea, const CNavLadder *ladder, const CFuncElevator *elevator, float length ) const
	{
		VPROF_BUDGET( "CTFBotPathCost::operator()", "NextBot" );

		CTFNavArea *area = (CTFNavArea *)baseArea;

		if ( fromArea == NULL )
		{
			// first area in path, no cost
			return 0.0f;
		}
		else
		{
			if ( !m_me->GetLocomotionInterface()->IsAreaTraversable( area ) )
			{
				return -1.0f;
			}

			// compute distance traveled along path so far
			float dist;

			if ( ladder )
			{
				dist = ladder->m_length;
			}
			else if ( length > 0.0 )
			{
				dist = length;
			}
			else
			{
				dist = ( area->GetCenter() - fromArea->GetCenter() ).Length();
			}

			// check height change
			float deltaZ = fromArea->ComputeAdjacentConnectionHeightChange( area );

			if ( deltaZ >= m_stepHeight )
			{
				if ( deltaZ >= m_maxJumpHeight )
				{
					// too high to reach
					return -1.0f;
				}

				// jumping is slower than flat ground
				const float jumpPenalty = 2.0f;
				dist *= jumpPenalty;
			}
			else if ( deltaZ < -m_maxDropHeight )
			{
				// too far to drop
				return -1.0f;
			}

			// add a random penalty unique to this character so they choose different routes to the same place
			float preference = ( m_routeType == FASTEST_ROUTE ) ? 1.0f : ( 10.0f * ( 1.0f + TableCos( (float)m_me->GetEntity()->entindex() * area->GetID() ) ) );

			// if this area exposes us to enemy sentry fire, avoid it
			const float sentryDangerCost = 5.0f;
			if ( ( m_me->GetTeamNumber() == TF_TEAM_RED && area->HasAttributeTF( TF_NAV_BLUE_SENTRY_DANGER ) ) ||
				 ( m_me->GetTeamNumber() == TF_TEAM_BLUE && area->HasAttributeTF( TF_NAV_RED_SENTRY_DANGER ) ) )
			{
				dist *= sentryDangerCost;			
			}

			// avoid exposing ourselves to known threats
// 			CAreaDanger danger( m_me, area );
// 			m_me->GetVisionInterface()->ForEachKnownEntity( danger );
// 			dist += dist * 10.0f * danger.m_knownEnemyInfluence;
			
			float cost = ( dist * preference ) + fromArea->GetCostSoFar();

			return cost;
		}
	}

	CTFBot *m_me;
	RouteType m_routeType;
	float m_stepHeight;
	float m_maxJumpHeight;
	float m_maxDropHeight;
};


//---------------------------------------------------------------------------------------------
class CClosestTFPlayer
{
public:
	CClosestTFPlayer( CBaseEntity *entity )
	{
		m_entity = entity;
		m_closeRangeSq = FLT_MAX;
		m_closePlayer = NULL;
	}

	bool operator() ( CBasePlayer *player )
	{
		if ( !player->IsAlive() )
			return true;

		if ( player->GetTeamNumber() != TF_TEAM_RED && player->GetTeamNumber() != TF_TEAM_BLUE )
			return true;

		float rangeSq = ( m_entity->WorldSpaceCenter() - player->GetAbsOrigin() ).LengthSqr();
		if ( rangeSq < m_closeRangeSq )
		{
			m_closeRangeSq = rangeSq;
			m_closePlayer = player;
		}
		return true;
	}

	CBaseEntity *m_entity;
	float m_closeRangeSq;
	CBasePlayer *m_closePlayer;
};


#endif // TF_BOT_H
