#ifndef _INCLUDED_ASW_BUFF_H
#define _INCLUDED_ASW_BUFF_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
	#define CASW_Buff C_ASW_Buff
	#define CASW_Buff_Manager C_ASW_Buff_Manager
	class C_ASW_Marine;
#else
	class CASW_Marine;
#endif

#include "persistent_items.h"

class CASW_Buff_Manager;
class CASW_Skill_Details;

#define MAX_BUFF_LEVEL 100
#define MAX_BUFF_IDS 1024
#define MAX_ATTRIBUTES_PER_BUFF 4

// We cache buff IDs using this index, so if you change it make sure to check the references to INVALID_BUFF_ID
#define INVALID_BUFF_ID 0 

//-----------------------------------------------------------------------------
// Purpose: This is the static data contained inside the buff definition file.
//			Each buff has an index telling it which definition it's based off.
//
//			All the char * variables in this are just fast lookups, pointing
//			to entries within the pKVItem keyvalues block.
//-----------------------------------------------------------------------------
struct buff_scriptfile_data
{
	// ---------------------------------------------
	// Display related data
	// ---------------------------------------------
	// The base name of this buff
	const char		*m_pszBuffName;

	// class to use for this buff
	const char		*m_pszBuffClassname;

	// particle effect to attach to the marine while this buff is active
	const char		*m_pszParticleEffect;

	// attacement points for the particle effect
	const char		*m_pszParticleAttachmentName[2];

	// trace effect sent from buff source to the entity being buffs
	const char		*m_pszParticleTracer;
	const char		*m_pszParticleTracerAttachmentName[2];

	// sound to play when the buff is added
	const char		*m_pszStartSound;

	// sound to loop continuously while the buff is attached
	const char		*m_pszLoopSound;
	
	// if set to true, the buff is only applied if the buff target is an enemy of the source target
	bool			m_bEnemiesOnly;

	// The raw keyvalues for this buff definition. Passed into buffs that are instanced from this definition.
	KeyValues		*pKVBuff;
};

//-----------------------------------------------------------------------------
// Purpose: Container for the static buff definitions
//-----------------------------------------------------------------------------
class CASW_Buff_Data
{
public:
	CASW_Buff_Data( void );
	~CASW_Buff_Data( void );

	// Setup & parse in the buff data files.
	void		Init( void );
	void		Shutdown( void );

	// Return the number of item definitions
	int			GetNumBuffDefinitions( void ) { return m_Buffs.Count(); }

	int			FindBuffID( const char *szBuffName );

	// Return the static item data for the specified item index
	buff_scriptfile_data *GetStaticDataForBuff( int iBuffIndex ) 
	{ 
		iBuffIndex--;
		Assert(iBuffIndex >= 0 && iBuffIndex < m_Buffs.Count()); 
		if ( iBuffIndex >= 0 && iBuffIndex < m_Buffs.Count() )
			return &m_Buffs[iBuffIndex]; 
		return NULL;
	}

protected:
	// Read the specified item data file. Add the buffs found within to our global buff list.
	void		ParseBuffDataFile( const char *pFilename, KeyValues *pFileKV );

private:
	// Contains the entire keyvalues block read in from the item data file.
	KeyValues	*m_pKVBuffData;

	// Contains the list of item definitions read in from the item data files.
	CUtlVector<buff_scriptfile_data>		m_Buffs;
};

CASW_Buff_Data *BuffData();

// Temporary status effect that can be applied to IBuffable NPCs
//  Buffs contain attributes similar to CScriptCreatedItems
class CASW_Buff
{
	DECLARE_CLASS_NOBASE( CASW_Buff );
public:	
	//DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_DATADESC();

	CASW_Buff();
	virtual ~CASW_Buff();
	bool operator==( const CASW_Buff & other ) const;

	// allow this buff to think regularly
	virtual void			Update( float flFrameTime );

	virtual void			Init( int iBuffID, float flDuration, bool bGenerateAttributes );		// buff added
	virtual void			BuffRemoved();

	void					FlagForDeletion() { m_bFlaggedForDeletion = true; }
	bool					IsFlaggedForDeletion() const { return m_bFlaggedForDeletion; }

	// Get the static data for this buff
	buff_scriptfile_data	*GetStaticData( void );

	virtual void			GenerateAttributes( void );

	// Remove all attributes on this buff
	void					DestroyAllAttributes( void );

	// Add an attribute to this buff
	void					AddAttribute( CScriptCreatedAttribute *pAttribute );

	// Returns the attribute matching the specified class, carried by this buff, if it exists.
	CScriptCreatedAttribute *GetAttributeByClass( const char *szAttribClass );

	// Attribute accessing
	int						GetNumAttributes( void );// { return m_Attributes.Count(); }
	CScriptCreatedAttribute *GetAttribute( int iIndex );// { Assert( iIndex >= 0 && iIndex < m_Attributes.Count()); return &m_Attributes[iIndex]; }

	// TODO: Get description of this buff?
	const char*				GetBuffName();

	int						GetBuffDefinitionIndex() { return m_iBuffDefinitionIndex; }

	void					SetEndTime( float flEndTime ) { m_flEndTime = flEndTime; }
	float					GetEndTime() { return m_flEndTime; }
	float					GetInitialDuration() { return m_flInitialDuration; }

	CBaseEntity*			GetOuter();	

	void					SetBuffManager( CASW_Buff_Manager* pManager ) { m_pBuffManager = pManager; }
	CASW_Buff_Manager*		GetBuffManager() { return m_pBuffManager; }

	virtual	bool			ShouldPreventMelee() { return false; }

	CBaseEntity*			GetBuffSource() { return m_hSource.Get(); }
	void					SetBuffSource( CBaseEntity *pSource ) { m_hSource = pSource; }

	void					SetSkillDetails( CASW_Skill_Details *pSkill, int iSkillPoints ) { m_pSkillDetails = pSkill; m_iSkillPoints = iSkillPoints; }
	CASW_Skill_Details*		GetSkillDetails() { return m_pSkillDetails; }
	int						GetSkillPoints() { return m_iSkillPoints; }

#ifdef CLIENT_DLL
	virtual void			AdjustMove( float flInputSampleTime, CUserCmd *pCmd ) { }
	virtual void			AddEffects();
	virtual void			RemoveEffects();

	CUtlReference<CNewParticleEffect> m_pParticleEffect;

	C_ASW_Marine*			GetMarine();
	virtual void			ReceiveUserMessageData( bf_read &msg ) { }			// buffs can send custom data down
#else
	CASW_Marine*			GetMarine();
	virtual void			WriteUserMessageData() { }			// buffs can send custom data down

	// events
	virtual void			OnOuterTakeDamage( const CTakeDamageInfo& info ) { }
	virtual void			OnOuterEvent_Killed( const CTakeDamageInfo& info ) { }
	virtual void			OnOuterAddThreat( CBaseEntity *pThreatSource, float *pThreat ) { }
#endif

	bool m_bAttributeUsed[MAX_ATTRIBUTES_PER_BUFF];
protected:

	// Our list of attributes
	//CUtlVector<CScriptCreatedAttribute>		m_Attributes;
	CScriptCreatedAttribute		m_Attributes[MAX_ATTRIBUTES_PER_BUFF];	

	//CNetworkVar( float, m_flEndTime );
	float m_flEndTime;
	float m_flInitialDuration;
	bool m_bFlaggedForDeletion;

	//CNetworkVar( int, m_iBuffDefinitionIndex );
	int m_iBuffDefinitionIndex;
	EHANDLE m_hSource;				// the entity that cast this buff on us

	// if this buff was created by a marine, the buff stores the skill details so it can adjust parameters based on the skill level
	int m_iSkillPoints;
	CASW_Skill_Details *m_pSkillDetails;

	CASW_Buff_Manager*		m_pBuffManager;
};
/*
#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_ASW_Buff );
#else
EXTERN_SEND_TABLE( DT_ASW_Buff );
#endif
*/


#endif // _INCLUDED_ASW_BUFF_H