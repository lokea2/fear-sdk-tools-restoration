// Filename and implementation class name inferred from the DLL name.
#include "stdafx.h"
#include "SpellEdLTA.h"
#include "SpellEdPacker.h"
#include <string>
#include "resourceextensions.h"
#include "IPackerImpl.h"
#include "IPackerUI.h"
#include "PackerProperty.h"
#include "PackerOutput.h"

// Layout shared with the existing ProjectDirInfo object.
class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();
	bool LoadProjectFile(const char* pszProjectFile);
	bool MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const;
	bool GetPlatformPath(const char* pszPlatform, const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetXenonPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;

private:
	void BuildProjectPath(const char* pszBaseDir, const char* pszPath, bool bDirectory, std::string& sResult) const;

public:
	std::string m_sGame;
	std::string m_sProjectFileDir;
	std::string m_sResourceRoot;
	std::string m_sToolsRoot;
	std::string m_sPCDir;
	std::string m_sXenonDir;
	std::string m_sClientFx;
	std::string m_sGameServer;
	std::string m_sGameDatabase;
	std::string m_sSourceControlProvider;
	std::string m_sSourceControlDatabase;
	std::string m_sPCBinary;
	std::string m_sPCWorking;
	std::string m_sXenonBinary;
	std::string m_sXenonWorking;
};

bool LocateProject(const char* pszFilename, CProjectDirInfo& Project, bool bUseProject00);

class CFxPackerImpl : public IPackerImpl
{
public:
	virtual bool GetPackerName(char* pszBuffer, int nBufferSize);
	virtual bool RequestUserOptions(IPackerUI* pUI);
	virtual bool PropertyChanged(CPackerProperty* pProperty, CPackerPropList* pProps, IPackerUI* pUI);
	virtual bool Process(const char* pszFilename, CPackerPropList* pProps, IPackerOutput* pOutput);
};

static CFxPackerImpl g_Packer;

bool CFxPackerImpl::GetPackerName(char* pszBuffer, int nBufferSize)
{
	LTStrCpy(pszBuffer, "Fx Packer", nBufferSize);
	return true;
}

bool CFxPackerImpl::RequestUserOptions(IPackerUI* pUI)
{
	pUI->CreateProperty(CPackerInterfaceProperty("Fx Settings", CPackerInterfaceProperty::TEXT_LEFT, NULL), "Common");
	pUI->CreateProperty(CPackerInterfaceProperty("Separator", CPackerInterfaceProperty::SEPARATOR, NULL), "Common");
	return true;
}

bool CFxPackerImpl::PropertyChanged(CPackerProperty*, CPackerPropList*, IPackerUI*)
{
	return true;
}

extern "C" __declspec(dllexport) IPackerImpl* AssociatePacker(const char* pszFilename)
{
	if (CResExtUtil::IsFileOfType(pszFilename, RESEXT_EFFECT_UNCOMPRESSED) ||
		CResExtUtil::IsFileOfType(pszFilename, RESEXT_EFFECT_COMPRESSED))
		return &g_Packer;

	return NULL;
}

bool CFxPackerImpl::Process(const char* pszFilename, CPackerPropList*, IPackerOutput* pOutput)
{
	SetPackerOutput(pOutput);
	ActivateTask("Packing Fx");
	ReportMessage("Processing Fx '%s'", pszFilename);

	CProjectDirInfo Project;
	if (!LocateProject(pszFilename, Project, true))
	{
		ReportError("Unable to locate project locator file for '%s'", pszFilename);
		return false;
	}

	const char* pszClientFX = Project.m_sClientFx.c_str();
	ReportMessage("Loading ClientFX module: %s", pszClientFX);

	CFxMgr FxMgr;
	if (!FxMgr.Init(pszClientFX))
	{
		ReportError("Unable to load in ClientFX file '%s'", pszClientFX);
		return false;
	}

	CSpellMgr SpellMgr;
	ReportMessage("Loading Effect file: %s", pszFilename);
	CString sError;
	if (!LoadEffectFile(pszFilename, SpellMgr, FxMgr, NULL, NULL, sError))
	{
		ReportError("Error loading Effect file '%s': %s", pszFilename, (const char*)sError);
		return false;
	}

	std::string sOutput(pszFilename);
	CResExtUtil::SetFileExtension(sOutput, RESEXT_EFFECT_PACKED);
	if (!CheckFileWriteable(sOutput.c_str()))
	{
		ReportError("Unable to open file %s for writing", sOutput.c_str());
		return false;
	}

	ReportMessage("Packing Effect file: %s", sOutput.c_str());
	if (!PackEffectFile(sOutput.c_str(), SpellMgr, FxMgr))
	{
		ReportError("Error packing file '%s' to destination file '%s'", pszFilename, sOutput.c_str());
		return false;
	}
	FxMgr.Term();
	return true;
}
