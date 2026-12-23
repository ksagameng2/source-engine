#include "cbase.h"
#include "asw_alien_names.h"
#include "filesystem.h"
#include "asw_util_shared.h"
#include <KeyValues.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CASW_Alien_Names *g_pASWAlienNames = NULL;

CASW_Alien_Names* ASWAlienNames()
{
	if (g_pASWAlienNames == NULL)
	{
		g_pASWAlienNames = new CASW_Alien_Names();
	}
	return g_pASWAlienNames;
}

CASW_Alien_Names::CASW_Alien_Names()
{
	m_bLoadedAlienNames = false;
}

CASW_Alien_Names::~CASW_Alien_Names()
{
	m_AlienNames.PurgeAndDeleteElements();
}

void CASW_Alien_Names::LoadAlienNames()
{
	m_bLoadedAlienNames = true;

	KeyValues *kv = new KeyValues( "AlienNames" );
	if ( !kv->LoadFromFile(filesystem, "resource/swarm/alien_names.txt") )
		return;
	
	for ( KeyValues *pKey = kv->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		m_AlienNames.AddToTail( ASW_AllocString( pKey->GetString() ) );
	}
}

const char *CASW_Alien_Names::GetAlienName( int index )
{
	if ( !m_bLoadedAlienNames )
	{
		LoadAlienNames();
	}
	if ( index < 0 || index >= m_AlienNames.Count() )
		return "";

	return m_AlienNames[ index ];
}

int	CASW_Alien_Names::GetNumAlienNames()
{
	if ( !m_bLoadedAlienNames )
	{
		LoadAlienNames();
	}
	return m_AlienNames.Count();
}