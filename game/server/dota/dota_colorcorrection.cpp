//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Color correction entity.
//
// $NoKeywords: $
//===========================================================================//

#include "cbase.h"
#include "dota_colorcorrection.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS(dota_color_correction, CDOTAColorCorrection);

IMPLEMENT_SERVERCLASS_ST(CDOTAColorCorrection, DT_DOTAColorCorrection)
END_SEND_TABLE()
