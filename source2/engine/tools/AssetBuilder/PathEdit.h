// An edit control for paths in the font of the message boxes. (Class name is the authors' own.)
#ifndef __PATHEDIT_H__
#define __PATHEDIT_H__

class CPathEdit : public CEdit
{
	DECLARE_DYNAMIC(CPathEdit)

public:
	CPathEdit();
	virtual ~CPathEdit();

protected:
	DECLARE_MESSAGE_MAP()

	CFont	m_Font;
};

#endif
