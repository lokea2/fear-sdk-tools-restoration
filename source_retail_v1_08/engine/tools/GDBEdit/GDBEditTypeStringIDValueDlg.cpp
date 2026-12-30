#include "stdafx.h"
#include "GDBEditTypeStringIDValueDlg.h"
#include "GDBEditTypeView.h"
#include "GDBEditListViewList.h"
#include "GDBEditFind.h"
#include "istringeditmgr.h"
#include "sys/win/mpstrconv.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeStringIDValueDlg, CGDBEditListTypeDlg)
BEGIN_MESSAGE_MAP(CGDBEditTypeStringIDValueDlg, CGDBEditListTypeDlg)
	ON_EN_KILLFOCUS(1002, OnKillFocus)
	ON_WM_SIZE()
	ON_EN_CHANGE(1002, OnChange)
	ON_WM_DESTROY()
	ON_MESSAGE(WM_STRINGID_ACCEPT, OnAccept)
	ON_MESSAGE(WM_STRINGID_KEY, OnKey)
	ON_MESSAGE(WM_STRINGID_WHEEL, OnWheel)
END_MESSAGE_MAP()

CGDBEditTypeStringIDValueDlg::CGDBEditTypeStringIDValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent), m_DropList(NULL)
{
	AfxInitRichEdit2();
}

CGDBEditTypeStringIDValueDlg::~CGDBEditTypeStringIDValueDlg()
{
}

BOOL CGDBEditTypeStringIDValueDlg::CreateValueDlg(IGDBEditTypeView* pView, const wchar_t* szValue, CWnd* pParent)
{
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

void CGDBEditTypeStringIDValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1002, m_Edit);
}

BOOL CGDBEditTypeStringIDValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_bCancelled = false;
	m_Edit.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)m_sText.c_str());
	m_Edit.SendMessage(EM_LIMITTEXT, MAX_STRINGID_LENGTH);
	m_Edit.SendMessage(EM_SETEVENTMASK, 0, ENM_CHANGE | ENM_KEYEVENTS);

	// The drop list is a window of its own: the list view has to know that it belongs to the editing
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	if (pList)
		pList->m_bDropDownOpen = true;
	CWnd* pFrame = m_pView->GetList()->GetParentFrame();
	m_DropList.Create(pFrame, pList, this);
	pList->AddEditWindow(&m_DropList);
	pList->m_bDropDownOpen = false;
	return TRUE;
}

BOOL CGDBEditTypeStringIDValueDlg::PreTranslateMessage(MSG* pMessage)
{
	if (pMessage->message == WM_KEYDOWN && pMessage->wParam == VK_RETURN)
	{
		if (m_DropList.SendMessage(WM_STRINGID_KEY, VK_RETURN, pMessage->lParam))
			return TRUE;
	}
	return CGDBEditListTypeDlg::PreTranslateMessage(pMessage);
}

void CGDBEditTypeStringIDValueDlg::OnKillFocus()
{
}

void CGDBEditTypeStringIDValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
	if (::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect rc(0, 0, cx, cy);
		rc.DeflateRect(2, 2);
		m_Edit.SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	}
}

void CGDBEditTypeStringIDValueDlg::OnDestroy()
{
	CGDBEditListViewList* pList = (CGDBEditListViewList*)GetParent();
	pList->RemoveEditWindow(&m_DropList);
	CGDBEditListTypeDlg::OnDestroy();
}

void CGDBEditTypeStringIDValueDlg::ReadEditText(std::wstring& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = 2 * m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) + 2;
	char* szBuffer = new char[nBytes];

	GETTEXTEX Text = { 0 };
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	m_Edit.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)szBuffer);
	sText = (const wchar_t*)szBuffer;
	delete[] szBuffer;
}

void CGDBEditTypeStringIDValueDlg::UpdateValue()
{
	ReadEditText(m_sText);
}

void CGDBEditTypeStringIDValueDlg::OnChange()
{
	if (!m_Edit.GetTextLength())
	{
		m_DropList.Hide();
		return;
	}
	std::wstring sText;
	ReadEditText(sText);
	if (m_DropList.Update(MPW2A(sText.c_str())))
	{
		CRect rc;
		GetClientRect(rc);
		ClientToScreen(rc);
		rc.OffsetRect(0, rc.Height());
		m_DropList.ShowAt(rc);
	}
	else
		m_DropList.Hide();
	if (::IsWindow(m_Edit.GetSafeHwnd()))
		m_Edit.SetFocus();
}

LRESULT CGDBEditTypeStringIDValueDlg::OnAccept(WPARAM wParam, LPARAM lParam)
{
	m_Edit.SendMessage(EM_SETEVENTMASK, 0, 0);
	SETTEXTEX Text;
	Text.codepage = 1200;
	Text.flags = ST_DEFAULT;
	const CString& sText = m_DropList.GetText();
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&Text, (LPARAM)(const wchar_t*)sText);
	m_Edit.SendMessage(EM_SETSEL, sText.GetLength(), sText.GetLength());
	m_Edit.SendMessage(EM_SCROLLCARET);
	m_Edit.SendMessage(EM_SETEVENTMASK, 0, ENM_CHANGE | ENM_KEYEVENTS);
	return 0;
}

LRESULT CGDBEditTypeStringIDValueDlg::OnKey(WPARAM wParam, LPARAM lParam)
{
	return m_DropList.SendMessage(WM_STRINGID_KEY, wParam, lParam);
}

LRESULT CGDBEditTypeStringIDValueDlg::OnWheel(WPARAM wParam, LPARAM lParam)
{
	return m_DropList.SendMessage(WM_STRINGID_WHEEL, wParam, lParam);
}
