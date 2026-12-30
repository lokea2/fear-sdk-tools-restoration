#include "stdafx.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"

uint32			CAssetPackerList::s_nNumPackers = 0;
IAssetPacker*	CAssetPackerList::s_pPackers[MAX_PACKERS];

uint32 CAssetPackerList::GetNumPackers()
{
	return s_nNumPackers;
}

IAssetPacker* CAssetPackerList::GetPacker(uint32 nPacker)
{
	if(nPacker < s_nNumPackers)
		return s_pPackers[nPacker];
	return NULL;
}

bool CAssetPackerList::AddPacker(IAssetPacker* pPacker)
{
	if(!pPacker || (s_nNumPackers >= MAX_PACKERS))
	{
#line 37
		LTERROR("Warning: Encountered too many packers to add to list. The list should be made larger or an alternate implementation used");
		return false;
	}

	s_pPackers[s_nNumPackers] = pPacker;
	s_nNumPackers++;
	return true;
}

void CAssetPackerList::FreePackers()
{
	for(uint32 nPacker = 0; nPacker < s_nNumPackers; nPacker++)
		delete s_pPackers[nPacker];
	s_nNumPackers = 0;
}
