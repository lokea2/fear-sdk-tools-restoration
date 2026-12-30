//------------------------------------------------------------------
//
// BuildStreamingTree.cpp - builds the world streaming data for the packer and removes the
// editor-only streaming objects from the region.
//
// FEAR WorldPacker 0x10009D70..0x1000A936. The file and class names are ours.
//
//------------------------------------------------------------------

#include "bdefs.h"
#include "processing.h"
#include "preworld.h"
#include "editregion.h"
#include "streamingbuilder.h"
#include "streamingregion.h"
#include "resourceextensions.h"
#include "PackMaterial.h"
#include "MaterialInstanceParam.h"
#include "iltinstream.h"
#include <vector>
#include <string>
#include <time.h>

ILTInStream* OpenInFile(const char* pszFilename);

// PackerOutput.cpp: a packer task, reports its time when it ends
class CPackerTask
{
public:
	CPackerTask(const char* pszName, bool bSetTask = true);
	~CPackerTask();

private:
	std::string m_sName;
	clock_t m_nStartTime;
};

//the identifier and version of a texture animation file
#define TEXTUREANIM_FILE_ID			0x4154544C		//'LTTA'
#define TEXTUREANIM_FILE_VERSION	1

//the contents of a texture animation file that the streaming needs: the frame textures
struct STextureAnim
{
	uint32						m_nFlags;
	std::vector<std::string>	m_Frames;
};

//loads the texture list of a texture animation file
bool LoadTextureAnim(ILTInStream* pStream, STextureAnim& Anim)
{
	Anim.m_nFlags = 1;
	Anim.m_Frames.clear();

	//an empty file is an empty animation
	if(pStream->GetLen() > 0)
	{
		uint32 nFileID, nVersion;
		pStream->Read(&nFileID, sizeof(nFileID));
		pStream->Read(&nVersion, sizeof(nVersion));
		if(nFileID != TEXTUREANIM_FILE_ID)
			return false;
		if(nVersion != TEXTUREANIM_FILE_VERSION)
			return false;

		uint32 nStringTableSize, nNumFrames;
		pStream->Read(&Anim.m_nFlags, sizeof(Anim.m_nFlags));
		pStream->Read(&nStringTableSize, sizeof(nStringTableSize));
		pStream->Read(&nNumFrames, sizeof(nNumFrames));

		char* pszStringTable = new char[nStringTableSize];
		if(!pszStringTable)
			return false;
		pStream->Read(pszStringTable, nStringTableSize);

		Anim.m_Frames.reserve(nNumFrames);
		for(uint32 nCurrFrame = 0; nCurrFrame < nNumFrames; nCurrFrame++)
		{
			uint32 nOffset = 0;
			pStream->Read(&nOffset, sizeof(nOffset));
			Anim.m_Frames.push_back(std::string(&pszStringTable[nOffset]));
		}

		delete [] pszStringTable;
	}

	return true;
}

//the resource source of the packer: reports go to the packer output, resources are files of the project
class CPackerStreamingSource :
	public IStreamingResourceSource
{
public:

	CPackerStreamingSource() :
		m_nErrors(0),
		m_nWarnings(0)
	{
	}

	virtual void Report(int32 nSeverity, const char* pszName, uint32 nSourceID, const char* pszMessage)
	{
		if(!pszName || !pszName[0])
			pszName = "Global";

		switch(nSeverity)
		{
		case 1:
			ReportWarning("%s:%s", pszName, pszMessage);
			m_nWarnings++;
			break;
		case 2:
		case 3:
			ReportError("%s:%s", pszName, pszMessage);
			m_nErrors++;
			break;
		default:
			ReportMessage("%s:%s", pszName, pszMessage);
			break;
		}
	}

	virtual void GetDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies);

	virtual bool GetFullPath(const char* pszResource, std::string& sPath)
	{
		sPath = g_pGlobs->m_ProjectDir;
		sPath += '\\';
		sPath += pszResource;
		return true;
	}

	virtual bool GetSurfaceType(const char* pszResource, uint32& nSurface);

	uint32	m_nErrors;
	uint32	m_nWarnings;
};

void CPackerStreamingSource::GetDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies)
{
	std::string* pDependency;
	if(pszResource)
	{
		const int32 nMatExt = CResExtUtil::GetExtensionIndex(pszResource);
		if(nMatExt >= 0 ? LTStrIEquals(pszResource + nMatExt, RESEXT_MATERIAL) : false)
		{
			//the textures of the material
			CMaterialFile* pMaterial = CPackMaterialMgr::GetSingleton().GetMaterial(pszResource);
			if(pMaterial)
			{
				for(uint32 nCurrParam = 0; nCurrParam < pMaterial->GetNumInstanceParams(); nCurrParam++)
				{
					const CMaterialInstanceParam* pParam = pMaterial->GetInstanceParam(nCurrParam);
					if(pParam->GetType() == eMatParamType_Texture)
					{
						const char* pszTexture = ((const CMaterialInstanceParam_Texture*)pParam)->GetFilename();
						if(pszTexture)
						{
							pDependency = new std::string(pszTexture);
							if(pDependency)
								Dependencies.Add(pDependency);
						}
					}
				}
			}
		}
		else
		{
			const int32 nAnimExt = CResExtUtil::GetExtensionIndex(pszResource);
			if(!(nAnimExt >= 0 ? LTStrIEquals(pszResource + nAnimExt, RESEXT_TEXTUREANIM) : false))
				return;
			//the frames of the texture animation
			char pszFilename[MAX_PATH + 1];
			LTSNPrintF(pszFilename, LTARRAYSIZE(pszFilename), "%s\\%s", g_pGlobs->m_ProjectDir, pszResource);

			ILTInStream* pStream = OpenInFile(pszFilename);
			if(pStream)
			{
				STextureAnim Anim;
				if(LoadTextureAnim(pStream, Anim))
				{
					for(std::vector<std::string>::iterator it = Anim.m_Frames.begin(); it != Anim.m_Frames.end(); it++)
					{
						pDependency = new std::string(it->c_str());
						if(pDependency)
							Dependencies.Add(pDependency);
					}
				}

				pStream->Release();
			}
		}
	}
}

bool CPackerStreamingSource::GetSurfaceType(const char* pszResource, uint32& nSurface)
{
	//the surface type is the SurfaceFlags parameter of a material
	if(CResExtUtil::IsFileOfType(pszResource, RESEXT_MATERIAL))
	{
		CMaterialFile* pMaterial = CPackMaterialMgr::GetSingleton().GetMaterial(pszResource);
		if(pMaterial)
		{
			for(uint32 nCurrParam = 0; nCurrParam < pMaterial->GetNumInstanceParams(); nCurrParam++)
			{
				const CMaterialInstanceParam* pParam = pMaterial->GetInstanceParam(nCurrParam);
				if(!pParam)
					continue;

				if(LTStrIEquals(pParam->GetName(), "SurfaceFlags") && (pParam->GetType() == eMatParamType_Int))
				{
					nSurface = ((const CMaterialInstanceParam_Int*)pParam)->GetValue();
					return true;
				}
			}
		}
	}

	return false;
}


void RemoveEditorObjects(CEditRegion* pRegion)
{
	CStreamingBuilder Builder;
	Builder.RemoveStreamingObjects(*pRegion, *pRegion->GetRootNode());
}

bool BuildStreamingTree(const char* pszRelativePath, CPreMainWorld* pWorld, CEditRegion* pRegion, HCLASSMODULE hClassModule)
{
	ActivateTask("World Streaming");
	CPackerTask Task("Creating World Streaming");

	if(!pWorld || !pRegion || !hClassModule)
		return false;

	delete pWorld->m_pStreamingTree;

	CPackerStreamingSource Source;
	CStreamingBuilder Builder;
	pWorld->m_pStreamingTree = Builder.Build(pRegion->GetRootNode(), false, pszRelativePath,
		hClassModule, pWorld->m_pSectorTree, pWorld->m_vWorldOffset, Source);

	ReportMessage("Streaming Errors: %d", Source.m_nErrors);
	ReportMessage("Streaming Warnings: %d", Source.m_nWarnings);

	if(!pWorld->m_pStreamingTree)
		return false;

	return true;
}
