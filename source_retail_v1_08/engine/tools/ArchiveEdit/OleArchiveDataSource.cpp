#include "stdafx.h"
#include "resource.h"
#include <atlbase.h>
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "MainFrm.h"
#include "OleArchiveDataSource.h"
#include "ltbasedefs.h"

#define ALIGN_DWORD(nSize)	(((nSize) + 3) & ~3)

IMPLEMENT_DYNAMIC(COleArchiveDataSource, COleAsyncDataSource)

BEGIN_MESSAGE_MAP(COleArchiveDataSource, COleAsyncDataSource)
END_MESSAGE_MAP()

COleArchiveDataSource::COleArchiveDataSource()
{
	m_nFileContents = RegisterClipboardFormat(CFSTR_FILECONTENTS);
	m_nFileGroupDescriptor = RegisterClipboardFormat(CFSTR_FILEDESCRIPTORW);
	m_nPreferredDropEffect = RegisterClipboardFormat(CFSTR_PREFERREDDROPEFFECT);
	m_nPerformedDropEffect = RegisterClipboardFormat(CFSTR_PERFORMEDDROPEFFECT);
	m_nPasteSucceeded = RegisterClipboardFormat(CFSTR_PASTESUCCEEDED);
	m_nInProcInfo = RegisterClipboardFormat(_T("ArchiveEditInProcInfo"));
	m_nInProcData = RegisterClipboardFormat(_T("ArchiveEditInProcData"));

	m_bAsyncMode = true;
	m_bCut = false;
	m_bPasteSucceeded = false;
	m_dwDropEffect = DROPEFFECT_COPY;
	m_pDragSourceHelper = NULL;
	CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC_SERVER, IID_IDragSourceHelper, (void**)&m_pDragSourceHelper);
}

COleArchiveDataSource::~COleArchiveDataSource()
{
	if(m_pDragSourceHelper)
	{
		m_pDragSourceHelper->Release();
		m_pDragSourceHelper = NULL;
	}

	if(m_pDocument && ((m_bCut && m_bPasteSucceeded && m_dwDropEffect == DROPEFFECT_MOVE) || m_dwDropEffect == DROPEFFECT_MOVE))
		m_pDocument->Delete(m_Files, m_Folders);
	else if(m_bCut && m_pDocument)
		m_pDocument->ClearCut(m_Files, m_Folders);
}

bool COleArchiveDataSource::InitializeFromBitmap(SHDRAGIMAGE* pImage)
{
	IDataObject* pDataObject = (IDataObject*)GetInterface(&IID_IDataObject);
	if(m_pDragSourceHelper)
		m_pDragSourceHelper->InitializeFromBitmap(pImage, pDataObject);

	return true;
}

bool COleArchiveDataSource::InitializeFromWindow(HWND hWnd, POINT* pPoint)
{
	IDataObject* pDataObject = (IDataObject*)GetInterface(&IID_IDataObject);
	if(m_pDragSourceHelper)
		m_pDragSourceHelper->InitializeFromWindow(hWnd, pPoint, pDataObject);

	return true;
}

BOOL COleArchiveDataSource::OnRenderData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!lpFormatEtc || !lpStgMedium)
		return FALSE;

	if(lpFormatEtc->cfFormat == m_nFileContents)
		return RenderFileContents(lpFormatEtc, lpStgMedium);
	else if(lpFormatEtc->cfFormat == m_nFileGroupDescriptor)
		return RenderFileGroupDescriptor(lpFormatEtc, lpStgMedium);
	else if(lpFormatEtc->cfFormat == m_nPerformedDropEffect)
		return FALSE;
	else if(lpFormatEtc->cfFormat == m_nPasteSucceeded)
		return FALSE;
	else if(lpFormatEtc->cfFormat == m_nInProcInfo)
		return RenderInProcInfo(lpFormatEtc, lpStgMedium);
	else if(lpFormatEtc->cfFormat == m_nInProcData)
		return RenderInProcData(lpFormatEtc, lpStgMedium);

	return FALSE;
}

BOOL COleArchiveDataSource::RenderDropEffect(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!(lpFormatEtc->tymed & TYMED_HGLOBAL))
		return FALSE;

	lpFormatEtc->ptd = NULL;
	lpFormatEtc->dwAspect = DVASPECT_CONTENT;
	lpFormatEtc->lindex = -1;
	lpFormatEtc->tymed = TYMED_HGLOBAL;

	HGLOBAL hData = GlobalAlloc(GHND | GMEM_SHARE, sizeof(DWORD));
	if(!hData)
		return FALSE;

	DWORD* pdwEffect = (DWORD*)GlobalLock(hData);
	if(pdwEffect)
		*pdwEffect = m_bCut ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
	GlobalUnlock(hData);

	lpStgMedium->hGlobal = hData;
	lpStgMedium->tymed = TYMED_HGLOBAL;
	lpStgMedium->pUnkForRelease = NULL;
	return TRUE;
}

BOOL COleArchiveDataSource::OnSetData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium, BOOL bRelease)
{
	if(lpFormatEtc->cfFormat == m_nPasteSucceeded)
	{
		m_bPasteSucceeded = true;
	}
	else if(lpFormatEtc->cfFormat == m_nPerformedDropEffect)
	{
		if(lpFormatEtc->tymed == TYMED_HGLOBAL && lpStgMedium->hGlobal)
		{
			m_dwDropEffect = *(DWORD*)GlobalLock(lpStgMedium->hGlobal);
			GlobalUnlock(lpStgMedium->hGlobal);
		}
	}

	return TRUE;
}

void COleArchiveDataSource::CopyToClipboard(bool bCut)
{
	m_bCut = bCut;
	COleAsyncDataSource::SetClipboard();

	if(m_bCut && m_pDocument)
		m_pDocument->SetCut(m_Files, m_Folders);
}

BOOL COleArchiveDataSource::RenderInProcInfo(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!(lpFormatEtc->tymed & TYMED_HGLOBAL))
		return FALSE;

	DWORD nSize = sizeof(SInProcInfo) + (LTStrLen(m_sFolder.c_str()) + 1) * sizeof(wchar_t);

	lpFormatEtc->ptd = NULL;
	lpFormatEtc->dwAspect = DVASPECT_CONTENT;
	lpFormatEtc->lindex = -1;
	lpFormatEtc->tymed = TYMED_HGLOBAL;

	HGLOBAL hData = GlobalAlloc(GHND | GMEM_SHARE, nSize);
	if(!hData)
		return FALSE;

	SInProcInfo* pInfo = (SInProcInfo*)GlobalLock(hData);
	pInfo->m_nProcessID = GetCurrentProcessId();
	pInfo->m_nFiles = m_Items.size();
	wchar_t* pszFolder = (wchar_t*)(pInfo + 1);
	memcpy(pszFolder, m_sFolder.c_str(), (LTStrLen(m_sFolder.c_str()) + 1) * sizeof(wchar_t));
	GlobalUnlock(hData);

	lpStgMedium->hGlobal = hData;
	lpStgMedium->tymed = TYMED_HGLOBAL;
	lpStgMedium->pUnkForRelease = NULL;
	return TRUE;
}

HRESULT COleArchiveDataSource::OnStartOperation()
{
	::PostMessage(AfxGetMainWnd()->m_hWnd, WM_EXTRACT_BEGIN, (WPARAM)m_pDocument, 0);
	return S_OK;
}

HRESULT COleArchiveDataSource::OnEndOperation(HRESULT hResult, DWORD dwEffects)
{
	::PostMessage(AfxGetMainWnd()->m_hWnd, WM_EXTRACT_END, (WPARAM)m_pDocument, m_bCut ? DROPEFFECT_MOVE : dwEffects);

	if(m_bCut)
	{
		COleDataSource::FlushClipboard();
		if(::OpenClipboard(AfxGetMainWnd()->m_hWnd))
		{
			EmptyClipboard();
			CloseClipboard();
		}
	}

	if(dwEffects == DROPEFFECT_MOVE)
		m_bCut = true;

	return S_OK;
}

BOOL COleArchiveDataSource::RenderFileGroupDescriptor(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!(lpFormatEtc->tymed & TYMED_HGLOBAL))
		return FALSE;

	DWORD nSize = sizeof(FILEGROUPDESCRIPTORW) + (m_Items.size() - 1) * sizeof(FILEDESCRIPTORW);

	lpFormatEtc->ptd = NULL;
	lpFormatEtc->dwAspect = DVASPECT_CONTENT;
	lpFormatEtc->lindex = -1;
	lpFormatEtc->tymed = TYMED_HGLOBAL;

	((CMainFrame*)AfxGetMainWnd())->m_ProgressDlg.m_Context.SetRangeStatus(0, m_Items.size());

	HGLOBAL hData = GlobalAlloc(GHND | GMEM_SHARE, nSize);
	if(!hData)
		return FALSE;

	FILEGROUPDESCRIPTORW* pGroup = (FILEGROUPDESCRIPTORW*)GlobalLock(hData);
	pGroup->cItems = m_Items.size();

	for(uint32 nItem = 0; nItem < m_Items.size(); nItem++)
	{
		uint32 nSizeHigh;
		uint32 nSizeLow;
		m_pDocument->GetArchiveTree()->GetUncompressedFileSize(CComBSTR(m_Items[nItem].first.c_str()), &nSizeHigh, &nSizeLow);

		pGroup->fgd[nItem].dwFlags = FD_ATTRIBUTES | FD_FILESIZE;
		pGroup->fgd[nItem].dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
		pGroup->fgd[nItem].nFileSizeLow = nSizeLow;
		pGroup->fgd[nItem].nFileSizeHigh = nSizeHigh;
		LTStrCpy(pGroup->fgd[nItem].cFileName, m_Items[nItem].second.c_str(), LTARRAYSIZE(pGroup->fgd[nItem].cFileName));
	}
	GlobalUnlock(hData);

	lpStgMedium->hGlobal = hData;
	lpStgMedium->tymed = TYMED_HGLOBAL;
	lpStgMedium->pUnkForRelease = NULL;
	return TRUE;
}

BOOL COleArchiveDataSource::RenderFileContents(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!(lpFormatEtc->tymed & TYMED_ISTREAM))
		return FALSE;

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if(pFrame)
	{
		pFrame->m_ProgressDlg.m_Context.SetPositionStatus(lpFormatEtc->lindex + 1);
		if(pFrame->m_ProgressDlg.m_Context.m_bCancel)
			return FALSE;
	}

	if(lpFormatEtc->lindex > m_Items.size())
		return FALSE;

	lpFormatEtc->ptd = NULL;
	lpFormatEtc->dwAspect = DVASPECT_CONTENT;
	lpFormatEtc->tymed = TYMED_ISTREAM;

	IStream* pStream = NULL;
	HRESULT hResult = m_pDocument->GetArchiveTree()->ExtractFileToStream(CComBSTR(m_Items[lpFormatEtc->lindex].first.c_str()), &pStream);
	if(FAILED(hResult))
		return FALSE;

	lpStgMedium->pUnkForRelease = NULL;
	lpStgMedium->pstm = pStream;
	lpStgMedium->tymed = TYMED_ISTREAM;
	return TRUE;
}

BOOL COleArchiveDataSource::RenderInProcData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium)
{
	if(!(lpFormatEtc->tymed & TYMED_HGLOBAL))
		return FALSE;

	// the names, each one starts at a multiple of 4
	DWORD nSize = 0;
	uint32 nItem;
	for(nItem = 0; nItem < m_Items.size(); nItem++)
	{
		nSize += ALIGN_DWORD((LTStrLen(m_Items[nItem].first.c_str()) + 1) * sizeof(wchar_t));
	}

	lpFormatEtc->ptd = NULL;
	lpFormatEtc->dwAspect = DVASPECT_CONTENT;
	lpFormatEtc->lindex = -1;
	lpFormatEtc->tymed = TYMED_HGLOBAL;

	HGLOBAL hData = GlobalAlloc(GHND | GMEM_SHARE, nSize);
	if(!hData)
		return FALSE;

	BYTE* pData = (BYTE*)GlobalLock(hData);
	for(nItem = 0; nItem < m_Items.size(); nItem++)
	{
		DWORD nLength = (LTStrLen(m_Items[nItem].first.c_str()) + 1) * sizeof(wchar_t);
		memcpy(pData, m_Items[nItem].first.c_str(), nLength);
		pData += ALIGN_DWORD(nLength);
	}
	GlobalUnlock(hData);

	lpStgMedium->hGlobal = hData;
	lpStgMedium->tymed = TYMED_HGLOBAL;
	lpStgMedium->pUnkForRelease = NULL;
	return TRUE;
}

bool COleArchiveDataSource::SetClipboardFileList(CArchiveEditDoc* pDoc, std::vector<CString>* pFiles, const wchar_t* pszFolder, bool bCut)
{
	if(!pDoc || !pszFolder)
		return false;

	m_bCut = bCut;
	m_pDocument = pDoc;
	m_sFolder = pszFolder;

	if(!m_pDocument->GetArchiveTree())
		return false;

	if(pFiles->empty())
		return false;

	std::wstring sFolder(pszFolder);
	for(uint32 nFile = 0; nFile < pFiles->size(); nFile++)
	{
		(*pFiles)[nFile].Replace(_T('/'), _T('\\'));
		const wchar_t* pszFile = (*pFiles)[nFile];

		std::wstring sFile = sFolder;
		sFile += pszFile;
		m_Items.push_back(std::pair<std::wstring, std::wstring>(sFile.c_str(), pszFile));
	}

	FORMATETC FileContents = { m_nFileContents, NULL, DVASPECT_CONTENT, -1, TYMED_ISTREAM };
	FORMATETC FileGroupDescriptor = { m_nFileGroupDescriptor, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC PreferredDropEffect = { m_nPreferredDropEffect, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC PerformedDropEffect = { m_nPerformedDropEffect, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC PasteSucceeded = { m_nPasteSucceeded, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC InProcInfo = { m_nInProcInfo, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
	FORMATETC InProcData = { m_nInProcData, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };

	DelayRenderData(m_nFileContents, &FileContents);
	DelayRenderData(m_nFileGroupDescriptor, &FileGroupDescriptor);
	DelayRenderData(m_nPreferredDropEffect, &PreferredDropEffect);
	DelayRenderData(m_nInProcData, &InProcData);

	STGMEDIUM InfoMedium;
	RenderInProcInfo(&InProcInfo, &InfoMedium);
	CacheData(m_nInProcInfo, &InfoMedium, &InProcInfo);

	if(bCut)
	{
		STGMEDIUM PreferredMedium;
		RenderDropEffect(&PreferredDropEffect, &PreferredMedium);
		CacheData(m_nPreferredDropEffect, &PreferredMedium, &PreferredDropEffect);

		STGMEDIUM PerformedMedium;
		RenderDropEffect(&PerformedDropEffect, &PerformedMedium);
		CacheData(m_nPerformedDropEffect, &PerformedMedium, &PerformedDropEffect);

		STGMEDIUM PasteMedium;
		RenderDropEffect(&PasteSucceeded, &PasteMedium);
		CacheData(m_nPasteSucceeded, &PasteMedium, &PasteSucceeded);
	}

	return true;
}
