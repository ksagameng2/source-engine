//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef URLRETRIEVETHREAD_H
#define URLRETRIEVETHREAD_H

#include "KeyValues.h"
#include "cs_weapon_parse.h"

bool BlackMarket_DownloadPrices( void );

#define MED_BUFFER_SIZE 1024
#define SMALL_BUFFER_SIZE 255
#define MAX_DNS_NAME 255

#define PRICE_BLOB_VERSION 1
#define PRICE_BLOB_NAME "weeklyprices.dat"

struct weeklyprice_t
{
	short iVersion;
	short iPreviousPrice[CS_WEAPON_COUNT];
	short iCurrentPrice[CS_WEAPON_COUNT];
};

#endif // URLRETRIEVETHREAD_H
