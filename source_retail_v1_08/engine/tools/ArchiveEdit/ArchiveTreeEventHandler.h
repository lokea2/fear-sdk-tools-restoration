// CArchiveTreeEventHandler: passes the progress on to everybody who asked for it.
// File name, class name and AdviseHandler come from the assertions of the build of 2007
#ifndef __ARCHIVETREEEVENTHANDLER_H__
#define __ARCHIVETREEEVENTHANDLER_H__

#include <vector>
#include "Archive.h"

class CArchiveTreeEventHandler
{
public:
	struct SSink
	{
		DWORD			m_dwCookie;
		IArchiveEvents*	m_pEventSink;
	};
	typedef std::vector<SSink>	TSinkList;

	CArchiveTreeEventHandler();

	virtual HRESULT	SetTitle(const wchar_t* pszTitle);
	virtual HRESULT	SetStatus(const wchar_t* pszStatus);
	virtual HRESULT	SetOperation(const wchar_t* pszStatus);
	virtual HRESULT	SetRangeStatus(int nMin, int nMax);
	virtual HRESULT	SetPositionStatus(int nPos);
	virtual HRESULT	SetRangeOperation(int nMin, int nMax);
	virtual HRESULT	SetPositionOperation(int nPos);
	virtual HRESULT	ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult);

	virtual HRESULT	AdviseHandler(IArchiveEvents* pEventSink, DWORD* pdwCookie);
	virtual HRESULT	UnadviseHandler(DWORD dwCookie);

	TSinkList		m_Sinks;
	DWORD			m_dwNextCookie;
};

#endif
