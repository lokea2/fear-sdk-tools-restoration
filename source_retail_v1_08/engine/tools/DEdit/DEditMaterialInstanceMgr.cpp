// Owns the material instances that are created by the editor.
#include "bdefs.h"
#include "dedit.h"
#include "edithelpers.h"
#include "deditmaterialinstancemgr.h"
#include "materialinstanceparam.h"
#include "materialinfo.h"
#include "materialinfomgr.h"
#include "resourceextensions.h"
#include "spriteeditdlg.h"
#include "ltstrutils.h"
#include <algorithm>

extern ILTInStream* OpenInFile(const char* pszFilename);

//used to sort the textures by their layer
static bool CompareTextureLayers(const CMaterialInstanceParam_Texture* pParam1, const CMaterialInstanceParam_Texture* pParam2)
{
	if(!pParam1)
		return false;
	if(!pParam2)
		return true;
	return (pParam1->GetTextureLayer() < pParam2->GetTextureLayer()) ? true : false;
}

//finds the file with the picture of a texture. This is the first frame of an animation, and a picture with the same
//name for a video
DFileIdent* FindTextureFile(const char* pszTexture)
{
	if(!pszTexture)
		return NULL;

	DFileIdent* pIdent = NULL;
	if(CResExtUtil::IsFileOfType(pszTexture, "TxAnm00"))
	{
		uint32 nFrameRate;
		std::vector<std::string> Frames;
		if(LoadTextureAnim(pszTexture, nFrameRate, Frames) && !Frames.empty())
			dfm_GetFileIdentifier(GetFileMgr(), Frames[0].c_str(), &pIdent);
	}
	else if(CResExtUtil::IsFileOfType(pszTexture, "bik"))
	{
		char szPicture[MAX_PATH];
		LTStrCpy(szPicture, pszTexture, LTARRAYSIZE(szPicture));
		CResExtUtil::SetFileExtension(szPicture, LTARRAYSIZE(szPicture), "dds");
		dfm_GetFileIdentifier(GetFileMgr(), szPicture, &pIdent);
	}
	else
	{
		dfm_GetFileIdentifier(GetFileMgr(), pszTexture, &pIdent);
	}
	return pIdent;
}

//---------------------------------------------------------------------------
// CDEditMaterialInstance

bool CDEditMaterialInstance::STexturePass::Init(uint32 nTextures)
{
	delete [] ppTextures;
	ppTextures = NULL;
	nNumTextures = 0;

	ppTextures = new DFileIdent* [nTextures];
	if(!ppTextures)
		return false;

	ppParams = new const CMaterialInstanceParam_Texture* [nTextures];
	if(!ppParams)
	{
		delete [] ppTextures;
		ppTextures = NULL;
		return false;
	}

	memset(ppTextures, 0, sizeof(ppTextures[0]) * nTextures);
	memset(ppParams, 0, sizeof(ppParams[0]) * nTextures);
	nNumTextures = nTextures;
	return true;
}

CDEditMaterialInstance::CDEditMaterialInstance() :
	m_fDefaultWidth(100.0f),
	m_fDefaultHeight(100.0f),
	m_pPreviewParam(NULL),
	m_pPreviewTexture(NULL),
	m_pTexturePasses(NULL),
	m_nTexturePasses(0),
	m_pFileIdent(NULL)
{
}

CDEditMaterialInstance::~CDEditMaterialInstance()
{
	ReleaseFileIdent();
	FreeTexturePasses();
}

void CDEditMaterialInstance::ReleaseFileIdent()
{
	if(m_pFileIdent && (m_pFileIdent->m_pUser == this))
	{
		m_pFileIdent->m_pUser = NULL;
		m_pFileIdent->m_UserType = DFileIdent::USER_NONE;
	}
	m_pFileIdent = NULL;
}

void CDEditMaterialInstance::SetFileIdent(DFileIdent* pIdent)
{
	ReleaseFileIdent();
	if(pIdent)
	{
		pIdent->m_pUser = this;
		pIdent->m_UserType = DFileIdent::USER_MATERIAL;
	}
	m_pFileIdent = pIdent;
}

void CDEditMaterialInstance::FreeTexturePasses()
{
	delete [] m_pTexturePasses;
	m_pTexturePasses = NULL;
	m_nTexturePasses = 0;
	m_pPreviewParam = NULL;
	m_pPreviewTexture = NULL;
}

bool CDEditMaterialInstance::BuildTexturePasses()
{
	FreeTexturePasses();

	const CMaterialInfo* pInfo = GetMaterialInfo();
	if(!pInfo)
		return true;

	m_pTexturePasses = new STexturePass [pInfo->GetNumTextureMaps()];
	m_nTexturePasses = pInfo->GetNumTextureMaps();
	if(!m_pTexturePasses)
	{
		FreeTexturePasses();
		return false;
	}

	uint32 nPass;
	for(nPass = 0; nPass < pInfo->GetNumTextureMaps(); nPass++)
	{
		if(!m_pTexturePasses[nPass].Init(pInfo->GetNumTexturesUsingMap(nPass)))
		{
			FreeTexturePasses();
			return false;
		}
	}

	//put each texture into the first free place of its mapping
	for(uint32 nParam = 0; nParam < GetNumInstanceParams(); nParam++)
	{
		const CMaterialInstanceParam* pParam = GetInstanceParam(nParam);
		if(!pParam || (pParam->GetType() != eMatParamType_Texture))
			continue;

		const CMaterialInstanceParam_Texture* pTexture = (const CMaterialInstanceParam_Texture*)pParam;
		for(uint32 nTexture = 0; nTexture < m_pTexturePasses[pTexture->GetMapping()].nNumTextures; nTexture++)
		{
			if(!m_pTexturePasses[pTexture->GetMapping()].ppParams[nTexture])
			{
				m_pTexturePasses[pTexture->GetMapping()].ppParams[nTexture] = pTexture;
				break;
			}
		}

		if(!m_pPreviewParam || pTexture->IsPreviewTexture())
			m_pPreviewParam = pTexture;
	}

	for(nPass = 0; nPass < pInfo->GetNumTextureMaps(); nPass++)
	{
		STexturePass& Pass = m_pTexturePasses[nPass];
		std::sort(Pass.ppParams, Pass.ppParams + Pass.nNumTextures, CompareTextureLayers);
	}

	return true;
}

bool CDEditMaterialInstance::UpdateTextures()
{
	for(uint32 nPass = 0; nPass < m_nTexturePasses; nPass++)
	{
		STexturePass& Pass = m_pTexturePasses[nPass];
		for(uint32 nTexture = 0; nTexture < Pass.nNumTextures; nTexture++)
		{
			Pass.ppTextures[nTexture] = NULL;
			if(Pass.ppParams[nTexture])
				Pass.ppTextures[nTexture] = FindTextureFile(Pass.ppParams[nTexture]->GetFilename());
		}
	}

	for(uint32 nParam = 0; nParam < GetNumInstanceParams(); nParam++)
	{
		const CMaterialInstanceParam* pParam = GetInstanceParam(nParam);
		if(pParam->GetType() == eMatParamType_Float)
		{
			if(LTStrIEquals(pParam->GetName(), "DefaultWidth"))
			{
				const CMaterialInstanceParam_Float* pFloat = (const CMaterialInstanceParam_Float*)pParam;
				m_fDefaultWidth = pFloat->m_fValue;
			}
			else if(LTStrIEquals(pParam->GetName(), "DefaultHeight"))
			{
				const CMaterialInstanceParam_Float* pFloat = (const CMaterialInstanceParam_Float*)pParam;
				m_fDefaultHeight = pFloat->m_fValue;
			}
		}
	}

	if(m_pPreviewParam)
		m_pPreviewTexture = FindTextureFile(m_pPreviewParam->GetFilename());
	else
		m_pPreviewTexture = NULL;

	return true;
}

uint32 CDEditMaterialInstance::GetNumPasses() const
{
	return m_nTexturePasses;
}

uint32 CDEditMaterialInstance::GetNumTextures(uint32 nPass) const
{
	if(nPass >= m_nTexturePasses)
		return 0;
	return m_pTexturePasses[nPass].nNumTextures;
}

DFileIdent* CDEditMaterialInstance::GetPreviewTexture() const
{
	return m_pPreviewTexture;
}

DFileIdent* CDEditMaterialInstance::GetTexture(uint32 nPass, uint32 nTexture) const
{
	if(nPass >= m_nTexturePasses)
		return NULL;
	const STexturePass& Pass = m_pTexturePasses[nPass];
	if(nTexture >= Pass.nNumTextures)
		return NULL;
	return Pass.ppTextures[nTexture];
}

//---------------------------------------------------------------------------
// CDEditMaterialInstanceMgr

CDEditMaterialInstanceMgr CDEditMaterialInstanceMgr::s_Singleton;

CDEditMaterialInstanceMgr& CDEditMaterialInstanceMgr::GetSingleton()
{
	return s_Singleton;
}

CDEditMaterialInstanceMgr::~CDEditMaterialInstanceMgr()
{
	Term();
}

bool CDEditMaterialInstanceMgr::Init(const char* pszBasePath)
{
	Term();
	CMaterialInfoMgr::GetSingleton().SetBasePath(pszBasePath);
	return true;
}

void CDEditMaterialInstanceMgr::Term()
{
	for(TInstanceList::iterator it = m_Instances.begin(); it != m_Instances.end(); it++)
	{
		delete *it;
	}
	m_Instances.clear();

	CMaterialInfoMgr::GetSingleton().Free();
}

CMaterialInfoMgr& CDEditMaterialInstanceMgr::GetMaterialInfoMgr()
{
	return CMaterialInfoMgr::GetSingleton();
}

void CDEditMaterialInstanceMgr::DestroyMaterialInstance(CDEditMaterialInstance* pInstance)
{
	TInstanceList::iterator it = std::find(m_Instances.begin(), m_Instances.end(), pInstance);
	if(it != m_Instances.end())
	{
		m_Instances.erase(it);
		delete pInstance;
	}
	else
	{
#line 123
		LTERROR("Error: Found material instance not in the material instance manager");
	}
}

CDEditMaterialInstance* CDEditMaterialInstanceMgr::GetMaterialInstance(DFileIdent* pIdent)
{
	if(!pIdent)
		return NULL;

	//see if it is loaded already
	if(pIdent->m_UserType == DFileIdent::USER_MATERIAL)
		return (CDEditMaterialInstance*)pIdent->m_pUser;

	ILTInStream* pStream = OpenInFile(dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename));
	if(!pStream)
	{
		//don't try this again
		pIdent->m_UserType = DFileIdent::USER_MATERIAL;
		pIdent->m_pUser = NULL;
		return NULL;
	}

	CDEditMaterialInstance* pInstance = new CDEditMaterialInstance;
	if(!pInstance)
	{
		pStream->Release();
		return NULL;
	}

	if(!pInstance->Load(*pStream, CMaterialInfoMgr::GetSingleton()))
	{
		LTSafeRelease(pStream);
		delete pInstance;
		return NULL;
	}
	LTSafeRelease(pStream);

	if(!pInstance->BuildTexturePasses())
	{
		delete pInstance;
		return NULL;
	}

	pInstance->SetFileIdent(pIdent);
	m_Instances.push_back(pInstance);
	pInstance->UpdateTextures();
	return pInstance;
}

CDEditMaterialInstance* CDEditMaterialInstanceMgr::GetMaterialInstance(const char* pszFilename)
{
	DFileIdent* pIdent = NULL;
	dfm_GetFileIdentifier(GetFileMgr(), pszFilename, &pIdent);
	return GetMaterialInstance(pIdent);
}
