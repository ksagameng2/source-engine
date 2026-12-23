#ifndef _INCLUDED_ASW_TUTORIAL_MESSAGE_H
#define _INCLUDED_ASW_TUTORIAL_MESSAGE_H
#pragma once

#include "baseentity.h"

// Sets which tutorial hint is to be displayed on the right side of the screen,
//  based on tutorial stages defined in asw_hud_tutorial

class CASW_Tutorial_Message : public CLogicalEntity
{
public:
	DECLARE_CLASS( CASW_Tutorial_Message, CLogicalEntity );
	DECLARE_DATADESC();
	
	void InputTutorialStage( inputdata_t &inputdata );	
	void InputGiveMarineToCommander( inputdata_t &inputdata );
	void InputSelectMarine( inputdata_t &inputdata );
	void InputRecommendHoldPosition( inputdata_t &inputdata );
	virtual void Spawn();
};

#endif /* _INCLUDED_ASW_TUTORIAL_MESSAGE_H */