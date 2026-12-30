// TabbedDialog.h: base of the dialogs that are shown as a page in a tab control
// (the name of the file is not known)
//
//////////////////////////////////////////////////////////////////////

#ifndef __TABBEDDIALOG_H__
#define __TABBEDDIALOG_H__

class CTabbedDialog : public CDialog
{
	DECLARE_DYNAMIC(CTabbedDialog)

public:
	CTabbedDialog(UINT nIDTemplate, CWnd* pParent = NULL);
	CTabbedDialog(LPCTSTR lpszTemplateName, CWnd* pParent = NULL);
	virtual ~CTabbedDialog();

	// gives the page the background of the tab, false if there are no visual styles
	bool	EnableTabTexture();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	DECLARE_MESSAGE_MAP()
};

#endif  // __TABBEDDIALOG_H__
