// The manager of the database: writes the list of the resources that the records use.
// (File name and names of the members are ours.)
#include "stdafx.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"
#include "ProgressModalDlg.h"
#include "sys/win/mpstrconv.h"
#include "AssetLibrarySource.h"
#include "ltamgr.h"

// What the thread works on
struct SDependencyContext
{
	SDependencyContext(CGDBEditMgr* pMgr, const wchar_t* szFileName) : m_pMgr(pMgr), m_szFileName(szFileName) {}

	uint32 GetPercent() const { return m_nDone * 100 / m_nTotal; }

	CGDBEditMgr*	m_pMgr;
	const wchar_t*	m_szFileName;
	uint32			m_nTotal;
	uint32			m_nDone;
};

static HRESULT CancelDependencies(bool bCancel, void* pUser)
{
	SDependencyContext* pContext = (SDependencyContext*)pUser;
	if (!pContext)
		return E_FAIL;
	pContext->m_pMgr->m_bCancelPacking = true;
	return S_OK;
}

HRESULT CGDBEditMgr::SaveResources(CAssetLibrarySource& Library, CProgressEvents* pEvents, SDependencyContext* pContext, CGDBEditCategory* pCategory, uint32 nBuild)
{
	if (!pCategory)
		return S_OK;
	if (m_bCancelPacking)
		return E_ABORT;
	pEvents->SetPosition(pContext->GetPercent());
	std::wstring sPath;
	const std::vector<CGDBEditRecord*>& aRecords = pCategory->GetRecordList();
	for (uint32 i = 0; i < aRecords.size(); ++i)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		CGDBEditRecord* pRecord = aRecords[i];
		if (pRecord)
		{
			GetVirtualRecordPath(pRecord, sPath);
			Library.AddResource(MPW2A(sPath.c_str()), "Record");
			++pContext->m_nDone;
			pEvents->SetPosition(pContext->GetPercent());
		}
	}
	const std::vector<CGDBEditCategory*>& aCategories = pCategory->GetCategoryList();
	for (uint32 j = 0; j < aCategories.size(); ++j)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		HRESULT hResult = SaveResources(Library, pEvents, pContext, aCategories[j], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nDone;
	}
	return S_OK;
}

HRESULT CGDBEditMgr::SaveDependencies(CAssetLibrarySource& Library, CProgressEvents* pEvents, SDependencyContext* pContext, CGDBEditCategory* pCategory, uint32 nBuild)
{
	if (!pCategory)
		return S_OK;
	if (m_bCancelPacking)
		return E_ABORT;
	pEvents->SetPosition(pContext->GetPercent());
	const std::vector<CGDBEditRecord*>& aRecords = pCategory->GetRecordList();
	for (uint32 i = 0; i < aRecords.size(); ++i)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		CGDBEditRecord* pRecord = aRecords[i];
		if (pRecord)
		{
			const CGDBEditRecord::TAttributeList& aAttributes = pRecord->GetAttributeList();
			for (uint32 j = 0; j < aAttributes.size(); ++j)
			{
				if (m_bCancelPacking)
					return E_ABORT;
				CGDBEditAttrib* pAttrib = aAttributes[j];
				if (pAttrib && IsAttributeAvailableForBuild(pAttrib, nBuild))
				{
					if (!pAttrib->SaveToDependency(Library, nBuild, NULL))
						return E_FAIL;
				}
			}
			++pContext->m_nDone;
			pEvents->SetPosition(pContext->GetPercent());
		}
	}
	const std::vector<CGDBEditCategory*>& aCategories = pCategory->GetCategoryList();
	for (uint32 k = 0; k < aCategories.size(); ++k)
	{
		if (m_bCancelPacking)
			return E_ABORT;
		HRESULT hResult = SaveDependencies(Library, pEvents, pContext, aCategories[k], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nDone;
	}
	return S_OK;
}

HRESULT CGDBEditMgr::SaveDependenciesThread(CProgressEvents* pEvents, void* pUser)
{
	SDependencyContext* pContext = (SDependencyContext*)pUser;
	if (!pContext)
		return E_FAIL;
	CGDBEditMgr* pMgr = pContext->m_pMgr;
	const wchar_t* szFileName = pContext->m_szFileName;
	pEvents->SetTitle(L"Save Dependencies");
	uint32 nCategories = 0;
	uint32 nRecords = 0;
	uint32 nAttributes = 0;
	uint32 i;
	for (i = 0; i < pMgr->m_aCategories.size(); ++i)
		pMgr->CountCategoryTree(pMgr->m_aCategories[i], nCategories, nRecords, nAttributes);
	pContext->m_nTotal = nRecords + nCategories;
	pContext->m_nDone = 0;
	CAssetLibrarySource Library;
	pEvents->SetStatus(L"Generating resource list...");
	for (i = 0; i < pMgr->m_aCategories.size(); ++i)
	{
		if (pMgr->m_bCancelPacking)
			return E_ABORT;
		int nBuild = pMgr->m_nBuild;
		HRESULT hResult = pMgr->SaveResources(Library, pEvents, pContext, pMgr->m_aCategories[i], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nDone;
		pEvents->SetPosition(pContext->GetPercent());
	}
	if (pMgr->m_bCancelPacking)
		return E_ABORT;
	pEvents->SetStatus(L"Generating dependency list...");
	pContext->m_nTotal = nRecords + nCategories;
	pContext->m_nDone = 0;
	pEvents->SetPosition(0);
	for (i = 0; i < pMgr->m_aCategories.size(); ++i)
	{
		if (pMgr->m_bCancelPacking)
			return E_ABORT;
		int nBuild = pMgr->m_nBuild;
		HRESULT hResult = pMgr->SaveDependencies(Library, pEvents, pContext, pMgr->m_aCategories[i], nBuild);
		if (FAILED(hResult))
			return hResult;
		++pContext->m_nDone;
		pEvents->SetPosition(pContext->GetPercent());
	}
	pEvents->SetStatus(L"Saving file...");
	pEvents->SetPosition(100);
	CLTADefaultAlloc Allocator;
	CLTANodeBuilder Builder(&Allocator);
	Library.ExportLTAData(Builder);
	MPW2A sFile(szFileName);
	CLTANode* pHead = Builder.DetachHead();
	const char* szAnsiFile = sFile;
	if (!CLTANodeWriter::SaveNode(pHead, szAnsiFile, CLTAUtil::IsFileCompressed(szAnsiFile)))
		return E_FAIL;
	return S_OK;
}

bool CGDBEditMgr::SaveDependencies(const wchar_t* szFileName)
{
	SDependencyContext Context(this, szFileName);
	m_bCancelPacking = false;
	CProgressModalDlg Progress(SaveDependenciesThread, CancelDependencies, &Context);
	Progress.DoModal();
	return true;
}
