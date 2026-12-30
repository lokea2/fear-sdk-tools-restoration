#ifndef __GDBEDITTYPEVECTORFINDDLG_H__
#define __GDBEDITTYPEVECTORFINDDLG_H__

#include "GDBEditFind.h"
#include "resource.h"

// The dialog class name is in the executable. Member names are reconstructed.
class CGDBEditTypeVectorFindDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeVectorFindDlg)
	DECLARE_MESSAGE_MAP()

public:
	enum { IDD = IDD_DIALOG_205 };

	CGDBEditTypeVectorFindDlg(CWnd* pParent);
	virtual ~CGDBEditTypeVectorFindDlg();
	void EnableControls(bool bEnable);
	bool FindVector2() const { return m_Vector2.GetCheck() == BST_CHECKED; }
	bool FindVector3() const { return m_Vector3.GetCheck() == BST_CHECKED; }
	bool FindVector4() const { return m_Vector4.GetCheck() == BST_CHECKED; }
	LTVector4 GetFindValue();
	LTVector4 GetReplaceValue();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnEditKillFocus(UINT nID);

private:
	float GetComponent(CWnd* pEdit);

	CRichEditCtrl m_FindX, m_FindY, m_FindZ, m_FindW;
	CRichEditCtrl m_ReplaceX, m_ReplaceY, m_ReplaceZ, m_ReplaceW;
	CButton m_Vector2, m_Vector3, m_Vector4;
};

#endif
