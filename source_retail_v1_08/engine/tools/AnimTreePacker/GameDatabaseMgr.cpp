#include "stdafx.h"
// ----------------------------------------------------------------------- //
//
// MODULE  : GameDatabaseMgr.cpp
//
// PURPOSE : GameDatabaseMgr implementation
//
// CREATED : 06/16/03
//
// (c) 2003 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "GameDatabaseMgr.h"
#include "streamsim_fear.h"
#include "ltstrutils.h"

CGameDatabaseMgr::CGameDatabaseMgr()
:	m_sDatabaseFile		( ),
	m_hDatabase			( NULL )
{
}

CGameDatabaseMgr::~CGameDatabaseMgr()
{
	// Clean up...

	if( m_hDatabase )
		g_pLTDatabase->ReleaseDatabase( m_hDatabase );
}

bool CGameDatabaseMgr::OpenDatabase( const char *szDatabaseFile, bool bInRezTree /* = true  */ )
{
	if( !g_pLTDatabase || !szDatabaseFile )
		return false;

	m_sDatabaseFile = szDatabaseFile;

	// Open the file...

	ILTInStream* pDBStream = OpenInFile( m_sDatabaseFile.c_str() );
	if( !pDBStream )
		return false;

	// Open the database...

	m_hDatabase = g_pLTDatabase->OpenNewDatabase( m_sDatabaseFile.c_str(), *pDBStream );
	pDBStream->Release( );

	return m_hDatabase ? true : false;
}
