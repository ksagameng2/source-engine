//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Attaches to a fizzling entity to simulate the physical and graphical
//			effects.
//=============================================================================//

#ifndef FIZZLER_EFFECTS_ENTITY_H
#define FIZZLER_EFFECTS_ENTITY_H

class FizzlerEffects : public CBaseEntity
{
public:
	DECLARE_CLASS( FizzlerEffects, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	FizzlerEffects();
	static FizzlerEffects* Create( CBaseEntity* pAttachTo );

	virtual void Spawn();
	virtual int UpdateTransmitState( void )	{ return SetTransmitState( FL_EDICT_ALWAYS ); }
	void AttachToEntity( CBaseEntity* pAttachTo );

private:
	void FizzleThink();

	float m_ElapsedAnimationTime;
	bool m_ScaleStarted;
};

#endif // ifndef FIZZLER_EFFECTS_ENTITY_H
