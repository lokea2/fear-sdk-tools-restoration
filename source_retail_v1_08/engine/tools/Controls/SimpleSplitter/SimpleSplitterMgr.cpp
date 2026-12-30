//------------------------------------------------------------------
// SimpleSplitterMgr.cpp
//
// (restored from SimpleSplitterA.lib of the FEAR SDK, see SimpleSplitter.h)
//------------------------------------------------------------------
#include "stdafx.h"
#include "SimpleSplitter.h"
#include "SimpleSplitterMgr.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CSimpleSplitterMgr::CSimpleSplitterMgr()
{
	m_rcArea.SetRectEmpty();
}

CSimpleSplitterMgr::~CSimpleSplitterMgr()
{
}

bool CSimpleSplitterMgr::Insert(CSimpleSplitter* pSplitter)
{
	float fPercent = 1.0f;
	if(m_SplitterDataList.size())
		fPercent = 1.0f / m_SplitterDataList.size();

	ITRSIMPLESPLITTERDATA itrLeftTop;
	ITRSIMPLESPLITTERDATA itrSimpleSplitData = std::find(m_SplitterDataList.begin(), m_SplitterDataList.end(), pSplitter->m_pWndLeftTop);
	if(itrSimpleSplitData == m_SplitterDataList.end())
		itrLeftTop = m_SplitterDataList.insert(m_SplitterDataList.end(), SimpleSplitterData(pSplitter->m_pWndLeftTop, NULL, fPercent, pSplitter->TestStyle(SSS_HORZ) == SSS_HORZ));
	else
		itrLeftTop = itrSimpleSplitData;

	ITRSIMPLESPLITTERDATA itrRightBottom;
	itrSimpleSplitData = std::find(m_SplitterDataList.begin(), m_SplitterDataList.end(), pSplitter->m_pWndRightBottom);
	if(itrSimpleSplitData == m_SplitterDataList.end())
	{
		fPercent = 1.0f / m_SplitterDataList.size();
		itrRightBottom = m_SplitterDataList.insert(m_SplitterDataList.end(), SimpleSplitterData(pSplitter->m_pWndRightBottom, pSplitter, fPercent, pSplitter->TestStyle(SSS_HORZ) == SSS_HORZ));
	}
	else
	{
		itrSimpleSplitData->m_pSplitter = pSplitter;
		itrRightBottom = itrSimpleSplitData;
	}

	pSplitter->m_pSplitterMgr = this;
	itrLeftTop->m_fPercent = fPercent;
	itrRightBottom->m_fPercent = fPercent;

	Normalize();
	RecalcLayout(NULL);
	return true;
}

bool CSimpleSplitterMgr::Remove(CSimpleSplitter* pSplitter)
{
	ITRSIMPLESPLITTERDATA itrSimpleSplitDataTop = std::find(m_SplitterDataList.begin(), m_SplitterDataList.end(), pSplitter->m_pWndLeftTop);
	if(itrSimpleSplitDataTop != m_SplitterDataList.end())
	{
		if(!itrSimpleSplitDataTop->m_pWnd || !IsWindow(itrSimpleSplitDataTop->m_pWnd->GetSafeHwnd()))
			m_SplitterDataList.erase(itrSimpleSplitDataTop);
	}

	ITRSIMPLESPLITTERDATA itrSimpleSplitDataBottom = std::find(m_SplitterDataList.begin(), m_SplitterDataList.end(), pSplitter->m_pWndRightBottom);
	if(itrSimpleSplitDataBottom != m_SplitterDataList.end())
	{
		itrSimpleSplitDataBottom->m_pSplitter = NULL;
		if(!itrSimpleSplitDataBottom->m_pWnd || !IsWindow(itrSimpleSplitDataBottom->m_pWnd->GetSafeHwnd()))
			m_SplitterDataList.erase(itrSimpleSplitDataBottom);
	}

	if((itrSimpleSplitDataTop != m_SplitterDataList.end()) && (itrSimpleSplitDataBottom != m_SplitterDataList.end()))
		return false;

	Normalize();
	RecalcLayout(NULL);
	return true;
}

bool CSimpleSplitterMgr::Remove(CWnd* pWnd)
{
	ITRSIMPLESPLITTERDATA itrSimpleSplitData = std::find(m_SplitterDataList.begin(), m_SplitterDataList.end(), pWnd);
	if(itrSimpleSplitData != m_SplitterDataList.end())
	{
		m_SplitterDataList.erase(itrSimpleSplitData);
		return true;
	}

	return false;
}

// makes the sum of the shares 1
void CSimpleSplitterMgr::Normalize()
{
	float fPercentTotal = 0.0f;

	ITRSIMPLESPLITTERDATA itrSplitData;
	for(itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		fPercentTotal += itrSplitData->m_fPercent;
	}

	if(fPercentTotal == 0.0f)
		return;

	for(itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		itrSplitData->m_fPercent *= 1.0f / fPercentTotal;
	}
}

void CSimpleSplitterMgr::Update()
{
	float fTotalWidth = (float)m_rcArea.Width();
	float fTotalHeight = (float)m_rcArea.Height();

	for(ITRSIMPLESPLITTERDATA itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		if(itrSplitData->m_pWnd && IsWindow(itrSplitData->m_pWnd->GetSafeHwnd()))
		{
			CRect rcWindow;
			itrSplitData->m_pWnd->GetWindowRect(&rcWindow);

			if(itrSplitData->m_bHorz)
			{
				float fHeight = (float)rcWindow.Height();
				if(itrSplitData->m_pSplitter)
					fHeight += itrSplitData->m_pSplitter->m_nSize;
				itrSplitData->m_fPercent = fHeight / fTotalHeight;
			}
			else
			{
				float fWidth = (float)rcWindow.Width();
				if(itrSplitData->m_pSplitter)
					fWidth += itrSplitData->m_pSplitter->m_nSize;
				itrSplitData->m_fPercent = fWidth / fTotalWidth;
			}
		}
	}
}

void CSimpleSplitterMgr::RecalcLayout(CRect* pRect)
{
	if(m_SplitterDataList.empty())
		return;

	if(pRect)
		m_rcArea = *pRect;
	else
		m_SplitterDataList.begin()->m_pWnd->GetParent()->GetClientRect(&m_rcArea);

	float fTotalWidth = (float)m_rcArea.Width();
	float fTotalHeight = (float)m_rcArea.Height();
	float fTop = (float)m_rcArea.top;
	float fLeft = (float)m_rcArea.left;

	for(ITRSIMPLESPLITTERDATA itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		if(itrSplitData->m_bHorz)
		{
			float fHeight = fTotalHeight * itrSplitData->m_fPercent;

			if(itrSplitData->m_pSplitter)
			{
				if(IsWindow(itrSplitData->m_pSplitter->GetSafeHwnd()))
					itrSplitData->m_pSplitter->SetWindowPos(NULL, m_rcArea.left, (int)fTop, m_rcArea.Width(), itrSplitData->m_pSplitter->m_nSize, SWP_NOZORDER);

				fHeight -= itrSplitData->m_pSplitter->m_nSize;
				fTop += itrSplitData->m_pSplitter->m_nSize;
			}

			if(itrSplitData->m_pWnd && IsWindow(itrSplitData->m_pWnd->GetSafeHwnd()))
				itrSplitData->m_pWnd->SetWindowPos(NULL, m_rcArea.left, (int)fTop, m_rcArea.Width(), (int)fHeight, SWP_NOZORDER);

			fTop += fHeight;
		}
		else
		{
			float fWidth = fTotalWidth * itrSplitData->m_fPercent;

			if(itrSplitData->m_pSplitter)
			{
				if(IsWindow(itrSplitData->m_pSplitter->GetSafeHwnd()))
					itrSplitData->m_pSplitter->SetWindowPos(NULL, (int)fLeft, m_rcArea.top, itrSplitData->m_pSplitter->m_nSize, m_rcArea.Height(), SWP_NOZORDER);

				fWidth -= itrSplitData->m_pSplitter->m_nSize;
				fLeft += itrSplitData->m_pSplitter->m_nSize;
			}

			if(itrSplitData->m_pWnd && IsWindow(itrSplitData->m_pWnd->GetSafeHwnd()))
				itrSplitData->m_pWnd->SetWindowPos(NULL, (int)fLeft, m_rcArea.top, (int)fWidth, m_rcArea.Height(), SWP_NOZORDER);

			fLeft += fWidth;
		}
	}
}

void CSimpleSplitterMgr::SaveSplitterState(CWinApp* pWinApp, LPCTSTR szSection, LPCTSTR szEntry)
{
	if(!pWinApp || !szSection || !szEntry || m_SplitterDataList.empty())
		return;

	std::vector<float> SizeList;
	for(ITRSIMPLESPLITTERDATA itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		SizeList.push_back(itrSplitData->m_fPercent);
	}

	if(SizeList.empty())
		return;

	float* pfData = new float[SizeList.size()];
	if(!pfData)
		return;

	for(unsigned int i = 0; i < SizeList.size(); i++)
	{
		pfData[i] = SizeList[i];
	}

	pWinApp->WriteProfileBinary(szSection, szEntry, (LPBYTE)pfData, SizeList.size() * sizeof(float));
	delete [] pfData;
}

void CSimpleSplitterMgr::LoadSplitterState(CWinApp* pWinApp, LPCTSTR szSection, LPCTSTR szEntry)
{
	if(!pWinApp || !szSection || !szEntry || m_SplitterDataList.empty())
		return;

	BYTE* pData = NULL;
	UINT dwSize = 0;
	if(!pWinApp->GetProfileBinary(szSection, szEntry, &pData, &dwSize))
		return;

	std::vector<float> SizeList;
	for(UINT nPos = 0; nPos < dwSize; nPos += sizeof(float))
	{
		if(nPos + sizeof(float) <= dwSize)
			SizeList.push_back(*(float*)(pData + nPos));
	}
	delete [] pData;

	unsigned int i = 0;
	for(ITRSIMPLESPLITTERDATA itrSplitData = m_SplitterDataList.begin(); itrSplitData != m_SplitterDataList.end(); ++itrSplitData)
	{
		if(SizeList.size() > i)
			itrSplitData->m_fPercent = SizeList[i++];
	}
}
