//====== Copyright (c) 1996-2009, Valve Corporation, All rights reserved. =====
//
// Purpose: Get feedback from users while they're still playing. This isn't intended
// to be to customers and is only tested for the viper recording resolution.
//
//=============================================================================

#ifndef SURVEYPANEL_H 
#define SURVEYPANEL_H
#if defined( COMPILER_MSVC )
#pragma once
#endif

#include <vgui_controls/frame.h>
#include <game/client/iviewport.h>
#include <keyvalues.h>
#include "utlvector.h"
#include "vgui/ischeme.h"

class CSurveyQuestion : public vgui::EditablePanel
{
private:
	DECLARE_CLASS_SIMPLE( CSurveyQuestion, vgui::EditablePanel );
public:
	CSurveyQuestion( vgui::Panel *parent, const char *pName ) : BaseClass ( parent, pName ) {}

	enum questiontype_t
	{
		SVQ_ONE_TO_TEN,
		SVQ_ESSAY,
		SVQ_RADIOCHOICES,

		SVQ_COUNT,
	};

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	// Questions implement these to report results
	virtual void GetQuestionText( char* pBuffOut, int iBuffLen ) { Assert( 0 ); }
	virtual void GetAnswerText( char* pBuffOut, int iBuffLen ) {  Assert( 0 ); }

protected:
	questiontype_t m_questiontype;
};

class CSurveyPanel : public vgui::Frame, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CSurveyPanel, vgui::Frame );

public:
	CSurveyPanel( IViewPort *pViewport );
	virtual ~CSurveyPanel();

	//IViewportPanel overrides 
	virtual const char *GetName( void ) { return PANEL_SURVEY; }
	virtual void SetData( KeyValues *data );
	virtual void Reset( void );
	virtual void Update( void );
	virtual bool NeedsUpdate( void );
	virtual bool HasInputElements( void ){ return true; }
	virtual void ShowPanel( bool bShow );
	virtual bool WantsBackgroundBlurred( void ) { return true; }
	// VGUI functions:
	virtual vgui::VPANEL GetVPanel( void ) { return BaseClass::GetVPanel(); }
	virtual bool IsVisible() { return BaseClass::IsVisible(); }
	virtual void SetParent( vgui::VPANEL parent ) { BaseClass::SetParent( parent ); } 

	virtual void OnCommand( const char *command );

	EHANDLE		m_hPointSurveyEntity; // One of several horrible hacks to fire outputs on the server when surveys are complete.
	void SendSurveyDoneCmd();
protected:
	bool WriteSurveyDataToFile( const char *file );

	IViewPort *m_pViewPort;


	char m_szSurveyName[MAX_PATH];

	// From the KV file... If we store all different surveys in one table
	// we can use the id/version to make sure we're looking at data for a perticular survey 
	// TODO: This is easy to break. Adding an autogamesys that reads in all surveys can
	// sanity check the ids and check for accidental duplicates.
	int id;
	int version;

	vgui::PanelListPanel	*m_pQuestionsList;

	vgui::Button		*m_pSubmitButton;

};

bool ShowSurveyPanel( const char *pszSurveyName );

#endif // SURVEYPANEL_H 