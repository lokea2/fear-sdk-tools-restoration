#include "stdafx.h"
#include "resource.h"
#include "StringEditViewEdit.h"

IMPLEMENT_DYNAMIC(CStringEditViewEdit_TextDlg, CDialog)

BEGIN_MESSAGE_MAP(CStringEditViewEdit_TextDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_ACTIVATE()
	ON_EN_KILLFOCUS(IDC_EDIT_TEXT, OnEditKillFocus)
END_MESSAGE_MAP()

CStringEditViewEdit_TextDlg::CStringEditViewEdit_TextDlg(CWnd* pParent) :
	CDialog(IDD_VIEWEDIT_TEXT, pParent)
{
	AfxInitRichEdit2();
	m_pCallback = NULL;
	m_pContext = NULL;
	m_bCanAccept = true;
}

CStringEditViewEdit_TextDlg::~CStringEditViewEdit_TextDlg()
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
}

void CStringEditViewEdit_TextDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_EDIT_TEXT, m_Edit);
}

bool CStringEditViewEdit_TextDlg::Create(CWnd* pParent)
{
	if(!pParent)
	{
#line 141
		LTASSERT(pParent, "CStringEditViewEdit_TextDlg::Create");
		return false;
	}
	CDialog* pDialog = this;
	return pDialog->Create(MAKEINTRESOURCE(IDD_VIEWEDIT_TEXT), pParent) ? true : false;
}

BOOL CStringEditViewEdit_TextDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_Edit.SetTextMode(TM_PLAINTEXT | TM_MULTICODEPAGE);
	CRect Rect;
	GetClientRect(&Rect);
	int nHeight = Rect.Height();
	int nWidth = Rect.Width();
	if(::IsWindow(m_Edit.GetSafeHwnd()))
		m_Edit.SetWindowPos(NULL, 0, 0, nWidth, nHeight, SWP_NOZORDER);
	return TRUE;
}

void CStringEditViewEdit_TextDlg::OnSize(UINT nType, int nWidth, int nHeight)
{
	CDialog::OnSize(nType, nWidth, nHeight);
	if(::IsWindow(m_Edit.GetSafeHwnd()))
		m_Edit.SetWindowPos(NULL, 0, 0, nWidth, nHeight, SWP_NOZORDER);
}

bool CStringEditViewEdit_TextDlg::Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext)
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

	int nExtra = pRect->bottom - pRect->top - 18;
	::InflateRect(pRect, -4, (nExtra > 0 ? nExtra : 0) / -2);
	pRect->top += 3;

	SETTEXTEX SetText;
	SetText.codepage = 1200;
	SetText.flags = ST_DEFAULT;
	m_Edit.SendMessage(EM_SETTEXTEX, (WPARAM)&SetText, (LPARAM)sText.c_str());
	RECT Rect = *pRect;
	GetParent()->ScreenToClient(&Rect);
	SetWindowPos(&wndTop, Rect.left, Rect.top, Rect.right - Rect.left, Rect.bottom - Rect.top, 0);
	m_Edit.SendMessage(EM_SETSEL, sText.length(), sText.length());
	m_Edit.SendMessage(EM_SCROLLCARET);
	ShowWindow(SW_SHOW);
	m_Edit.SetFocus();
	return true;
}

bool CStringEditViewEdit_TextDlg::GetUnicodeText(CString& sText)
{
	GETTEXTLENGTHEX Length;
	Length.codepage = 1200;
	Length.flags = GTL_DEFAULT;
	DWORD nBytes = m_Edit.SendMessage(EM_GETTEXTLENGTHEX, (WPARAM)&Length) * sizeof(wchar_t) + sizeof(wchar_t);
	char* pBuffer = new char[nBytes];
	if(!pBuffer)
	{
#line 276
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

bool CStringEditViewEdit_TextDlg::SetOptions(const wchar_t* wszOptions)
{
	AddOptions(wszOptions, L';');
	return true;
}

void CStringEditViewEdit_TextDlg::AddOption(const wchar_t* wszOption)
{
	const wchar_t* pEquals = wcschr(wszOption, L'=');
	if(pEquals && LTSubStrIEquals(wszOption, L"Max", pEquals - wszOption))
	{
		int nMax = _wtoi(pEquals + 1);
		if(nMax >= 0)
			m_Edit.LimitText(nMax);
	}
}

bool CStringEditViewEdit_TextDlg::Accept()
{
	if(m_bCanAccept)
	{
		m_bCanAccept = false;
		if(m_pCallback)
		{
			CString sText;
			GetUnicodeText(sText);
			if(!m_pCallback(sText, m_pContext))
			{
				m_Edit.SetFocus();
				m_bCanAccept = true;
				return false;
			}
			m_pCallback = NULL;
		}
		m_bCanAccept = true;
		ShowWindow(SW_HIDE);
	}
	return true;
}

bool CStringEditViewEdit_TextDlg::Cancel()
{
	m_bCanAccept = true;
	ShowWindow(SW_HIDE);
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
	m_pCallback = NULL;
	return true;
}

bool CStringEditViewEdit_TextDlg::Hide()
{
	if(m_bCanAccept)
	{
		m_bCanAccept = false;
		if(m_pCallback)
		{
			m_pCallback(m_sOriginal.c_str(), m_pContext);
			m_pCallback = NULL;
		}
		m_bCanAccept = true;
		ShowWindow(SW_HIDE);
	}
	return true;
}

BOOL CStringEditViewEdit_TextDlg::PreTranslateMessage(MSG* pMessage)
{
	if(pMessage->message != WM_CLOSE)
		return CDialog::PreTranslateMessage(pMessage);
	Accept();
	return TRUE;
}

void CStringEditViewEdit_TextDlg::OnOK()
{
	if(Accept())
		CDialog::OnOK();
}

void CStringEditViewEdit_TextDlg::OnCancel()
{
	if(Hide())
		CDialog::OnCancel();
}

void CStringEditViewEdit_TextDlg::OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized)
{
	CDialog::OnActivate(nState, pOther, bMinimized);
	if(nState == WA_INACTIVE)
		Accept();
}


void CStringEditViewEdit_TextDlg::OnEditKillFocus()
{
	Accept();
}
