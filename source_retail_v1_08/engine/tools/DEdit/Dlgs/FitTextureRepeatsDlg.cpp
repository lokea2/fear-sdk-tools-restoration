// FitTextureRepeatsDlg.cpp : implementation file

#include "bdefs.h"
#include "fittexturerepeatsdlg.h"

CFitTextureRepeatsDlg::CFitTextureRepeatsDlg(CWnd* pParent) :
	CDialog(CFitTextureRepeatsDlg::IDD),
	m_fRepeatsU(1.0f),
	m_fRepeatsV(1.0f),
	m_bInitialized(false)
{
}

void CFitTextureRepeatsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_REPEATS_U, m_fRepeatsU);
	DDX_Text(pDX, IDC_EDIT_REPEATS_V, m_fRepeatsV);
}

BEGIN_MESSAGE_MAP(CFitTextureRepeatsDlg, CDialog)
	ON_BN_CLICKED(IDC_BUTTON_RESET, OnReset)
	ON_EN_CHANGE(IDC_EDIT_REPEATS_U, OnChangeRepeats)
	ON_EN_CHANGE(IDC_EDIT_REPEATS_V, OnChangeRepeats)
END_MESSAGE_MAP()

BOOL CFitTextureRepeatsDlg::OnInitDialog()
{
	if(!CDialog::OnInitDialog())
		return FALSE;

	((CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_REPEATS_U))->SetRange(0, 0x1000);
	((CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_REPEATS_V))->SetRange(0, 0x1000);

	m_bInitialized = true;
	return TRUE;
}

void CFitTextureRepeatsDlg::UpdateRepeats()
{
	CString sText;

	GetDlgItem(IDC_EDIT_REPEATS_U)->GetWindowText(sText);
	m_fRepeatsU = (float)atof(sText);

	GetDlgItem(IDC_EDIT_REPEATS_V)->GetWindowText(sText);
	m_fRepeatsV = (float)atof(sText);
}

void CFitTextureRepeatsDlg::OnChangeRepeats()
{
	if(m_bInitialized)
		UpdateRepeats();
}

void CFitTextureRepeatsDlg::OnReset()
{
	m_fRepeatsU = 1.0f;
	m_fRepeatsV = 1.0f;
	UpdateData(FALSE);
}

void CFitTextureRepeatsDlg::OnOK()
{
	ShowWindow(SW_HIDE);
}

void CFitTextureRepeatsDlg::OnCancel()
{
	ShowWindow(SW_HIDE);
}
