#ifndef __GDBEDITTYPERANGEVALUEDLG_H__
#define __GDBEDITTYPERANGEVALUEDLG_H__

#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeRangeValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeRangeValueDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_165 };

	CGDBEditTypeRangeValueDlg(CWnd* pParent);
	virtual ~CGDBEditTypeRangeValueDlg();
	virtual void UpdateValue();
	virtual BOOL CreateValueDlg(IGDBEditTypeView* pView, LTVector2 vRange, CWnd* pParent);
	const wchar_t* GetText() const { return m_sText.c_str(); }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);

private:
	void Clamp(float& fValue);
	LTVector2 m_vRange;
	std::wstring m_sText;
	bool m_bInteger;
	CGDBEListEdit m_Low, m_High;
};

#endif
