// AboutSharedDlg.h: the about dialog shared by all of the tools
//
//////////////////////////////////////////////////////////////////////

#ifndef __ABOUTSHAREDDLG_H__
#define __ABOUTSHAREDDLG_H__

#include "resource.h"

class CAboutSharedDlg : public CDialog
{
public:

	CAboutSharedDlg();

	enum { IDD = IDD_ABOUTBOX };

	//lets the tool change the name of the product that is shown
	virtual void	ModifyProductName(CString& strProductName)		{ }

	//displays the version of the specified module, or of the application if there is none
	virtual int		DoModal(LPCTSTR pszModuleName);

protected:

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	//reads the strings from the version resource of the module
	bool			ExtractVersionInformation(CString* pstrProductName, CString* pstrVersion,
											  CString* pstrCopyright, CString* pstrBuildString);

	CString		m_strModuleName;

	CStatic		m_Version;
	CStatic		m_ProductName;
	CStatic		m_Copyright;
	CStatic		m_Edition;
	CStatic		m_Warning;

	DECLARE_MESSAGE_MAP()
};

#endif  // __ABOUTSHAREDDLG_H__
