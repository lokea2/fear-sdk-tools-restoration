// A list with check boxes that sets the checks of all the selected items. (Class name is the authors' own.)
#ifndef __MPLISTCTRL_H__
#define __MPLISTCTRL_H__

// Sent by the control to itself after the check of an item changed: item, flags of the keys
#define LCM_CHECK_CHANGED	(WM_USER + 100)

class CMPListCtrl : public CListCtrl
{
	DECLARE_DYNAMIC(CMPListCtrl)

public:
	CMPListCtrl();
	virtual ~CMPListCtrl();

protected:
	DECLARE_MESSAGE_MAP()

	afx_msg void	OnClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnKeyDown(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg LRESULT	OnCheckChanged(WPARAM wParam, LPARAM lParam);

private:
	enum
	{
		KEY_SHIFT	= 0x01,
		KEY_CTRL	= 0x02,
		KEY_SPACE	= 0x04
	};

	static uint32	GetKeyFlags();
};

#endif
