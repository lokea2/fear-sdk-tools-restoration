#ifndef __CHECKBOXLISTCTRL_H__
#define __CHECKBOXLISTCTRL_H__

// Reconstructed member names. CCheckBoxListCtrl is from the runtime class.

// Posted after a click or a key has changed the check box of an item.
// wParam: the item, lParam: CHECKBOXLIST_* keys that were down
#define WM_CHECKBOXLIST_CHANGED		(WM_USER + 100)

#define CHECKBOXLIST_SHIFT			0x01
#define CHECKBOXLIST_CONTROL		0x02
#define CHECKBOXLIST_SPACE			0x04

// A list with check boxes that sets the check box of all the selected items together
class CCheckBoxListCtrl : public CListCtrl
{
	DECLARE_DYNAMIC(CCheckBoxListCtrl)

public:
	CCheckBoxListCtrl();
	virtual ~CCheckBoxListCtrl();

protected:
	afx_msg LRESULT OnCheckChanged(WPARAM wParam, LPARAM lParam);
	afx_msg void OnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()
};

#endif
