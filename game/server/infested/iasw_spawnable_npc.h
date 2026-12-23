#ifndef _INCLUDED_ASW_SPAWNABLE_NPC_H
#define _INCLUDED_ASW_SPAWNABLE_NPC_H

class CASW_Spawner;
class CAI_BaseNPC;
class CASW_NPC_Group;

// Spawnable interface for all spawnable NPC types to implement
abstract_class IASW_Spawnable_NPC
{
public:	

	virtual void SetSpawner(CASW_Spawner* spawner) = 0;		// inform our spawnable about the spawner, so the spawn can be notified of the spawnable's death
	virtual CAI_BaseNPC* GetNPC() = 0;
	virtual bool CanStartBurrowed() = 0;					// spawnables should return true if they can spawn underground
	virtual void StartBurrowed( int iBurrowType ) = 0;						// should make the spawnable start underground
	virtual void MoveAside() = 0;							// this means the spawnable is blocking a spawn point and should try to move out of the way
	virtual bool CanIgnite( CBaseEntity *pAttacker, const Vector &vecBurnDamagePos ) = 0;
	virtual void ASW_Ignite( float flFlameLifetime, float flBurnDamage, CBaseEntity *pAttacker ) = 0;	
	virtual void ElectroStun( float flStuntime ) = 0;
	virtual void OnSwarmSensed(int iDistance) = 0;		// sensing for asw_ai_senses
	virtual void OnSwarmSenseEntity(CBaseEntity* pEnt) = 0;
	virtual void SetNPCGroup( CASW_NPC_Group* pGroup ) = 0;
	virtual void SetAlienQuality( ENPCQuality_t quality ) = 0;
};

#endif // _INCLUDED_ASW_SPAWNABLE_NPC_H