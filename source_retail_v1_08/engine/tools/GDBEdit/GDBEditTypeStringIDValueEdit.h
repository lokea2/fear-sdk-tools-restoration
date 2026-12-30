#ifndef __GDBEDITTYPESTRINGIDVALUEEDIT_H__
#define __GDBEDITTYPESTRINGIDVALUEEDIT_H__

#include "GDBEListEdit.h"

class CGDBEditTypeStringIDValueEdit : public CGDBEListEdit
{
	DECLARE_DYNAMIC(CGDBEditTypeStringIDValueEdit)
public:
	CGDBEditTypeStringIDValueEdit();
	virtual ~CGDBEditTypeStringIDValueEdit();
protected:
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg LRESULT OnChar(WPARAM wParam, LPARAM lParam);
	DECLARE_MESSAGE_MAP()
};

#endif
