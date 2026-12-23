//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#include "cbase.h"

#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_race_checkpoint_inactive_color( "cl_race_checkpoint_inactive_color", "27 202 241 255" );
ConVar cl_race_checkpoint_active_color( "cl_race_checkpoint_active_color", "215 155 54 255" );

class C_PortalRaceCheckpoint : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_PortalRaceCheckpoint, C_BaseAnimating );
	//DECLARE_CLIENTCLASS();

	C_PortalRaceCheckpoint( void );
	~C_PortalRaceCheckpoint( void );

	virtual int	DrawModel( int flags, const RenderableInstance_t &instance );
	virtual bool ShouldDraw( void );

private:

	bool InitMaterials( void );

	IMaterial *m_pCheckpointMaterial;
	IMaterialVar *m_pMyColor;

	bool m_bCheckpointActive;
};

//IMPLEMENT_CLIENTCLASS_DT( C_PortalRaceCheckpoint, DT_PortalRaceCheckpoint, CPortalRaceCheckpoint )
//	RecvPropBool( RECVINFO( m_bCheckpointActive ) ),
//END_RECV_TABLE()

C_PortalRaceCheckpoint::C_PortalRaceCheckpoint( void )
{
}


C_PortalRaceCheckpoint::~C_PortalRaceCheckpoint( void )
{
}


bool C_PortalRaceCheckpoint::ShouldDraw( void )
{
	return true;
}


int C_PortalRaceCheckpoint::DrawModel( int flags, const RenderableInstance_t &instance )
{
	if( !InitMaterials() )
	{
		AssertOnce( 0 );
		return 0;
	}

	Vector vecOrigin = GetAbsOrigin();
	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );
	Vector vecVertex;
	
	vecOrigin -= vecForward * 8.0f;
	vecUp *= 60.0f;
	vecRight *= 35.0f;

	//Set the color of the checkpoint
	Color meshColor = m_bCheckpointActive ? cl_race_checkpoint_active_color.GetColor() : cl_race_checkpoint_inactive_color.GetColor();

	float flColors[3];

	flColors[0] = (float)(meshColor.r()) / 255.0f;
	flColors[1] = (float)(meshColor.g()) / 255.0f;
	flColors[2] = (float)(meshColor.b()) / 255.0f;

	m_pMyColor->SetVecValue( flColors, 3 );

	float pColors[4];
	m_pMyColor->GetLinearVecValue( pColors, 3 );
	pColors[3] = 1.0f;

	SetRenderColor( meshColor.r(), meshColor.g(), meshColor.b() );

	//Get the meshbuilder
	CMatRenderContextPtr pRenderContext( materials );

	IMesh* pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pCheckpointMaterial );
	CMeshBuilder meshBuilder;

	//Start drawing the mesh
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	//Top Left
	vecVertex = vecOrigin;
	vecVertex += vecUp;
	vecVertex -= vecRight;

	meshBuilder.Color4fv( pColors );
	meshBuilder.TexCoord2f( 0, 0, 0 );
	meshBuilder.Position3fv( vecVertex.Base() );
	meshBuilder.AdvanceVertex();

	//Top Right
	vecVertex = vecOrigin;
	vecVertex += vecUp;
	vecVertex += vecRight;

	meshBuilder.Color4fv( pColors );
	meshBuilder.TexCoord2f( 0, 1, 0 );
	meshBuilder.Position3fv( vecVertex.Base() );
	meshBuilder.AdvanceVertex();

	//Bottom Right
	vecVertex = vecOrigin;
	vecVertex -= vecUp;
	vecVertex += vecRight;

	meshBuilder.Color4fv( pColors );
	meshBuilder.TexCoord2f( 0, 0, 1 );
	meshBuilder.Position3fv( vecVertex.Base() );
	meshBuilder.AdvanceVertex();

	//Bottom Left
	vecVertex = vecOrigin;
	vecVertex -= vecUp;
	vecVertex -= vecRight;

	meshBuilder.Color4fv( pColors );
	meshBuilder.TexCoord2f( 0, 1, 1 );
	meshBuilder.Position3fv( vecVertex.Base() );
	meshBuilder.AdvanceVertex();

	//Draw the mesh
	meshBuilder.End();
	pMesh->Draw();

	return BaseClass::DrawModel( flags, instance );
}


bool C_PortalRaceCheckpoint::InitMaterials( void )
{
	if ( m_pCheckpointMaterial == NULL )
	{
		m_pCheckpointMaterial = materials->FindMaterial( "effects/projected_wall", NULL, false );

		if ( m_pCheckpointMaterial == NULL )
			return false;
	}

	bool bFound = false;
	if ( m_pMyColor == NULL )
	{
		m_pMyColor = m_pCheckpointMaterial->FindVar( "$color", &bFound );

		if ( bFound == false )
			return false;
	}

	return true;
}
