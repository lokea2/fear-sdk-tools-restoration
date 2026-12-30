// The drop down list of a CHeaderComboBox: keys and mouse skip the headers. (The class name is the authors'; the members are ours.)
#ifndef __HEADERLISTBOX_H__
#define __HEADERLISTBOX_H__

#include "HeaderComboBox.h"

class CHeaderListBox : public CListBox
{
	DECLARE_DYNAMIC(CHeaderListBox)
	DECLARE_MESSAGE_MAP()

public:
	CHeaderListBox();
	virtual ~CHeaderListBox();

	void SetComboBox(CHeaderComboBox* pComboBox) { m_pComboBox = pComboBox; }

protected:
	virtual void DrawItem(LPDRAWITEMSTRUCT pDraw);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT pMeasure);
	virtual void DeleteItem(LPDELETEITEMSTRUCT pDelete);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg BOOL OnSelChange();

	CHeaderComboBox*	m_pComboBox;
};

#endif
