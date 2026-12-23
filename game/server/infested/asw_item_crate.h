#ifndef _INCLUDED_ASW_ITEM_CRATE_H
#define _INCLUDED_ASW_ITEM_CRATE_H
#pragma once

#include "props.h"
#include "asw_prop_physics.h"

class CASW_Emitter;

class CASW_Item_Crate : public CASW_Prop_Physics, public IDifficultyListener
{
public:
	DECLARE_CLASS( CASW_Item_Crate, CASW_Prop_Physics );
	DECLARE_DATADESC();

	virtual void Precache();

	CASW_Item_Crate();
	// virtual ~CASW_Item_Crate();
	virtual void	Spawn( void );
	virtual void	OnDifficultyChanged( int iDifficulty );
	virtual void	InitHealth();
	
	// damage related
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );

	bool IsAmmoCrate() { return m_bAmmoCrate; }

	bool m_bAmmoCrate;	// ammo crates just drop a random selection of ammo when smashed
};


#endif /* _INCLUDED_ASW_ITEM_CRATE_H */