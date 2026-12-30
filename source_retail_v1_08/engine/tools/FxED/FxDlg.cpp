// FxDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SpellEd.h"
#include "FxDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CFxDlg dialog


CFxDlg::CFxDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CFxDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CFxDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT

	m_pFxRef = NULL;
}


void CFxDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFxDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP

	CFxMgr *pFxMgr = ((CSpellEdApp *)AfxGetApp())->GetFxMgr();

	CListBox *pBox = (CListBox *)GetDlgItem(IDC_FXLIST);

	if (!pDX->m_bSaveAndValidate)
	{
		// Load the dialog

		unsigned int nNumTypes = pFxMgr->GetNumFX();
		for (unsigned int i = 0; i < nNumTypes; ++i)
		{
			const CEffectTypeDesc* pType = pFxMgr->GetFX(i);
			if (pType)
			{
				int nIndex = pBox->AddString(pType->m_pszName);
				pBox->SetItemData(nIndex, (DWORD)pType);
			}
		}
	}
	else
	{
		int nCurSel = pBox->GetCurSel();
		if (nCurSel == LB_ERR)
		{
			m_pFxRef = NULL;
		}
		else
		{
			m_pFxRef = (const CEffectTypeDesc*)pBox->GetItemData(nCurSel);
		}
	}
}


BEGIN_MESSAGE_MAP(CFxDlg, CDialog)
	//{{AFX_MSG_MAP(CFxDlg)
	ON_LBN_DBLCLK(IDC_FXLIST, OnDblclkFxlist)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFxDlg message handlers

void CFxDlg::OnDblclkFxlist() 
{
	CListBox *pBox = (CListBox *)GetDlgItem(IDC_FXLIST);
	
	if (pBox->GetCurSel() != LB_ERR)
	{
		OnOK();
	}	
}
