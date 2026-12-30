// The dialog with a check box for every flag. (The class name is the authors'; the members are ours.)
#ifndef __GDBEDITTYPEFLAGSVALUEACTIVATEDLG_H__
#define __GDBEDITTYPEFLAGSVALUEACTIVATEDLG_H__

#include "GDBEditTypeFlags.h"
#include "resource.h"

class CGDBEditTypeFlagsValueActivateDlg : public CDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeFlagsValueActivateDlg)
	DECLARE_MESSAGE_MAP()

public:
	CGDBEditTypeFlagsValueActivateDlg(CWnd* pParent = NULL);
	virtual ~CGDBEditTypeFlagsValueActivateDlg();

	int		DoModal(CGDBEditSchemaAttribDataFlags* pAttribData, uint32 nFlags);
	uint32	GetFlags() const { return m_nFlags; }

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	afx_msg void OnFlag(UINT nID);

	enum { NUM_FLAGS = 32 };

	CGDBEditSchemaAttribDataFlags*	m_pAttribData;
	uint32							m_nFlags;
	CButton							m_aFlags[NUM_FLAGS];
	CToolTipCtrl					m_aToolTips[NUM_FLAGS];
	CEdit							m_Value;
};

#endif
