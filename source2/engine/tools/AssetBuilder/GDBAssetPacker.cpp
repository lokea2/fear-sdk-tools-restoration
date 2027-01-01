#include "stdafx.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"
#include "PackingInterface.h"
#include "ProjectDirInfo.h"
#include "resourceextensions.h"
#include "TokenStringUtils.h"
#include "UnicodeFileParse.h"

#define GDBEDIT_PROGRAM		"GDBEdit.exe"

// Packs the game databases with GDBEdit
class CGDBAssetPacker : public IAssetPacker
{
public:
	virtual bool		IsAvailable() const		{ return true; }
	virtual const char*	GetName() const			{ return "Game Database"; }
	virtual const char*	GetExtensions() const	{ return RESEXT_GAMEDATABASE_SOURCE; }
	virtual bool		SupportsFile(const char* pszFilename, const char* pszPlatform);
	virtual bool		PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface);

private:
	void				ReadLog(const char* pszFilename, CPackingInterface* pInterface);
	void				ReadAnimTreeLog(CPackingInterface* pInterface);
};

REGISTER_ASSET_PACKER(CGDBAssetPacker);

bool CGDBAssetPacker::SupportsFile(const char* pszFilename, const char* pszPlatform)
{
	if(!IsAvailable())
		return false;
	if(CResExtUtil::IsFileOfType(pszFilename, RESEXT_GAMEDATABASE_SOURCE))
		return true;
	return false;
}

// Passes the errors of AnimTreePacker on
void CGDBAssetPacker::ReadAnimTreeLog(CPackingInterface* pInterface)
{
	char szLine[512];
	pInterface->GetProjectDir().GetToolsPath("AnimTreePackerError.log", szLine, sizeof(szLine));

	FILE* pFile = fopen(szLine, "r");
	if(!pFile)
		return;

	// skip the header
	fgets(szLine, sizeof(szLine), pFile);
	fgets(szLine, sizeof(szLine), pFile);
	fgets(szLine, sizeof(szLine), pFile);

	char szError[] = "ERROR: ";
	while(fgets(szLine, sizeof(szLine), pFile))
	{
		if(!LTSubStrICmp(szLine, szError, sizeof(szError) - 1))
		{
			CString sMessage("AnimTreePacker.exe -->\r\n\t");
			sMessage += szLine + sizeof(szError) - 1;
			while(fgets(szLine, sizeof(szLine), pFile))
			{
				if(!szLine[0])
					break;
				sMessage += "\t";
				sMessage += szLine;
			}
			pInterface->LogError(sMessage);
		}
	}
	fclose(pFile);
}

// Passes the messages of GDBEdit on
void CGDBAssetPacker::ReadLog(const char* pszFilename, CPackingInterface* pInterface)
{
	FILE* pFile = fopen(pszFilename, "r");
	if(!pFile)
	{
		CString sMessage;
		sMessage.Format("Failed to open the log file: %s", pszFilename);
		pInterface->LogError(sMessage);
		return;
	}

	fseek(pFile, 0, SEEK_END);
	int32 nSize = ftell(pFile);
	fseek(pFile, 0, SEEK_SET);

	uint8* pBuffer = new uint8[nSize + sizeof(wchar_t)];
	if(!pBuffer)
	{
		pInterface->LogError("Out of memory.  Cannot load log file!");
		return;
	}
	fread(pBuffer, nSize, 1, pFile);
	fclose(pFile);

	if(nSize < 2 || *(wchar_t*)pBuffer != 0xFEFF)
	{
		CString sMessage;
		sMessage.Format("Invalid log file. File not Unicode. %s", pszFilename);
		pInterface->LogError(sMessage);
		return;
	}

	pBuffer[nSize] = 0;
	pBuffer[nSize + 1] = 0;
	CStringW sLog((wchar_t*)pBuffer + 1);
	delete [] pBuffer;

	sLog.Replace(L"\r", L"");

	TWStringTokens Lines;
	TokenizeString(sLog, Lines, L"\n");

	for(uint32 nLine = 0; nLine < Lines.size(); nLine++)
	{
		std::wstring sLine = Lines[nLine];

		TWStringTokens Fields;
		TokenizeString(Lines[nLine].c_str(), Fields, L"|");
		if(Fields.size() != 7)
			continue;

		CString sMessage;
		sMessage.Format("\r\n\tRecord:\t\t%S\r\n\tType:\t\t%S\r\n\tError:\t\t%S\r\n\tAttribute:\t\t%S, %S\r\n\tDescription:\t%S",
			Fields[3].c_str(), Fields[2].c_str(), Fields[1].c_str(), Fields[4].c_str(), Fields[5].c_str(), Fields[6].c_str());

		if(LTStrIEquals(Fields[0].c_str(), L"Warning"))
			pInterface->LogWarning(sMessage);
		else if(LTStrIEquals(Fields[0].c_str(), L"Critical"))
			pInterface->LogError(sMessage);
	}
}

bool CGDBAssetPacker::PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface)
{
	char szProgram[512];
	pInterface->GetProjectDir().GetToolsPath(GDBEDIT_PROGRAM, szProgram, sizeof(szProgram));
	if(GetFileAttributes(szProgram) == INVALID_FILE_ATTRIBUTES)
		return false;

	CUnicodeFileParse_ReadOnly Parser;
	bool bParsed = Parser.Import(pszFilename);
	if(!bParsed)
	{
		pInterface->LogError("Failed to open or parse source file!");
		return false;
	}

	char szDrive[4];
	char szDir[512];
	char szFullPath[512];
	_splitpath(pszFilename, szDrive, szDir, NULL, NULL);

	std::string sOutput;
	bool bBuild = Parser.ReadString("General", "Build", sOutput);
	if(bBuild)
	{
		std::string sPath(szDrive);
		sPath += szDir;
		sPath += sOutput;
		_fullpath(szFullPath, sPath.c_str(), sizeof(szFullPath));
		sOutput = szFullPath;
		CResExtUtil::SetFileExtension(sOutput, RESEXT_GAMEDATABASE_PACKED);
	}
	else
	{
		sOutput = pszFilename;
		CResExtUtil::SetFileExtension(sOutput, RESEXT_GAMEDATABASE_PACKED);
	}
	pInterface->CheckOutFile(sOutput.c_str());

	std::string sLog;
	sLog = pszFilename;
	CResExtUtil::SetFileExtension(sLog, "log");
	pInterface->CheckOutFile(sLog.c_str());

	// the files that the step after the build writes
	std::string sPostBuildOutput;
	if(Parser.ReadString("General", "PostBuildOutput", sPostBuildOutput))
	{
		TStringTokens Files;
		TokenizeString(sPostBuildOutput.c_str(), Files, ";");
		for(uint32 nFile = 0; nFile < Files.size(); nFile++)
		{
			std::string sPath(szDrive);
			sPath += szDir;
			sPath += Files[nFile];
			_fullpath(szFullPath, sPath.c_str(), sizeof(szFullPath));

			CFileFind Find;
			BOOL bFound = Find.FindFile(szFullPath);
			while(bFound)
			{
				bFound = Find.FindNextFile();
				if(!Find.IsDirectory())
					pInterface->CheckOutFile(Find.GetFilePath());
			}
			Find.Close();
		}
	}

	bool bAnimTrees = false;
	std::string sPostBuildStep;
	if(Parser.ReadString("General", "PostBuildStep", sPostBuildStep))
	{
		char szAnimTreePacker[] = "AnimTreePacker";
		if(LTSubStrIEquals(sPostBuildStep.c_str(), szAnimTreePacker, sizeof(szAnimTreePacker) - 1))
			bAnimTrees = true;
	}

	char szCommandLine[1024];
	LTStrCpy(szCommandLine, szProgram, sizeof(szCommandLine));
	LTStrCat(szCommandLine, " -Log \"", sizeof(szCommandLine));
	const char* pszLog = sLog.c_str();
	LTStrCat(szCommandLine, pszLog, sizeof(szCommandLine));
	LTStrCat(szCommandLine, "\" -Pack -Silent \"", sizeof(szCommandLine));
	LTStrCat(szCommandLine, pszFilename, sizeof(szCommandLine));
	LTStrCat(szCommandLine, "\"", sizeof(szCommandLine));

	STARTUPINFO StartupInfo = { 0 };
	StartupInfo.cb = sizeof(StartupInfo);
	PROCESS_INFORMATION ProcessInfo = { 0 };
	bool bFailed = (CreateProcess(szProgram, szCommandLine, NULL, NULL, FALSE, 0, NULL, NULL, &StartupInfo, &ProcessInfo) == FALSE);
	if(bFailed)
	{
		CString sMessage;
		sMessage.Format("Failed to launch GDBEdit, \"%s %s\"", GDBEDIT_PROGRAM, szCommandLine);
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
			sMessage.Format("GDBEdit has exited with code '%d'.  ", nExitCode);
			switch(nExitCode)
			{
			case 0:
				sMessage += "The operation completed successfully.";
				bSuccess = true;
				break;
			case 1:
				sMessage += "The operation completed but there were errors in the records.";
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
			sMessage.Format("Failed to wait for GDBEdit. ERROR: %d", GetLastError());
			pInterface->LogError(sMessage);
			return false;
		}
		}
	}

	ReadLog(sLog.c_str(), pInterface);
	if(bAnimTrees)
		ReadAnimTreeLog(pInterface);

	return bSuccess;
}
