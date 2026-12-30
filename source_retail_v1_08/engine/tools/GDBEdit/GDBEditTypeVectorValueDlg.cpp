#include "stdafx.h"
#include "GDBEditTypeVectorValueDlg.h"
#include "GDBEditTypeVectorView.h"
#include "GDBEditTypeVector.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeVectorValueDlg, CGDBEditListTypeDlg)

BEGIN_MESSAGE_MAP(CGDBEditTypeVectorValueDlg, CGDBEditListTypeDlg)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1014, 1017, OnEditKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeVectorValueDlg::CGDBEditTypeVectorValueDlg(CWnd* pParent)
	: CGDBEditListTypeDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeVectorValueDlg::~CGDBEditTypeVectorValueDlg()
{
}

void CGDBEditTypeVectorValueDlg::OnSize(UINT nType, int cx, int cy)
{
	CGDBEditListTypeDlg::OnSize(nType, cx, cy);
}

void CGDBEditTypeVectorValueDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	CString sText;
	pEdit->GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	sText.Format(L"%f", fValue);
	pEdit->SetWindowText(sText);
}

void CGDBEditTypeVectorValueDlg::DoDataExchange(CDataExchange* pDX)
{
	CGDBEditListTypeDlg::DoDataExchange(pDX);
	DDX_Control(pDX, 1014, m_X);
	DDX_Control(pDX, 1015, m_Y);
	DDX_Control(pDX, 1016, m_Z);
	DDX_Control(pDX, 1017, m_W);
}

BOOL CGDBEditTypeVectorValueDlg::CreateValueDlg(IGDBEditTypeView* pView, LTVector4 vValue, CWnd* pParent)
{
	m_vValue = vValue;
	wchar_t szValue[200];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f, %f, %f", m_vValue.x, m_vValue.y, m_vValue.z, m_vValue.w);
	m_sText = szValue;
	return CGDBEditListTypeDlg::CreateValueDlg(pView, IDD, pParent);
}

BOOL CGDBEditTypeVectorValueDlg::OnInitDialog()
{
	CGDBEditListTypeDlg::OnInitDialog();
	m_X.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Y.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_Z.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_W.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);

	CGDBEditTypeVector* pType = static_cast<CGDBEditTypeVector*>(m_pView->m_pParentType);
	CGDBEditTypeVector::EVectorKind eKind = pType->m_eVectorKind;
	wchar_t szText[50];
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vValue.x);
	m_X.SetWindowText(szText);
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vValue.y);
	m_Y.SetWindowText(szText);
	if (eKind == CGDBEditTypeVector::VECTOR_3 || eKind == CGDBEditTypeVector::VECTOR_4)
	{
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vValue.z);
		m_Z.SetWindowText(szText);
	}
	else
	{
		m_Z.ShowWindow(SW_HIDE);
		GetDlgItem(1020)->ShowWindow(SW_HIDE);
	}
	if (eKind == CGDBEditTypeVector::VECTOR_4)
	{
		LTSNPrintF(szText, LTARRAYSIZE(szText), L"%f", m_vValue.w);
		m_W.SetWindowText(szText);
	}
	else
	{
		m_W.ShowWindow(SW_HIDE);
		GetDlgItem(1021)->ShowWindow(SW_HIDE);
	}

	// Select the part of the value that was clicked
	if (!static_cast<CGDBEditTypeVectorView*>(m_pView)->m_nEditChar)
	{
		CRect rc;
		m_X.GetWindowRect(&rc);
		ScreenToClient(&rc);
		rc.OffsetRect(18, 0);
		if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
		{
			m_X.SetSel(0, -1);
			m_X.SetFocus();
			return FALSE;
		}

		m_Y.GetWindowRect(&rc);
		ScreenToClient(&rc);
		rc.OffsetRect(18, 0);
		if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
		{
			m_Y.SetSel(0, -1);
			m_Y.SetFocus();
			return FALSE;
		}

		if (eKind == CGDBEditTypeVector::VECTOR_3 || eKind == CGDBEditTypeVector::VECTOR_4)
		{
			m_Z.GetWindowRect(&rc);
			ScreenToClient(&rc);
			rc.OffsetRect(18, 0);
			if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
			{
				m_Z.SetSel(0, -1);
				m_Z.SetFocus();
				return FALSE;
			}

			if (eKind == CGDBEditTypeVector::VECTOR_4)
			{
				m_W.GetWindowRect(&rc);
				ScreenToClient(&rc);
				rc.OffsetRect(18, 0);
				if (rc.left <= m_pView->GetClickPoint().x && rc.right >= m_pView->GetClickPoint().x)
				{
					m_W.SetSel(0, -1);
					m_W.SetFocus();
					return FALSE;
				}
			}
		}
	}
	return TRUE;
}

void CGDBEditTypeVectorValueDlg::UpdateValue()
{
	CString sText;
	m_X.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vValue.x);
	m_Y.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vValue.y);
	m_Z.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vValue.z);
	m_W.GetWindowText(sText);
	swscanf(sText, L"%f", &m_vValue.w);

	wchar_t szValue[200];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f, %f, %f", m_vValue.x, m_vValue.y, m_vValue.z, m_vValue.w);
	m_sText = szValue;
}
