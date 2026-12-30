// The dialog with a check box for every flag. See GDBEditTypeFlagsValueActivateDlg.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFlagsValueActivateDlg.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeFlagsValueActivateDlg, CDialog)
CGDBEditTypeFlagsValueActivateDlg::CGDBEditTypeFlagsValueActivateDlg(CWnd* pParent)
	: CDialog(IDD_FLAGS, pParent)
{
	AfxInitRichEdit2();
	m_pAttribData = NULL;
}

CGDBEditTypeFlagsValueActivateDlg::~CGDBEditTypeFlagsValueActivateDlg()
{
	if (m_pAttribData)
	{
		m_pAttribData->Release();
		m_pAttribData = NULL;
	}
}

void CGDBEditTypeFlagsValueActivateDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1202, m_aFlags[0]);
	DDX_Control(pDX, 1203, m_aFlags[1]);
	DDX_Control(pDX, 1204, m_aFlags[2]);
	DDX_Control(pDX, 1205, m_aFlags[3]);
	DDX_Control(pDX, 1206, m_aFlags[4]);
	DDX_Control(pDX, 1207, m_aFlags[5]);
	DDX_Control(pDX, 1208, m_aFlags[6]);
	DDX_Control(pDX, 1209, m_aFlags[7]);
	DDX_Control(pDX, 1210, m_aFlags[8]);
	DDX_Control(pDX, 1211, m_aFlags[9]);
	DDX_Control(pDX, 1212, m_aFlags[10]);
	DDX_Control(pDX, 1213, m_aFlags[11]);
	DDX_Control(pDX, 1214, m_aFlags[12]);
	DDX_Control(pDX, 1215, m_aFlags[13]);
	DDX_Control(pDX, 1216, m_aFlags[14]);
	DDX_Control(pDX, 1217, m_aFlags[15]);
	DDX_Control(pDX, 1218, m_aFlags[16]);
	DDX_Control(pDX, 1219, m_aFlags[17]);
	DDX_Control(pDX, 1220, m_aFlags[18]);
	DDX_Control(pDX, 1221, m_aFlags[19]);
	DDX_Control(pDX, 1222, m_aFlags[20]);
	DDX_Control(pDX, 1223, m_aFlags[21]);
	DDX_Control(pDX, 1224, m_aFlags[22]);
	DDX_Control(pDX, 1225, m_aFlags[23]);
	DDX_Control(pDX, 1226, m_aFlags[24]);
	DDX_Control(pDX, 1227, m_aFlags[25]);
	DDX_Control(pDX, 1228, m_aFlags[26]);
	DDX_Control(pDX, 1229, m_aFlags[27]);
	DDX_Control(pDX, 1230, m_aFlags[28]);
	DDX_Control(pDX, 1231, m_aFlags[29]);
	DDX_Control(pDX, 1232, m_aFlags[30]);
	DDX_Control(pDX, 1233, m_aFlags[31]);
	DDX_Control(pDX, 1242, m_Value);
}

BEGIN_MESSAGE_MAP(CGDBEditTypeFlagsValueActivateDlg, CDialog)
	ON_WM_DESTROY()
	ON_CONTROL_RANGE(BN_CLICKED, 1202, 1233, OnFlag)
END_MESSAGE_MAP()

int CGDBEditTypeFlagsValueActivateDlg::DoModal(CGDBEditSchemaAttribDataFlags* pAttribData, uint32 nFlags)
{
	m_pAttribData = pAttribData;
	if (!m_pAttribData)
		return IDABORT;
	m_pAttribData->AddRef();
	m_nFlags = nFlags;
	return CDialog::DoModal();
}

void CGDBEditTypeFlagsValueActivateDlg::OnDestroy()
{
	CDialog::OnDestroy();
	if (m_pAttribData)
	{
		m_pAttribData->Release();
		m_pAttribData = NULL;
	}
}

BOOL CGDBEditTypeFlagsValueActivateDlg::PreTranslateMessage(MSG* pMsg)
{
	for (int i = 0; i < NUM_FLAGS; ++i)
	{
		if (::IsWindow(m_aToolTips[i].GetSafeHwnd()))
			m_aToolTips[i].RelayEvent(pMsg);
	}
	return CDialog::PreTranslateMessage(pMsg);
}

void CGDBEditTypeFlagsValueActivateDlg::OnFlag(UINT nID)
{
	int nFlag = nID - 1202;
	if (((CButton*)GetDlgItem(nID))->GetCheck() == BST_CHECKED)
		m_nFlags |= 1 << nFlag;
	else
		m_nFlags &= ~(1 << nFlag);
	wchar_t szText[60];
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", m_nFlags);
	m_Value.SetWindowText(szText);
}

BOOL CGDBEditTypeFlagsValueActivateDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	SetWindowText(m_pAttribData->GetName());
	for (int i = 0; i < NUM_FLAGS; ++i)
	{
		CString sText;
		sText.Format(L"Unassigned");
		m_aFlags[i].SetWindowText(sText);
	}
	for (uint32 i = 0; i < m_pAttribData->m_aFlags.size(); ++i)
	{
		int nFlag = m_pAttribData->m_aFlags[i].m_nFlag - 1;
		const wchar_t* szName = m_pAttribData->m_aFlags[i].m_sName.c_str();
		m_aFlags[nFlag].SetWindowText(szName);
		m_aFlags[nFlag].EnableWindow();
		uint32 nFlags = m_nFlags;
		if (nFlags & (1 << nFlag))
			m_aFlags[nFlag].SetCheck(BST_CHECKED);
		const wchar_t* szHelpText = m_pAttribData->m_aFlags[i].m_sHelpText.c_str();
		if (szHelpText && szHelpText[0])
		{
			CString sHelpText(szHelpText);
			sHelpText.Replace(L"\n", L"\r\n");
			sHelpText.Replace(L"\\r", L"\r\n");
			sHelpText.Replace(L"\\n", L"\r\n");
			m_aToolTips[nFlag].Create(this);
			m_aToolTips[nFlag].Activate(TRUE);
			m_aToolTips[nFlag].SetMaxTipWidth(400);
			m_aToolTips[nFlag].SetTitle(0, m_pAttribData->m_aFlags[i].m_sName.c_str());
			m_aToolTips[nFlag].AddTool(&m_aFlags[nFlag], sHelpText);
		}
	}
	wchar_t szText[60];
	LTSNPrintF(szText, LTARRAYSIZE(szText), L"0x%.8X", m_nFlags);
	m_Value.SetWindowText(szText);
	return TRUE;
}
