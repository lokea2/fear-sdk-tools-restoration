// VectorButton.cpp : implementation file
//

#include "stdafx.h"
#include "ltstrutils.h"
#include "VectorButton.h"
#include "EditVectorDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CVectorButton

CVectorButton::CVectorButton(CEdit* pEditX, CEdit* pEditY, CEdit* pEditZ)
	: m_pEditX(pEditX), m_pEditY(pEditY), m_pEditZ(pEditZ)
{
}

CVectorButton::~CVectorButton()
{
}


BEGIN_MESSAGE_MAP(CVectorButton, CButton)
	//{{AFX_MSG_MAP(CVectorButton)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CVectorButton message handlers

void CVectorButton::OnClicked() 
{
	CString sWndTxt;
	// Retrieve the three vector components

	LTVector fVec;

	m_pEditX->GetWindowText(sWndTxt);
	fVec.x = (float)atof(sWndTxt);

	m_pEditY->GetWindowText(sWndTxt);
	fVec.y = (float)atof(sWndTxt);

	m_pEditZ->GetWindowText(sWndTxt);
	fVec.z = (float)atof(sWndTxt);

	CEditVectorDlg dlg(fVec);

	if (dlg.DoModal() == IDOK)
	{
		char sTmp[256];

		LTSNPrintF(sTmp, sizeof(sTmp), "%4.3f", dlg.m_tran.x);
		m_pEditX->SetWindowText(sTmp);

		LTSNPrintF(sTmp, sizeof(sTmp), "%4.3f", dlg.m_tran.y);
		m_pEditY->SetWindowText(sTmp);

		LTSNPrintF(sTmp, sizeof(sTmp), "%4.3f", dlg.m_tran.z);
		m_pEditZ->SetWindowText(sTmp);
	}
}
