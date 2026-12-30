#ifndef __GDBEDITTYPESTRINGIDVALUELIST_H__
#define __GDBEDITTYPESTRINGIDVALUELIST_H__

enum
{
	WM_STRINGID_ACCEPT = WM_APP + 55,
	WM_STRINGID_KEY = WM_APP + 56,
	WM_STRINGID_WHEEL = WM_APP + 57
};

class CGDBEditTypeStringIDValueList : public CListBox
{
	DECLARE_DYNAMIC(CGDBEditTypeStringIDValueList)
public:
	CGDBEditTypeStringIDValueList();
	virtual ~CGDBEditTypeStringIDValueList();
protected:
	afx_msg void OnMouseMove(UINT nFlags, CPoint pt);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint pt);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	DECLARE_MESSAGE_MAP()
};

#endif
