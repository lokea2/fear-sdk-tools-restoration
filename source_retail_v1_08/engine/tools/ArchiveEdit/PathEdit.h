// CPathEdit: a read-only edit control that shortens a path to its own width
#ifndef __PATHEDIT_H__
#define __PATHEDIT_H__

class CPathEdit : public CEdit
{
	DECLARE_DYNAMIC(CPathEdit)

public:
	CPathEdit();
	virtual ~CPathEdit();

	void SetPath(LPCTSTR pszPath);

protected:
	CFont		m_Font;

	DECLARE_MESSAGE_MAP()
};

#endif
