#ifndef __GDBEDITTYPECOLORDIALOG_H__
#define __GDBEDITTYPECOLORDIALOG_H__

#include "MPColorDialog.h"

class CGDBEditTypeColorDialog : public CMPColorDialog
{
	DECLARE_DYNAMIC(CGDBEditTypeColorDialog)
public:
	CGDBEditTypeColorDialog(CMPColor Color, DWORD dwFlags, CWnd* pParent);
	virtual ~CGDBEditTypeColorDialog();
protected:
	virtual bool LoadCustomColors();
	virtual bool SaveCustomColors();
	DECLARE_MESSAGE_MAP()
};

#endif
