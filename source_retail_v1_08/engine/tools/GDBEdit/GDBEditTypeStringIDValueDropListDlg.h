#ifndef __GDBEDITTYPESTRINGIDVALUEDROPLISTDLG_H__
#define __GDBEDITTYPESTRINGIDVALUEDROPLISTDLG_H__

#include "GDBEditTypeStringIDValueList.h"

class CGDBEditTypeStringIDValueDlg;
class CGDBEditListViewList;

class CGDBEditTypeStringIDValueDropListDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeStringIDValueDropListDlg)
public:
	enum { IDD = 268 };
	CGDBEditTypeStringIDValueDropListDlg(CWnd* pParent);
	virtual ~CGDBEditTypeStringIDValueDropListDlg();
	bool Create(CWnd* pParent, CGDBEditListViewList* pList, CGDBEditTypeStringIDValueDlg* pValueDlg);
	bool Update(const char* szText);
	bool ShowAt(const CRect& rc);
	bool Hide();
	const CString& GetText() const { return m_sText; }
protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg UINT OnNcHitTest(CPoint pt);
	afx_msg void OnNcPaint();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT nMessage);
	afx_msg LRESULT OnAccept(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnKey(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnWheel(WPARAM wParam, LPARAM lParam);
	DECLARE_MESSAGE_MAP()
private:
	void RepositionControls(int cx, int cy);
	static void AddStringID(const char* szID, void* pUser);
	CBrush m_Brush;
	CGDBEditListViewList* m_pList;	// only set
	CGDBEditTypeStringIDValueDlg* m_pValueDlg;
	CGDBEditTypeStringIDValueList m_List;
	CScrollBar m_Grip;
	CString m_sText;
};

#endif
