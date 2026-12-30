//------------------------------------------------------------------
// MPFrameLayout.cpp
//
// The layouts that arrange the controls of a frame
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframelayout.h"
#include "mpframecontainer.h"


















CMPFrameLayout::CMPFrameLayout(CMPFrameContainer* pContainer) :
	m_pContainer(pContainer)
{
	LTASSERT(m_pContainer, "Invalid container object");
}

void CMPFrameLayout::GetSize(CRect* pRect, bool bLayout)
{
	pRect->SetRect(0, 0, 0, 0);

	for(uint32 nControl = 0; nControl < m_pContainer->GetNumControls(); nControl++)
	{
		CMPFrameControl* pControl = m_pContainer->GetControl(nControl);
		if(pControl)
		{
			CRect rcControl;
			pControl->GetRect(&rcControl);

			if(bLayout)
			{
				pRect->right	= LTMAX(pRect->right, rcControl.right - rcControl.left);
				pRect->bottom	= LTMAX(pRect->bottom, rcControl.bottom - rcControl.top);
			}
			else if(nControl == 0)
			{
				*pRect = rcControl;
			}
			else
			{
				pRect->UnionRect(pRect, &rcControl);
			}
		}
	}
}

CMPFrameLayoutAbsolute::CMPFrameLayoutAbsolute(CMPFrameContainer* pContainer) :
	CMPFrameLayout(pContainer)
{
	m_eType = eLayout_Absolute;
}

void CMPFrameLayoutAbsolute::Arrange()
{
	if(!m_pContainer)
		return;

	RECT rcMargins;
	m_pContainer->GetMargins(&rcMargins);

	CRect rcArea;
	GetSize(&rcArea, false);

	for(uint32 nControl = 0; nControl < m_pContainer->GetNumControls(); nControl++)
	{
		CMPFrameControl* pControl = m_pContainer->GetControl(nControl);
		if(pControl)
		{
			CRect rcControl;
			pControl->GetRect(&rcControl);
			::OffsetRect(&rcControl, -rcArea.left, -rcArea.top);
			::OffsetRect(&rcControl, rcMargins.left, rcMargins.top);
			pControl->SetRect(rcControl);
		}
	}
}

CMPFrameLayoutBorder::CMPFrameLayoutBorder(CMPFrameContainer* pContainer) :
	CMPFrameLayout(pContainer)
{
	m_eType = eLayout_Border;

	if(pContainer)
		m_Positions.insert(m_Positions.end(), pContainer->GetNumControls(), ePosition_Center);
}

CMPFrameLayoutBorder::~CMPFrameLayoutBorder()
{
}

void CMPFrameLayoutBorder::OnInsertControl(uint32 nControl)
{
	if(m_Positions.size() >= nControl)
		m_Positions.insert(m_Positions.begin() + nControl, 1, ePosition_Center);
}

void CMPFrameLayoutBorder::OnRemoveControl(uint32 nControl)
{
	if(m_Positions.size() > nControl)
		m_Positions.erase(m_Positions.begin() + nControl);
}

void CMPFrameLayoutBorder::SetPosition(uint32 nControl, EPosition ePosition)
{
	if(m_Positions.size() > nControl)
		m_Positions[nControl] = ePosition;
}

void CMPFrameLayoutBorder::Arrange()
{
	if(!m_pContainer)
		return;

	CRect rcArea;
	m_pContainer->GetContainerRect(&rcArea);

	RECT rcMargins;
	m_pContainer->GetMargins(&rcMargins);
	rcArea.left		+= rcMargins.left;
	rcArea.top		+= rcMargins.top;
	rcArea.right	-= rcMargins.right;
	rcArea.bottom	-= rcMargins.bottom;

	//sort the controls by their positions
	std::vector<CMPFrameControl*> Controls[ePosition_Count];
	uint32 nControl;
	for(nControl = 0; nControl < m_pContainer->GetNumControls(); nControl++)
	{
		CMPFrameControl* pControl = m_pContainer->GetControl(nControl);
		if(pControl)
			Controls[m_Positions[nControl]].push_back(pControl);
	}

	CRect rcControls[ePosition_Count];

	//the top and the bottom have the whole width
	uint32 nCount = Controls[ePosition_Top].size();
	if(nCount)
	{
		rcControls[ePosition_Top] = rcArea;
		rcControls[ePosition_Top].bottom = rcControls[ePosition_Top].top;

		CSize szMax(0, 0);
		for(nControl = 0; nControl < nCount; nControl++)
		{
			CSize szControl(rcControls[ePosition_Top].Width(), 0);
			Controls[ePosition_Top][nControl]->GetMinSize(&szControl, true);
			szMax.cx = LTMAX(szMax.cx, szControl.cx);
			szMax.cy = LTMAX(szMax.cy, szControl.cy);
		}

		rcControls[ePosition_Top].bottom = rcControls[ePosition_Top].top + szMax.cy;
	}

	nCount = Controls[ePosition_Bottom].size();
	if(nCount)
	{
		rcControls[ePosition_Bottom] = rcArea;
		rcControls[ePosition_Bottom].top = rcControls[ePosition_Bottom].bottom;

		CSize szMax(0, 0);
		for(nControl = 0; nControl < nCount; nControl++)
		{
			CSize szControl(rcControls[ePosition_Bottom].Width(), 0);
			Controls[ePosition_Bottom][nControl]->GetMinSize(&szControl, true);
			szMax.cx = LTMAX(szMax.cx, szControl.cx);
			szMax.cy = LTMAX(szMax.cy, szControl.cy);
		}

		if(!Controls[ePosition_Center].empty())
			rcControls[ePosition_Bottom].top = rcControls[ePosition_Bottom].bottom - szMax.cy;
	}

	nCount = Controls[ePosition_Left].size();
	if(nCount)
	{
		rcControls[ePosition_Left] = rcArea;
		rcControls[ePosition_Left].right = rcControls[ePosition_Left].left;

		CSize szMax(0, 0);
		for(nControl = 0; nControl < nCount; nControl++)
		{
			CSize szControl(0, rcControls[ePosition_Left].Height());
			Controls[ePosition_Left][nControl]->GetMinSize(&szControl, true);
			szMax.cx = LTMAX(szMax.cx, szControl.cx);
			szMax.cy = LTMAX(szMax.cy, szControl.cy);
		}

		if(!Controls[ePosition_Top].empty())
			rcControls[ePosition_Left].top = rcControls[ePosition_Top].bottom;
		if(!Controls[ePosition_Bottom].empty())
			rcControls[ePosition_Left].bottom = rcControls[ePosition_Bottom].top;
		rcControls[ePosition_Left].right = rcControls[ePosition_Left].left + szMax.cx;
	}

	nCount = Controls[ePosition_Right].size();
	if(nCount)
	{
		rcControls[ePosition_Right] = rcArea;
		rcControls[ePosition_Right].left = rcControls[ePosition_Right].right;

		CSize szMax(0, 0);
		for(nControl = 0; nControl < nCount; nControl++)
		{
			CSize szControl(0, rcControls[ePosition_Right].Height());
			Controls[ePosition_Right][nControl]->GetMinSize(&szControl, true);
			szMax.cx = LTMAX(szMax.cx, szControl.cx);
			szMax.cy = LTMAX(szMax.cy, szControl.cy);
		}

		if(!Controls[ePosition_Top].empty())
			rcControls[ePosition_Right].top = rcControls[ePosition_Top].bottom;
		if(!Controls[ePosition_Bottom].empty())
			rcControls[ePosition_Right].bottom = rcControls[ePosition_Bottom].top;
		rcControls[ePosition_Right].left = rcControls[ePosition_Right].right - szMax.cx;
		if(!Controls[ePosition_Center].empty())
			rcControls[ePosition_Right].left = rcControls[ePosition_Right].right - szMax.cx;
	}

	//the others get the rest
	rcControls[ePosition_Center] = rcArea;
	if(!Controls[ePosition_Top].empty())
		rcControls[ePosition_Center].top = rcControls[ePosition_Top].bottom;
	if(!Controls[ePosition_Bottom].empty())
		rcControls[ePosition_Center].bottom = rcControls[ePosition_Bottom].top;
	if(!Controls[ePosition_Right].empty())
		rcControls[ePosition_Center].right = rcControls[ePosition_Right].left;
	if(!Controls[ePosition_Left].empty())
		rcControls[ePosition_Center].left = rcControls[ePosition_Left].right;

	for(uint32 nPosition = 0; nPosition < ePosition_Count; nPosition++)
	{
		nCount = Controls[nPosition].size();
		if(nCount)
		{
			for(nControl = 0; nControl < nCount; nControl++)
			{
				Controls[nPosition][nControl]->SetRect(rcControls[nPosition]);
			}
		}
	}
}
