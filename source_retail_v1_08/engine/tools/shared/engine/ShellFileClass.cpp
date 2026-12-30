// ShellFileClass.cpp: registers the file types of the tools with the shell
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "shellfileclass.h"
#include <shlobj.h>

//determines if a registry key exists
static bool DoesKeyExist(HKEY hParentKey, LPCTSTR szKeyName)
{
	HKEY hKey;
	bool bExists = (RegOpenKeyEx(hParentKey, szKeyName, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS);
	if(bExists)
		RegCloseKey(hKey);

	return bExists;
}

//builds a program ID out of its parts: Program.Component.Version
bool CShellFileClass::BuildProgID(LPTSTR szProgID, uint32 nBufferSize, LPCTSTR szComponent, uint32 nVersion, LPCTSTR szProgram)
{
	return LTSNPrintF(szProgID, nBufferSize, _T("%s.%s.%d"), szProgram, szComponent, nVersion) > 0;
}





















//registers the program ID of a file type. The icon and the texts are resources of this module
bool CShellFileClass::RegisterClass(LPCTSTR szProgID, LPCTSTR szDescription, uint32 nFlags, DWORD dwEditFlags,
									WORD nIconID, WORD nFriendlyTypeNameID, WORD nInfoTipID)
{
	LTASSERT(szProgID, "CShellFileClass::RegisterClass");

	TCHAR szModuleName[MAX_PATH];
	GetModuleFileName(GetModuleHandle(NULL), szModuleName, sizeof(szModuleName));

	HKEY hKey;
	DWORD dwDisposition;
	if(RegCreateKeyEx(HKEY_CLASSES_ROOT, szProgID, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &dwDisposition) != ERROR_SUCCESS)
		return false;

	if((dwDisposition == REG_OPENED_EXISTING_KEY) && !(nFlags & eFlag_Overwrite))
	{
		RegCloseKey(hKey);
		return false;
	}

	if(szDescription)
		RegSetValueEx(hKey, _T(""), 0, REG_SZ, (const BYTE*)szDescription, LTStrLen(szDescription) * sizeof(TCHAR));

	RegSetValueEx(hKey, _T("CurVer"), 0, REG_SZ, (const BYTE*)szProgID, LTStrLen(szProgID) * sizeof(TCHAR));

	if(dwEditFlags)
		RegSetValueEx(hKey, _T("EditFlags"), 0, REG_DWORD, (const BYTE*)&dwEditFlags, sizeof(dwEditFlags));

	TCHAR szValue[MAX_PATH + 10];

	if(nIconID)
	{
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("%s,-%d"), szModuleName, nIconID);
		RegSetValueEx(hKey, _T("DefaultIcon"), 0, REG_SZ, (const BYTE*)szValue, LTStrLen(szValue) * sizeof(TCHAR));
	}

	if(nFriendlyTypeNameID)
	{
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("@%s,-%d"), szModuleName, nFriendlyTypeNameID);
		RegSetValueEx(hKey, _T("FriendlyTypeName"), 0, REG_SZ, (const BYTE*)szValue, LTStrLen(szValue) * sizeof(TCHAR));
	}

	if(nInfoTipID)
	{
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), _T("@%s,-%d"), szModuleName, nInfoTipID);
		RegSetValueEx(hKey, _T("InfoTip"), 0, REG_SZ, (const BYTE*)szValue, LTStrLen(szValue) * sizeof(TCHAR));
	}

	RegCloseKey(hKey);
	return true;
}











//registers a command for the files of a program ID
bool CShellFileClass::RegisterVerb(LPCTSTR szProgID, uint32 nFlags, LPCTSTR szArguments, LPCTSTR szVerb,
								   LPCTSTR szDescription, LPCTSTR szApplication)
{
	LTASSERT(szProgID, __FUNCTION__);

	TCHAR szModuleName[MAX_PATH];
	if(!szApplication)
	{
		GetModuleFileName(GetModuleHandle(NULL), szModuleName, sizeof(szModuleName));
		szApplication = szModuleName;
	}

	TCHAR szShellKey[300];
	if(LTSNPrintF(szShellKey, LTARRAYSIZE(szShellKey), _T("%s\\shell"), szProgID) <= 0)
		return false;

	HKEY hShellKey;
	if(RegCreateKeyEx(HKEY_CLASSES_ROOT, szShellKey, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hShellKey, NULL) != ERROR_SUCCESS)
		return false;

	if(DoesKeyExist(hShellKey, szVerb) && !(nFlags & eFlag_Overwrite))
	{
		RegCloseKey(hShellKey);
		return false;
	}

	if(nFlags & eFlag_DefaultVerb)
		RegSetValueEx(hShellKey, _T(""), 0, REG_SZ, (const BYTE*)szVerb, LTStrLen(szVerb) * sizeof(TCHAR));

	HKEY hVerbKey;
	if(RegCreateKeyEx(hShellKey, szVerb, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hVerbKey, NULL) != ERROR_SUCCESS)
	{
		RegCloseKey(hShellKey);
		return false;
	}
	RegCloseKey(hShellKey);

	if(szDescription)
		RegSetValueEx(hVerbKey, _T(""), 0, REG_SZ, (const BYTE*)szDescription, LTStrLen(szDescription) * sizeof(TCHAR));

	if(nFlags & eFlag_ExtendedVerb)
		RegSetValueEx(hVerbKey, _T("extended"), 0, REG_SZ, (const BYTE*)_T(""), 0);

	TCHAR szCommand[300];
	if(LTSNPrintF(szCommand, LTARRAYSIZE(szCommand), _T("\"%s\" \"%s\""), szApplication, szArguments) <= 0)
		return false;

	HKEY hCommandKey;
	if(RegCreateKeyEx(hVerbKey, _T("command"), 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hCommandKey, NULL) != ERROR_SUCCESS)
	{
		RegCloseKey(hVerbKey);
		return false;
	}
	RegCloseKey(hVerbKey);

	RegSetValueEx(hCommandKey, _T(""), 0, REG_SZ, (const BYTE*)szCommand, LTStrLen(szCommand) * sizeof(TCHAR));
	RegCloseKey(hCommandKey);

	return true;
}

























//registers a command for the files of a program ID that passes flags to the application
bool CShellFileClass::RegisterVerbWithFlags(LPCTSTR szProgID, uint32 nFlags, LPCTSTR szArguments, LPCTSTR szFlags, LPCTSTR szVerb,
											LPCTSTR szDescription, LPCTSTR szApplication)
{
	LTASSERT(szProgID, "CShellFileClass::RegisterVerb");

	TCHAR szModuleName[MAX_PATH];
	if(!szApplication)
	{
		GetModuleFileName(GetModuleHandle(NULL), szModuleName, MAX_PATH);
		szApplication = szModuleName;
	}

	TCHAR szShellKey[300];
	if(LTSNPrintF(szShellKey, LTARRAYSIZE(szShellKey), _T("%s\\shell"), szProgID) <= 0)
		return false;

	HKEY hShellKey;
	if(RegCreateKeyEx(HKEY_CLASSES_ROOT, szShellKey, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hShellKey, NULL) != ERROR_SUCCESS)
		return false;

	if(DoesKeyExist(hShellKey, szVerb) && !(nFlags & eFlag_Overwrite))
	{
		RegCloseKey(hShellKey);
		return false;
	}

	if(nFlags & eFlag_DefaultVerb)
		RegSetValueEx(hShellKey, _T(""), 0, REG_SZ, (const BYTE*)szVerb, LTStrLen(szVerb) * sizeof(TCHAR));

	HKEY hVerbKey;
	if(RegCreateKeyEx(hShellKey, szVerb, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hVerbKey, NULL) != ERROR_SUCCESS)
	{
		RegCloseKey(hShellKey);
		return false;
	}
	RegCloseKey(hShellKey);

	if(szDescription)
		RegSetValueEx(hVerbKey, _T(""), 0, REG_SZ, (const BYTE*)szDescription, LTStrLen(szDescription) * sizeof(TCHAR));

	if(nFlags & eFlag_ExtendedVerb)
		RegSetValueEx(hVerbKey, _T("extended"), 0, REG_SZ, (const BYTE*)_T(""), 0);

	TCHAR szCommand[300];
	if(LTSNPrintF(szCommand, LTARRAYSIZE(szCommand), _T("\"%s\" %s \"%s\""), szApplication, szFlags, szArguments) <= 0)
		return false;

	HKEY hCommandKey;
	if(RegCreateKeyEx(hVerbKey, _T("command"), 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hCommandKey, NULL) != ERROR_SUCCESS)
	{
		RegCloseKey(hVerbKey);
		return false;
	}
	RegCloseKey(hVerbKey);

	RegSetValueEx(hCommandKey, _T(""), 0, REG_SZ, (const BYTE*)szCommand, LTStrLen(szCommand) * sizeof(TCHAR));
	RegCloseKey(hCommandKey);

	return true;
}


























//makes the files with this extension use the program ID
bool CShellFileClass::AssociateExtension(LPCTSTR szProgID, LPCTSTR szExtensionWithDot, uint32 nFlags)
{
	LTASSERT(szProgID, __FUNCTION__);
	LTASSERT(szExtensionWithDot, __FUNCTION__);
	LTASSERT(szExtensionWithDot[0] == '.', __FUNCTION__);

	if(DoesKeyExist(HKEY_CLASSES_ROOT, szExtensionWithDot) && !(nFlags & eFlag_Overwrite))
		return false;

	HKEY hKey;
	if(RegCreateKeyEx(HKEY_CLASSES_ROOT, szExtensionWithDot, 0, _T(""), REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL) != ERROR_SUCCESS)
		return false;

	RegSetValueEx(hKey, _T(""), 0, REG_SZ, (const BYTE*)szProgID, LTStrLen(szProgID) * sizeof(TCHAR));
	RegCloseKey(hKey);

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
	return true;
}
