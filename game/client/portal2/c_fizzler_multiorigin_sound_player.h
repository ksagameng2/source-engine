//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: An entity which plays a multi-origin sound from all members of the fizzler
//			autolist.
//
// $NoKeywords: $
//======================================================================================//
#ifndef C_FIZZLER_MULTIORIGIN_SOUND_PLAYER_H
#define C_FIZZLER_MULTIORIGIN_SOUND_PLAYER_H

class C_TriggerPortalCleanser;

class ClientFizzlerMultiOriginSoundPlayer : public C_BaseEntity
{
	DECLARE_CLASS( ClientFizzlerMultiOriginSoundPlayer, CBaseEntity );
	DECLARE_CLIENTCLASS();

public:
	virtual bool GetSoundSpatialization( SpatializationInfo_t& info );

private:
	bool GetSoundSpatializationFromFizzler( SpatializationInfo_t& info, C_TriggerPortalCleanser* pFizzler ) const;
};

#endif // ifndef C_FIZZLER_MULTIORIGIN_SOUND_PLAYER_H