// The file name follows SpellEdLTA.cpp, the function name is ours.
#ifndef __SPELLEDLTA_H__
#define __SPELLEDLTA_H__

#include "SpellMgr.h"
#include "FxMgr.h"

class CMultiSelTreeCtrl;

bool LoadEffectFile(const char* pszFilename, CSpellMgr& SpellMgr, const CFxMgr& FxMgr,
	CTreeCtrl* pEffectTree, CTreeCtrl* pPrefabTree, CString& sError);

bool SaveEffectFile(const char* pszFilename, CMultiSelTreeCtrl* pEffectTree, CMultiSelTreeCtrl* pPrefabTree);

#endif
