// ModelEdit.h : main header file for the MODELEDIT application
//

#if !defined(AFX_MODELEDIT_H__B6667225_2E9F_11D1_9462_0020AFF7CDC1__INCLUDED_)
#define AFX_MODELEDIT_H__B6667225_2E9F_11D1_9462_0020AFF7CDC1__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols
#include "recentmenumgr.h"
#include "modeleditcommandlineinfo.h"
#include <vector>

class CModelEditDlg;

/////////////////////////////////////////////////////////////////////////////
// CModelEditApp:
// See ModelEdit.cpp for the implementation of this class
//
#define WM_STARTIDLE	(WM_USER + 565)
#define WM_EDITAPPLY	(WM_USER + 566)

class CModelEditApp : public CWinApp
{
public:
	CModelEditApp();

	// The windows that want to know when the settings change register a function here. nMsg is one of the
	// messages below, pUser is what was given to AddSettingsCallback.
	enum ESettingsMsg
	{
		eSettingsMsg_Changed	= 1,	// read the settings again
		eSettingsMsg_Recreate	= 2		// the window has to be created again
	};

	typedef LRESULT (*TSettingsCallbackFn)(UINT nMsg, DWORD dwParam, void* pUser);

	bool	AddSettingsCallback(TSettingsCallbackFn pFn, void* pUser);
	bool	RemoveSettingsCallback(TSettingsCallbackFn pFn, void* pUser);
	void	CallSettingsCallbacks(UINT nMsg, DWORD dwParam);

	// Does what the command line asks for. Returns false when the application is to be left then.
	bool	ProcessCommandLine();

	// Registers the model files with the shell
	void	RegisterFileTypes(bool bOverwrite);

	CRecentMenuMgr&						GetRecentMenuMgr()			{ return m_RecentMenuMgr; }
	const CModelEditCommandLineInfo&	GetCommandLineInfo() const	{ return m_CommandLineInfo; }

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CModelEditApp)
	public:
	virtual BOOL InitInstance();
	virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CModelEditApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:

	struct SSettingsCallback
	{
		SSettingsCallback(TSettingsCallbackFn pFn, void* pUser) : m_pFn(pFn), m_pUser(pUser)	{ }

		bool operator==(const SSettingsCallback& Other) const	{ return (m_pFn == Other.m_pFn) && (m_pUser == Other.m_pUser); }

		TSettingsCallbackFn	m_pFn;
		void*				m_pUser;
	};

	CRecentMenuMgr					m_RecentMenuMgr;
	std::vector<SSettingsCallback>	m_SettingsCallbacks;
	CModelEditCommandLineInfo		m_CommandLineInfo;
};

extern CModelEditApp theApp;


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MODELEDIT_H__B6667225_2E9F_11D1_9462_0020AFF7CDC1__INCLUDED_)
