#include "bdefs.h"
#include "processing.h"
#include "preworld.h"
#include "gettextureinfo.h"
#include "PackMaterial.h"
#include "MaterialInstanceParam.h"


//gets the surface flags of a material: the integer instance parameter named SurfaceFlags
static uint32 GetMaterialSurfaceFlags(const char* pszMaterial)
{
	if(!pszMaterial)
		return 0;

	CMaterialFile* pMaterial = CPackMaterialMgr::GetSingleton().GetMaterial(pszMaterial);
	if(!pMaterial)
		return 0;

	for(uint32 nCurrParam = 0; nCurrParam < pMaterial->GetNumInstanceParams(); nCurrParam++)
	{
		const CMaterialInstanceParam* pParam = pMaterial->GetInstanceParam(nCurrParam);
		if(!pParam)
			continue;

		if(LTStrIEquals(pParam->GetName(), "SurfaceFlags") && (pParam->GetType() == eMatParamType_Int))
			return ((const CMaterialInstanceParam_Int*)pParam)->GetValue();
	}

	return 0;
}


TInfo* FindTInfo(CGLinkedList<TInfo*> &theList, const char *pTextureName)
{
	GPOS pos;
	TInfo *pFlags;

	for(pos=theList; pos; )
	{
		pFlags = theList.GetNext(pos);

		if(LTStrIEquals(pTextureName, pFlags->m_pTextureName))
		{
			return pFlags;
		}
	}

	return NULL;
}


uint32 GetWorldTextureInfo(CPreWorld *pWorld, CGLinkedList<TInfo*> &theList)
{
	GPOS			pos;
	CPreSurface		*pSurface;
	uint32			nFlagsGotten;
	TInfo			*pFlags;

	nFlagsGotten = 0;

	for(pos=pWorld->m_Surfaces; pos; )
	{
		pSurface = pWorld->m_Surfaces.GetNext(pos);

		if(!pSurface->m_pMaterialName)
			continue;

		pFlags = FindTInfo(theList, pSurface->m_pMaterialName);
		if(pFlags)
		{
			++nFlagsGotten;
		}
		else
		{
			pFlags = new TInfo;
			if(pFlags)
			{
				pFlags->m_Flags = GetMaterialSurfaceFlags(pSurface->m_pMaterialName);
				pFlags->m_pTextureName = pSurface->m_pMaterialName;
				theList.AddTail(pFlags);

				++nFlagsGotten;
			}
		}
	}

	return nFlagsGotten;
}


uint32 GetTextureInfo(CPreMainWorld *pMainWorld, CGLinkedList<TInfo*> &theList)
{
	uint32 nFlagsGotten = 0;

	for(uint32 i = 0; i < pMainWorld->m_WorldModels.GetSize(); i++)
	{
		CPreWorld *pWorld = pMainWorld->m_WorldModels[i];

		nFlagsGotten += GetWorldTextureInfo(pMainWorld->m_WorldModels[i], theList);
	}

	return nFlagsGotten;
}
