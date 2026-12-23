//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Code for Jody, the guy back at base issuing status updates and orders.
//          This is the voice in the player's head telling them about changes in objective status.
//
// $NoKeywords: $
//=============================================================================//

#ifndef ASW_ANNOUNCER_H
#define ASW_ANNOUNCER_H
#ifdef _WIN32
#pragma once
#endif

/// A very simple primitive mechanism just for testing.
/// must be replaced with a proper Expresser eventually.
class CASW_VoiceOfGod : public CBaseEntity
{
	DECLARE_CLASS( CASW_VoiceOfGod, CBaseEntity );
public:
	DECLARE_DATADESC();

	/// a convenience function for dispatching speech to the voice of god from anywhere
	static void AnnouncerSpeak( const char *conceptName, const AI_CriteriaSet &criteria );


	virtual void	DispatchResponse( const char *conceptName );
	void	DispatchResponse( const char *conceptName, const AI_CriteriaSet *pCriteria );
	virtual void ModifyOrAppendCriteria( AI_CriteriaSet& set );

	void InputSpeakResponseConcept( inputdata_t &inputdata );
private:
	void EmitSoundInsidePlayersHead( const char *soundname ); 
};



#endif // ASW_ANNOUNCER_H
