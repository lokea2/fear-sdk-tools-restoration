// The packer interface of the world processor: AssociatePacker (the DLL's only export) and the
// IPackerImpl implementation that publishes the options and dispatches to DoProcessing.
// FEAR version of the Jupiter PreProcPackerImpl.cpp (retail 0x10022700..0x10022C5E): no TdGuard,
// FEAR's option set, and AssociatePacker accepts only World00a / World00c files.

#include "bdefs.h"
#include "PreProcPackerImpl.h"
#include "IPackerUI.h"
#include "PackerProperty.h"
#include "PackerPropList.h"
#include "Processing.h"
#include "resourceextensions.h"
#include <string.h>

// PackerOutput.cpp
void SetPackerOutput(IPackerOutput* pOutput);

//several categories that the UI fields can go into
#define PROPTAB_COMMON		"Common"
#define PROPTAB_ADVANCED	"Advanced"

CPreProcPackerImpl g_GlobalPacker;

CPreProcPackerImpl::CPreProcPackerImpl()
{
}

CPreProcPackerImpl::~CPreProcPackerImpl()
{
}

// Called when a property is changed by the user. Creating only the object file implies objects only,
// and neither mode can split or optimize the geometry.
bool CPreProcPackerImpl::PropertyChanged(CPackerProperty* pProperty, CPackerPropList* pPropList, IPackerUI* pUI)
{
	bool bObjectsOnly		= pPropList->GetBool("ObjectsOnly");
	bool bCreateObjectFile	= pPropList->GetBool("CreateObjectFile");

	pPropList->EnableProperty("ObjectsOnly", !bCreateObjectFile);
	pPropList->EnableProperty("OptimizeVertices", !bObjectsOnly && !bCreateObjectFile);
	pPropList->EnableProperty("SplitMeshes", !(bObjectsOnly || bCreateObjectFile));

	return true;
}

// Called when the user has chosen to begin processing the level.
bool CPreProcPackerImpl::Process(const char* pszFilename, CPackerPropList* pPropList, IPackerOutput* pOutput)
{
	//the data structure
	CProcessorGlobs Globs;

	//setup the strucutre
	InitProcessOptions(&Globs, pszFilename);

	Globs.m_bCreateObjectFile			= pPropList->GetBool("CreateObjectFile", Globs.m_bCreateObjectFile);
	Globs.m_bSplitMeshes				= pPropList->GetBool("SplitMeshes", Globs.m_bSplitMeshes);
	Globs.m_bObjectsOnly				= pPropList->GetBool("ObjectsOnly", Globs.m_bObjectsOnly);
	Globs.m_bIgnoreHidden				= pPropList->GetBool("IgnoreHidden", Globs.m_bIgnoreHidden);
	Globs.m_bIgnoreFrozen				= pPropList->GetBool("IgnoreFrozen", Globs.m_bIgnoreFrozen);
	Globs.m_bOptimizeVertices			= pPropList->GetBool("OptimizeVertices", Globs.m_bOptimizeVertices);
	Globs.m_bSplitMeshes				= pPropList->GetBool("SplitMeshes", Globs.m_bSplitMeshes);
	Globs.m_bSaveRawNavMesh				= pPropList->GetBool("RawNavMesh", Globs.m_bSaveRawNavMesh);
	Globs.m_bCenterWorldAroundOrigin	= pPropList->GetBool("CenterWorld", Globs.m_bCenterWorldAroundOrigin);

	//an object file contains only the objects
	if(Globs.m_bCreateObjectFile)
		Globs.m_bObjectsOnly = true;

	SetPackerOutput(pOutput);

	return DoProcessing(pszFilename, &Globs);
}

//---------------------
// General Information

bool CPreProcPackerImpl::GetPackerName(char *pszBuffer, int nBufferSize)
{
	LTStrCpy(pszBuffer, "World Packer", nBufferSize);
	return true;
}

//---------------------
// User Interface

// Called by the application when it needs to retrieve a list
// of options that the user can set
bool CPreProcPackerImpl::RequestUserOptions(IPackerUI* pUI)
{
	//------------------------------------------------------------------
	//Common
	pUI->CreateProperty(CPackerInterfaceProperty("Process Settings", CPackerInterfaceProperty::TEXT_LEFT), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerInterfaceProperty("Separator", CPackerInterfaceProperty::SEPARATOR), PROPTAB_COMMON);

	pUI->CreateProperty(CPackerBoolProperty("ObjectsOnly", false, "Determines if only objects should be processed"), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerBoolProperty("IgnoreHidden", false, "If all hidden nodes should be ignored while processing"), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerBoolProperty("IgnoreFrozen", false, "If all frozen nodes should be ignored while processing"), PROPTAB_COMMON);
	pUI->CreateProperty(CPackerBoolProperty("OptimizeVertices", true, "Determines if the vertices of the level should be optimized. This speeds up runtime, but takes longer to process"), PROPTAB_COMMON);

	//------------------------------------------------------------------
	//Advanced
	pUI->CreateProperty(CPackerInterfaceProperty("Advanced", CPackerInterfaceProperty::TEXT_LEFT), PROPTAB_ADVANCED);
	pUI->CreateReference("Separator", PROPTAB_ADVANCED);

	pUI->CreateProperty(CPackerBoolProperty("RawNavMesh", false, "Determines if the NavMesh should not be processed and packed as raw data"), PROPTAB_ADVANCED);
	pUI->CreateProperty(CPackerBoolProperty("CenterWorld", true, "This will center the world around the origin in order to reduce numerical accuracy errors"), PROPTAB_ADVANCED);
	pUI->CreateProperty(CPackerBoolProperty("SplitMeshes", false, "Specifies whether or not the meshes in this level should be broken into separate resources for streaming"), PROPTAB_ADVANCED);
	pUI->CreateProperty(CPackerBoolProperty("CreateObjectFile", false, "Specifies whether or not the level should be packed or if just an external object file should be created"), PROPTAB_ADVANCED);

	return true;
}

//file used to associate this packer with the specified filename
extern "C"  //disable name mangling
{
	__declspec(dllexport) IPackerImpl* AssociatePacker(const char* pszFilename)
	{
		if(CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_UNCOMPRESSED) ||
		   CResExtUtil::IsFileOfType(pszFilename, RESEXT_WORLD_COMPRESSED))
		{
			return &g_GlobalPacker;
		}

		return NULL;
	}
}
