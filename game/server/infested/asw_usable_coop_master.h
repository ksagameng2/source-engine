//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef _INCLUDED_ASW_COOP_USE_OBJECT_H
#define _INCLUDED_ASW_COOP_USE_OBJECT_H
#pragma once

#include "utlvector.h"
#include "asw_marine.h"
#include "iasw_server_usable_entity.h"

class IASW_Usable_Coop_Slave;


extern ConVar asw_multicrate_cheat;

/** @brief Base to master logic class for cooperative-use objects.
	@desc This is for situations where we want multiple marines
	to USE something at the same time in order for something to 
	trigger. For example, a crate that requires the cooperation
	of two marines to open, or two buttons that must be pressed
	at the same time. 
	This class contains the logic for determining how many marines
	are currently in the using state, and for trigging whatever 
	appropriate behavior ensues when all the marines have done 
	their thing at the same time.
	Right now it is assumed that we indicate a marine as being in the
	USE state by tethering him. 

	Contains a list of sub-objects which are the actual IASW_Server_Usable_Entity
	in the world which deal with the physical use by the marines. 
	There may be only one such object, as in the case of a multicrate,
	or many, as in the case of the buttons. Therefore there is not 
	necessarily a 1:1 correspondence of using marines to UsableSlaves.

	This is a partially abstract class; it contains base list data,
	but inheritors should override the necessary functions to create
	and set up the slaves.
*/
class IASW_Usable_Coop_Master : public CBaseEntity
{
public:
	DECLARE_CLASS( IASW_Usable_Coop_Master, CBaseEntity );
	DECLARE_DATADESC();
	
	// local types
	typedef int SlaveIdx_t; 

	// // ABSTRACT FUNCTIONS, TO BE OVERRIDDEN BY INHERITORS
	virtual void CreateSlaves() = 0;
	virtual void OnThinkWithUsers() = 0; ///< called each Think interval while at least one marine is using this object
	virtual void OnThinkPerMarinePerTick( CASW_Marine *pMarine, float flDeltaTime ) = 0;
	virtual void OnFull() = 0; ///< called immediately when we have adequate users. You can ignore it and do a later poll in OnThink if you prefer.

	// // CONCRETE FUNCTIONS
	/// register a user being added to a specific slave.
	/// you can override this if you have specific behavior 
	/// to perform on a marine being added; just chain to 
	/// BaseClass::RegisterAddUser() first
	/// should be called from the slave class
	virtual void RegisterAddUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser );

	/// as above, chain to BaseClass::RegisterRemoveUser in overrides.
	virtual void RegisterRemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser );

	/// Force a user to be removed from a specific slave. (You can FindIndex if you need to.)
	virtual void RemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser );

	/// returns InvalidSlaveIdx() if none found
	SlaveIdx_t FindIndexForSlaveObject( IASW_Usable_Coop_Slave *pSlave ) ;
	static SlaveIdx_t InvalidSlaveIdx() { return CUtlVector< EHANDLE >::InvalidIndex(); }

	inline IASW_Usable_Coop_Master( unsigned int nMaxUsers );
	virtual ~IASW_Usable_Coop_Master() {};

	// set the number of required users to zero (thereby making this master quiescent) 
	// and call RegisterRemoveUser on each connected marine.
	void Disable(); 
	virtual void SetNumUsersRequired( int numUsers )=0; ///< call with zero to disable
	inline unsigned int GetNumUsersRequired() const { return asw_multicrate_cheat.GetBool() ? 1 : m_nMaxUsers; }
	inline unsigned int GetNumUsers() const { return m_hUsers.Count(); } 
	bool IsBeingUsedByMarine( CASW_Marine *pMarine );


	// okay, this is a little ick -- our slave objects inherit from both IASW_Usable_Coop_Slave and CBaseEntity, but
	// the IASW_Usable_Coop_Slave interface itself doesn't inherit from CBaseEntity. 
	// we can't just store IASW_Usable_Coop_Slave*'s because the underlying object might die and go away,
	// but we can't reinterpret_cast from a CBaseEntity back to the interface because it's not the first thing
	// in the inheritance list. And I can't simply make IASW_Usable_Coop_Slave be a CBaseEntity because 
	// the implementation will want it to inherit from a physprop, dynprop, etc. So, we need a structure
	// that's aware of the relationship between a IASW_Usable_Coop_Slave and its entity.
	class SlaveInfo_t
	{
	public:
		inline IASW_Usable_Coop_Slave *Slave() 
		{
			return hEntity.Get() ? pSlaveObj : NULL;
		}
		inline CBaseEntity *Entity() { return hEntity.Get(); }

		inline SlaveInfo_t( IASW_Usable_Coop_Slave *pObj );
		inline SlaveInfo_t( );
	private:
		IASW_Usable_Coop_Slave *pSlaveObj;
		EHANDLE hEntity;
	};

protected:

	/// the actual think function called -- handles intervals and self-deactivation if no users.
	void ThinkWithUsersWrapper();

	SlaveIdx_t FindSlaveForMarine( CASW_Marine *pMarine ); /// returns index into m_hSlaves, or InvalidIndex if marine is in no slave. 

	/// failsafe code for removing marines even when their slave is missing.
	virtual void RemoveUserWhenSlaveHasBeenMisplaced( int iMarineIdx );


	// // MEMBER DATA

	int m_nMaxUsers; ///< the number of marines who need to use this simultaneously to trigger. Set zero to disable.


	CUtlVector< SlaveInfo_t > m_hSlaves;
	CUtlVector< CHandle<CASW_Marine> >m_hUsers;

	const static float s_fkThinkInterval;// = 0.1f;

};


/**
	@param nMaxUsers the number of marines who need to use this simultaneously to trigger
 */
IASW_Usable_Coop_Master::IASW_Usable_Coop_Master( unsigned int nMaxUsers ) : 
	m_nMaxUsers(nMaxUsers), m_hSlaves( 0, nMaxUsers ), m_hUsers( 0, nMaxUsers )
{

}



/** @brief Baseclass for cooperative-use object instances.
	@desc This class is used in conjunction with IASW_Usable_Coop_Master.
	It represents the physical entities in the world that implement IASW_Server_Usable_Entity.

	This stores a pointer back to the master and contains the necessary logic
	for notifying about use/unuse etc.

	You will need to create a concrete inheritor of this, which should also
	inherit from some CBaseEntity deriviative.
*/
abstract_class IASW_Usable_Coop_Slave : public IASW_Server_Usable_Entity
{
public:

	inline IASW_Usable_Coop_Master *GetMaster() const ;

	/// True if the master entity is at the limit allowing no more users to connect.
	inline bool IsMasterAtUserLimit();
	inline bool IsMasterEnabled();
	virtual bool IsMarineAttached(CASW_Marine *pMarine)=0; ///< returns true iff given marine is using me 

#pragma region IASW_Server_Usable_Entity overrides
	/// Inheritors should chain through to these.
	virtual void MarineStartedUsing(CASW_Marine* pMarine);
	virtual void MarineStoppedUsing(CASW_Marine* pMarine);
#pragma endregion

	/////////////// Only the master's CreateSlaves() should be calling these:
	inline void SetMaster( IASW_Usable_Coop_Master *pMaster ) { m_hMaster = pMaster; }
	operator EHANDLE() { return EHANDLE(GetEntity()); }

protected:
	CHandle<IASW_Usable_Coop_Master> m_hMaster;

private:
	/// this will be shadowed by CBaseEntity inheritors
	static const char *GetDebugName() { return "IASW_Usable_Coop_Master"; }
	friend void IASW_Usable_Coop_Master::RegisterAddUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser );
	friend void IASW_Usable_Coop_Master::RegisterRemoveUser( const SlaveIdx_t &slaveIdx, CASW_Marine *pUser );

};



inline IASW_Usable_Coop_Master::SlaveInfo_t::SlaveInfo_t( IASW_Usable_Coop_Slave *pObj ) : pSlaveObj(pObj), hEntity(pObj->GetEntity()) {};
inline IASW_Usable_Coop_Master::SlaveInfo_t::SlaveInfo_t( ) : pSlaveObj(NULL), hEntity() {};

IASW_Usable_Coop_Master * IASW_Usable_Coop_Slave::GetMaster() const
{ 
	IASW_Usable_Coop_Master *pMaster = m_hMaster.Get(); 
	AssertMsg( pMaster, "IASW_Usable_Coop_Slave has no master" );
	return pMaster;
}

bool IASW_Usable_Coop_Slave::IsMasterAtUserLimit()
{
	IASW_Usable_Coop_Master *pMaster = GetMaster(); 
	if ( pMaster )
	{
		return pMaster->GetNumUsers() >= pMaster->GetNumUsersRequired(); 
	}
	else
	{
		return false;
	}
};

bool IASW_Usable_Coop_Slave::IsMasterEnabled()
{
	IASW_Usable_Coop_Master *pMaster = GetMaster(); 
	if ( pMaster )
	{
		return pMaster->GetNumUsersRequired() > 0; 
	}
	else
	{
		return false;
	}
};


#endif /* _INCLUDED_ASW_COOP_USE_OBJECT_H */