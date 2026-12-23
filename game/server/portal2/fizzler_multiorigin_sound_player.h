//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: An entity which plays a multi-origin sound from all members of the fizzler
//			autolist.
//
// $NoKeywords: $
//======================================================================================//
#ifndef FIZZLER_MULTIORIGIN_SOUND_PLAYER_H
#define FIZZLER_MULTIORIGIN_SOUND_PLAYER_H

class FizzlerMultiOriginSoundPlayer : public CBaseEntity
{
	DECLARE_CLASS( FizzlerMultiOriginSoundPlayer, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

public:
	static FizzlerMultiOriginSoundPlayer* Create( IRecipientFilter& filter, const char* soundName );
	FizzlerMultiOriginSoundPlayer();
	~FizzlerMultiOriginSoundPlayer();

	virtual void Spawn();
	virtual int UpdateTransmitState();

private:
	CSoundPatch* m_pSound;

	void RemoveThink();
};

#endif // ifndef FIZZLER_MULTIORIGIN_SOUND_PLAYER_H
