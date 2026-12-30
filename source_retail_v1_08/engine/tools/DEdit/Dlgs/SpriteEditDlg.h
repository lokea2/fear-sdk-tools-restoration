//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
#ifndef __SPRITEEDITDLG_H__
#define __SPRITEEDITDLG_H__


	// Includes....
	#include "editprojectmgr.h"
	#include "framelist.h"

	#include "resizedlg.h"
	#include "autotooltipctrl.h"
	#include <string>
	#include <vector>

	class ILTInStream;

//makes the id of a file from four characters (the name is ours)
inline uint32 MakeFileID(char c1, char c2, char c3, char c4)
{
	return ((uint32)c4 << 24) | ((uint32)c3 << 16) | ((uint32)c2 << 8) | (uint32)c1;
}

#define TEXTUREANIM_FILE_ID			MakeFileID('L', 'T', 'T', 'A')
#define TEXTUREANIM_FILE_VERSION	1

	//the contents of a texture animation file
	struct STextureAnim
	{
		uint32						m_nFlags;
		std::vector<std::string>	m_Frames;
	};

	//loads a texture animation
	bool LoadTextureAnim(ILTInStream* pStream, STextureAnim& Anim);

	//loads the texture animation with the given relative filename
	bool LoadTextureAnim(const char* pszFile, uint32& nFrameRate, std::vector<std::string>& Frames);

	

	// SpriteEditDlg.h : header file
	//

	/////////////////////////////////////////////////////////////////////////////
	// CSpriteEditDlg dialog

	class CSpriteEditDlg : public CDialog, public CFrameListNotifier
	{
	// Construction
	public:
		CSpriteEditDlg(CWnd* pParent = NULL);   // standard constructor
		~CSpriteEditDlg();

		void Term( );

		//the texture animation that is being edited
		DFileIdent			*m_pFile;

	// Dialog Data
		//{{AFX_DATA(CSpriteEditDlg)
	enum { IDD = IDD_SPRITEEDIT_DLG };
	CSpinButtonCtrl	m_FrameRate;
	//}}AFX_DATA

		//the relative filenames of the textures, which are held by the string holder
		CMoArray<const char*>	m_Frames;
		CStringHolder		m_StringHolder;

		//the pictures of the textures
		CFrameList			m_SpriteList;

		void				NotifySelChange( CFrameList *pList, int curSel );
		void				NotifyDblClk( CFrameList *pList, int curSel );
		void				NotifyReCreate( CFrameList *pList);

	// Overrides
		// ClassWizard generated virtual function overrides
		//{{AFX_VIRTUAL(CSpriteEditDlg)
	protected:
		virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	// Implementation
	protected:

		void				InitSpriteList();

		bool				LoadSpriteFile();
		bool				SaveSpriteFile();

		//adds or removes a texture. An index of -1 adds it to the end.
		bool				AddFrame(const char* pszTexture, int nIndex);
		bool				RemoveFrame(uint32 nIndex);

		//numbers the names of the textures
		void				UpdateNames();

		//shows how long the animation takes
		void				UpdateDuration(int nFrameRate);

		//enables the buttons that require a selection
		void				UpdateControls();

		//selects the same items in both of the lists
		void				SyncSelection(CListBox* pSrc, CListBox* pDest);

		CAutoToolTipCtrl	m_ToolTip;
		CDlgResizer			m_cResizer;

		//set while the selection is copied from one list to the other
		bool				m_bSyncingSelection;

		// Generated message map functions
		//{{AFX_MSG(CSpriteEditDlg)
		virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnAddTexture();
	afx_msg void OnRemoveTexture();
	afx_msg void OnDuplicateTexture();
	afx_msg void OnMoveUp();
	afx_msg void OnMoveDown();
	afx_msg void OnSort();
	afx_msg void OnShuffle();
	afx_msg void OnDeltaFramerate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelChangeNames();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_MSG
		DECLARE_MESSAGE_MAP()
	};


#endif

