#include "cbase.h"
#include "asw_tutorial_message.h"
#include "util_shared.h"
#include "asw_player.h"
#include "asw_marine.h"
#include "asw_marine_resource.h"
#include "asw_marine_speech.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( asw_tutorial_message, CASW_Tutorial_Message );

BEGIN_DATADESC( CASW_Tutorial_Message )
	DEFINE_INPUTFUNC( FIELD_INTEGER,	"TutorialStage",			InputTutorialStage ),
	DEFINE_INPUTFUNC( FIELD_INTEGER,	"GiveMarineToCommander",	InputGiveMarineToCommander ),
	DEFINE_INPUTFUNC( FIELD_INTEGER,	"SelectMarine",				InputSelectMarine ),
	DEFINE_INPUTFUNC( FIELD_VOID,		"RecommendHoldPosition",	InputRecommendHoldPosition ),
END_DATADESC()

void CASW_Tutorial_Message::Spawn()
{
	BaseClass::Spawn();	
}

void CASW_Tutorial_Message::InputTutorialStage( inputdata_t &inputdata )
{
	int stage = inputdata.value.Int();

	//Msg("CASW_Tutorial_Message::InputTutorialStage %d\n", stage);

	CReliableBroadcastRecipientFilter filter;
	UserMessageBegin( filter, "TutorialStage" );
		WRITE_SHORT( stage );
	MessageEnd();
}

void CASW_Tutorial_Message::InputGiveMarineToCommander( inputdata_t &inputdata )
{
	int iMarineResourceIndex = inputdata.value.Int();
	//Msg("CASW_Tutorial_Message::InputGiveMarineToCommander %d\n", iMarineResourceIndex);
	
	// find the marine info with this index and give it to the local player
	if ( !ASWGameResource() )
		return;

	CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource(iMarineResourceIndex);
	if (!pMR)
		return;

	CASW_Marine *pMarine = pMR->GetMarineEntity();
	if (!pMarine)
		return;

	CASW_Player *pPlayer = dynamic_cast<CASW_Player*>(UTIL_GetLocalPlayer());
	if (!pPlayer)
		return;

	// assign marine to the player
	pMR->SetCommander(pPlayer);
	pMarine->SetCommander(pPlayer);
	
	// have the new marine say a greeting
	if (pMarine->GetMarineSpeech() && pMarine->GetMarineProfile())
	{
		if (!Q_stricmp(pMarine->GetMarineProfile()->m_ShortName, "Crash"))
		{			
			pMarine->GetMarineSpeech()->ClientRequestChatter(CHATTER_SELECTION, 1);

			// commenting this out for now... auto follow confuses people about marine natural behaviour
			// have him set to follow the player's current marine
			//pMarine->OrdersFromPlayer(ASW_ORDER_FOLLOW, pPlayer->GetMarine(), false);
		}
		else if (!Q_stricmp(pMarine->GetMarineProfile()->m_ShortName, "Faith"))
		{
			// hmm, faith doesn't say anything or follow because she's busy in the tutorial firing at aliens, demonstrating how good a marine is on holding position
		}
	}
}

void CASW_Tutorial_Message::InputSelectMarine( inputdata_t &inputdata )
{
	int iMarineResourceIndex = inputdata.value.Int();

	// find the marine info with this index and give it to the local player
	if ( !ASWGameResource() )
		return;

	CASW_Marine_Resource *pMR = ASWGameResource()->GetMarineResource( iMarineResourceIndex );
	if ( !pMR )
		return;

	CASW_Marine *pMarine = pMR->GetMarineEntity();
	if ( !pMarine )
		return;

	CASW_Player *pPlayer = dynamic_cast< CASW_Player* >( UTIL_GetLocalPlayer() );
	if ( !pPlayer )
		return;

	// assign marine to the player
	pMR->SetCommander( pPlayer );
	pMarine->SetCommander( pPlayer );
	pPlayer->SwitchMarine( iMarineResourceIndex );
}

void CASW_Tutorial_Message::InputRecommendHoldPosition( inputdata_t &inputdata )
{
	IGameEvent * event = gameeventmanager->CreateEvent( "recommend_hold_position" );
	if ( event )
	{
		gameeventmanager->FireEvent( event );
	}
}
