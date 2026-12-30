// The application. (File, class and member names reconstructed.)
#ifndef __ASSETBUILDER_H__
#define __ASSETBUILDER_H__

#include "resource.h"

class CAssetBuilderApp : public CWinApp
{
public:
	CAssetBuilderApp();

	virtual BOOL	InitInstance();
	virtual int		ExitInstance();

	BOOL	WriteProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fValue);
	float	GetProfileFloat(LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault);

protected:
	DECLARE_MESSAGE_MAP()

	// The exit code of the program
	int		m_nExitCode;
};

extern CAssetBuilderApp theApp;

#endif
