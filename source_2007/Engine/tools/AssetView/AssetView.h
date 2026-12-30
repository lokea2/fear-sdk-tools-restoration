// AssetView.h : main header file for the AssetView application
//

#ifndef __ASSETVIEW_H__
#define __ASSETVIEW_H__

#include "resource.h"
#include "projectdirinfo.h"

//a tree gets it after its menu is closed
#define WM_MENU_CLOSED	(WM_APP + 20)

class CAssetViewApp : public CWinApp
{
public:
	CAssetViewApp();

	virtual BOOL	InitInstance();

	//finds the project of the file
	bool			LoadProject(LPCTSTR szFile);

	//lets the windows work after a dialog with a thread
	void			PumpMessages();

	//a size in kilobytes, with commas
	void			FormatSize(uint64 nSize, CString& sSize);

	//numbers with a fraction in the registry
	BOOL			WriteProfileFloat(LPCTSTR szSection, LPCTSTR szEntry, float fValue);
	float			GetProfileFloat(LPCTSTR szSection, LPCTSTR szEntry, float fDefault);

	afx_msg void	OnAppAbout();
	afx_msg void	OnNullCommand();
	DECLARE_MESSAGE_MAP()

public:

	CProjectDirInfo		m_ProjectDir;
	CSingleDocTemplate*	m_pDocTemplate;
};

extern CAssetViewApp theApp;

#endif  // __ASSETVIEW_H__
