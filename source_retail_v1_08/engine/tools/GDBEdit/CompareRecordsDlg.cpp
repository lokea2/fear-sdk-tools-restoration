// Chooses the records that are shown side by side. (The names are reconstructed.)
#include "stdafx.h"
#include "GDBEdit.h"
#include "CompareRecordsDlg.h"
#include "GDBEditCategory.h"
#include "GDBEditCategoryCompare.h"
#include "GDBEditSchema.h"
#include "MainFrm.h"

IMPLEMENT_DYNAMIC(CCompareRecordsDlg, CDialog)
BEGIN_MESSAGE_MAP(CCompareRecordsDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_DESTROY()
	ON_LBN_DBLCLK(1156, OnAvailableDblClick)
	ON_LBN_DBLCLK(1158, OnCompareDblClick)
	ON_CBN_SELCHANGE(1155, OnSchemaChange)
	ON_BN_CLICKED(1157, OnAdd)
	ON_BN_CLICKED(1159, OnRemove)
END_MESSAGE_MAP()

CCompareRecordsDlg::CCompareRecordsDlg(CWnd* pParent) : CDialog(212, pParent)
{
}

CCompareRecordsDlg::~CCompareRecordsDlg()
{
}

void CCompareRecordsDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1160, m_Grip);
	DDX_Control(pDX, 1155, m_Schemas);
	DDX_Control(pDX, 1161, m_AvailableLabel);
	DDX_Control(pDX, 1156, m_Available);
	DDX_Control(pDX, 1158, m_Compare);
	DDX_Control(pDX, 1162, m_CompareLabel);
	DDX_Control(pDX, 1157, m_Add);
	DDX_Control(pDX, 1159, m_Remove);
	DDX_Control(pDX, 1103, m_MiddleLine);
	DDX_Control(pDX, 1163, m_TopLine);
	DDX_Control(pDX, IDOK, m_OK);
	DDX_Control(pDX, IDCANCEL, m_Close);
}

void CCompareRecordsDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);
	pRect->right = max(pRect->right, pRect->left + 350);
	pRect->bottom = max(pRect->bottom, pRect->top + 260);
}

void CCompareRecordsDlg::RestoreWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	rc.left = theApp.GetProfileInt(L"Dialogs\\Compare Records", L"Window.Left", rc.left);
	rc.right = theApp.GetProfileInt(L"Dialogs\\Compare Records", L"Window.Right", rc.right);
	rc.top = theApp.GetProfileInt(L"Dialogs\\Compare Records", L"Window.Top", rc.top);
	rc.bottom = theApp.GetProfileInt(L"Dialogs\\Compare Records", L"Window.Bottom", rc.bottom);
	SetWindowPos(NULL, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOZORDER);
	if (theApp.GetProfileInt(L"Dialogs\\Compare Records", L"Zoomed", 0))
		ShowWindow(SW_MAXIMIZE);
}

void CCompareRecordsDlg::SaveWindowPosition()
{
	CRect rc;
	GetWindowRect(&rc);
	if (!IsZoomed() && !IsIconic())
	{
		theApp.WriteProfileInt(L"Dialogs\\Compare Records", L"Window.Left", rc.left);
		theApp.WriteProfileInt(L"Dialogs\\Compare Records", L"Window.Right", rc.right);
		theApp.WriteProfileInt(L"Dialogs\\Compare Records", L"Window.Top", rc.top);
		theApp.WriteProfileInt(L"Dialogs\\Compare Records", L"Window.Bottom", rc.bottom);
	}
	if (!IsIconic())
		theApp.WriteProfileInt(L"Dialogs\\Compare Records", L"Zoomed", IsZoomed() == TRUE);
}

void CCompareRecordsDlg::OnDestroy()
{
	CDialog::OnDestroy();
	SaveWindowPosition();
}

bool CCompareRecordsDlg::AddRecord(CGDBEditRecord* pRecord, void* pUser)
{
	CCompareRecordsDlg* pDialog = (CCompareRecordsDlg*)pUser;
	if (pRecord->GetParent()->GetSchema() == pDialog->m_pSchema)
	{
		std::wstring sPath;
		theApp.m_GDBEditMgr.GetRecordPath(pRecord, sPath);
		pDialog->m_Available.SetItemData(pDialog->m_Available.AddString(sPath.c_str()), (DWORD_PTR)pRecord);
	}
	return true;
}

void CCompareRecordsDlg::MoveLine(CWnd* pControl, int nWidth, int nHeight)
{
	if (::IsWindow(pControl->GetSafeHwnd()))
	{
		CRect rc;
		pControl->GetWindowRect(&rc);
		ScreenToClient(&rc);
		pControl->SetWindowPos(&wndBottom, 0, 0, nWidth - rc.left - 16, rc.Height(), SWP_NOMOVE);
	}
}

void CCompareRecordsDlg::RepositionControls(int cx, int cy)
{
	if (::IsWindow(m_Grip.GetSafeHwnd()))
	{
		CRect rc;
		m_Grip.GetWindowRect(&rc);
		m_Grip.SetWindowPos(NULL, cx - rc.Width(), cy - rc.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_Grip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}
	if (::IsWindow(m_Schemas.GetSafeHwnd()))
	{
		CRect rc;
		m_Schemas.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Schemas.SetWindowPos(NULL, 0, 0, cx - rc.left - 16, rc.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}
	if (::IsWindow(m_AvailableLabel.GetSafeHwnd()))
	{
		CRect rc;
		m_AvailableLabel.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_AvailableLabel.SetWindowPos(NULL, 16, rc.top, cx / 2 - 68, rc.Height(), SWP_NOZORDER);
		m_AvailableLabel.Invalidate(FALSE);
	}
	if (::IsWindow(m_CompareLabel.GetSafeHwnd()))
	{
		CRect rc;
		m_CompareLabel.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_CompareLabel.SetWindowPos(NULL, cx / 2 + 52, rc.top, cx / 2 - 68, rc.Height(), SWP_NOZORDER);
		m_CompareLabel.Invalidate(FALSE);
	}
	if (::IsWindow(m_Available.GetSafeHwnd()))
	{
		CRect rc;
		m_Available.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Available.SetWindowPos(NULL, 16, rc.top, cx / 2 - 68, cy - rc.top - 48, SWP_NOZORDER);
	}
	if (::IsWindow(m_Compare.GetSafeHwnd()))
	{
		CRect rcCompare;
		m_Compare.GetWindowRect(&rcCompare);
		ScreenToClient(&rcCompare);
		m_Compare.SetWindowPos(NULL, cx / 2 + 52, rcCompare.top, cx / 2 - 68, cy - rcCompare.top - 48, SWP_NOZORDER);
		m_Compare.GetWindowRect(&rcCompare);
		ScreenToClient(&rcCompare);
		if (::IsWindow(m_Add.GetSafeHwnd()))
		{
			CRect rc;
			m_Add.GetWindowRect(&rc);
			ScreenToClient(&rc);
			m_Add.SetWindowPos(NULL, (cx - rc.Width()) / 2, (rcCompare.Height() - rc.Height()) / 2 + rcCompare.top - 15, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		}
		if (::IsWindow(m_Remove.GetSafeHwnd()))
		{
			CRect rc;
			m_Remove.GetWindowRect(&rc);
			ScreenToClient(&rc);
			m_Remove.SetWindowPos(NULL, (cx - rc.Width()) / 2, (rcCompare.Height() - rc.Height()) / 2 + rcCompare.top + 15, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		}
	}
	MoveLine(&m_MiddleLine, cx, cy);
	MoveLine(&m_TopLine, cx, cy);
	if (::IsWindow(m_OK.GetSafeHwnd()))
	{
		CRect rc;
		m_OK.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_OK.SetWindowPos(NULL, cx - rc.Width() - 96, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_Close.GetSafeHwnd()))
	{
		CRect rc;
		m_Close.GetWindowRect(&rc);
		ScreenToClient(&rc);
		m_Close.SetWindowPos(NULL, cx - rc.Width() - 14, cy - rc.Height() - 12, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}
}

// Lists the records of the chosen schema
bool CCompareRecordsDlg::UpdateRecords()
{
	CWaitCursor Wait;
	m_Available.ResetContent();
	m_Compare.ResetContent();
	m_OK.EnableWindow(FALSE);
	int nItem = m_Schemas.GetCurSel();
	if (nItem == CB_ERR)
		return false;
	m_pSchema = (CGDBEditSchema*)m_Schemas.GetItemData(nItem);
	if (!m_pSchema)
		return false;
	theApp.m_GDBEditMgr.EnumerateRecords(AddRecord, this);
	return true;
}

void CCompareRecordsDlg::OnSchemaChange()
{
	if (m_Compare.GetCount() > 0)
	{
		if (MessageBox(L"The existing record compare list will be destroyed if a new schema is selected.  Do you want to proceed with the schema selection and clear the current record compare list?",
			L"Record List", MB_YESNO | MB_ICONQUESTION) == IDNO)
		{
			m_Schemas.SetCurSel(m_nSchema);
			return;
		}
	}
	m_nSchema = m_Schemas.GetCurSel();
	UpdateRecords();
}

void CCompareRecordsDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	RepositionControls(cx, cy);
}

bool CCompareRecordsDlg::PopulateSchemas()
{
	CWaitCursor Wait;
	m_Available.ResetContent();
	m_Compare.ResetContent();
	m_OK.EnableWindow(FALSE);
	for (uint32 i = 0; i < theApp.m_GDBEditMgr.m_aSchemas.size(); ++i)
	{
		int nItem = m_Schemas.AddString(theApp.m_GDBEditMgr.m_aSchemas[i]->GetName());
		m_Schemas.SetItemData(nItem, (DWORD_PTR)theApp.m_GDBEditMgr.m_aSchemas[i]);
	}
	m_nSchema = 0;
	m_Schemas.SetCurSel(0);
	UpdateRecords();
	return true;
}

BOOL CCompareRecordsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_MiddleLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_TopLine.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Grip.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Add.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Remove.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_OK.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Close.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Available.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	m_Compare.ModifyStyle(0, WS_CLIPSIBLINGS, SWP_FRAMECHANGED);
	PopulateSchemas();
	CRect rc;
	GetClientRect(&rc);
	RepositionControls(rc.Width(), rc.Height());
	RestoreWindowPosition();
	return TRUE;
}

// Makes a record of the special category "Compare Results" and opens it
void CCompareRecordsDlg::OnOK()
{
	CGDBEditRecord::TRecordList aRecords;
	if (m_Compare.GetCount() > 0)
	{
		for (int i = 0; i < m_Compare.GetCount(); ++i)
			aRecords.push_back((CGDBEditRecord*)m_Compare.GetItemData(i));
		CGDBEditCategory* pCategory = theApp.m_GDBEditMgr.FindSpecialCategory(SPECIAL_CATEGORY_COMPARE);
		if (!pCategory)
			return;
		CGDBEditRecordCompare* pRecord = CGDBEditRecordCompare::Create(m_pSchema, pCategory, aRecords);
		if (!pRecord)
			return;
		theApp.m_GDBEditMgr.RestoreRecord(pRecord);
		((CMainFrame*)AfxGetMainWnd())->SelectRecord(pRecord, false);
	}
	CDialog::OnOK();
}

void CCompareRecordsDlg::OnAdd()
{
	int nCount = m_Available.GetSelCount();
	if (nCount && nCount != LB_ERR)
	{
		int* pItems = new int[nCount];
		if (pItems)
		{
			int nSelected = m_Available.GetSelItems(nCount, pItems);
			if (nSelected != LB_ERR)
			{
				std::sort(pItems, pItems + nSelected);
				for (int i = 0; i < nSelected; ++i)
				{
					CGDBEditRecord* pRecord = (CGDBEditRecord*)m_Available.GetItemData(pItems[i]);
					if (!pRecord)
						return;
					CString sName;
					m_Available.GetText(pItems[i], sName);
					m_Compare.SetItemData(m_Compare.InsertString(-1, sName), (DWORD_PTR)pRecord);
				}
				for (int i = nSelected - 1; i >= 0; --i)
					m_Available.DeleteString(pItems[i]);
				delete [] pItems;
				m_OK.EnableWindow(TRUE);
			}
		}
	}
}

void CCompareRecordsDlg::OnRemove()
{
	int nCount = m_Compare.GetSelCount();
	if (nCount && nCount != LB_ERR)
	{
		int* pItems = new int[nCount];
		if (pItems)
		{
			int nSelected = m_Compare.GetSelItems(nCount, pItems);
			if (nSelected != LB_ERR)
			{
				std::sort(pItems, pItems + nSelected);
				for (int i = 0; i < nSelected; ++i)
				{
					CGDBEditRecord* pRecord = (CGDBEditRecord*)m_Compare.GetItemData(pItems[i]);
					if (!pRecord)
						return;
					CString sName;
					m_Compare.GetText(pItems[i], sName);
					m_Available.SetItemData(m_Available.InsertString(-1, sName), (DWORD_PTR)pRecord);
				}
				for (int i = nSelected - 1; i >= 0; --i)
					m_Compare.DeleteString(pItems[i]);
				delete [] pItems;
				if (!m_Compare.GetCount())
					m_OK.EnableWindow(FALSE);
			}
		}
	}
}

void CCompareRecordsDlg::OnAvailableDblClick()
{
	CPoint pt;
	::GetCursorPos(&pt);
	m_Available.ScreenToClient(&pt);
	BOOL bOutside;
	m_Available.ItemFromPoint(pt, bOutside);
	if (!bOutside)
		OnAdd();
}

void CCompareRecordsDlg::OnCompareDblClick()
{
	CPoint pt;
	::GetCursorPos(&pt);
	m_Compare.ScreenToClient(&pt);
	BOOL bOutside;
	m_Compare.ItemFromPoint(pt, bOutside);
	if (!bOutside)
		OnRemove();
}
