#ifndef ASW_POLYTEST_H
#define ASW_POLYTEST_H
#pragma once

class CASW_PolyTest : public CBaseAnimating
{
public:
	DECLARE_CLASS( CASW_PolyTest, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache()
	{
		// Prevents a warning
		SelectModel( );
		BaseClass::Precache();
	}

	CASW_PolyTest();
	virtual ~CASW_PolyTest();
	void	Spawn( void );
	void	SelectModel();
	void	AnimThink( void );
	virtual int				ShouldTransmit( const CCheckTransmitInfo *pInfo );
	int UpdateTransmitState();
};


#endif /* ASW_POLYTEST_H */