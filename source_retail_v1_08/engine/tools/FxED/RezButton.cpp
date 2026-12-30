// RezButton.cpp : implementation file
//

#include "stdafx.h"
#include "RezButton.h"
#include "SpellEd.h"

// Application accessor name inferred from the resource root lookup.


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CRezButton

CRezButton::CRezButton(const char* pszInitial, const char* pszExt)
{
	m_sRez = pszInitial;
	m_sExt = pszExt;
}

CRezButton::~CRezButton()
{
}


BEGIN_MESSAGE_MAP(CRezButton, CButton)
	//{{AFX_MSG_MAP(CRezButton)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CRezButton message handlers

void CRezButton::OnClicked()
{
	CString sRoot = ((CSpellEdApp *)AfxGetApp())->GetResourceRoot();
	CString sInitial = sRoot + m_sRez;
	CString sFilter = m_sExt;
	if (sFilter.IsEmpty())
		sFilter = "All Files (*.*)|*.*||";

	CFileStatus Status;
	BOOL bExists = CFile::GetStatus(sInitial, Status);

	CFileDialog dlg(TRUE, NULL, bExists ? (LPCTSTR)sInitial : NULL, 0, sFilter, this);

	if (dlg.DoModal() != IDOK)
		return;

	CString sPath = dlg.GetPathName();
	sPath.Replace('/', '\\');
	CString sPathRoot = (sPath.GetLength() >= sRoot.GetLength()) ? sPath.Left(sRoot.GetLength()) : CString("");
	if (sRoot.CompareNoCase(sPathRoot) != 0)
	{
		CString sMessage;
		sMessage.Format("The file selected must reside beneath the game resource root which is currently %s. "
			"If this is incorrect it can be changed under the File menu with the Edit Game Info command",
			sRoot);
		MessageBox(sMessage, "Invalid File Selected", MB_ICONEXCLAMATION);
		return;
	}
	m_sRez = sPath.Mid(sRoot.GetLength());
	SetWindowText(m_sRez);
	m_Callback.Call();
}
