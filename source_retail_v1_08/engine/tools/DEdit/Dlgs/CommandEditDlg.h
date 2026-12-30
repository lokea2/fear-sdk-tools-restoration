//------------------------------------------------------------------
// CommandEditDlg.h
//
// The dialog to edit the command of an object, with the colors of a source code editor
// (File and class name reconstructed.)
//------------------------------------------------------------------
#ifndef __COMMANDEDITDLG_H__
#define __COMMANDEDITDLG_H__

#include "resource.h"

class CCommandProp;
class CWorldNode;
class CPrefabRef;

class CCommandEditorDlg : public CDialog
{
	DECLARE_DYNAMIC(CCommandEditorDlg)

public:

	CCommandEditorDlg(CWnd* pParent = NULL);
	virtual ~CCommandEditorDlg();

	enum { IDD = IDD_COMMAND_EDITOR };

	//the property that is edited
	void			SetProperty(CCommandProp* pProp);

	void			SetText(const char* pszText)			{ m_sText = pszText; }
	void			SetTitle(const char* pszTitle)			{ m_sTitle = pszTitle; }

	//the object that executes the command, instead of the selected ones
	void			SetObject(CWorldNode* pObject)		{ m_pObject = pObject; }

protected:

	virtual BOOL	OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX)	{}
	virtual BOOL	OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult);

	//sends a message to the editor
	LRESULT			SendEditor(UINT nMsg, WPARAM wParam = 0, LPARAM lParam = 0);

	//sets the colors and the keywords
	void			InitEditor();
	void			SetStyle(int nStyle, COLORREF crFore, COLORREF crBack = RGB(0, 0, 0), int nSize = 0, const char* pszFace = NULL);

	//adds the names of all the objects to the keywords
	void			AddObjectNames(CWorldNode* pNode, CString& sNames, const CString& sPrepend, CPrefabRef* pPrefab);

	//displays the brackets at the cursor
	bool			FindMatchingBraces(int& nOpen, int& nClose);
	void			UpdateBraces();

	afx_msg void	OnApply();
	afx_msg void	OnValidate();

	DECLARE_MESSAGE_MAP()

	HWND			m_hEditor;
public:

	CString			m_sText;

protected:

	CString			m_sTitle;
	CCommandProp*	m_pProp;
	CWorldNode*		m_pObject;
};

#endif
