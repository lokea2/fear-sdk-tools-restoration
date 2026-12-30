// The progress of the archive library in the two progress dialogs (our names)
#ifndef __ARCHIVEPROGRESS_H__
#define __ARCHIVEPROGRESS_H__

#include "Archive.h"
#include "ProgressDlg.h"
#include "ProgressExDlg.h"

// CProgressDlg has one bar, it shows the current file
class CArchiveEvents : public IArchiveEvents
{
public:
	CArchiveEvents(CProgressEvents* pContext) : m_pContext(pContext) {}

	virtual HRESULT	SetTitle(const wchar_t* pszTitle);
	virtual HRESULT	SetStatus(const wchar_t* pszStatus);
	virtual HRESULT	SetOperation(const wchar_t* pszStatus);
	virtual HRESULT	SetRangeStatus(int nMin, int nMax);
	virtual HRESULT	SetPositionStatus(int nPos);
	virtual HRESULT	SetRangeOperation(int nMin, int nMax);
	virtual HRESULT	SetPositionOperation(int nPos);
	virtual HRESULT	ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult);

protected:
	CProgressEvents*	m_pContext;
};

// CProgressExDlg has a bar for the current file and one for the whole work
class CArchiveExEvents : public IArchiveEvents
{
public:
	CArchiveExEvents(CProgressExEvents* pContext) : m_pContext(pContext) {}

	virtual HRESULT	SetTitle(const wchar_t* pszTitle);
	virtual HRESULT	SetStatus(const wchar_t* pszStatus);
	virtual HRESULT	SetOperation(const wchar_t* pszStatus);
	virtual HRESULT	SetRangeStatus(int nMin, int nMax);
	virtual HRESULT	SetPositionStatus(int nPos);
	virtual HRESULT	SetRangeOperation(int nMin, int nMax);
	virtual HRESULT	SetPositionOperation(int nPos);
	virtual HRESULT	ShowMessage(const wchar_t* pszText, const wchar_t* pszTitle, UINT nType, int* pnResult);

protected:
	CProgressExEvents*	m_pContext;
};

#endif
