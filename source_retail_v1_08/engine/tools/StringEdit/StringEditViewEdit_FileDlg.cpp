#include "stdafx.h"
#include "resource.h"
#include "StringEditViewEdit.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditView.h"

IMPLEMENT_DYNAMIC(CStringEditViewEdit_FileDlg, CDialog)

BEGIN_MESSAGE_MAP(CStringEditViewEdit_FileDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_ACTIVATE()
	ON_BN_CLICKED(IDC_BROWSE_FILE, OnBrowse)
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

CStringEditViewEdit_FileDlg::CStringEditViewEdit_FileDlg(CWnd* pParent) :
	CDialog(IDD_VIEWEDIT_FILE, pParent)
{
	AfxInitRichEdit2();
	m_pCallback = NULL;
	m_pContext = NULL;
}

CStringEditViewEdit_FileDlg::~CStringEditViewEdit_FileDlg()
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
}

void CStringEditViewEdit_FileDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_TEXT, m_Edit);
	DDX_Control(pDX, IDC_BROWSE_FILE, m_Browse);
}

bool CStringEditViewEdit_FileDlg::Create(CWnd* pParent)
{
	if(!pParent)
	{
#line 123
		LTASSERT(pParent, "CStringEditViewEdit_FileDlg::Create");
		return false;
	}
	CDialog* pDialog = this;
	return pDialog->Create(MAKEINTRESOURCE(IDD_VIEWEDIT_FILE), pParent) ? true : false;
}

bool CStringEditViewEdit_FileDlg::Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext)
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
	m_pCallback = pCallback;
	m_pContext = pContext;
	if(m_pContext)
		m_pContext->AddRef();
	m_sOriginal = sText;

	RECT Rect = *pRect;
	GetParent()->ScreenToClient(&Rect);
	SetWindowPos(NULL, Rect.left, Rect.top, Rect.right - Rect.left, Rect.bottom - Rect.top, SWP_NOZORDER);
	SETTEXTEX SetText;
		SetText.codepage = 1200;
		SetText.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&SetText, (LPARAM)sText.c_str());
	m_Edit.SendMessage(EM_SETSEL, sText.length(), sText.length());
	m_Edit.SendMessage(EM_SCROLLCARET);
	ShowWindow(SW_SHOW);
	m_Edit.SetFocus();
	m_Edit.Invalidate();
	return true;
}

bool CStringEditViewEdit_FileDlg::GetUnicodeText(CString& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) * sizeof(wchar_t) + sizeof(wchar_t);
	char* pBuffer = new char[nBytes];
	if(!pBuffer)
	{
#line 235
		LTERROR("Out of memory");
		return false;
	}
	GETTEXTEX Text = {0};
	Text.cb = nBytes;
	Text.codepage = 1200;
	Text.flags = GT_DEFAULT;
	m_Edit.SendMessage(EM_GETTEXTEX, (WPARAM)&Text, (LPARAM)pBuffer);
	sText = (wchar_t*)pBuffer;
	delete [] pBuffer;
	return true;
}

bool CStringEditViewEdit_FileDlg::SetOptions(const wchar_t* wszOptions)
{
	m_sFilter = wszOptions;
	m_sFilter += L"All Files (*.*)|*.*||";
	return true;
}

bool CStringEditViewEdit_FileDlg::Accept()
{
	ShowWindow(SW_HIDE);
	if(m_pCallback)
	{
		CString sText;
		GetUnicodeText(sText);
		m_pCallback(sText, m_pContext);
	}
	return true;
}

bool CStringEditViewEdit_FileDlg::Cancel()
{
	ShowWindow(SW_HIDE);
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
	m_pCallback = NULL;
	return true;
}

bool CStringEditViewEdit_FileDlg::Hide()
{
	ShowWindow(SW_HIDE);
	if(m_pCallback)
	{
		m_pCallback(m_sOriginal.c_str(), m_pContext);
		m_pCallback = NULL;
	}
	return true;
}

BOOL CStringEditViewEdit_FileDlg::PreTranslateMessage(MSG* pMessage)
{
	if(pMessage->message != WM_CLOSE)
	{
		if(::IsWindow(m_ToolTip.GetSafeHwnd()))
			m_ToolTip.RelayEvent(pMessage);
		return CDialog::PreTranslateMessage(pMessage);
	}
	Accept();
	return TRUE;
}

void CStringEditViewEdit_FileDlg::OnOK()
{
	if(GetAsyncKeyState(VK_CONTROL) & 0x8000)
	{
		CStringEditView* pView = (CStringEditView*)GetParent();
		if(pView)
			pView->PlayVoice();
	}
	else
	{
		Accept();
		CDialog::OnOK();
	}
}

void CStringEditViewEdit_FileDlg::OnCancel()
{
	Hide();
	CDialog::OnCancel();
}

void CStringEditViewEdit_FileDlg::OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized)
{
	CDialog::OnActivate(nState, pOther, bMinimized);
	if(nState == WA_INACTIVE)
		Accept();
}

void CStringEditViewEdit_FileDlg::OnBrowse()
{
	CStringEditView* pView = (CStringEditView*)GetParent();
	if(!pView)
		return;
	CStringEditDoc* pDoc = pView->GetDocument();
	if(!pDoc)
		return;

	CString sText;
	GetUnicodeText(sText);
	const CString& sBase = pDoc->m_sBasePathWithSlash;
	CString sFile((const wchar_t*)sBase);
	sFile += (const wchar_t*)sText;
	CFileDialog Dialog(TRUE, NULL, sFile, OFN_HIDEREADONLY | OFN_ENABLESIZING |
		OFN_EXPLORER | OFN_FILEMUSTEXIST, m_sFilter.c_str(), this);
	if(Dialog.DoModal() == IDOK)
	{
		sFile = Dialog.GetPathName();
		if(LTSubStrIEquals((const wchar_t*)sFile, (const wchar_t*)sBase, LTStrLen((const wchar_t*)sBase)))
			sFile.Delete(0, LTStrLen((const wchar_t*)sBase));
		std::wstring sPath((const wchar_t*)sFile);
		SETTEXTEX SetText;
		SetText.codepage = 1200;
		SetText.flags = ST_DEFAULT;
		m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&SetText, (LPARAM)sPath.c_str());
	}
}

HBRUSH CStringEditViewEdit_FileDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType)
{
	if(nType >= CTLCOLOR_BTN && nType <= CTLCOLOR_DLG)
		return GetSysColorBrush(COLOR_WINDOW);
	return CDialog::OnCtlColor(pDC, pWnd, nType);
}

void CStringEditViewEdit_FileDlg::Resize(int nWidth, int nHeight)
{
	CRect Button;
	if(::IsWindow(m_Browse.GetSafeHwnd()))
	{
		m_Browse.GetWindowRect(&Button);
		int nPadding = (nHeight - Button.Height()) / 2;
		Button.InflateRect(nPadding, nPadding);
		m_Browse.SetWindowPos(NULL, nWidth - Button.Width(), (nHeight - Button.Height()) / 2,
			Button.Width(), Button.Height(), SWP_NOZORDER);
	}
	if(::IsWindow(m_Edit.GetSafeHwnd()))
	{
		CRect Rect(0, 0, nWidth, nHeight);
		Rect.InflateRect(-4, LTMAX(0, nHeight - 18) / -2);
		Rect.top += 3;
		m_Edit.SetWindowPos(NULL, Rect.left, Rect.top, nWidth - Button.Width() - Rect.left, 18, SWP_NOZORDER);
	}
}

BOOL CStringEditViewEdit_FileDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_Browse, L"Browse");
	m_Browse.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(SYSTEM_FONT), TRUE);
	m_Edit.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
	CRect Rect;
	GetClientRect(&Rect);
	Resize(Rect.Width(), Rect.Height());
	return TRUE;
}

void CStringEditViewEdit_FileDlg::OnSize(UINT nType, int nWidth, int nHeight)
{
	CDialog::OnSize(nType, nWidth, nHeight);
	Resize(nWidth, nHeight);
}
