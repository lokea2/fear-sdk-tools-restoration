#include "bdefs.h"
#include "SectorTreeNode.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"
#include <algorithm>
#include <math.h>








const CSectorTreeNode* CSectorTreeNode::GetChild(uint32 nIndex) const
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	return static_cast<const CSectorTreeNode*>(m_pChildren[nIndex]);
}

CSectorTreeNode* CSectorTreeNode::GetChild(uint32 nIndex)
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	return static_cast<CSectorTreeNode*>(m_pChildren[nIndex]);
}

void CSectorTreeNode::SetChild(uint32 nIndex, CSectorTreeNode* pChild)
{
	LTASSERT(nIndex < 2, "Error: Invalid BSP node index");
	m_pChildren[nIndex] = pChild;
}

uint32 CSectorTreeNode::GetDepth() const
{
	const uint32 nLeft = m_pChildren[0] ? static_cast<const CSectorTreeNode*>(m_pChildren[0])->GetDepth() : 0;
	if (m_pChildren[1])
	{
		const uint32 nRight = static_cast<const CSectorTreeNode*>(m_pChildren[1])->GetDepth();
		if (nLeft < nRight)
			return nRight + 1;
	}
	return nLeft + 1;
}

struct SSectorSplitEvent
{
	SSectorSplitEvent(float fPosition, bool bEnter) : m_fPosition(fPosition), m_bEnter(bEnter) {}

	float m_fPosition;
	bool m_bEnter;

	bool operator<(const SSectorSplitEvent& Other) const
	{
		return m_fPosition < Other.m_fPosition;
	}
};

bool SplitSectors(const CMoArray<CConvexRegion*>& Regions, uint32& nAxis, float& fSplit,
	CMoArray<uint32>& Crossing, CMoArray<uint32>& Left, CMoArray<uint32>& Right)
{
	// slack added to the region bounds. A named constant in retail; the name is not known.
	static const float k_fSectorEpsilon = 0.1f;
	if (!Regions.GetSize())
		return false;

	if (Regions.GetSize() < 4)
	{
		for (uint32 nRegion = 0; nRegion < Regions.GetSize(); ++nRegion)
		{
			Crossing.Append(nRegion);
		}
		nAxis = 3;
		return true;
	}

	uint32 nBestAxis = 3;
	float fBestSplit = 0.0f;
	uint32 nBestScore = uint32(-1);
	for (uint32 nDimension = 0; nDimension < 3; ++nDimension)
	{
		static std::vector<SSectorSplitEvent> Events;
		Events.clear();
		for (uint32 nRegion = 0; nRegion < Regions.GetSize(); ++nRegion)
		{
			const CConvexRegion* pRegion = Regions.Get(nRegion);
			Events.push_back(SSectorSplitEvent(pRegion->m_vMin[nDimension] - k_fSectorEpsilon, true));
			Events.push_back(SSectorSplitEvent(pRegion->m_vMax[nDimension] + k_fSectorEpsilon, false));
		}
		std::stable_sort(Events.begin(), Events.end());

		uint32 nCrossing = 0;
		uint32 nLeft = 0;
		for (uint32 nEvent = 0; nEvent < Events.size() - 1; ++nEvent)
		{
			if (Events[nEvent].m_bEnter)
			{
				++nCrossing;
			}
			else
			{
				--nCrossing;
				++nLeft;
			}
			uint32 nRight = Regions.GetSize() - nLeft - nCrossing;
			if (nLeft && nRight)
			{
				float fDifference = static_cast<float>(static_cast<int32>(nRight) - static_cast<int32>(nLeft));
				float fBalance = static_cast<float>(fabs(fDifference)) / (nLeft + nRight);
				uint32 nScore = nCrossing * 6 - static_cast<int32>(fBalance * -100.0f);
				if (nScore < nBestScore)
				{
					nBestAxis = nDimension;
					fBestSplit = (Events[nEvent].m_fPosition + Events[nEvent + 1].m_fPosition) / 2.0f;
					nBestScore = nScore;
				}
			}
		}
	}

	nAxis = nBestAxis;
	fSplit = fBestSplit;
	if (nAxis == 3)
	{
		for (uint32 nRegion = 0; nRegion < Regions.GetSize(); ++nRegion)
		{
			Crossing.Append(nRegion);
		}
	}
	else
	{
		for (uint32 nRegion = 0; nRegion < Regions.GetSize(); ++nRegion)
		{
			const CConvexRegion* pRegion = Regions.Get(nRegion);
			if (pRegion->m_vMax[nAxis] + k_fSectorEpsilon < fSplit)
				Left.Append(nRegion);
			else if (pRegion->m_vMin[nAxis] - k_fSectorEpsilon > fSplit)
				Right.Append(nRegion);
			else
				Crossing.Append(nRegion);
		}
		if (!Left.GetSize() || !Right.GetSize())
		{
			nAxis = 3;
			fSplit = 0.0f;
			for (uint32 nRegion = 0; nRegion < Left.GetSize(); ++nRegion)
			{
				Crossing.Append(Left.Get(nRegion));
			}
			for (uint32 nRegion = 0; nRegion < Right.GetSize(); ++nRegion)
			{
				Crossing.Append(Right.Get(nRegion));
			}
			Left.Term();
			Right.Term();
		}
	}
	return true;
}


CConvexRegionPoly::CConvexRegionPoly()
{
}

CConvexRegionPoly::~CConvexRegionPoly()
{
}

CSectorTreeNode::CSectorTreeNode()
{
}

CSectorTreeNode::~CSectorTreeNode()
{
}

void CSectorTreeNode::Save(ILTOutConverter& OutFile) const
{
	OutFile << m_Sectors.GetSize();
	for (uint32 nSector = 0; nSector < m_Sectors.GetSize(); ++nSector)
		OutFile << m_Sectors.Get(nSector)->m_nSaveIndex;
	OutFile << m_nAxis;
	OutFile << m_fSplit;
	OutFile << (m_pChildren[0] ? m_pChildren[0]->m_nSaveIndex : uint32(-1));
	OutFile << (m_pChildren[1] ? m_pChildren[1]->m_nSaveIndex : uint32(-1));
	if (m_pChildren[0])
		static_cast<const CSectorTreeNode*>(m_pChildren[0])->Save(OutFile);
	if (m_pChildren[1])
		static_cast<const CSectorTreeNode*>(m_pChildren[1])->Save(OutFile);
}
