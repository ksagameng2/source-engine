//===== Copyright � 1996-2009, Valve Corporation, All rights reserved. ======//
//
// This class is a giant hack to get server entity i/o relating to surveys
//
//=============================================================================//

#include "cbase.h"
#include "vgui/surveypanel.h"
#include "baseviewport.h"
#include "iclientmode.h"
#include "hud_macros.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


class C_PointSurvey : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_PointSurvey, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_PointSurvey();

	virtual void PostDataUpdate( DataUpdateType_t updateType )
	{
	#ifdef _PS3
		__nop();
	#endif
	}
	const char *GetSurveyName() { return STRING( m_iszSurveyName ); }

protected:
	char							m_iszSurveyName[MAX_PATH];

};

IMPLEMENT_CLIENTCLASS_DT( C_PointSurvey, DT_PointSurvey, CPointSurvey )
	RecvPropString( RECVINFO( m_iszSurveyName ) ), 
END_RECV_TABLE()

C_PointSurvey::C_PointSurvey()
{
}

void __MsgFunc_StartSurvey(bf_read &msg)
{
	C_PointSurvey *pPointSurvey = (C_PointSurvey*)( UTIL_EntityFromUserMessageEHandle( msg.ReadLong() ) );

	if ( pPointSurvey )
	{
		// Another lovely bit of code... If we fail to show the survey for
		// any reason, send up the 'survey done' command so the entity io fires
		// and the maps dont break.
		if ( false == ShowSurveyPanel( pPointSurvey->GetSurveyName() ) )
		{
			CUtlString strCmd;
			int nEntityIndex = ( pPointSurvey ) ? pPointSurvey->entindex() : -1;
			strCmd.Format( "survey_done %i", nEntityIndex );
			engine->ClientCmd( strCmd );
			return;
		}
		
		CBaseViewport *pViewport = dynamic_cast<CBaseViewport *>( GetClientMode()->GetViewport() );
		CSurveyPanel *pSurveyPanel = NULL;
		if ( pViewport )
		{
			pSurveyPanel = (CSurveyPanel*)pViewport->FindPanelByName( PANEL_SURVEY );
			if ( pSurveyPanel )
			{
				pSurveyPanel->m_hPointSurveyEntity = pPointSurvey;
			}
		}
	}
	else
	{
		Warning( "PointSurvey: Unable to find client side survey entity\n" );
	}
}

class C_PointSurveyHelper : public CAutoGameSystem
{
	virtual bool Init()
	{
		for ( int i = 0; i < MAX_SPLITSCREEN_PLAYERS; ++i )
		{
			ACTIVE_SPLITSCREEN_PLAYER_GUARD( i );
			HOOK_MESSAGE( StartSurvey );
		}

		return true;
	}
};
static C_PointSurveyHelper s_PointSurveyHelper;
