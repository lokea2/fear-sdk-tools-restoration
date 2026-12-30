// Chooses the records that are shown side by side. (The names are reconstructed.)
#ifndef __COMPARERECORDSDLG_H__
#define __COMPARERECORDSDLG_H__
#include "GDBEditRecordCompare.h"
class CCompareRecordsDlg : public CDialog
{
	DECLARE_DYNAMIC(CCompareRecordsDlg)
	DECLARE_MESSAGE_MAP()
public:
	CCompareRecordsDlg(CWnd* pParent=NULL);
	virtual ~CCompareRecordsDlg();
protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void OnDestroy();
	void RestoreWindowPosition();
	void SaveWindowPosition();
	afx_msg void OnAdd();
	afx_msg void OnRemove();
	afx_msg void OnSchemaChange();
	static bool AddRecord(CGDBEditRecord* pRecord, void* pUser);
	bool UpdateRecords();
	afx_msg void OnAvailableDblClick();
	afx_msg void OnCompareDblClick();
	bool PopulateSchemas();
	void MoveLine(CWnd* pControl, int nWidth, int nHeight);
	void RepositionControls(int cx, int cy);
	CGDBEditSchema* m_pSchema;
	int m_nSchema;
	CButton m_Add;
	CButton m_Remove;
	CButton m_OK;
	CButton m_Close;
	CScrollBar m_Grip;
	CComboBox m_Schemas;
	CStatic m_AvailableLabel;
	CStatic m_CompareLabel;
	CStatic m_MiddleLine;
	CStatic m_TopLine;
	CListBox m_Available;
	CListBox m_Compare;
};
#endif
