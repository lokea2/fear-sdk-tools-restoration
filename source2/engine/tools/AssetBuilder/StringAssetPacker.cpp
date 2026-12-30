#include "stdafx.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"
#include "PackingInterface.h"
#include "ProjectDirInfo.h"
#include "resourceextensions.h"

#define STRINGEDIT_PROGRAM	"StringEdit.exe"

// Packs the string databases with StringEdit
class CStringAssetPacker : public IAssetPacker
{
public:
	virtual bool		IsAvailable() const		{ return true; }
	virtual const char*	GetName() const			{ return "String Database"; }
	virtual const char*	GetExtensions() const	{ return RESEXT_STRINGEDIT_SOURCE; }
	virtual bool		SupportsFile(const char* pszFilename, const char* pszPlatform);
	virtual bool		PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface);
};

REGISTER_ASSET_PACKER(CStringAssetPacker);

bool CStringAssetPacker::SupportsFile(const char* pszFilename, const char* pszPlatform)
{
	if(!IsAvailable())
		return false;
	if(CResExtUtil::IsFileOfType(pszFilename, RESEXT_STRINGEDIT_SOURCE))
		return true;
	return false;
}

bool CStringAssetPacker::PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface)
{
	char szProgram[512];
	pInterface->GetProjectDir().GetToolsPath(STRINGEDIT_PROGRAM, szProgram, sizeof(szProgram));
	if(GetFileAttributes(szProgram) == INVALID_FILE_ATTRIBUTES)
		return false;

	std::string sOutput(pszFilename);
	CResExtUtil::SetFileExtension(sOutput, RESEXT_STRINGEDIT_PACKED);
	pInterface->CheckOutFile(sOutput.c_str());

	char szCommandLine[1024];
	LTStrCpy(szCommandLine, szProgram, sizeof(szCommandLine));
	LTStrCat(szCommandLine, " -Pack -Silent \"", sizeof(szCommandLine));
	LTStrCat(szCommandLine, pszFilename, sizeof(szCommandLine));
	LTStrCat(szCommandLine, "\"", sizeof(szCommandLine));

	STARTUPINFO StartupInfo = { 0 };
	StartupInfo.cb = sizeof(StartupInfo);
	PROCESS_INFORMATION ProcessInfo = { 0 };
	bool bFailed = (CreateProcess(szProgram, szCommandLine, NULL, NULL, FALSE, 0, NULL, NULL, &StartupInfo, &ProcessInfo) == FALSE);
	if(bFailed)
	{
		CString sMessage;
		sMessage.Format("Failed to launch StringEdit, \"%s %s\"", STRINGEDIT_PROGRAM, szCommandLine);
		pInterface->LogError(sMessage);
		return false;
	}

	// wait until the program is done, but handle the messages of the thread
	bool bSuccess = false;
	bool bDone = false;
	while(!bDone)
	{
		DWORD nResult = MsgWaitForMultipleObjects(1, &ProcessInfo.hProcess, FALSE, INFINITE, QS_ALLINPUT);
		switch(nResult)
		{
		case WAIT_OBJECT_0:
		{
			DWORD nExitCode = 0;
			GetExitCodeProcess(ProcessInfo.hProcess, &nExitCode);

			CString sMessage;
			sMessage.Format("StringEdit has exited with code '%d'.  ", nExitCode);
			switch(nExitCode)
			{
			case 0:
				sMessage += "The operation completed successfully.";
				bSuccess = true;
				break;
			case E_FAIL:
				sMessage += "The operation failed.  There may not be enough disk space or the packed file was not found or could not be opened.";
				break;
			}
			pInterface->LogMessage(sMessage);
			bDone = true;
		}
		break;

		case WAIT_OBJECT_0 + 1:
		{
			MSG Msg;
			while(PeekMessage(&Msg, NULL, 0, 0, PM_REMOVE))
			{
				if(Msg.message == WM_QUIT)
				{
					bDone = true;
					break;
				}
				DispatchMessage(&Msg);
			}
		}
		break;

		default:
		{
			CString sMessage;
			sMessage.Format("Failed to wait for StringEdit. ERROR: %d", GetLastError());
			pInterface->LogError(sMessage);
			return false;
		}
		}
	}

	return bSuccess;
}
