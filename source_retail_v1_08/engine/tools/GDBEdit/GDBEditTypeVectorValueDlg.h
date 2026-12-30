#ifndef __GDBEDITTYPEVECTORVALUEDLG_H__
#define __GDBEDITTYPEVECTORVALUEDLG_H__

#include "GDBEditListTypeDlg.h"
#include "GDBEListEdit.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeVectorValueDlg : public CGDBEditListTypeDlg
{
	DECLARE_DYNAMIC(CGDBEditTypeVectorValueDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_158 };

	CGDBEditTypeVectorValueDlg(CWnd* pParent);
	virtual ~CGDBEditTypeVectorValueDlg();
	virtual void UpdateValue();
	virtual BOOL CreateValueDlg(IGDBEditTypeView* pView, LTVector4 vValue, CWnd* pParent);
	const wchar_t* GetText() const { return m_sText.c_str(); }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);

private:
	LTVector4 m_vValue;
	std::wstring m_sText;
	CGDBEListEdit m_X, m_Y, m_Z, m_W;
};

#endif
