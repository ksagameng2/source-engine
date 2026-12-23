//========= Copyright © 1996-2011, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#ifndef PORTAL_UI_CONTROLLER_H
#define PORTAL_UI_CONTROLLER_H


class CPortal_UI_Controller : public CAutoGameSystem
{
public:
	CPortal_UI_Controller( char const *name );
	~CPortal_UI_Controller();

	//CAutoGameSystem members
	virtual char const *Name() { return "Portal_UI_Controller"; }
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPreEntity();

	void OnLevelStart( float flDisplayTime = 5.0f );
	void OnLevelEnd( float flDisplayTime = 5.0f );

private:
};

void ResetAllPlayersStats( void );
void ChallengePlayersReady( void );

extern CPortal_UI_Controller g_portal_ui_controller;

#endif //PORTAL_UI_CONTROLLER_H

