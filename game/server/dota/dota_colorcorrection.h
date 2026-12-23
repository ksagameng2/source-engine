//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: DotA color correction entity.
//
// $NoKeywords: $
//===========================================================================//

#ifndef DOTA_COLOR_CORRECTION_H
#define DOTA_COLOR_CORRECTION_H
#ifdef _WIN32
#pragma once
#endif

#include "colorcorrection.h"

class CDOTAColorCorrection : public CColorCorrection
{
	DECLARE_CLASS( CDOTAColorCorrection, CColorCorrection );
public:
	DECLARE_SERVERCLASS();


};

#endif // DOTA_COLOR_CORRECTION_H