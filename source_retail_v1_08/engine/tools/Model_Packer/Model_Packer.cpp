#include "bdefs.h"
#include "model.h"
#include "ltaModel.h"
#include "IPackerImpl.h"
#include "IPackerUI.h"
#include "IPackerOutput.h"
#include "PackerProperty.h"
#include "PackerPropList.h"
#include "Processing.h"
#include "resourceextensions.h"
#include "streamsim_fear.h"
#include "iltoutconverter.h"
#include <string>

class CProjectDirInfo
{
public:
	CProjectDirInfo();
	~CProjectDirInfo();
	bool LoadProjectFile(const char* pszProjectFile);
	bool MakeRelativePath(const char* pszSrc, char* pszDest, uint32 nDestLen) const;
	bool GetPlatformPath(const char* pszPlatform, const char* pszPath, char* pszDest, uint32 nDestLen) const;
	void GetXenonPath(const char* pszPath, char* pszDest, uint32 nDestLen) const;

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

void SetPackerOutput(IPackerOutput* pOutput);
bool CheckFileWriteable(const char* pszFilename);
bool LocateProject(const char* pszFilename, CProjectDirInfo& Project, bool bUseProject00);
ILTOutConverter* CreateOutConverter(const char* pszPlatform, ILTOutStream* pStream);
class C_LTB_D3D_File
{
public:
	C_LTB_D3D_File();
	~C_LTB_D3D_File();

	bool ExportD3DFile(const char* pszRelFile, const char* pszOutFile, const char* pszPlatform, ILTOutConverter* pOutFile, Model* pModel, uint32 nCacheSize, int32 eAnimCompression, bool bSplitMeshes, bool bReportNonManifold, bool bEmbedChildModels);
};

class CModelPackerImpl : public IPackerImpl
{
public:
	CModelPackerImpl() {}
	virtual ~CModelPackerImpl() {}

	virtual bool GetPackerName(char* pszBuffer, int nBufferSize);
	virtual bool RequestUserOptions(IPackerUI* pUI);
	virtual bool PropertyChanged(CPackerProperty* pProperty, CPackerPropList* pPropList, IPackerUI* pUI);
	virtual bool Process(const char* pszFilename, CPackerPropList* pPropList, IPackerOutput* pOutput);
};

static CModelPackerImpl g_Packer;

extern "C" __declspec(dllexport) IPackerImpl* AssociatePacker(const char* pszFilename)
{
	if (CResExtUtil::IsFileOfType(pszFilename, RESEXT_MODEL_UNCOMPRESSED) ||
		CResExtUtil::IsFileOfType(pszFilename, RESEXT_MODEL_COMPRESSED))
		return &g_Packer;

	return NULL;
}

bool CModelPackerImpl::GetPackerName(char* pszBuffer, int nBufferSize)
{
	LTStrCpy(pszBuffer, "Model Packer", nBufferSize);
	return true;
}

bool CModelPackerImpl::RequestUserOptions(IPackerUI* pUI)
{
	pUI->CreateProperty(CPackerInterfaceProperty("Model Settings", CPackerInterfaceProperty::TEXT_LEFT), "Common");
	pUI->CreateProperty(CPackerInterfaceProperty("Separator", CPackerInterfaceProperty::SEPARATOR), "Common");

	pUI->CreateProperty(CPackerInterfaceProperty("Advanced Settings", CPackerInterfaceProperty::TEXT_LEFT), "Advanced");
	pUI->CreateReference("Separator", "Advanced");

	pUI->CreateProperty(CPackerBoolProperty("SplitMeshes", false, "Indicates whether or not the meshes associated with this model resource should be written to a separate mesh resource"), "Advanced");
	pUI->CreateProperty(CPackerBoolProperty("ReportNonManifold", false, "Indicates whether or not the positions of the edges that are determined to be non-manifold should be listed out"), "Advanced");
	pUI->CreateProperty(CPackerBoolProperty("EmbedChildModels", true, "Indicates whether or not child models designated as being embedded should have their animations placed within this model."), "Advanced");

	return true;
}

bool CModelPackerImpl::PropertyChanged(CPackerProperty* pProperty, CPackerPropList* pPropList, IPackerUI* pUI)
{
	return true;
}

bool CModelPackerImpl::Process(const char* pszFilename, CPackerPropList* pPropList, IPackerOutput* pOutput)
{
	bool bSplitMeshes = pPropList->GetBool("SplitMeshes", false);
	bool bReportNonManifold = pPropList->GetBool("ReportNonManifold", false);
	bool bEmbedChildModels = pPropList->GetBool("EmbedChildModels", true);

	SetPackerOutput(pOutput);
	ActivateTask("Packing Model");
	ReportMessage("Processing model '%s'", pszFilename);

	CProjectDirInfo Project;
	if (!LocateProject(pszFilename, Project, true))
	{
		ReportError("Unable to load project file for resource '%s'", pszFilename);
		return false;
	}

	char szRelPath[MAX_PATH];
	Project.MakeRelativePath(pszFilename, szRelPath, LTARRAYSIZE(szRelPath));
	CResExtUtil::SetFileExtension(szRelPath, LTARRAYSIZE(szRelPath), RESEXT_MODEL_PACKED);

	char szOutFile[MAX_PATH];
	Project.GetPlatformPath("PC", szRelPath, szOutFile, LTARRAYSIZE(szOutFile));

	Model* pNewModel = ltaModelLoad(pszFilename, true);
	if (!pNewModel)
	{
		ReportError("Unable to load the model '%s'. Failed packing.", pszFilename);
		return false;
	}

	if (!CheckFileWriteable(szOutFile))
	{
		ReportError("Unable to open file %s for writing", szOutFile);
		delete pNewModel;
		return false;
	}

	ILTOutStream* pOutStream = OpenOutFile(szOutFile);
	if (!pOutStream)
	{
		ReportError("Unable to open destination file for writing '%s'. Failed packing.", szOutFile);
		delete pNewModel;
		return false;
	}

	ILTOutConverter* pOutConverter = CreateOutConverter("PC", pOutStream);
	if (!pOutConverter)
	{
		ReportError("Unable to create conversion stream for file '%s'. Failed packing.", szOutFile);
		LTSafeRelease(pOutStream);
		delete pNewModel;
		return false;
	}

	int32 eCompressionType = pNewModel->m_CompressionType;
	if (eCompressionType >= 4)
	{
		ReportWarning("Invalid compression type specified, defaulting to using compressed rotations.");
		eCompressionType = 2;
	}

	C_LTB_D3D_File Exporter;
	if (!Exporter.ExportD3DFile(szRelPath, szOutFile, "PC", pOutConverter, pNewModel, 24, eCompressionType, bSplitMeshes, bReportNonManifold, bEmbedChildModels))
	{
		ReportError("Error exporting file '%s'", szOutFile);
		LTSafeRelease(pOutConverter);
		delete pNewModel;
		return false;
	}

	LTSafeRelease(pOutConverter);
	delete pNewModel;
	return true;
}
