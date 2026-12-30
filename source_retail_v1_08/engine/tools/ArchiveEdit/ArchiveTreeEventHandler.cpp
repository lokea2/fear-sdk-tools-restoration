//------------------------------------------------------------------
// ArchiveTreeEventHandler.cpp
//
// Passes the progress of the archive on to the sinks
//------------------------------------------------------------------
#include "stdafx.h"
#include <olectl.h>
#include "ArchiveTreeEventHandler.h"

CArchiveTreeEventHandler::CArchiveTreeEventHandler() :
	m_dwNextCookie(0)
{
}

HRESULT CArchiveTreeEventHandler::AdviseHandler(IArchiveEvents* pEventSink, DWORD* pdwCookie)
{
	if(!pEventSink || !pdwCookie)
		return E_POINTER;

	SSink Sink;
	Sink.m_dwCookie = m_dwNextCookie;
	Sink.m_pEventSink = pEventSink;
	m_Sinks.push_back(Sink);

	*pdwCookie = m_dwNextCookie;
	++m_dwNextCookie;
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::UnadviseHandler(DWORD dwCookie)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
	{
		if(m_Sinks[nSink].m_dwCookie == dwCookie)
		{
			m_Sinks.erase(m_Sinks.begin() + nSink);
			return S_OK;
		}
	}
	return CONNECT_E_NOCONNECTION;
}

HRESULT CArchiveTreeEventHandler::SetTitle(const wchar_t* pszTitle)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetTitle(pszTitle);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetStatus(const wchar_t* pszStatus)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetStatus(pszStatus);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetOperation(const wchar_t* pszStatus)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetOperation(pszStatus);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetRangeStatus(int nMin, int nMax)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetRangeStatus(nMin, nMax);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetPositionStatus(int nPos)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetPositionStatus(nPos);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetRangeOperation(int nMin, int nMax)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetRangeOperation(nMin, nMax);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::SetPositionOperation(int nPos)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->SetPositionOperation(nPos);
	return S_OK;
}

HRESULT CArchiveTreeEventHandler::ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult)
{
	for(uint32 nSink = 0; nSink < m_Sinks.size(); ++nSink)
		m_Sinks[nSink].m_pEventSink->ShowMessage(pszText, pszTitle, nType, pnResult);
	return S_OK;
}
