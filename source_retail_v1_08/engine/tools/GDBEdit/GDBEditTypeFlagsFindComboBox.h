// The list of all Flags attributes in the find dialog. (The class name is the authors'; the members and the item are ours.)
#ifndef __GDBEDITTYPEFLAGSFINDCOMBOBOX_H__
#define __GDBEDITTYPEFLAGSFINDCOMBOBOX_H__

#include "HeaderComboBox.h"
#include "GDBEditTypeFlags.h"

// A header has no attribute
class CGDBEditTypeFlagsFindItem : public CHeaderItem
{
public:
	CGDBEditTypeFlagsFindItem(const wchar_t* szText, bool bHeader, CGDBEditSchemaAttribDataFlags* pAttribData) : CHeaderItem(szText, bHeader)
	{
		m_pAttribData = pAttribData;
		if (m_pAttribData)
			m_pAttribData->AddRef();
	}
	virtual ~CGDBEditTypeFlagsFindItem()
	{
		if (m_pAttribData)
		{
			m_pAttribData->Release();
			m_pAttribData = NULL;
		}
	}

	CGDBEditSchemaAttribDataFlags*	m_pAttribData;
};

class CGDBEditTypeFlagsFindComboBox : public CHeaderComboBox
{
	DECLARE_DYNAMIC(CGDBEditTypeFlagsFindComboBox)
	DECLARE_MESSAGE_MAP()

public:
	CGDBEditTypeFlagsFindComboBox();
	virtual ~CGDBEditTypeFlagsFindComboBox();

protected:
	virtual void DrawItem(LPDRAWITEMSTRUCT pDraw);
};

#endif
