#include "stdafx.h"
#include "resource.h"
#include "StringEditViewEdit.h"

IMPLEMENT_DYNAMIC(CStringEditViewEdit_EnumDlg, CDialog)

BEGIN_MESSAGE_MAP(CStringEditViewEdit_EnumDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_ACTIVATE()
	ON_CBN_SELENDOK(IDC_COMBO_VALUES, OnSelEndOK)
	ON_CBN_SELENDCANCEL(IDC_COMBO_VALUES, OnSelEndCancel)
END_MESSAGE_MAP()

void IStringEditViewEdit::AddOptions(const wchar_t* wszOptions, wchar_t nSeparator)
{
	uint32 nStart = 0;
	std::wstring sOption;
	while(wszOptions[nStart])
	{
		const wchar_t* pSeparator = wcschr(wszOptions + nStart, nSeparator);
		if(pSeparator)
		{
			uint32 nLength = pSeparator - (wszOptions + nStart);
			sOption.assign(wszOptions + nStart, nLength);
			nStart += nLength + 1;
		}
		else
		{
			sOption = wszOptions + nStart;
			nStart += sOption.length();
		}
		AddOption(sOption.c_str());
	}
}

CStringEditViewEdit_EnumDlg::CStringEditViewEdit_EnumDlg(CWnd* pParent) :
	CDialog(IDD_VIEWEDIT_ENUM, pParent)
{
	m_pCallback = NULL;
	m_pContext = NULL;
	m_bCanAccept = true;
}

CStringEditViewEdit_EnumDlg::~CStringEditViewEdit_EnumDlg()
{
	if(m_pContext)
	{
		m_pContext->Release();
		m_pContext = NULL;
	}
}

void CStringEditViewEdit_EnumDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_COMBO_VALUES, m_Values);
}

bool CStringEditViewEdit_EnumDlg::Create(CWnd* pParent)
{
	if(!pParent)
	{
#line 140
		LTASSERT(pParent, "CStringEditViewEdit_EnumDlg::Create");
		return false;
	}
	CDialog* pDialog = this;
	return pDialog->Create(MAKEINTRESOURCE(IDD_VIEWEDIT_ENUM), pParent) ? true : false;
}

BOOL CStringEditViewEdit_EnumDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	CRect Rect;
	GetClientRect(&Rect);
	int nWidth = Rect.Width();
	if(::IsWindow(m_Values.GetSafeHwnd()))
		m_Values.SetWindowPos(NULL, -1, -1, nWidth + 1, 300, SWP_NOZORDER);
	return TRUE;
}

void CStringEditViewEdit_EnumDlg::OnSize(UINT nType, int nWidth, int nHeight)
{
	CDialog::OnSize(nType, nWidth, nHeight);
	if(::IsWindow(m_Values.GetSafeHwnd()))
		m_Values.SetWindowPos(NULL, -1, -1, nWidth + 1, 300, SWP_NOZORDER);
}

bool CStringEditViewEdit_EnumDlg::Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext)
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
	int nSelection = m_Values.FindStringExact(-1, sText.c_str());
	m_Values.SetCurSel(nSelection < 0 ? 0 : nSelection);
	m_Values.SetFocus();
	UpdateWindow();
	ShowWindow(SW_SHOW);
	m_Values.ShowDropDown(TRUE);
	return true;
}

bool CStringEditViewEdit_EnumDlg::GetUnicodeText(CString& sText)
{
	int nSelection = m_Values.GetCurSel();
	CString sValue;
	m_Values.GetLBText(nSelection, sValue);
	sText = (const wchar_t*)sValue;
	return true;
}

bool CStringEditViewEdit_EnumDlg::SetOptions(const wchar_t* wszOptions)
{
	m_Values.ResetContent();
	AddOptions(wszOptions, L'|');
	return true;
}

void CStringEditViewEdit_EnumDlg::AddOption(const wchar_t* wszOption)
{
	m_Values.AddString(wszOption);
}

bool CStringEditViewEdit_EnumDlg::Accept()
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
				m_Values.SetFocus();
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

bool CStringEditViewEdit_EnumDlg::Cancel()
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

bool CStringEditViewEdit_EnumDlg::Hide()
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

BOOL CStringEditViewEdit_EnumDlg::PreTranslateMessage(MSG* pMessage)
{
	if(pMessage->message != WM_CLOSE)
		return CDialog::PreTranslateMessage(pMessage);
	Accept();
	return TRUE;
}

void CStringEditViewEdit_EnumDlg::OnOK()
{
	if(Accept())
		CDialog::OnOK();
}

void CStringEditViewEdit_EnumDlg::OnCancel()
{
	if(Hide())
		CDialog::OnCancel();
}

void CStringEditViewEdit_EnumDlg::OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized)
{
	CDialog::OnActivate(nState, pOther, bMinimized);
	if(nState == WA_INACTIVE)
		Accept();
}

void CStringEditViewEdit_EnumDlg::OnSelEndOK()
{
	Accept();
}

void CStringEditViewEdit_EnumDlg::OnSelEndCancel()
{
	Hide();
}
