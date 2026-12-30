// ----------------------------------------------------------------------- //
//
// MODULE  : GameDatabaseMgr.h
//
// PURPOSE : GameDatabaseMgr definition (the packer's own short version of Game\Shared\GameDatabaseMgr.h)
//
// (c) 2003 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __GAME_DATABASE_MGR_H__
#define __GAME_DATABASE_MGR_H__

#include "DatabaseUtils.h"
#include <string>

class CGameDatabaseMgr : public CGameDatabaseReader
{
	public :	// Methods...

		CGameDatabaseMgr( );
		virtual ~CGameDatabaseMgr( );

		virtual bool	Init( const char *szDatabaseFile, const char *szDirectory ) = 0;

	protected :	// Methods...

		bool	OpenDatabase( const char *szDatabaseFile, bool bInRezTree = true );

	protected :	// Members...

		std::string	m_sDatabaseFile;
		HDATABASE	m_hDatabase;
};

#endif  // __GAME_DATABASE_MGR_H__
