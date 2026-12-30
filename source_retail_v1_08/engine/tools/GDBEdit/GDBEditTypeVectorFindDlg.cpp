#include "stdafx.h"
#include "GDBEditTypeVectorFindDlg.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeVectorFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeVectorFindDlg, CDialog)
	ON_WM_SIZE()
	ON_CONTROL_RANGE(EN_KILLFOCUS, 1127, 1134, OnEditKillFocus)
END_MESSAGE_MAP()

CGDBEditTypeVectorFindDlg::CGDBEditTypeVectorFindDlg(CWnd* pParent)
	: CDialog(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeVectorFindDlg::~CGDBEditTypeVectorFindDlg()
{
}

void CGDBEditTypeVectorFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
}

void CGDBEditTypeVectorFindDlg::OnEditKillFocus(UINT nID)
{
	CWnd* pEdit = GetDlgItem(nID);
	CString sText;
	pEdit->GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	sText.Format(L"%f", fValue);
	pEdit->SetWindowText(sText);
}

void CGDBEditTypeVectorFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1127, m_FindX);
	DDX_Control(pDX, 1128, m_FindY);
	DDX_Control(pDX, 1129, m_FindZ);
	DDX_Control(pDX, 1130, m_FindW);
	DDX_Control(pDX, 1131, m_ReplaceX);
	DDX_Control(pDX, 1132, m_ReplaceY);
	DDX_Control(pDX, 1133, m_ReplaceZ);
	DDX_Control(pDX, 1134, m_ReplaceW);
	DDX_Control(pDX, 1124, m_Vector2);
	DDX_Control(pDX, 1125, m_Vector3);
	DDX_Control(pDX, 1126, m_Vector4);
}

void CGDBEditTypeVectorFindDlg::EnableControls(bool bEnable)
{
	m_FindX.EnableWindow(bEnable);
	m_FindY.EnableWindow(bEnable);
	m_FindZ.EnableWindow(bEnable);
	m_FindW.EnableWindow(bEnable);
	m_ReplaceX.EnableWindow(bEnable);
	m_ReplaceY.EnableWindow(bEnable);
	m_ReplaceZ.EnableWindow(bEnable);
	m_ReplaceW.EnableWindow(bEnable);
	m_Vector2.EnableWindow(bEnable);
	m_Vector3.EnableWindow(bEnable);
	m_Vector4.EnableWindow(bEnable);
}

BOOL CGDBEditTypeVectorFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_FindX.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindY.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindZ.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindW.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_FindX.SetWindowText(L"0.000000");
	m_FindY.SetWindowText(L"0.000000");
	m_FindZ.SetWindowText(L"0.000000");
	m_FindW.SetWindowText(L"0.000000");

	m_ReplaceX.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceY.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceZ.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceW.SendMessage(EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTICODEPAGE);
	m_ReplaceX.SetWindowText(L"0.000000");
	m_ReplaceY.SetWindowText(L"0.000000");
	m_ReplaceZ.SetWindowText(L"0.000000");
	m_ReplaceW.SetWindowText(L"0.000000");

	m_Vector2.SetCheck(BST_CHECKED);
	m_Vector3.SetCheck(BST_CHECKED);
	m_Vector4.SetCheck(BST_CHECKED);
	return TRUE;
}

float CGDBEditTypeVectorFindDlg::GetComponent(CWnd* pEdit)
{
	CString sText;
	pEdit->GetWindowText(sText);
	float fValue = 0.0f;
	swscanf(sText, L"%f", &fValue);
	return fValue;
}

LTVector4 CGDBEditTypeVectorFindDlg::GetFindValue()
{
	return LTVector4(GetComponent(&m_FindX), GetComponent(&m_FindY), GetComponent(&m_FindZ), GetComponent(&m_FindW));
}

LTVector4 CGDBEditTypeVectorFindDlg::GetReplaceValue()
{
	return LTVector4(GetComponent(&m_ReplaceX), GetComponent(&m_ReplaceY), GetComponent(&m_ReplaceZ), GetComponent(&m_ReplaceW));
}
