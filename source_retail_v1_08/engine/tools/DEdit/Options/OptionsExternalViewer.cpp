//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// OptionsExternalViewer.cpp: implementation of the COptionsExternalViewer class.
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "dedit.h"
#include "optionsexternalviewer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

COptionsExternalViewer::COptionsExternalViewer()
{

}

COptionsExternalViewer::~COptionsExternalViewer()
{

}

/************************************************************************/
// Load the options
BOOL COptionsExternalViewer::Load()
{
	// Load the program arguments
	m_sProgramArguments=GetStringValue("ProgramArguments", "-runworld \"%WorldName%\"");

	// Load the minimize setting
	m_bMinimizeOnLaunch=GetBoolValue("MinimizeOnLaunch", FALSE) != FALSE;

	return TRUE;
}

BOOL COptionsExternalViewer::LoadFromOptionsFile()
{
	// Load the program arguments
	m_sProgramArguments=GetStringValueFromOptionsFile("ProgramArguments", m_sProgramArguments);

	// Load the minimize setting
	m_bMinimizeOnLaunch=GetBoolValueFromOptionsFile("MinimizeOnLaunch", m_bMinimizeOnLaunch) != FALSE;

	return TRUE;
}

/************************************************************************/
// Save the options
BOOL COptionsExternalViewer::Save()
{
	// Save the program arguments
	SetStringValue("ProgramArguments", m_sProgramArguments);

	// Save the minimize setting
	SetBoolValue("MinimizeOnLaunch", m_bMinimizeOnLaunch ? TRUE : FALSE);

	return TRUE;
}

BOOL COptionsExternalViewer::SaveToOptionsFile()
{
	// Load the program arguments
	SetStringValueToOptionsFile("ProgramArguments", m_sProgramArguments);

	// Save the minimize setting
	SetBoolValueToOptionsFile("MinimizeOnLaunch", m_bMinimizeOnLaunch);

	return TRUE;
}

