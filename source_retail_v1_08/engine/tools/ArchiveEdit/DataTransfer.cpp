#include "stdafx.h"
#include "resource.h"
#include "DataTransfer.h"
#include "ArchiveEditDoc.h"
#include "OleArchiveDataSource.h"

CDataTransfer::CDataTransfer()
{
	m_nPasteSucceeded = RegisterClipboardFormat(CFSTR_PASTESUCCEEDED);
	m_nPreferredDropEffect = RegisterClipboardFormat(CFSTR_PREFERREDDROPEFFECT);
	m_nPerformedDropEffect = RegisterClipboardFormat(CFSTR_PERFORMEDDROPEFFECT);
}

CDataTransfer& CDataTransfer::Get()
{
	static CDataTransfer s_DataTransfer;
	return s_DataTransfer;
}

bool CDataTransfer::CopyToClipboard(CArchiveEditDoc* pDoc, std::vector<CString>& Files, std::vector<std::wstring>& Folders, LPCTSTR pszFolder, bool bCut)
{
	COleArchiveDataSource* pSource = new COleArchiveDataSource;
	if(!pSource->SetClipboardFileList(pDoc, &Files, pszFolder, bCut))
		return false;

	std::wstring sFolder(pszFolder);
	std::vector<std::wstring> Names;
	Names.reserve(Files.size());
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
	{
		std::wstring sFile(sFolder);
		sFile += Files[nFile];
		Names.push_back(sFile.c_str());
	}
	pSource->m_Files.insert(pSource->m_Files.end(), Names.begin(), Names.end());
	pSource->m_Folders.insert(pSource->m_Folders.end(), Folders.begin(), Folders.end());
	pSource->CopyToClipboard(bCut);
	return true;
}

DROPEFFECT CDataTransfer::DoDragDrop(CArchiveEditDoc* pDoc, std::vector<CString>& Files, std::vector<std::wstring>& Folders, LPCTSTR pszFolder, COleDropSource* pDropSource, HWND hWnd, POINT* pPoint)
{
	COleArchiveDataSource* pSource = new COleArchiveDataSource;
	if(!pSource->SetClipboardFileList(pDoc, &Files, pszFolder, false))
		return DROPEFFECT_NONE;
	if(pPoint)
		pSource->InitializeFromWindow(hWnd, pPoint);

	std::wstring sFolder(pDoc->GetActiveFolder());
	std::vector<std::wstring> Names;
	Names.reserve(Files.size());
	for(uint32 nFile = 0; nFile < Files.size(); ++nFile)
	{
		std::wstring sFile(sFolder);
		sFile += Files[nFile];
		Names.push_back(sFile.c_str());
	}
	pSource->m_Files.insert(pSource->m_Files.end(), Names.begin(), Names.end());
	pSource->m_Folders.insert(pSource->m_Folders.end(), Folders.begin(), Folders.end());

	DROPEFFECT nEffect = pSource->DoDragDrop(DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK, NULL, pDropSource);
	if(pSource->InOperation())
		nEffect = DROPEFFECT_ASYNC;
	else
		pSource->SetDropEffect(nEffect);
	pSource->InternalRelease();
	return nEffect;
}

DROPEFFECT CDataTransfer::GetPreferredDropEffect()
{
	DROPEFFECT nEffect = DROPEFFECT_COPY;
	COleDataObject DataObject;
	DataObject.AttachClipboard();

	FORMATETC Format = { (CLIPFORMAT)m_nPreferredDropEffect, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	STGMEDIUM Medium;
	if(DataObject.GetData(m_nPreferredDropEffect, &Medium, &Format))
	{
		nEffect = *(DWORD*)GlobalLock(Medium.hGlobal);
		GlobalUnlock(Medium.hGlobal);
	}
	return nEffect;
}

bool CDataTransfer::PasteSucceeded()
{
	COleDataObject DataObject;
	DataObject.AttachClipboard();

	FORMATETC Preferred = { (CLIPFORMAT)m_nPreferredDropEffect, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC Performed = { (CLIPFORMAT)m_nPerformedDropEffect, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC Succeeded = { (CLIPFORMAT)m_nPasteSucceeded, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };

	STGMEDIUM Medium;
	if(DataObject.GetData(m_nPasteSucceeded, &Medium, &Succeeded))
		DataObject.m_lpDataObject->SetData(&Succeeded, &Medium, TRUE);

	DWORD nEffect = DROPEFFECT_COPY;
	STGMEDIUM PreferredMedium;
	if(DataObject.GetData(m_nPreferredDropEffect, &PreferredMedium, &Preferred))
	{
		STGMEDIUM PerformedMedium;
		if(DataObject.GetData(m_nPerformedDropEffect, &PerformedMedium, &Performed))
		{
			nEffect = *(DWORD*)GlobalLock(PreferredMedium.hGlobal);
			GlobalUnlock(PreferredMedium.hGlobal);
			DWORD* pEffect = (DWORD*)GlobalLock(PerformedMedium.hGlobal);
			if(pEffect)
				*pEffect = nEffect;
			GlobalUnlock(PerformedMedium.hGlobal);
			DataObject.m_lpDataObject->SetData(&Performed, &PerformedMedium, TRUE);
		}
	}
	DataObject.Release();

	if(nEffect == DROPEFFECT_MOVE)
	{
		if(OpenClipboard(AfxGetMainWnd()->m_hWnd))
		{
			EmptyClipboard();
			CloseClipboard();
		}
	}
	return true;
}
