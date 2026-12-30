// ModelPropertiesDlg.cpp: the properties of the model that the packer uses
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "precompile.h"
#include "resource.h"
#include "model.h"
#include "ModelPropertiesDlg.h"

CModelPropertiesDlg::CModelPropertiesDlg(CWnd* pParent)
	: CDialog(CModelPropertiesDlg::IDD, pParent)
{
	m_bInitialized				= false;
	m_nCompressionType			= ModelAnim::NONE;
	m_bExcludeGeom				= false;
	m_fMinBoneWeight			= 0.0f;
	m_fAdditiveVisibleRadius	= 0.0f;
}

BEGIN_MESSAGE_MAP(CModelPropertiesDlg, CDialog)
	ON_BN_CLICKED(IDC_NO_GEOM, OnChange)
	ON_EN_CHANGE(IDC_EXPORT_MINBONEWEIGHT, OnChange)
	ON_EN_CHANGE(IDC_ADDITIVE_VIS_RADIUS, OnChange)
	ON_CBN_SELCHANGE(IDC_COMBO_COMPRESSION_TYPE, OnChange)
END_MESSAGE_MAP()

BOOL CModelPropertiesDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	char sText[32];

	CWnd* pWnd = GetDlgItem(IDC_EXPORT_MINBONEWEIGHT);
	LTSNPrintF(sText, LTARRAYSIZE(sText), "%4.2f", m_fMinBoneWeight);
	pWnd->SetWindowText(sText);

	pWnd = GetDlgItem(IDC_ADDITIVE_VIS_RADIUS);
	LTSNPrintF(sText, LTARRAYSIZE(sText), "%4.2f", m_fAdditiveVisibleRadius);
	pWnd->SetWindowText(sText);

	CButton* pButton = (CButton*)GetDlgItem(IDC_NO_GEOM);
	pButton->SetCheck(m_bExcludeGeom);

	CComboBox* pCombo = (CComboBox*)GetDlgItem(IDC_COMBO_COMPRESSION_TYPE);
	pCombo->AddString("No compression");
	pCombo->AddString("Compress Position");
	pCombo->AddString("Compress Rotation");
	pCombo->AddString("Compress Position and Rotation ");
	pCombo->SetCurSel(m_nCompressionType);
	pCombo->UpdateData(FALSE);

	m_bInitialized = true;
	return TRUE;
}

void CModelPropertiesDlg::OnChange()
{
	if (!m_bInitialized)
		return;

	char sText[32];

	CWnd* pWnd = GetDlgItem(IDC_EXPORT_MINBONEWEIGHT);
	pWnd->GetWindowText(sText, sizeof(sText));
	m_fMinBoneWeight = (float)atof(sText);

	pWnd = GetDlgItem(IDC_ADDITIVE_VIS_RADIUS);
	pWnd->GetWindowText(sText, sizeof(sText));
	m_fAdditiveVisibleRadius = (float)atof(sText);

	m_bExcludeGeom = ((CButton*)GetDlgItem(IDC_NO_GEOM))->GetCheck() != 0;

	switch (((CComboBox*)GetDlgItem(IDC_COMBO_COMPRESSION_TYPE))->GetCurSel())
	{
	case 0:
		m_nCompressionType = ModelAnim::NONE;
		break;
	case 1:
		m_nCompressionType = ModelAnim::RELEVANT;
		break;
	case 2:
		m_nCompressionType = ModelAnim::RELEVANT_16;
		break;
	case 3:
		m_nCompressionType = ModelAnim::RELEVANT_ROT16_ONLY;
		break;
	}
}
