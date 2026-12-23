#include "cbase.h"

#ifdef CLIENT_DLL
	#include "flashlighteffect.h"	
	#include "c_asw_player.h"
	#include "input.h"
	#include "asw_input.h"
	#define CASW_Menu_Flashlight C_ASW_Menu_Flashlight
#endif

#include "asw_menu_flashlight_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define FLASHLIGHT_DISTANCE 5000.0f

IMPLEMENT_NETWORKCLASS_ALIASED( ASW_Menu_Flashlight, DT_ASW_Menu_Flashlight )

BEGIN_NETWORK_TABLE( CASW_Menu_Flashlight, DT_ASW_Menu_Flashlight )
#ifdef CLIENT_DLL
	// recvprops
#else
	// sendprops
#endif
END_NETWORK_TABLE()

#ifdef GAME_DLL
// Note:  Removed on 5th June 07 as deprecated
//LINK_ENTITY_TO_CLASS( asw_menu_flashlight, CASW_Menu_Flashlight );
#endif

CASW_Menu_Flashlight::CASW_Menu_Flashlight()
{
	
#ifdef CLIENT_DLL
	m_pFlashlight = NULL;
	m_bFlashlightActive= true;
	Msg("[C] Menu flashlight created\n");
#else
	Msg("[S] Menu flashlight created\n");
#endif
}

CASW_Menu_Flashlight::~CASW_Menu_Flashlight()
{	
#ifdef CLIENT_DLL
	delete m_pFlashlight;
#endif
}

#ifndef CLIENT_DLL

// ======================== SERVER ONLY SECTION =========================

void CASW_Menu_Flashlight::Spawn()
{
	BaseClass::Spawn();
}

int CASW_Menu_Flashlight::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	return FL_EDICT_ALWAYS;
}

int CASW_Menu_Flashlight::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_FULLCHECK );
}

// ======================== END SERVER ONLY SECTION =========================

#else

// ======================== CLIENT ONLY SECTION =========================

void CASW_Menu_Flashlight::UpdateFlashlight()
{
	// The dim light is the flashlight.
	if ( m_bFlashlightActive )
	{
		if (!m_pFlashlight)
		{
			// Turned on the headlight; create it.
			m_pFlashlight = new CFlashlightEffect(index);

			if (!m_pFlashlight)
				return;

			m_pFlashlight->TurnOn();
		}		

		Vector vecForward, vecRight, vecUp;
		C_ASW_Player *pPlayer = C_ASW_Player::GetLocalASWPlayer();
		if (!pPlayer)
			return;
		QAngle angFlashlight = pPlayer->EyeAngles();
		// todo: get mouse cursor pos and adjust angles accordingly		
		//angFlashlight.x = 20;	// tilt the flashlight down by default
		//angFlashlight.y = -90;
		//angFlashlight.z = 0;

		static float y = 0;
		y += gpGlobals->frametime * 300;
		angFlashlight.y = y;

		int mx, my, ux, uy, cx, cy;
		::input->GetFullscreenMousePos(&mx, &my, &ux, &uy);
		ASWInput()->ASW_GetWindowCenter(cx, cy);

		float fx, fy;
		fx = (float(mx - cx) * -1.0f ) / float(cx);
		fy = float(my - cy) / float(cy);

		float yaw = fx * 30.0f;
		float pitch = fy * 30.0f;

		angFlashlight[YAW] = yaw + 80;
		angFlashlight[PITCH] = pitch;
		
		AngleVectors( angFlashlight, &vecForward, &vecRight, &vecUp );

		// Update the light with the new position and direction.
		// asw fixme: change FLASHLIGHT_DISTANCE to a trace out ahead?
		//   hm, distance is only used for the old flashlight (which was just a dlight?)

		// projector light:
		m_pFlashlight->UpdateLight( pPlayer->entindex(), pPlayer->EyePosition(), vecForward, vecRight, vecUp, 0.0f, 0.0f, 0.0f, true, NULL );
	}
	else
	{
		if (m_pFlashlight)
		{
			// Turned off the flashlight; delete it.
			delete m_pFlashlight;
			m_pFlashlight = NULL;
		}		
	}
}

void CASW_Menu_Flashlight::OnDataChanged(DataUpdateType_t updateType)
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink(CLIENT_THINK_ALWAYS);
	}
}

void CASW_Menu_Flashlight::ClientThink()
{
	UpdateFlashlight();

	SetNextClientThink(CLIENT_THINK_ALWAYS);
}

// ======================== END CLIENT ONLY SECTION =========================

#endif