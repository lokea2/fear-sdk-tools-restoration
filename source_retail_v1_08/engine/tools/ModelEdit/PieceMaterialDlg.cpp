// PieceMaterialDlg.cpp : implementation file
//

#include "precompile.h"
#include "stdafx.h"
#include "modeledit.h"
#include "PieceMaterialDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPieceMaterialDlg dialog

CPieceMaterialDlg::CPieceMaterialDlg( const vector<PieceLODInfo>& selection, CWnd* pParent )
	: CDialog(CPieceMaterialDlg::IDD, pParent), m_Selection( selection ), m_LODDistChanged( false ), m_StartDist( -1.0f )
{
	//{{AFX_DATA_INIT(CPieceMaterialDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CPieceMaterialDlg::DoDataExchange(CDataExchange* pDX)
{
	if (m_Selection.empty())
		return;

	if (!pDX->m_bSaveAndValidate)
	{
		float lodDistance = m_Selection[0].m_ModelPiece->GetLODDist(m_Selection[0].m_LODNum);
		int materialIndex = m_Selection[0].m_PieceLOD->m_nMaterialIndex;

		for (uint32 i = 1; i < m_Selection.size(); i++)
		{
			PieceLOD* curLOD = m_Selection[i].m_PieceLOD;
#line 49
			LTASSERT(curLOD, "");

			if (m_Selection[i].m_ModelPiece->GetLODDist(m_Selection[i].m_LODNum) != lodDistance)
				lodDistance = -1.0f;
			if (curLOD->m_nMaterialIndex != materialIndex)
				materialIndex = -1;
		}

		CString sVal;
		if (lodDistance >= 0.0f)
		{
			sVal.Format("%0.2f", lodDistance);
			m_StartDist = (float)atof(sVal);
		}
		GetDlgItem(IDC_LODDISTANCE)->SetWindowText(sVal);

		// The retail dialog reuses the distance text when material indices differ.
		if (materialIndex >= 0)
			sVal.Format("%d", materialIndex);
		GetDlgItem(IDC_MATERIALINDEX)->SetWindowText(sVal);

		((CButton*)GetDlgItem(IDC_CHECK_NULL_LOD))->SetCheck(m_Selection[0].m_PieceLOD->NumVerts() ? 0 : 1);
		((CButton*)GetDlgItem(IDC_PIECE_TRANSLUCENT))->SetCheck(m_Selection[0].m_PieceLOD->m_bTranslucent ? 1 : 0);
		((CButton*)GetDlgItem(IDC_PIECE_CASTSHADOW))->SetCheck(m_Selection[0].m_PieceLOD->m_bCastShadow ? 1 : 0);
	}
	else
	{
		CString str;
		GetDlgItem(IDC_LODDISTANCE)->GetWindowText(str);
		float lodDistance = -1.0f;
		if (!str.IsEmpty())
			lodDistance = LTMAX(0.0f, (float)atof(str));

		GetDlgItem(IDC_MATERIALINDEX)->GetWindowText(str);
		int materialIndex = -1;
		if (!str.IsEmpty())
			materialIndex = LTMIN(255, LTMAX(0, atoi(str)));

		for (uint32 i = 0; i < m_Selection.size(); i++)
		{
			PieceLOD* curLOD = m_Selection[i].m_PieceLOD;
#line 97
			LTASSERT(curLOD, "");

			if (m_StartDist != lodDistance)
			{
				m_Selection[i].m_ModelPiece->SetLODDist(m_Selection[i].m_LODNum, lodDistance);
				m_LODDistChanged = true;
			}
			if (materialIndex >= 0)
				curLOD->m_nMaterialIndex = materialIndex;

			m_Selection[i].m_PieceLOD->m_bTranslucent = ((CButton*)GetDlgItem(IDC_PIECE_TRANSLUCENT))->GetCheck() != 0;
			m_Selection[i].m_PieceLOD->m_bCastShadow = ((CButton*)GetDlgItem(IDC_PIECE_CASTSHADOW))->GetCheck() != 0;
		}
	}
}

BEGIN_MESSAGE_MAP(CPieceMaterialDlg, CDialog)
END_MESSAGE_MAP()

BOOL CPieceMaterialDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	CSpinButtonCtrl* pSpin = (CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_MATERIALINDEX);
	pSpin->SetRange32(0, 255);

	UpdateData(FALSE);
	return TRUE;
}
