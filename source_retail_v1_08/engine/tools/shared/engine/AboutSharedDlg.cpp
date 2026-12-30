// AboutSharedDlg.cpp: the about dialog shared by all of the tools
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "aboutshareddlg.h"

CAboutSharedDlg::CAboutSharedDlg() : CDialog(CAboutSharedDlg::IDD)
{
}

void CAboutSharedDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_ABOUT_VERSION, m_Version);
	DDX_Control(pDX, IDC_ABOUT_PRODUCTNAME, m_ProductName);
	DDX_Control(pDX, IDC_ABOUT_COPYRIGHT, m_Copyright);
	DDX_Control(pDX, IDC_ABOUT_EDITION, m_Edition);
	DDX_Control(pDX, IDC_ABOUTWARN, m_Warning);
}

BEGIN_MESSAGE_MAP(CAboutSharedDlg, CDialog)
END_MESSAGE_MAP()

//displays the version of the specified module, or of the application if there is none
int CAboutSharedDlg::DoModal(LPCTSTR pszModuleName)
{
	if(pszModuleName)
		m_strModuleName = pszModuleName;
	else
		m_strModuleName.Empty();

	return CDialog::DoModal();
}

BOOL CAboutSharedDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	CString strProductName, strVersion, strCopyright, strBuildString;
	ExtractVersionInformation(&strProductName, &strVersion, &strCopyright, &strBuildString);

	ModifyProductName(strProductName);
	m_ProductName.SetWindowText(strProductName);

	CString strFullVersion;
	strFullVersion.Format(IDS_ABOUT_VERSION, (LPCTSTR)strVersion, (LPCTSTR)strBuildString);
	m_Version.SetWindowText(strFullVersion);

	m_Copyright.SetWindowText(strCopyright);

	CString strWarning;
	strWarning.LoadString(IDS_ABOUTWARN);
	m_Warning.SetWindowText(strWarning);

	CString strEdition;
#ifdef _UNICODE
	strEdition = _T("Unicode Edition");
#else
	strEdition = _T("ANSI Edition");
#endif
	m_Edition.SetWindowText(strEdition);

	return TRUE;
}


































//reads the strings from the version resource of the module
bool CAboutSharedDlg::ExtractVersionInformation(CString* pstrProductName, CString* pstrVersion,
												CString* pstrCopyright, CString* pstrBuildString)
{
	LTASSERT(pstrProductName, __FUNCTION__);
	LTASSERT(pstrVersion, __FUNCTION__);
	LTASSERT(pstrCopyright, __FUNCTION__);
	LTASSERT(pstrBuildString, __FUNCTION__);

	if(!pstrProductName || !pstrVersion || !pstrCopyright || !pstrBuildString)
		return false;

	HMODULE hModule;
	if(m_strModuleName.IsEmpty())
		hModule = GetModuleHandle(NULL);
	else
		hModule = LoadLibrary(m_strModuleName);

	if(!hModule)
		return false;

	TCHAR szFileName[512];
	GetModuleFileName(hModule, szFileName, LTARRAYSIZE(szFileName));

	if(!m_strModuleName.IsEmpty())
		FreeLibrary(hModule);

	if(!_tcsrchr(szFileName, _T('\\')) && !_tcsrchr(szFileName, _T('/')))
		return false;

	LPTSTR	pszProductName	= NULL;
	LPTSTR	pszVersion		= NULL;
	LPTSTR	pszCopyright	= NULL;
	LPTSTR	pszBuildString	= NULL;
	BYTE*	pVersionInfo	= NULL;

	DWORD dwHandle;
	UINT nSize = GetFileVersionInfoSize(szFileName, &dwHandle);
	if(nSize)
	{
		pVersionInfo = new BYTE[nSize];
		if(pVersionInfo && GetFileVersionInfo(szFileName, dwHandle, nSize, pVersionInfo))
		{
			if(!VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904b0\\ProductName"), (void**)&pszProductName, &nSize))
				VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904e4\\ProductName"), (void**)&pszProductName, &nSize);

			if(!VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904b0\\FileVersion"), (void**)&pszVersion, &nSize))
				VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904e4\\FileVersion"), (void**)&pszVersion, &nSize);

			if(!VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904b0\\LegalCopyright"), (void**)&pszCopyright, &nSize))
				VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904e4\\LegalCopyright"), (void**)&pszCopyright, &nSize);

			if(!VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904b0\\Monolith Build String"), (void**)&pszBuildString, &nSize))
				VerQueryValue(pVersionInfo, _T("\\StringFileInfo\\040904e4\\Monolith Build String"), (void**)&pszBuildString, &nSize);
		}
	}

	if(pszProductName)
		*pstrProductName = pszProductName;

	if(pszVersion)
		*pstrVersion = pszVersion;

	if(pszCopyright)
		*pstrCopyright = pszCopyright;

	if(pszBuildString)
		*pstrBuildString = pszBuildString;

	if(pVersionInfo)
		delete [] pVersionInfo;

	return true;
}
