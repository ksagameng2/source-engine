#ifndef _INCLUDED_ASW_ALIEN_NAMES_H
#define _INCLUDED_ASW_ALIEN_NAMES_H
#ifdef _WIN32
#pragma once
#endif

// This class holds a list of alien names (used for bosses, etc.)
// TODO: Expand this into some random generation system, rather than just a fixed list of names?

class CASW_Alien_Names
{
public:
	DECLARE_CLASS_NOBASE( CASW_Alien_Names );

	CASW_Alien_Names();
	virtual ~CASW_Alien_Names();
		
	void LoadAlienNames();

	int	GetNumAlienNames();
	const char *GetAlienName( int index );

private:
	CUtlVector<const char*> m_AlienNames;

	bool m_bLoadedAlienNames;	
};

extern CASW_Alien_Names* ASWAlienNames();

#endif /* _INCLUDED_ASW_ALIEN_NAMES_H */