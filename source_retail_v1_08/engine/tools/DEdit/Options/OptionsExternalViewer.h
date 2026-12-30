//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// OptionsExternalViewer.h: interface for the COptionsExternalViewer class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(__OPTIONSEXTERNALVIEWER_H__)
#define __OPTIONSEXTERNALVIEWER_H__

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "optionsbase.h"

class COptionsExternalViewer : public COptionsBase  
{
public:
	COptionsExternalViewer();
	virtual ~COptionsExternalViewer();

	// Load/Save the options
	BOOL		Load();
	BOOL		Save();

	BOOL		LoadFromOptionsFile();	// support for project-based run options
	BOOL		SaveToOptionsFile();	// support for project-based run options

	// Access to the options
	const CString&	GetProgramArguments() const	 			{ return m_sProgramArguments; }

	void		SetProgramArguments(const char* sArguments)	{ m_sProgramArguments=sArguments; }

	bool		IsMinimizeOnLaunch() const					{ return m_bMinimizeOnLaunch; }
	void		SetMinimizeOnLaunch(bool bVal)				{ m_bMinimizeOnLaunch=bVal; }

protected:
	CString		m_sProgramArguments;	// The program arguments
	bool		m_bMinimizeOnLaunch;	// Minimize the editor when the viewer is launched
};

#endif 
