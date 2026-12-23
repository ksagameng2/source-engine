#ifndef _INCLUDED_ASW_WEAPON_AUTOGUN_H
#define _INCLUDED_ASW_WEAPON_AUTOGUN_H
#pragma once

#ifdef CLIENT_DLL
	#define CASW_Weapon_Autogun C_ASW_Weapon_Autogun
	#include "c_asw_weapon_rifle.h"

class C_ASW_Gun_Smoke_Emitter;
#else
	#include "npc_combine.h"
	#include "asw_weapon_rifle.h"
#endif

class CASW_Weapon_Autogun : public CASW_Weapon_Rifle
{
public:
	DECLARE_CLASS( CASW_Weapon_Autogun, CASW_Weapon_Rifle );
	DECLARE_NETWORKCLASS();

	CASW_Weapon_Autogun();
	virtual ~CASW_Weapon_Autogun();
	void Precache();

	virtual const float GetAutoAimAmount() { return 0.36f; }	
	virtual const Vector& GetBulletSpread( void );
	virtual void PrimaryAttack();

	#ifndef CLIENT_DLL
		DECLARE_DATADESC();
			
		virtual void Spawn();
		virtual void SecondaryAttack();		
		virtual float GetMadFiringBias() { return 1.0f; }	// scales the rate at which the mad firing counter goes up when we shoot aliens with this weapon
	#else
		DECLARE_PREDICTABLE();

		virtual float GetMuzzleFlashScale();
		virtual bool GetMuzzleFlashRed();
		virtual void OnMuzzleFlashed();
		virtual void ReachedEndOfSequence();
		float m_flLastMuzzleFlashTime;
		virtual const char* GetPartialReloadSound(int iPart);
		RenderableTranslucencyType_t ComputeTranslucencyType();

		// gunsmoke
		virtual void OnDataChanged( DataUpdateType_t updateType );
		virtual void UpdateOnRemove();
		void CreateGunSmoke();
		CHandle<C_ASW_Gun_Smoke_Emitter> m_hGunSmoke;
		
	#endif
	//virtual float GetFireRate( void ) { return 1.0f; }
	virtual int ASW_SelectWeaponActivity( int idealActivity );
	virtual void AdjustMovementScale( float &flMovementScale );
	virtual bool SupportsBayonet();
	virtual void OnStoppedFiring();

	virtual bool SupportsGroundShooting() { return false; }
};


#endif /* _INCLUDED_ASW_WEAPON_AUTOGUN_H */
