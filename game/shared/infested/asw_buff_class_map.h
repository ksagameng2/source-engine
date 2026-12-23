#ifndef _INCLUDED_ASW_BUFF_CLASS_MAP_H
#define _INCLUDED_ASW_BUFF_CLASS_MAP_H

#include "utldict.h"

class CASW_Buff;

// For entity creation on the client
typedef CASW_Buff* (*BUFFDISPATCHFUNCTION)( void );

class buffclassentry_t
{
public:
	buffclassentry_t()
	{
		mapname[ 0 ] = 0;
		factory = 0;
		size = -1;
	}

	char const *GetMapName() const
	{
		return mapname;
	}

	void SetMapName( char const *newname )
	{
		Q_strncpy( mapname, newname, sizeof( mapname ) );
	}

	BUFFDISPATCHFUNCTION	factory;
	int					size;
private:
	char				mapname[ 40 ];
};

class CBuffClassMap
{
public:
	virtual void			Add( const char *mapname, const char *classname, int size, BUFFDISPATCHFUNCTION factory /*= 0*/ );
	virtual const char		*Lookup( const char *classname );
	virtual CASW_Buff		*CreateBuff( const char *mapname );
	virtual int				GetClassSize( const char *classname );

private:
	CUtlDict< buffclassentry_t, unsigned short > m_ClassDict;
};

extern CBuffClassMap& GetBuffClassMap( void );

#define LINK_BUFF_TO_CLASS( localName, className )						\
	static CASW_Buff *C##className##Factory( void )						\
	{																		\
		return static_cast< CASW_Buff * >( new className );				\
	};																		\
	class C##localName##Foo													\
	{																		\
	public:																	\
		C##localName##Foo( void )											\
		{																	\
			GetBuffClassMap().Add( #localName, #className, sizeof( className ),	\
				&C##className##Factory );									\
		}																	\
	};																		\
	static C##localName##Foo g_C##localName##Foo;

#endif	 // _INCLUDED_ASW_BUFF_CLASS_MAP_H