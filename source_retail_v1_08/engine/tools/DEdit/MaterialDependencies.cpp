// MaterialDependencies.cpp: creates the asset library file of the materials
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "dedit.h"
#include "materialdependencies.h"
#include "edithelpers.h"
#include "projectdirinfo.h"
#include "fileutils.h"
#include "resourceextensions.h"
#include "assetlibrarysource.h"
#include "iltstream.h"
#include "streamsim_fear.h"
#include "ltanodebuilder.h"
#include "ltanodewriter.h"
#include "ltadefaultalloc.h"
#include "ltautil.h"
#include "packmaterial.h"
#include "materialinfomgr.h"
#include "materialinstanceparam.h"

bool CreateMaterialDependencies(const char* pszFilename)
{
	CAssetLibrarySource Library;

	//get all of the materials
	const char* pszExtension = RESEXT_MATERIAL;
	CMoArray<CString> FileList;
	CFileUtils::GetAllFiles(GetProjectDirInfo().GetResourceRoot(), FileList, &pszExtension, 1);

	CMaterialInfoMgr::GetSingleton().SetBasePath(GetProjectDirInfo().GetResourceRoot());

	for(uint32 nCurrFile = 0; nCurrFile < FileList.GetSize(); nCurrFile++)
	{
		CMaterialFile Material;

		ILTInStream* pStream = OpenInFile(FileList[nCurrFile]);
		if(!pStream)
			continue;

		if(!Material.Load(*pStream, CMaterialInfoMgr::GetSingleton()))
		{
			pStream->Release();
			continue;
		}

		CString sName = CFileUtils::GetRelativePath(FileList[nCurrFile]);

		//the shader of the material
		if(!LTStrEmpty(Material.GetMaterialName()))
			Library.AddDependency(sName, Material.GetMaterialName(), "Shader Source", NULL, NULL, 1);

		//and all of the textures that it uses
		for(uint32 nCurrParam = 0; nCurrParam < Material.GetNumInstanceParams(); nCurrParam++)
		{
			const CMaterialInstanceParam* pParam = Material.GetInstanceParam(nCurrParam);
			if(pParam && (pParam->GetType() == eMatParamType_Texture))
			{
				const CMaterialInstanceParam_Texture* pTexture = (const CMaterialInstanceParam_Texture*)pParam;
				if(!LTStrEmpty(pTexture->GetFilename()))
				{
					if(CResExtUtil::IsFileOfType(pTexture->GetFilename(), RESEXT_VIDEO_BINK))
						Library.AddDependency(sName, pTexture->GetFilename(), "Video Source", pTexture->GetName(), NULL, 1);
					else
						Library.AddDependency(sName, pTexture->GetFilename(), "Image Source", pTexture->GetName(), NULL, 1);
				}
			}
		}

		pStream->Release();
	}

	//and write out the library
	CLTADefaultAlloc	Allocator;
	CLTANodeBuilder		Builder(&Allocator);
	Library.ExportLTAData(Builder);

	CLTANode* pRoot = Builder.DetachHead();
	if(!CLTANodeWriter::SaveNode(pRoot, pszFilename, CLTAUtil::IsFileCompressed(pszFilename)))
		return false;

	return true;
}
