// ScriptEdit.h : the field for the script of a filter
// (the name of the class is the authors')

#ifndef __SCRIPTEDIT_H__
#define __SCRIPTEDIT_H__

class CScriptEdit : public CEdit
{
	DECLARE_DYNAMIC(CScriptEdit)

public:

	CScriptEdit();
	virtual ~CScriptEdit();

protected:

	DECLARE_MESSAGE_MAP()
	afx_msg void	OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
};

#endif  // __SCRIPTEDIT_H__
