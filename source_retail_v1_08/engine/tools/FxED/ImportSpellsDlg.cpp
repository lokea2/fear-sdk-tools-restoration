// ImportSpellsDlg.cpp : implementation file
//

#include "stdafx.h"
#include "ImportSpellsDlg.h"
#include "SpellEdLTA.h"

// Application accessor name inferred from the runtime module lookup.

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CImportSpellsDlg dialog

CImportSpellsDlg::CImportSpellsDlg(CString sDicFile, CWnd* pParent /*=NULL*/)
	: CDialog(CImportSpellsDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CImportSpellsDlg)
	//}}AFX_DATA_INIT

	m_sDicFile = sDicFile;
}

//------------------------------------------------------------------
//
//   FUNCTION : DoDataExchange()
//
//   PURPOSE  : Data exchange function
//
//------------------------------------------------------------------

void CImportSpellsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CImportSpellsDlg)
	DDX_Control(pDX, IDC_SPELLS, m_spells);
	//}}AFX_DATA_MAP

	if (!pDX->m_bSaveAndValidate)
	{
		CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
		CString sError;

		// We are loading the dialog

		if (!LoadEffectFile(m_sDicFile, m_spellMgr, *pApp->GetFxMgr(), NULL, NULL, sError))
		{
			CString sMessage;
			sMessage.Format("Failed loading the file %s:\r\n%s", m_sDicFile, sError);
			MessageBox(sMessage, "Error Loading", MB_ICONEXCLAMATION);
		}
		else
		{
			// Run through the effects and add them into the list box
			for (CLinkListNode<CSpell *> *pNode = m_spellMgr.GetSpells()->GetHead(); pNode; pNode = pNode->m_pNext)
			{
				int nIndex = m_spells.AddString(pNode->m_Data->GetName());
				m_spells.SetItemData(nIndex, (DWORD)pNode->m_Data);
			}
		}
	}
	else
	{
		// We are unloading the dialog

		int *pSel = new int [m_spells.GetCount()];
		int nSel = m_spells.GetSelItems(m_spells.GetCount(), pSel);

		for (int i = 0; i < nSel; i ++)
		{
			CSpell *pSpell = (CSpell *)m_spells.GetItemData(pSel[i]);
			m_selectedSpells.AddTail(pSpell);
		}

		delete [] pSel;
	}
}


BEGIN_MESSAGE_MAP(CImportSpellsDlg, CDialog)
	//{{AFX_MSG_MAP(CImportSpellsDlg)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CImportSpellsDlg message handlers
