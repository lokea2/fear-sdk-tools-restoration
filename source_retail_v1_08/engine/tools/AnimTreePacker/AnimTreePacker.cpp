// AnimTreePacker: packs the animation trees of the game database.
#include "stdafx.h"
#include "AnimDatabaseMgr.h"
#include "AnimTreeProcessor.h"
#include "AnimTreeDecisionTree.h"
#include "AnimTreeWriter.h"
#include "AnimTreePackerErrorLog.h"
#include "ltstrutils.h"

struct PACKER_ARGS
{
	std::string	strExeDirectory;
	std::string	strLibrary;
	std::string	strInput;
	std::string	strGameDirectory;
};

// Leaves the directory with the slash at the end
void StripFilename(std::string& strPath)
{
	uint32 iSlash = strPath.find_last_of('/');
	if (iSlash == -1)
		iSlash = strPath.find_last_of('\\');
	strPath.erase(iSlash + 1, strPath.length() - iSlash);
}

void ParseArgs(int argc, char* argv[], PACKER_ARGS* pArgs)
{
	if (!pArgs)
		return;

	pArgs->strExeDirectory = argv[0];
	StripFilename(pArgs->strExeDirectory);

	for (int iArg = 1; iArg < argc - 1; ++iArg)
	{
		if (LTStrIEquals(argv[iArg], "-lib"))
		{
			pArgs->strLibrary = argv[iArg + 1];
		}
		else if (LTStrIEquals(argv[iArg], "-input"))
		{
			pArgs->strInput = argv[iArg + 1];
		}
		else if (LTStrIEquals(argv[iArg], "-gamedir"))
		{
			pArgs->strGameDirectory = argv[iArg + 1];

			// "C:\Game\" leaves a quote at the end.
			uint32 iLast = pArgs->strGameDirectory.length() - 1;
			if (pArgs->strGameDirectory[iLast] == '\"')
				pArgs->strGameDirectory.erase(iLast, 1);
			pArgs->strGameDirectory += '\\';
		}
	}
}

int main(int argc, char* argv[])
{
	uint32 nStartTime = ::GetTickCount();

	PACKER_ARGS Args;
	ParseArgs(argc, argv, &Args);

	CAnimTreePackerErrorLog ErrorLog;
	ErrorLog.Init(Args.strExeDirectory.c_str());

	if (Args.strLibrary.empty())
	{
		ErrorLog.Error("ERROR: Missing required argument: -lib. Exiting.");
		ErrorLog.Error("Usage: AnimTreePacker -lib <GameDatabase.dll> -input <.Gamdb00p file> -gamedir <path>\n");
		return 1;
	}
	if (Args.strInput.empty())
	{
		ErrorLog.Error("ERROR: Missing required argument: -input. Exiting.");
		ErrorLog.Error("Usage: AnimTreePacker -lib <GameDatabase.dll> -input <.Gamdb00p file> -gamedir <path>\n");
		return 1;
	}
	if (Args.strGameDirectory.empty())
	{
		ErrorLog.Error("ERROR: Missing required argument: -gamedir. Exiting.");
		ErrorLog.Error("Usage: AnimTreePacker -lib <GameDatabase.dll> -input <.Gamdb00p file> -gamedir <path>\n");
		return 1;
	}

	if (!LoadDatabaseInterface(Args.strLibrary.c_str()))
	{
		std::string strError = "ERROR: Failed to load ";
		strError += Args.strLibrary;
		strError += ". Exiting.\n";
		ErrorLog.Error(strError.c_str());
		return 1;
	}

	if (!CAnimDatabaseMgr::Instance().Init(Args.strInput.c_str(), Args.strGameDirectory.c_str()))
	{
		ErrorLog.Error("ERROR: Failed to read animation database.\n");
		return 1;
	}

	StripFilename(Args.strInput);

	std::string strOutput;
	CAnimTreeProcessor Processor;
	CAnimTreeDecisionTree DecisionTree;
	CAnimTreeWriter Writer;

	uint32 cAnimTrees = g_pAnimDatabaseMgr->GetNumAnimTrees();
	for (uint32 iAnimTree = 0; iAnimTree < cAnimTrees; ++iAnimTree)
	{
		Processor.Init();
		Processor.ProcessAnimTree(iAnimTree);

		DecisionTree.Init();
		if (DecisionTree.BuildTree(&Processor))
		{
			strOutput = Args.strInput;
			strOutput += "AnimTrees\\";
			Writer.WriteAnimTree(strOutput.c_str(), iAnimTree, &Processor, &DecisionTree);
		}

		DecisionTree.Term();
		Processor.Term();
	}

	FreeDatabaseInterface();

	uint32 nEndTime = ::GetTickCount();

	if (ErrorLog.HasErrors())
		return 1;
	return 0;
}
