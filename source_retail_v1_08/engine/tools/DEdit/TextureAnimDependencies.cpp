// TextureAnimDependencies.cpp: creates the asset library file of the texture animations
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "dedit.h"
#include "textureanimdependencies.h"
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
#include "spriteeditdlg.h"

bool CreateTextureAnimationDependencies(const char* pszFilename)
{
	CAssetLibrarySource Library;

	//get all of the texture animations
	const char* pszExtension = RESEXT_TEXTUREANIM;
	CMoArray<CString> FileList;
	CFileUtils::GetAllFiles(GetProjectDirInfo().GetResourceRoot(), FileList, &pszExtension, 1);

	for(uint32 nCurrFile = 0; nCurrFile < FileList.GetSize(); nCurrFile++)
	{
		ILTInStream* pStream = OpenInFile(FileList[nCurrFile]);
		if(!pStream)
			continue;

		STextureAnim Anim;
		if(!LoadTextureAnim(pStream, Anim))
		{
			pStream->Release();
			continue;
		}

		CString sName = CFileUtils::GetRelativePath(FileList[nCurrFile]);

		//add all of the frames
		uint32 nNumFrames = Anim.m_Frames.size();
		for(uint32 nCurrFrame = 0; nCurrFrame < nNumFrames; nCurrFrame++)
		{
			if(!Anim.m_Frames[nCurrFrame].empty())
				Library.AddDependency(sName, Anim.m_Frames[nCurrFrame].c_str(), "Image Source", NULL, NULL, 1);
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
