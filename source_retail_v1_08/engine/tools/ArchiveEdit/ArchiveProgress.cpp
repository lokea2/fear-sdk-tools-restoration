#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveProgress.h"

//------------------------------------------------------------------
// CArchiveEvents
//------------------------------------------------------------------

HRESULT CArchiveEvents::SetTitle(const wchar_t* pszTitle)
{
	m_pContext->SetTitle(pszTitle);
	return S_OK;
}

HRESULT CArchiveEvents::SetStatus(const wchar_t* pszStatus)
{
	m_pContext->SetStatus(pszStatus);
	return S_OK;
}

HRESULT CArchiveEvents::SetOperation(const wchar_t* pszStatus)
{
	return E_NOTIMPL;
}

HRESULT CArchiveEvents::SetRangeStatus(int nMin, int nMax)
{
	m_pContext->SetRange(nMin, nMax);
	return S_OK;
}

HRESULT CArchiveEvents::SetPositionStatus(int nPos)
{
	m_pContext->SetPosition(nPos);
	return S_OK;
}

HRESULT CArchiveEvents::SetRangeOperation(int nMin, int nMax)
{
	return E_NOTIMPL;
}

HRESULT CArchiveEvents::SetPositionOperation(int nPos)
{
	return E_NOTIMPL;
}

HRESULT CArchiveEvents::ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult)
{
	if(theApp.m_bSilent)
		return S_FALSE;

	HWND hWnd = NULL;
	CWnd* pWnd = m_pContext->m_pProgress;
	if(!pWnd)
		pWnd = AfxGetMainWnd();
	if(pWnd)
		hWnd = pWnd->m_hWnd;

	int nResult = ::MessageBox(hWnd, pszText, pszTitle, nType);
	if(pnResult)
		*pnResult = nResult;

	return S_OK;
}

//------------------------------------------------------------------
// CArchiveExEvents
//------------------------------------------------------------------

HRESULT CArchiveExEvents::SetTitle(const wchar_t* pszTitle)
{
	m_pContext->SetTitle(pszTitle);
	return S_OK;
}

HRESULT CArchiveExEvents::SetStatus(const wchar_t* pszStatus)
{
	m_pContext->SetStatus(pszStatus);
	return S_OK;
}

HRESULT CArchiveExEvents::SetOperation(const wchar_t* pszStatus)
{
	m_pContext->SetOperation(pszStatus);
	return S_OK;
}

HRESULT CArchiveExEvents::SetRangeStatus(int nMin, int nMax)
{
	m_pContext->SetRangeStatus(nMin, nMax);
	return S_OK;
}

HRESULT CArchiveExEvents::SetPositionStatus(int nPos)
{
	m_pContext->SetPositionStatus(nPos);
	return S_OK;
}

HRESULT CArchiveExEvents::SetRangeOperation(int nMin, int nMax)
{
	m_pContext->SetRangeOperation(nMin, nMax);
	return S_OK;
}

HRESULT CArchiveExEvents::SetPositionOperation(int nPos)
{
	m_pContext->SetPositionOperation(nPos);
	return S_OK;
}

HRESULT CArchiveExEvents::ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult)
{
	if(theApp.m_bSilent)
		return S_FALSE;

	HWND hWnd = NULL;
	CWnd* pWnd = m_pContext->m_pProgress;
	if(!pWnd)
		pWnd = AfxGetMainWnd();
	if(pWnd)
		hWnd = pWnd->m_hWnd;

	int nResult = ::MessageBox(hWnd, pszText, pszTitle, nType);
	if(pnResult)
		*pnResult = nResult;

	return S_OK;
}
