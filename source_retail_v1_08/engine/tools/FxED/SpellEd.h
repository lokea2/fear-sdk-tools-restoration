// SpellEd.h : main header file for the SPELLED application
//

#if !defined(AFX_SPELLED_H__A74036A4_6F17_11D2_8245_0060084EFFD8__INCLUDED_)
#define AFX_SPELLED_H__A74036A4_6F17_11D2_8245_0060084EFFD8__INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

// Includes....

#include "Clipboard.h"
#include "SpellMgr.h"
#include "FxMgr.h"
#include "projectdirinfo.h"

#define WM_VALUEUPDATE				WM_USER + 1000

#define FLOAT_PRECISION				"%6.4f"

class CSpellEdView;

/////////////////////////////////////////////////////////////////////////////
// CSpellEdApp:
// See SpellEd.cpp for the implementation of this class
//

class CSpellEdApp : public CWinApp
{
public:
	CSpellEdApp();

	public :

	virtual BOOL PreTranslateMessage(MSG* pMsg);

		// Member Functions

		BOOL						LoadSpells(const char *sFilename);
		bool						SaveSpells();
		bool						SaveSpellsAs();
		bool						PackSpells();
		bool						PackSpellsAs();
		void						UpdateViewNames();
		CSpellEdView*				GetViewBySpell(CSpell *pSpell);
		void						CloseSpellViews(CSpell *pSpell);
		void						CloseAllViews();

		// Accessors

		CClipboard*					GetClipboard() { return &m_Clipboard; }
		CImageList*					GetImageList() { return &m_collImages; }
		CSpellMgr*					GetSpellMgr() { return &m_spellMgr; }
		CFxMgr*						GetFxMgr() { return &m_fxMgr; }
		CMultiDocTemplate*			GetDocTemplate() { return m_pDocTemplate; }
		const char*					GetResourceRoot() { return m_sResourceRoot; }

	private :

		// Member Variables

		CClipboard					m_Clipboard;
		CString						m_sDicFile;
		CImageList					m_collImages;
		CSpellMgr					m_spellMgr;
		CFxMgr						m_fxMgr;
		CString						m_sResourceRoot;
		CMultiDocTemplate		   *m_pDocTemplate;
		CProjectDirInfo				m_ProjectDir;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSpellEdApp)
	public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();
	//}}AFX_VIRTUAL

// Implementation

	public :

	//{{AFX_MSG(CSpellEdApp)
	afx_msg void OnAppAbout();
	afx_msg void OnFileNew();
	afx_msg void OnEffectNew();
	afx_msg void OnUpdateFileSave(CCmdUI* pCmdUI);
	afx_msg void OnFileOpen();
	afx_msg void OnFileSave();
	afx_msg void OnFileSaveAs();
	afx_msg void OnFilePack();
	afx_msg void OnFilePackAs();
	afx_msg void OnFileSaveAndPack();
	afx_msg void OnFileSavePackLaunch();
	afx_msg void OnFileLaunch();
	afx_msg void OnFileEditgameinfo();
	afx_msg void OnSourceControlAdd();
	afx_msg void OnUpdateSourceControlAdd(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlSubmit();
	afx_msg void OnUpdateSourceControlSubmit(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlUndo();
	afx_msg void OnUpdateSourceControlUndo(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlCheckOut();
	afx_msg void OnUpdateSourceControlCheckOut(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlGetLatest();
	afx_msg void OnUpdateSourceControlGetLatest(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlHistory();
	afx_msg void OnUpdateSourceControlHistory(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlConnect();
	afx_msg void OnUpdateSourceControlConnect(CCmdUI* pCmdUI);
	afx_msg void OnSourceControlDisconnect();
	afx_msg void OnUpdateSourceControlDisconnect(CCmdUI* pCmdUI);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

#endif // !defined(AFX_SPELLED_H__A74036A4_6F17_11D2_8245_0060084EFFD8__INCLUDED_)
