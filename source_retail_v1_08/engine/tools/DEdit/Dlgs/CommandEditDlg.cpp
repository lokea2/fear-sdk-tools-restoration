//------------------------------------------------------------------
// CommandEditDlg.cpp
//
// The dialog to edit the command of an object
// (File and class name reconstructed.)
//------------------------------------------------------------------
#include "bdefs.h"
#include "dedit.h"
#include "commandeditdlg.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "regiondoc.h"
#include "worldnode.h"
#include "prefabref.h"
#include "proplist.h"
#include "scintilla.h"
#include "scilexer.h"

IMPLEMENT_DYNAMIC(CCommandEditorDlg, CDialog)

//our lexer in Scintilla, and its styles
#define SCLEX_COMMAND				42

#define SCE_COMMAND_DEFAULT			0
#define SCE_COMMAND_COMMENT			1
#define SCE_COMMAND_COMMAND			2
#define SCE_COMMAND_MESSAGE			3
#define SCE_COMMAND_OBJECT		4

//the colors of the editor
static COLORREF g_crObject		= RGB(210, 180, 140);
static COLORREF g_crMessage			= RGB(128, 128, 128);
static COLORREF g_crCommand			= RGB(15, 15, 255);
static COLORREF g_crComment			= RGB(0, 128, 0);
static COLORREF g_crSelection		= RGB(60, 60, 255);
static COLORREF g_crBadBrace		= RGB(255, 0, 0);
static COLORREF g_crBrace			= RGB(0, 255, 0);
static COLORREF g_crText			= RGB(255, 255, 255);
static COLORREF g_crBackground		= RGB(0, 0, 0);

BEGIN_MESSAGE_MAP(CCommandEditorDlg, CDialog)
	ON_COMMAND(IDOK, OnApply)
	ON_COMMAND(IDC_BUTTON_VALIDATE, OnValidate)
END_MESSAGE_MAP()

CCommandEditorDlg::CCommandEditorDlg(CWnd* pParent) :
	CDialog(CCommandEditorDlg::IDD, pParent),
	m_hEditor(NULL),
	m_sText(""),
	m_sTitle(""),
	m_pProp(NULL),
	m_pObject(NULL)
{
}

CCommandEditorDlg::~CCommandEditorDlg()
{
}

LRESULT CCommandEditorDlg::SendEditor(UINT nMsg, WPARAM wParam, LPARAM lParam)
{
	return ::SendMessage(m_hEditor, nMsg, wParam, lParam);
}

static BOOL IsOpenBrace(char ch)
{
	return (ch == '(') || (ch == '<') || (ch == '{');
}

static BOOL IsCloseBrace(char ch)
{
	return (ch == ')') || (ch == '>') || (ch == '}');
}

//finds the brackets that the cursor is in
bool CCommandEditorDlg::FindMatchingBraces(int& nOpen, int& nClose)
{
	nOpen = -1;
	nClose = -1;

	if(SendEditor(SCI_GETLENGTH) <= 0)
		return false;

	int nCursor = SendEditor(SCI_GETCURRENTPOS);
	int nPos = nCursor;

	bool bInside = false;
	bool bFound = true;

	while(bFound && !bInside)
	{
		bFound = false;

		//look for the previous bracket
		bool bBrace = false;
		while(!bBrace && (nPos > 0))
		{
			nPos--;
			char ch = (char)SendEditor(SCI_GETCHARAT, nPos);

			if(ch)
			{
				if(IsOpenBrace(ch))
				{
					bBrace = true;
					nOpen = nPos;
					nClose = SendEditor(SCI_BRACEMATCH, nPos);
					if(nClose >= 0)
						bFound = true;
				}
				else if(IsCloseBrace(ch))
				{
					bBrace = true;
					nClose = nPos;
					nOpen = SendEditor(SCI_BRACEMATCH, nPos);
					if(nOpen >= 0)
						bFound = true;
				}
			}
		}

		if((nOpen < nCursor) && (nCursor <= nClose))
			bInside = true;

		nPos = nOpen;
	}

	return bInside;
}

//displays the brackets at the cursor
void CCommandEditorDlg::UpdateBraces()
{
	int nOpen = -1;
	int nClose = -1;
	bool bInside = FindMatchingBraces(nOpen, nClose);

	if((nOpen > -1) && (nClose == -1))
	{
		SendEditor(SCI_BRACEBADLIGHT, nOpen);
	}
	else if((nClose > -1) && (nOpen == -1))
	{
		SendEditor(SCI_BRACEBADLIGHT, nClose);
	}
	else if(bInside)
	{
		SendEditor(SCI_BRACEHIGHLIGHT, nOpen, nClose);
	}
	else
	{
		SendEditor(SCI_BRACEHIGHLIGHT, (WPARAM)-1, -1);
		SendEditor(SCI_BRACEBADLIGHT, (WPARAM)-1);
	}
}

void CCommandEditorDlg::SetStyle(int nStyle, COLORREF crFore, COLORREF crBack, int nSize, const char* pszFace)
{
	SendEditor(SCI_STYLESETFORE, nStyle, crFore);
	SendEditor(SCI_STYLESETBACK, nStyle, crBack);
	if(nSize >= 1)
		SendEditor(SCI_STYLESETSIZE, nStyle, nSize);
	if(pszFace)
		SendEditor(SCI_STYLESETFONT, nStyle, (LPARAM)pszFace);
}

void CCommandEditorDlg::OnApply()
{
	int nLength = SendEditor(SCI_GETLENGTH);
	char* pszText = new char[nLength + 1];
	SendEditor(SCI_GETTEXT, nLength + 1, (LPARAM)pszText);
	m_sText = pszText;
	delete [] pszText;

	OnOK();
}

void CCommandEditorDlg::SetProperty(CCommandProp* pProp)
{
	m_pProp = pProp;
	if(pProp)
	{
		m_sTitle = pProp->GetName();
		m_sText = m_pProp->GetString();
	}
}

BOOL CCommandEditorDlg::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
	NMHDR* pHeader = (NMHDR*)lParam;
	if(!pHeader)
		return FALSE;

	switch(pHeader->code)
	{
	case SCN_UPDATEUI:
		UpdateBraces();
		return TRUE;
	}

	return FALSE;
}

//adds the names of all the objects to the keywords
void CCommandEditorDlg::AddObjectNames(CWorldNode* pNode, CString& sNames, const CString& sPrepend, CPrefabRef* pPrefab)
{
	if(!pNode)
		return;

	if(pNode->GetType() == Node_PrefabRef)
	{
		CPrefabRef* pNewPrefab = (CPrefabRef*)pNode;
		CWorldNode* pTree = (CWorldNode*)pNewPrefab->GetPrefabTree();
		if(pTree)
		{
			CString sNewPrepend = sPrepend;
			sNewPrepend += pNode->GetName();
			sNewPrepend += ".";

			AddObjectNames(pTree, sNames, sNewPrepend, (pPrefab) ? pPrefab : pNewPrefab);
		}
	}
	else if(pNode->GetType() == Node_Object)
	{
		sNames += sPrepend + pNode->GetName();
		sNames += " ";
	}

	//recurse into children
	GPOS Pos = pNode->m_Children;
	while(Pos)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);

		AddObjectNames(pChild, sNames, sPrepend, pPrefab);
	}
}

//sets the colors and the keywords
void CCommandEditorDlg::InitEditor()
{
	SendEditor(SCI_SETLEXER, SCLEX_COMMAND);

	CString sCommands;
	CString sObjects("player ");
	CString sMessages;

	CEditProjectMgr* pProject = GetProject();
	if(pProject)
	{
		ICommandDef* pCommands = cb_GetCommandDefs(pProject->m_hModule);
		uint32 nNumCommands = cb_GetNumCommandDefs(pProject->m_hModule);
		if(pCommands)
		{
			for(uint32 nCommand = 0; nCommand < nNumCommands; nCommand++)
			{
				sCommands += pCommands[nCommand].m_pszName;
				sCommands += " ";
			}
		}

		ICommandClassDef* pClasses = cb_GetCommandClassDefs(pProject->m_hModule);
		uint32 nNumClasses = cb_GetNumCommandClassDefs(pProject->m_hModule);
		if(pClasses)
		{
			for(uint32 nClass = 0; nClass < nNumClasses; nClass++)
			{
				ICommandMessageDef* pMessages = cb_GetClassMessages(pProject->m_hModule, pClasses[nClass].m_pszName);
				uint32 nNumMessages = cb_GetNumClassMessages(pProject->m_hModule, pClasses[nClass].m_pszName);

				for(uint32 nMessage = 1; nMessage < nNumMessages; nMessage++)
				{
					sMessages += pMessages[nMessage].m_pszName;
					sMessages += " ";
				}
			}
		}
	}

	CRegionDoc* pDoc = GetActiveRegionDoc();
	if(pDoc)
	{
		CEditRegion* pRegion = pDoc->GetRegion();
		if(pRegion)
		{
			CString sPrepend("");
			AddObjectNames(pRegion->GetRootNode(), sObjects, sPrepend, NULL);
		}
	}

	sCommands.MakeLower();
	sObjects.MakeLower();
	sMessages.MakeLower();

	SendEditor(SCI_SETKEYWORDS, 0, (LPARAM)(LPCTSTR)sCommands);
	SendEditor(SCI_SETKEYWORDS, 1, (LPARAM)(LPCTSTR)sObjects);
	SendEditor(SCI_SETKEYWORDS, 2, (LPARAM)(LPCTSTR)sMessages);

	SetStyle(STYLE_DEFAULT, g_crText, g_crBackground, 14, "Courier");
	SendEditor(SCI_STYLECLEARALL);

	SetStyle(STYLE_BRACELIGHT, g_crBrace);
	SendEditor(SCI_STYLESETBOLD, STYLE_BRACELIGHT, 1);
	SetStyle(STYLE_BRACEBAD, g_crBadBrace);
	SendEditor(SCI_STYLESETBOLD, STYLE_BRACEBAD, 1);

	SendEditor(SCI_SETCARETFORE, g_crText);
	SendEditor(SCI_SETSELFORE, TRUE, g_crText);
	SendEditor(SCI_SETSELBACK, TRUE, g_crSelection);

	CRect rcEditor;
	::GetClientRect(m_hEditor, &rcEditor);
	SendEditor(SCI_SETSCROLLWIDTH, rcEditor.Width() - 3);
	SendEditor(SCI_SETTABWIDTH, 4);

	SendEditor(SCI_SETMARGINWIDTHN, 0, 0);
	SendEditor(SCI_SETMARGINWIDTHN, 1, 0);
	SendEditor(SCI_SETMARGINWIDTHN, 2, 0);

	SetStyle(SCE_COMMAND_DEFAULT, g_crText);
	SetStyle(SCE_COMMAND_COMMENT, g_crComment);
	SetStyle(SCE_COMMAND_COMMAND, g_crCommand);
	SetStyle(SCE_COMMAND_MESSAGE, g_crMessage);
	SendEditor(SCI_STYLESETCASE, SCE_COMMAND_MESSAGE, SC_CASE_UPPER);
	SetStyle(SCE_COMMAND_OBJECT, g_crObject);
}

//sends the command to the game code for a test
void CCommandEditorDlg::OnValidate()
{
	int nLength = SendEditor(SCI_GETLENGTH);
	char* pszText = new char[nLength + 1];
	SendEditor(SCI_GETTEXT, nLength + 1, (LPARAM)pszText);

	CCommandProp Prop("<no name>");
	if(m_pProp)
	{
		Prop.Copy(m_pProp);
	}
	else
	{
		Prop.m_Type = LT_PT_COMMAND;
		Prop.m_PropFlags |= PF_NOTIFYCHANGE;
	}

	Prop.SetString(pszText);
	delete [] pszText;

	if(m_pObject)
	{
		m_pObject->OnPropertyChanged(&Prop, true, NULL);
	}
	else
	{
		CRegionDoc* pDoc = GetActiveRegionDoc();
		if(pDoc)
		{
			CEditRegion* pRegion = pDoc->GetRegion();
			for(uint32 nSel = 0; nSel < pRegion->m_Selections.GetSize(); nSel++)
			{
				pRegion->m_Selections[nSel]->OnPropertyChanged(&Prop, true, NULL);
			}
		}
	}
}

BOOL CCommandEditorDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetWindowText(m_sTitle);
	UpdateData(FALSE);

	//the editor is in the place of the button in the dialog
	CRect rcClient;
	GetDlgItem(IDC_COMMAND_EDITOR)->GetClientRect(&rcClient);
	CRect rcWindow;
	GetDlgItem(IDC_COMMAND_EDITOR)->GetWindowRect(&rcWindow);

	CRect rcDialog;
	GetClientRect(&rcDialog);
	ClientToScreen(&rcDialog);

	m_hEditor = CreateWindowEx(WS_EX_CLIENTEDGE, "Scintilla", "Scintilla", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
								rcWindow.left - rcDialog.left, rcWindow.top - rcDialog.top, rcClient.right, rcClient.bottom,
								m_hWnd, NULL, GetApp()->m_hInstance, NULL);

	InitEditor();

	::ShowWindow(m_hEditor, SW_SHOW);
	::SetFocus(m_hEditor);
	SendEditor(SCI_GRABFOCUS);
	SendEditor(SCI_SETFOCUS, TRUE);
	SendEditor(SCI_GOTOPOS, 0);

	SendEditor(SCI_SETTEXT, 0, (LPARAM)(LPCTSTR)m_sText);

	return TRUE;
}
