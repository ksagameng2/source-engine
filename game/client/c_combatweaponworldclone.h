//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
// Purpose: We network player-held weapon's as view models. But often need to draw them as world models.
//			Previous to this class, the method of handling this was to quickly switch between the two models.
//			Which caused prediction and animation problems. 
//			Now we copy the view model and set the world model on the clone only.
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//
#ifndef C_COMBATWEAPONCLONE_H
#define C_COMBATWEAPONCLONE_H

#ifdef _WIN32
#pragma once
#endif

#include "c_baseanimating.h"
class CBaseCombatWeapon;

class C_CombatWeaponClone : public C_BaseAnimating
{
public:
	C_CombatWeaponClone( CBaseCombatWeapon *pWeaponParent );
	~C_CombatWeaponClone( void );

	DECLARE_CLASS( C_CombatWeaponClone, C_BaseAnimating );
	virtual IClientModelRenderable*	GetClientModelRenderable();
	virtual int DrawModel( int flags, const RenderableInstance_t &instance );
	virtual bool ShouldSuppressForSplitScreenPlayer( int nSlot );
	virtual bool ShouldDraw();
	virtual bool SetupBones( matrix3x4a_t *pBoneToWorldOut, int nMaxBones, int boneMask, float currentTime );
	virtual bool ComputeStencilState( ShaderStencilState_t *pStencilState );
	virtual const Vector&	GetRenderOrigin( void );
	virtual const QAngle&	GetRenderAngles( void );
	virtual CBaseCombatWeapon *MyCombatWeaponPointer( void );

	void UpdateClone( void );

private:
	CBaseCombatWeapon	*m_pWeaponParent;
	int					m_nLastUpdatedWorldModelClone;

	int					m_nWeaponBoneIndex;
	Vector				m_vWeaponBonePosition;
	QAngle				m_qWeaponBoneAngle;
};

#endif // C_COMBATWEAPONCLONE_H