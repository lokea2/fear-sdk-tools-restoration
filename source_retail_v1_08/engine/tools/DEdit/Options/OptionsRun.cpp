//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// OptionsRun.cpp: implementation of the COptionsRun class.
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "dedit.h"
#include "optionsrun.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

COptionsRun::COptionsRun()
{

}

COptionsRun::~COptionsRun()
{

}

/************************************************************************/
// Load the options
BOOL COptionsRun::Load()
{
	// Load the program arguments
	m_sProgramArguments=GetStringValue("ProgramArguments", "-arch Game +runworld \"%WorldName%\"");

	return TRUE;
}

BOOL COptionsRun::LoadFromOptionsFile()
{
	// Load the program arguments
	m_sProgramArguments=GetStringValueFromOptionsFile("ProgramArguments", m_sProgramArguments);

	return TRUE;
}

/************************************************************************/
// Save the options
BOOL COptionsRun::Save()
{
	// Save the program arguments
	SetStringValue("ProgramArguments", m_sProgramArguments);

	return TRUE;
}

BOOL COptionsRun::SaveToOptionsFile()
{
	// Load the program arguments
	SetStringValueToOptionsFile("ProgramArguments", m_sProgramArguments);

	return TRUE;
}

