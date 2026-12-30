// A combo box whose list has headers that cannot be selected. (The class name is the authors'; the members and the item are ours.)
#ifndef __HEADERCOMBOBOX_H__
#define __HEADERCOMBOBOX_H__

#include <string>

// A line of the list: CB_ADDSTRING gets a pointer to it
class CHeaderItem
{
public:
	CHeaderItem(const wchar_t* szText, bool bHeader) { m_sText = szText; m_bHeader = bHeader; }
	virtual ~CHeaderItem() {}

	std::wstring	m_sText;
	bool			m_bHeader;
};

class CHeaderComboBox : public CComboBox
{
	DECLARE_DYNAMIC(CHeaderComboBox)
	DECLARE_MESSAGE_MAP()

public:
	CHeaderComboBox();
	virtual ~CHeaderComboBox();

protected:
	virtual void DrawItem(LPDRAWITEMSTRUCT pDraw);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT pMeasure);
	afx_msg void OnSelChange();
};

#endif
