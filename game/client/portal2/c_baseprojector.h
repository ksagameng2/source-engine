//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: The client version of base projector - mostly used for piping data
//			through that derived classes may need.
//
//=============================================================================//
#ifndef C_BASE_PROJECTOR_H
#define C_BASE_PROJECTOR_H

#include "c_baseanimating.h"
#include "c_baseprojectedentity.h"

class C_BaseProjector : public C_BaseAnimating
{
	DECLARE_CLASS( C_BaseProjector, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

public:
	C_BaseProjectedEntity const* GetFirstProjectedEntity() const;

protected:
	CHandle<C_BaseProjectedEntity> m_hFirstChild;
	bool m_bEnabled;
};

typedef C_BaseProjector CBaseProjector;

#endif // ifndef C_BASE_PROJECTOR_H
