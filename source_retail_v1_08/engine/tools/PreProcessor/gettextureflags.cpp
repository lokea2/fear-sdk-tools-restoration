#include "bdefs.h"
#include "processing.h"
#include "preworld.h"
#include "gettextureflags.h"
#include "gettextureinfo.h"


// Applies texture flags to all the world's surfaces.  Returns the number
// of surfaces it applied flags to.
uint32 ApplyTextureFlagsToWorld(CGLinkedList<TInfo*> &theList, CPreMainWorld *pMainWorld)
{
	uint32		nFlagsGotten = 0;

	for(uint32 i=0; i < pMainWorld->m_WorldModels; i++)
	{
		CPreWorld *pWorld = pMainWorld->m_WorldModels[i];
		for(GPOS pos = pWorld->m_Surfaces; pos; )
		{
			CPreSurface *pSurface = pWorld->m_Surfaces.GetNext(pos);

			if(!pSurface->m_pMaterialName)
				continue;

			TInfo *pInfo = FindTInfo(theList, pSurface->m_pMaterialName);
			if(pInfo)
			{
				pSurface->m_nMaterialFlags = pInfo->m_Flags;
				++nFlagsGotten;
			}
		}
	}

	return nFlagsGotten;
}


uint32 GetTextureFlags(CPreMainWorld *pWorld)
{
	CGLinkedList<TInfo*>	theList;
	if(GetTextureInfo(pWorld, theList) == 0)
	{
		ReportError("Couldn't find any textures. Make sure that the project path is properly set");
		return 0;
	}

	uint32 nFlagsGotten = ApplyTextureFlagsToWorld(theList, pWorld);

	GDeleteAndRemoveElements(theList);
	ReportMessage("Imported %d texture flags", nFlagsGotten);

	return nFlagsGotten;
}
