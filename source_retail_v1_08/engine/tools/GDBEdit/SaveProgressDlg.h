// The progress window of saving: counts what is done. (Our names.)
#ifndef __SAVEPROGRESSDLG_H__
#define __SAVEPROGRESSDLG_H__

#include "ProgressDlg.h"

class CSaveProgressDlg
{
public:
	enum
	{
		COUNT_CATEGORIES	= 1,
		COUNT_RECORDS		= 2,
		COUNT_SCHEMAS		= 4,
		COUNT_ATTRIBUTES	= 8
	};

	CSaveProgressDlg(CWnd* pParent) : m_Dlg(pParent)
	{
		m_nNumSchemas = 0;
		m_nNumCategories = 0;
		m_nNumRecords = 0;
		m_nNumAttributes = 0;
		m_nSchemas = 0;
		m_nCategories = 0;
		m_nRecords = 0;
		m_nAttributes = 0;
		m_nTotal = 0;
		m_nFlags = COUNT_CATEGORIES | COUNT_RECORDS | COUNT_SCHEMAS | COUNT_ATTRIBUTES;
	}

	uint32 GetPercent() const
	{
		uint32 nDone = 0;
		uint32 nTotal = 0;
		if (m_nFlags & COUNT_CATEGORIES)
		{
			nDone += m_nCategories;
			nTotal += m_nNumCategories;
		}
		if (m_nFlags & COUNT_SCHEMAS)
		{
			nDone += m_nSchemas;
			nTotal += m_nNumSchemas;
		}
		if (m_nFlags & COUNT_RECORDS)
		{
			nDone += m_nRecords;
			nTotal += m_nNumRecords;
		}
		if (m_nFlags & COUNT_ATTRIBUTES)
		{
			nDone += m_nAttributes;
			nTotal += m_nNumAttributes;
		}
		if (!nTotal)
			return 0;
		return nDone * 100 / nTotal;
	}

	// true: the user has cancelled
	bool Update()
	{
		m_Dlg.m_Progress.SetPos(GetPercent());
		return m_Dlg.PumpMessages();
	}

	CProgressDlg	m_Dlg;
	uint32	m_nFlags;
	uint32	m_nNumSchemas;
	uint32	m_nNumCategories;
	uint32	m_nNumRecords;
	uint32	m_nNumAttributes;
	uint32	m_nTotal;
	uint32	m_nSchemas;
	uint32	m_nCategories;
	uint32	m_nRecords;
	uint32	m_nAttributes;
};

#endif
