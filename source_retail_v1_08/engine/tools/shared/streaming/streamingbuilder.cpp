#include "bdefs.h"
#include "PreWorld.h"
#include "streamingtreenode.h"
#include "SectorVisGeometry.h"
#include "iltoutconverter.h"
#include "streamingregion.h"
#include "stringtable.h"
#include "SectorTreeNode.h"
#include "ltstrutils.h"
#include "streamingbuilder.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "PrefabRef.h"
#include "node_ops.h"
#include "resourceextensions.h"
#include <ctype.h>
#include <fstream>
#include <sys/stat.h>

static bool GetStreamingMemoryLimit(CWorldNode& Node, const char* pszProperty, uint32& nLimit)
{
	CRealProp* pProp = static_cast<CRealProp*>(Node.m_PropList.GetMatchingProp(pszProperty, LT_PT_REAL));
	if (!pProp)
		return false;
	nLimit = static_cast<uint32>(static_cast<uint64>(pProp->m_Value * 1048576.0f + 0.5f));
	return true;
}

bool CStreamingBuilder::IsWorldModelClass(const char* pszClass, HCLASSMODULE hModule)
{
	ClassDef* pClass = cb_FindClass(hModule, pszClass);
	if (!pClass)
		return false;
	return cb_IsClassFlagSet(hModule, pClass, CF_WORLDMODEL) != NULL;
}

CStreamingBuilder::SResourceInfo::SResourceInfo() : m_nSize(0)
{
}

CStreamingBuilder::SResourceInfo::~SResourceInfo()
{
	DeleteAndClearArray(m_Dependencies);
}

uint32 CStreamingBuilder::GetResourceSize(const char* pszResource)
{
	if (!m_pSource)
		return 0;

	std::string sPath;
	if (!m_pSource->GetFullPath(pszResource, sPath))
		return 0;

	struct _stat Stat;
	if (_stat(sPath.c_str(), &Stat))
		return 0;

	return Stat.st_size;
}

//the names of the regions are in brackets
static bool IsAssetSection(const char* pszLine)
{
	if (pszLine && *pszLine && *pszLine == '[')
		return true;
	return false;
}

void CStreamingBuilder::ReportObjectResource(uint32 nSeverity, const char* pszName,
	uint32 nSourceID, const char* pszMessage, va_list Args)
{
	if (m_pSource)
	{
		char szMessage[512];
		LTVSNPrintF(szMessage, LTARRAYSIZE(szMessage), pszMessage, Args);
		m_pSource->Report(static_cast<int32>(nSeverity), pszName, nSourceID, szMessage);
	}
}

bool CStreamingBuilder::IsResourceObjectClass(const char* pszClass, HCLASSMODULE)
{
	const char* aClasses[] = { "StreamingLink", "StreamingRegion", "AINavMesh", "AINodeStalk" };
	for (uint32 nClass = 0; nClass < LTARRAYSIZE(aClasses); ++nClass)
	{
		if (!LTStrICmp(pszClass, aClasses[nClass]))
			return false;
	}
	return true;
}

bool CStreamingBuilder::IsRenderableBrush(CEditBrush& Brush)
{
	CStringProp* pType = static_cast<CStringProp*>(Brush.m_PropList.GetMatchingProp("Type", LT_PT_STRING));
	if (!pType)
		return false;
	const char* pszType = pType->GetString();
	if (!LTStrICmp(pszType, "Normal") || !LTStrICmp(pszType, "RenderOnly") ||
		!LTStrICmp(pszType, "NonSolid"))
		return true;
	return false;
}

//returns false at the end of the file
static bool ReadAssetLine(std::istream& AssetFile, std::string& sLine)
{
	sLine.resize(0);
	sLine.reserve(256);
	std::getline<char, std::char_traits<char>, std::allocator<char> >(AssetFile, sLine, '\n');

	return !AssetFile.eof() || (sLine.size() > 0);
}

static void TrimAssetLine(std::string& sLine)
{
	std::string::iterator iChar;
	for (iChar = sLine.begin(); iChar != sLine.end(); ++iChar)
		if (!isspace(*iChar))
			break;
	if (iChar != sLine.begin())
		sLine.erase(sLine.begin(), iChar);

	for (iChar = sLine.begin(); iChar != sLine.end(); ++iChar)
	{
		if (*iChar == ';')
		{
			sLine.erase(iChar, sLine.end());
			break;
		}
	}

	std::string::iterator iEnd = sLine.begin();
	for (iChar = sLine.begin(); iChar != sLine.end(); ++iChar)
		if (!isspace(*iChar))
			iEnd = iChar + 1;
	if (iEnd != sLine.end())
		sLine.erase(iEnd, sLine.end());
}

void CStreamingBuilder::Report(uint32 nSeverity, const CConvexRegion& Region, const char* pszMessage, ...)
{
	const uint32 nSourceID = Region.m_nSourceID;
	const char* pszName = Region.m_sName.c_str();
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, pszName, nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, const CStreamingRegion& Region, const char* pszMessage, ...)
{
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, Region.m_sName.c_str(), Region.m_nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, const CLinkingRegion& Link, const char* pszMessage, ...)
{
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, Link.m_sName.c_str(), Link.m_nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, const CObjectResourceArea& Area, const char* pszMessage, ...)
{
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, Area.m_sName.c_str(), Area.m_nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, CWorldNode& Node, CWorldNode* pPrefab, const char* pszMessage, ...)
{
	va_list Args;
	va_start(Args, pszMessage);
	const uint32 nSourceID = pPrefab ? pPrefab->GetUniqueID() : Node.GetUniqueID();
	ReportObjectResource(nSeverity, Node.GetName(), nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, const CSector& Sector, const char* pszMessage, ...)
{
	const uint32 nSourceID = Sector.m_nSourceID;
	const char* pszName = Sector.m_sName.c_str();
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, pszName, nSourceID, pszMessage, Args);
	va_end(Args);
}

void CStreamingBuilder::Report(uint32 nSeverity, const char* pszMessage, ...)
{
	va_list Args;
	va_start(Args, pszMessage);
	ReportObjectResource(nSeverity, "", uint32(-1), pszMessage, Args);
	va_end(Args);
}

CStreamingRegion* CStreamingBuilder::CreateStreamingRegion(CWorldNode& Node, CWorldNode* pPrefab)
{
	CStreamingRegion* pRegion = new CStreamingRegion;
	if (!pRegion)
	{
		Report(3, Node, pPrefab, "Error allocating memory to convert node into streaming region");
		return NULL;
	}
	pRegion->m_sName = Node.GetName();
	pRegion->m_nSourceID = Node.GetUniqueID();
	CRealProp* pProp = static_cast<CRealProp*>(Node.m_PropList.GetMatchingProp("MemoryLimit", LT_PT_REAL));
	if (pProp)
	{
		pRegion->m_nMemoryLimit = static_cast<uint32>(static_cast<uint64>(pProp->m_Value * 1048576.0f + 0.5f));
		return pRegion;
	}

	Report(2, *pRegion, "Encountered streaming region without a memory limit property associated with it. Ignoring region.");
	delete pRegion;
	return NULL;
}

CLinkingRegion* CStreamingBuilder::CreateLinkingRegion(CWorldNode& Node, CWorldNode* pPrefab)
{
	CLinkingRegion* pLink = new CLinkingRegion;
	if (!pLink)
	{
		Report(3, Node, pPrefab, "Error allocating memory to convert node into linking region");
		return NULL;
	}
	pLink->m_sName = Node.GetName();
	pLink->m_nSourceID = Node.GetUniqueID();
	CStringProp* pProp = static_cast<CStringProp*>(Node.m_PropList.GetMatchingProp("LinkTo", LT_PT_STRING));
	if (pProp)
	{
		pLink->m_sLinkTo = pProp->GetString();
		return pLink;
	}

	Report(2, *pLink, "Encountered linking region without a link to property associated with it. Ignoring region.");
	delete pLink;
	return NULL;
}

bool CStreamingBuilder::ValidateRegions()
{
	bool bError = false;
	uint32 nRegion = 0;
	while (nRegion < m_pData->m_Regions.GetSize())
	{
		const CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		const char* pszName = pRegion->m_sName.c_str();
		if (!LTStrICmp(pszName, "Global"))
		{
			Report(2, *pRegion, "Encountered a streaming region that was named the same as the reserved name for the global streaming region. This causes severe issues and therefore further processing cannot occur.");
			bError = true;
		}
		const uint32& nNextRegion = nRegion + 1;
		++nRegion;
		for (; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
		{
			const CStreamingRegion* pOther = m_pData->m_Regions[nRegion];
			if (!LTStrICmp(pszName, pOther->m_sName.c_str()))
			{
				Report(2, *pOther, "Encountered a streaming region with a duplicate name. This causes severe issues and therefore further processing cannot occur.");
				bError = true;
			}
		}
		nRegion = nNextRegion;
	}
	return !bError;
}

CStreamingRegion* CStreamingBuilder::FindAssetSection(const char* pszLine, uint32 nLine)
{
	std::string sSection(pszLine + 1);
	uint32 nRegion = 0;
	std::string::iterator iChar;
	for (iChar = sSection.begin(); iChar != sSection.end(); ++iChar)
		if (!isspace(*iChar))
			break;
	if (iChar != sSection.begin())
		sSection.erase(sSection.begin(), iChar);

	std::string::iterator iEnd = sSection.begin();
	for (iChar = sSection.begin(); iChar != sSection.end(); iChar++)
	{
		if (*iChar == ']')
			break;
		if (!isspace(*iChar))
			iEnd = iChar + 1;
	}
	if (iEnd != sSection.end())
		sSection.erase(iEnd, sSection.end());

	for (; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		const char* pszSection = sSection.c_str();
		const char* pszRegion = pRegion->m_sName.c_str();
		if (!LTStrICmp(pszRegion, pszSection))
			return pRegion;
	}
	const char* pszSection = sSection.c_str();
	if (!LTStrICmp(pszSection, "Global"))
		return &m_pData->m_GlobalRegion;
	pszSection = sSection.c_str();
	if (LTStrICmp(pszSection, "Manual Assets"))
	{
		pszSection = sSection.c_str();
		if (LTStrICmp(pszSection, "Automatic Assets"))
			Report(1, "Asset List (%d): Encountered an unexpected section code in the level asset file: %s", nLine, sSection.c_str());
	}
	return NULL;
}

uint8 CStreamingBuilder::IsSkyPortal(CWorldNode& Node, CWorldNode* pPrefab)
{
	CStringProp* pType = static_cast<CStringProp*>(Node.m_PropList.GetMatchingProp("Type", LT_PT_STRING));
	if (!pType)
	{
		Report(2, Node, pPrefab, "Encountered brush without a corresponding type property. Ignoring brush resources.");
		return false;
	}
	return !LTStrICmp(pType->GetString(), "SkyPortal");
}

bool CStreamingBuilder::IsStreamableResource(const char* pszName)
{
	if (CResExtUtil::IsFileOfType(pszName, "dds") ||
		CResExtUtil::IsFileOfType(pszName, "wav") ||
		CResExtUtil::IsFileOfType(pszName, "xsb") ||
		CResExtUtil::IsFileOfType(pszName, "xwb") ||
		CResExtUtil::IsFileOfType(pszName, "Mesh00p"))
		return true;
	return false;
}

bool CStreamingBuilder::IsGlobalAsset(const char* pszAsset)
{
	if (!IsStreamableResource(pszAsset))
		return true;

	const uint32 nRegions = m_pData->m_Regions.GetSize();
	uint32 nMatches = 0;
	for (uint32 nRegion = 0; nRegion < nRegions; ++nRegion)
	{
		if (m_pData->m_Regions.Get(nRegion)->m_Assets.Contains(pszAsset))
			++nMatches;
	}
	if (nMatches >= nRegions)
		return true;
	return false;
}

bool CStreamingBuilder::RemoveEmptyRegions()
{
	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); )
	{
		CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); )
		{
			CLinkingRegion* pLink = pRegion->m_Links[nLink];
			if (!pLink->m_Regions.GetSize())
			{
				Report(1, *pLink, "Found a linking region with no contained brushes. This linking region will be ignored");
				delete pLink;
				pRegion->m_Links.Remove(nLink);
				continue;
			}
			++nLink;
		}
		if (pRegion->m_Regions.GetSize() || pRegion->m_Links.GetSize())
			++nRegion;
		else
		{
			Report(1, *pRegion, "Found a streaming region with no contained brushes. This streaming region will be ignored");
			delete pRegion;
			m_pData->m_Regions.Remove(nRegion);
		}
	}
	return true;
}

CStreamingBuilder::SResourceInfo* CStreamingBuilder::FindResource(const char* pszResource)
{
	if (!pszResource)
		return NULL;
	if (!*pszResource)
		return NULL;

	TResourceMap::iterator iResource = m_ResourceCache.find(pszResource);
	if (iResource != m_ResourceCache.end())
		return iResource->second;

	SResourceInfo* pResource = new SResourceInfo;
	if (!pResource)
	{
		Report(3, "Unable to allocate memory for the cached file information");
		return NULL;
	}

	pResource->m_sName = pszResource;
	pResource->m_nSize = GetResourceSize(pszResource);
	GetResourceDependencies(pszResource, pResource->m_Dependencies);
	m_ResourceCache.insert(TResourceMap::value_type(pResource->m_sName.c_str(), pResource));
	return pResource;
}

bool CStreamingBuilder::GetResourceDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies)
{
	if (!m_pSource)
		return false;

	m_pSource->GetDependencies(pszResource, Dependencies);
	for (uint32 nDependency = 0; nDependency < Dependencies.GetSize(); ++nDependency)
	{
		for (uint32 nOther = nDependency + 1; nOther < Dependencies.GetSize(); )
		{
			std::string* const& pOther = Dependencies.Get(nOther);
			std::string* const& pDependency = Dependencies.Get(nDependency);
			const char* pszOther = pOther->c_str();
			const char* pszDependency = pDependency->c_str();
			if (!LTStrICmp(pszDependency, pszOther))
			{
				// Retail discards the duplicate pointer without freeing it.
				Dependencies.Remove(nOther);
			}
			else
				++nOther;
		}
	}
	return true;
}

void CStreamingBuilder::RemoveStreamingNodes(CEditRegion& Region, CWorldNode* pNode,
	CMoArray<CWorldNode*>& InfoObjects)
{
	if (!pNode)
		return;

	if (pNode->GetType() == Node_Object)
	{
		const char* pszClass = pNode->GetClassName();
		if (!LTStrICmp(pszClass, "StreamingLink") || !LTStrICmp(pszClass, "StreamingRegion"))
		{
			no_DestroyNode(&Region, pNode, TRUE);
			return;
		}
		if (!LTStrICmp(pszClass, "StreamingInfo"))
			InfoObjects.Append(pNode);
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
		RemoveStreamingNodes(Region, pNode->m_Children.GetNext(Pos), InfoObjects);
}

CConvexRegion* CStreamingBuilder::CreateConvexRegion(CEditBrush* pBrush, CWorldNode* pPrefab,
	const LTMatrix& Transform)
{
	if (!pBrush)
		return NULL;

	CConvexRegion* pRegion = new CConvexRegion;
	if (!pRegion)
	{
		Report(3, "Failed to allocate sector %s", pBrush->GetName());
		return NULL;
	}
	if (pPrefab) pRegion->m_nSourceID = pPrefab->GetUniqueID();
	else pRegion->m_nSourceID = pBrush->GetUniqueID();
	pRegion->m_sName = pBrush->GetName();

	for (uint32 nPoly = 0; nPoly < pBrush->m_Polies.GetSize(); ++nPoly)
	{
		CEditPoly* pSource = pBrush->m_Polies.Get(nPoly);

		CConvexRegionPoly* pPoly = new CConvexRegionPoly;
		if (!pPoly)
		{
			Report(3, *pRegion, "Failed to allocate sector poly");
			delete pRegion;
			return NULL;
		}

		const uint32 nVerts = pSource->NumVerts();
		pPoly->m_Vertices.SetSize(nVerts);

		if (pPrefab)
		{
			for (uint32 nVert = 0; nVert < nVerts; ++nVert)
			{
				pPoly->m_Vertices.Get(nVert) = Transform * pSource->Pt(nVert);
			}
		}
		else
		{
			for (uint32 nVert = 0; nVert < nVerts; ++nVert)
			{
				const uint32 nPoint = pSource->Index(nVert);
				CMoArray<CEditVert>& Points = pSource->m_pBrush->m_Points;

				LTVector& vPoint = pPoly->m_Vertices.Get(nVert);
				vPoint = Points.Get(nPoint);
			}
		}


		if (!pPoly->UpdatePlane())
		{
			const LTVector vCenter = pPoly->GetCenter();
			Report(1, *pRegion, "Found polygon that was not usable. This could be because the polygon has no area, is concave, or is nonplanar. Poly midpoint: (%.2f %.2f %.2f). Skipping polygon.",
				vCenter.x, vCenter.y, vCenter.z);
			delete pPoly;
		}
		else
		{
			pRegion->m_Polies.Append(pPoly);
		}
	}

	pRegion->UpdateBounds();

	if (!pRegion->IsConvex(0.1f))
	{
		pRegion->Flip();
		if (!pRegion->IsConvex(0.1f))
		{
			Report(1, *pRegion, "Found concave sector. Sector brushes must be convex. Skipping sector.");
			delete pRegion;
			return NULL;
		}
	}

	if (!pRegion->IsClosed(0.1f))
	{
		Report(1, *pRegion, "Found open sector. Sectors must be closed brushes. Skipping sector.");
		delete pRegion;
		return NULL;
	}

	return pRegion;
}

CObjectResourceArea* CStreamingBuilder::CreateResourceArea(CWorldNode& Node, CWorldNode* pPrefab)
{
	CObjectResourceArea* pArea = new CObjectResourceArea;
	if (!pArea)
	{
		Report(3, Node, pPrefab, "Error allocating memory to convert node into resource area");
		return NULL;
	}

	pArea->m_sName = Node.GetName();
	pArea->m_nSourceID = Node.GetUniqueID();
	pArea->m_Transform = Node.GetTransform();

	CBoolProp* pGlobal = static_cast<CBoolProp*>(Node.m_PropList.GetMatchingProp("GlobalResourceOverride", LT_PT_BOOL));
	if (pGlobal)
		pArea->m_bGlobal = pGlobal->m_Value != 0;
	else
	{
		Report(2, *pArea, "Encountered a object resource area without a global resource property associated with it. Ignoring resource area.");
		delete pArea;
		return NULL;
	}

	CVectorProp* pDims = static_cast<CVectorProp*>(Node.m_PropList.GetMatchingProp("Dims", LT_PT_VECTOR));
	if (pDims)
		pArea->m_vDims = pDims->m_Vector;
	else
	{
		Report(2, *pArea, "Encountered a object resource area without a dimensions property associated with it. Ignoring resource area.");
		delete pArea;
		return NULL;
	}

	std::string sRegions;
	CStringProp* pRegions = static_cast<CStringProp*>(Node.m_PropList.GetMatchingProp("StreamingRegions", LT_PT_STRING));
	if (pRegions)
	{
		sRegions = pRegions->GetString();
		if (!sRegions.empty())
		{
			size_t nStart = 0;
			size_t nEnd = sRegions.find(",", nStart);
			while (nEnd != static_cast<size_t>(-1))
			{
				sRegions[nEnd] = '\0';
				const char* pszRegion = sRegions.c_str() + nStart;
				if (pszRegion && *pszRegion)
				{
					for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
					{
						CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
						const char* pszName = pRegion->m_sName.c_str();
						if (!LTStrICmp(pszName, pszRegion))
						{
							pArea->m_StreamingRegions.Append(pRegion);
							break;
						}
					}
				}
				nStart = nEnd + 1;
				nEnd = sRegions.find(",", nStart);
			}
			const char* pszRegion = sRegions.c_str() + nStart;
			if (pszRegion && *pszRegion)
			{
				for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
				{
					CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
					const char* pszName = pRegion->m_sName.c_str();
					if (!LTStrICmp(pszName, pszRegion))
					{
						pArea->m_StreamingRegions.Append(pRegion);
						break;
					}
				}
			}
			sRegions.clear();
		}
		return pArea;
	}

	Report(2, *pArea, "Encountered a object resource area without a streaming regions property associated with it. Ignoring resource area.");
	delete pArea;
	return NULL;
}

bool CStreamingBuilder::CollectRegions(CWorldNode* pNode, CStreamingRegion* pParentRegion, CLinkingRegion* pParentLink,
	CWorldNode* pPrefab, const LTMatrix& Transform, bool bIncludePrefabs, bool& bFoundStreamingInfo)
{
	if (!pNode)
		return true;

	CStreamingRegion* pRegion = pParentRegion;
	CLinkingRegion* pLink = pParentLink;
	if (pNode->GetType() == Node_Brush)
	{
		if (pParentRegion || pParentLink)
		{
			CConvexRegion* pVolume = CreateConvexRegion(pNode->AsBrush(), pPrefab, Transform);
			if (pVolume)
			{
				if (pParentLink)
					pParentLink->m_Regions.Append(pVolume);
				else
					pParentRegion->m_Regions.Append(pVolume);



			}
		}
	}
	else if (pNode->GetType() == Node_Object)
	{
		const char* pszClass = pNode->GetClassName();
		if (!LTStrICmp(pszClass, "StreamingRegion"))
		{
			if (pRegion)
				Report(2, *pNode, pPrefab, "Found a streaming region object embedded within another streaming region object. This object will be ignored");
			else
			{
				CStreamingRegion* pChildRegion = CreateStreamingRegion(*pNode->AsObject(), pPrefab);
				if (pChildRegion)
				{
					m_pData->m_Regions.Append(pChildRegion);
					pRegion = pChildRegion;




				}
			}
		}
		else if (!LTStrICmp(pszClass, "StreamingLink"))
		{
			if (!pRegion)
				Report(2, *pNode, pPrefab, "Found a linking region outside of a streaming region. Ignoring this linking region");
			else if (pLink)
				Report(2, *pNode, pPrefab, "Found a linking region within another linking region. Ignoring this linking region");
			else
			{
				CLinkingRegion* pChildLink = CreateLinkingRegion(*pNode->AsObject(), pPrefab);
				if (pChildLink)
				{
					pRegion->m_Links.Append(pChildLink);
					pLink = pChildLink;




				}
			}
		}
		else if (pRegion)
			Report(2, *pNode, pPrefab, "Found a non streaming object beneath a streaming region. This is invalid and the object must be removed from beneath the streaming region");
		else if (LTStrIEquals(pszClass, "StreamingInfo"))
		{
			if (bFoundStreamingInfo)
				Report(2, *pNode, pPrefab, "Found more than one streaming info object. This object will be ignored.");
			else if (GetStreamingMemoryLimit(*pNode, "GlobalLimit", m_pData->m_GlobalRegion.m_nMemoryLimit) &&
				GetStreamingMemoryLimit(*pNode, "StreamingLimit", m_pData->m_nStreamingMemory))
			{
				m_pData->m_vStart = pNode->GetPos();
				bFoundStreamingInfo = true;
			}
			else
				Report(3, *pNode, pPrefab, "Found a streaming info object that did not contain all of the necessary properties. Please make sure to get the latest object code and update world properties.");
		}
	}
	else if (pNode->GetType() == Node_PrefabRef && bIncludePrefabs)
	{
		CWorldNode* pSource = pPrefab ? pPrefab : pNode;
		LTMatrix LocalTransform;
		pNode->GetTransform().ToMatrix(LocalTransform);
		const LTMatrix PrefabTransform = Transform * LocalTransform;
		if (!CollectRegions(const_cast<CWorldNode*>(static_cast<CPrefabRef*>(pNode)->GetPrefabTree()), pRegion, pLink, pSource,
			PrefabTransform, bIncludePrefabs, bFoundStreamingInfo))
			return false;
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
	{
		if (!CollectRegions(pNode->m_Children.GetNext(Pos), pRegion, pLink, pPrefab, Transform, bIncludePrefabs, bFoundStreamingInfo))
			return false;
	}
	return true;
}

bool CStreamingBuilder::ResolveLinks()
{
	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); )
		{
			CLinkingRegion* pLink = pRegion->m_Links[nLink];
			pLink->m_pLink = NULL;
			for (uint32 nTarget = 0; nTarget < m_pData->m_Regions.GetSize(); ++nTarget)
			{
				CStreamingRegion* pTarget = m_pData->m_Regions.Get(nTarget);
				const char* pszTarget = pTarget->m_sName.c_str();
				const char* pszLink = pLink->m_sLinkTo.c_str();
				if (!LTStrICmp(pszLink, pszTarget))
				{
					pLink->m_pLink = pTarget;
					break;
				}
			}
			if (!pLink->m_pLink || pLink->m_pLink == pRegion)
			{
				Report(2, *pLink, "This linking region was either pointing to an invalid streaming region or to its parent streaming region. This linking region will be ignored.");
				for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
				{
					pRegion->m_Regions.Append(pLink->m_Regions[nVolume]);









				}
				pLink->m_Regions.Term();
				delete pLink;
				pRegion->m_Links.Remove(nLink);
			}
			else
				++nLink;
		}
	}
	return true;
}

void CStreamingBuilder::AssignSectors(const CPreSectorList& Visibility)
{
	if (!m_pData->m_Regions.GetSize())
		return;

	for (uint32 nSector = 0; nSector < Visibility.GetNumSectors(); ++nSector)
	{
		const CSector* pSector = Visibility.GetSector(nSector);
		bool bAssigned = false;
		for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
		{
			CStreamingRegion* pRegion = m_pData->m_Regions[nRegion];
			bool bIntersect = false;
			for (uint32 nVolume = 0; nVolume < pRegion->m_Regions.GetSize(); ++nVolume)
			{
				if (pSector->Intersects(*pRegion->m_Regions[nVolume], -2.0f))
				{
					bIntersect = true;
					break;
				}
			}
			for (uint32 nLink = 0; !bIntersect && nLink < pRegion->m_Links.GetSize(); ++nLink)
			{
				const CLinkingRegion* pLink = pRegion->m_Links[nLink];
				for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
				{
					if (pSector->Intersects(*pLink->m_Regions[nVolume], -2.0f))
					{
						bIntersect = true;
						break;
					}
				}
			}

			if (bIntersect)
			{
				if (bAssigned)
				{
					LTVector vCenter = (pSector->m_vMax + pSector->m_vMin) * 0.5f + m_vWorldOffset;
					Report(2, *pSector, "Found sector (%.2f, %.2f, %.2f) that is located within multiple streaming regions, this sector will only be placed in one of the regions!",
						vCenter.x, vCenter.y, vCenter.z);
					break;
				}
				pRegion->m_Sectors.Append(pSector);
				bAssigned = true;
			}
		}
		if (!bAssigned)
		{
			LTVector vCenter = (pSector->m_vMax + pSector->m_vMin) * 0.5f + m_vWorldOffset;
			Report(1, *pSector, "Found sector (%.2f, %.2f, %.2f) that is not located within any streaming regions.",
				vCenter.x, vCenter.y, vCenter.z);
		}
	}
}

void CStreamingBuilder::ExpandWorldModelBounds(CWorldNode* pNode, LTRect3f& Bounds,
	const LTRigidTransform& Transform, bool bIncludePrefabs, HCLASSMODULE hModule)
{
	if (!pNode)
		return;

	if (pNode->GetType() == Node_Brush)
	{
		CEditBrush* pBrush = pNode->AsBrush();
		if (IsRenderableBrush(*pBrush))
		{
			for (uint32 nPoint = 0; nPoint < pBrush->m_Points.GetSize(); ++nPoint)
			{
				const LTVector vPoint = Transform * pBrush->m_Points.Get(nPoint);
				Bounds.m_vMin.Min(vPoint);
				Bounds.m_vMax.Max(vPoint);
			}
		}
	}
	else if (pNode->GetType() == Node_Object)
	{
		if (!IsResourceObjectClass(pNode->GetClassName(), hModule))
			return;
	}
	else if (pNode->GetType() == Node_PrefabRef && bIncludePrefabs)
	{
		const LTRigidTransform PrefabTransform = Transform * pNode->GetTransform();
		CWorldNode* pTree = const_cast<CWorldNode*>(static_cast<CPrefabRef*>(pNode)->GetPrefabTree());
		ExpandWorldModelBounds(pTree, Bounds, PrefabTransform, bIncludePrefabs, hModule);
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		ExpandWorldModelBounds(pChild, Bounds, Transform, bIncludePrefabs, hModule);
	}
}

void CStreamingBuilder::PromoteGlobalAssets()
{
	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		CRegionAssetList& Assets = m_pData->m_Regions.Get(nRegion)->m_Assets;
		for (CRegionAssetList::TAssetMap::iterator iAsset = Assets.m_Assets.begin(); iAsset != Assets.m_Assets.end(); ++iAsset)
		{
			if (IsGlobalAsset(iAsset->first))
			{
				SRegionAsset* pAsset = iAsset->second;
				pAsset->m_bGlobal = true;
				m_pData->m_GlobalRegion.m_Assets.Add(*pAsset);
			}
		}
	}
}

void CStreamingBuilder::RemoveGlobalAssetsFromRegions()
{
	const CRegionAssetList& Global = m_pData->m_GlobalRegion.m_Assets;
	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		CRegionAssetList::TAssetMap::const_iterator iAsset = Global.m_Assets.begin();
		if (iAsset != Global.m_Assets.end())
		{
			CRegionAssetList& Assets = pRegion->m_Assets;
			do
			{
				Assets.Remove(iAsset->first);
				++iAsset;
			} while (iAsset != Global.m_Assets.end());
		}
	}
}

bool CStreamingBuilder::RemoveStreamingObjects(CEditRegion& Region, CWorldNode& RootNode)
{
	CMoArray<CWorldNode*> InfoObjects;
	RemoveStreamingNodes(Region, &Region.m_RootNode, InfoObjects);
	for (uint32 nInfo = 0; nInfo < InfoObjects.GetSize(); ++nInfo)
		no_DestroyNode(&Region, InfoObjects[nInfo], FALSE);
	return true;
}

// During construction the flat link array owns every link. Detach borrowed links before deleting a partial tree.
CStreamingTreeNode* CStreamingBuilder::BuildStreamingTree(const CMoArray<CStreamingTreeLink*>& Links)
{
	if (!Links.GetSize())
		return NULL;
	CStreamingTreeNode* pNode = new CStreamingTreeNode;
	if (!pNode)
	{
		Report(3, "Unable to allocate memory for AABSP tree node");
		return NULL;
	}
	CMoArray<CConvexRegion*> Regions;
	Regions.SetSize(Links.GetSize());
	for (uint32 nLink = 0; nLink < Links.GetSize(); ++nLink)
	{
		CConvexRegion*& pRegion = Regions.Get(nLink);
		pRegion = Links.Get(nLink)->m_pRegion;
	}

	CMoArray<uint32> Crossing;
	CMoArray<uint32> Left;
	CMoArray<uint32> Right;
	if (!SplitSectors(Regions, pNode->m_nAxis, pNode->m_fSplit, Crossing, Left, Right))
	{
		delete pNode;
		return NULL;
	}

	pNode->m_Links.SetSize(Crossing.GetSize());
	for (uint32 nLink = 0; nLink < Crossing.GetSize(); ++nLink)
	{
		const uint32 nIndex = Crossing.Get(nLink);
		CStreamingTreeLink*& pLink = pNode->m_Links.Get(nLink);
		pLink = Links.Get(nIndex);
	}

	if (Left.GetSize() > 0)
	{
		CMoArray<CStreamingTreeLink*> ChildLinks;
		ChildLinks.SetSize(Left.GetSize());
		for (uint32 nLink = 0; nLink < Left.GetSize(); ++nLink)
			ChildLinks.Get(nLink) = Links.Get(Left.Get(nLink));
		CStreamingTreeNode* pChild = BuildStreamingTree(ChildLinks);
		if (!pChild)
		{
			DeleteAndClearArray(ChildLinks);
			delete pNode;
			return NULL;
		}
		pNode->SetChild(0, pChild);
	}

	if (Right.GetSize() > 0)
	{
		CMoArray<CStreamingTreeLink*> ChildLinks;
		ChildLinks.SetSize(Right.GetSize());
		for (uint32 nLink = 0; nLink < Right.GetSize(); ++nLink)
			ChildLinks.Get(nLink) = Links.Get(Right.Get(nLink));
		CStreamingTreeNode* pChild = BuildStreamingTree(ChildLinks);
		if (!pChild)
		{
			DeleteAndClearArray(ChildLinks);
			delete pNode;
			return NULL;
		}
		pNode->SetChild(1, pChild);
	}

	return pNode;
}

bool CStreamingBuilder::BuildTree()
{
	CMoArray<CStreamingTreeLink*> Links;
	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);
		for (uint32 nVolume = 0; nVolume < pRegion->m_Regions.GetSize(); ++nVolume)
		{
			CStreamingTreeLink* pTreeLink = new CStreamingTreeLink;
			if (!pTreeLink)
			{
				Report(3, "Unable to allocate memory for streaming BSP link");
				DeleteAndClearArray(Links);
				return false;
			}
			pTreeLink->m_pOwner = pRegion;
			pTreeLink->m_pRegion = pRegion->m_Regions.Get(nVolume);
			Links.Append(pTreeLink);
		}

		for (uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); ++nLink)
		{
			CLinkingRegion* pLink = pRegion->m_Links[nLink];
			for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
			{
				CStreamingTreeLink* pTreeLink = new CStreamingTreeLink;
				if (!pTreeLink)
				{
					Report(3, "Unable to allocate memory for streaming BSP link");
					DeleteAndClearArray(Links);
					return false;
				}
				pTreeLink->m_pOwner = pRegion;
				pTreeLink->m_pLink = pLink;
				pTreeLink->m_pRegion = pLink->m_Regions.Get(nVolume);
				Links.Append(pTreeLink);
			}
		}
	}

	if (!Links.GetSize())
		return true;

	CStreamingTreeNode* pTree = BuildStreamingTree(Links);
	if (!pTree)
	{
		Report(3, "Unable to properly create the AABSP tree for this level");
		return false;
	}

	m_pData->m_pTree = pTree;
	return true;
}

CStreamingBuilder::CStreamingBuilder() :
	m_pData(NULL), m_pSource(NULL)
{
}

CStreamingBuilder::~CStreamingBuilder()
{
	ClearResourceCache();
}

extern bool ConvertSourceToRuntimeFilename(const char* pszSrc, char* pszDst, uint32 nDstLen);

bool CStreamingBuilder::AddResource(CStreamingRegion* pRegion, const char* pszResource, uint32 nReferences,
	bool bDependencies)
{
	if (!pszResource)
		return true;
	if (!*pszResource)
		return true;
	if (!pRegion)
		pRegion = &m_pData->m_GlobalRegion;
	SResourceInfo* pResource = FindResource(pszResource);
	if (!pResource)
		return false;

	char szRuntimeName[MAX_PATH];
	ConvertSourceToRuntimeFilename(pszResource, szRuntimeName, LTARRAYSIZE(szRuntimeName));
	pRegion->m_Assets.Add(szRuntimeName, pResource->m_nSize, nReferences);

	uint32 nSurface;
	if (m_pSource->GetSurfaceType(pszResource, nSurface))
		pRegion->AddSurfaceType(nSurface);

	// Dependencies are added recursively; the resource data has no cycles.
	bool bSuccess = true;
	if (bDependencies)
	{
		for (uint32 nDependency = 0; nDependency < pResource->m_Dependencies.GetSize(); ++nDependency)
		{
			if (!AddResource(pRegion, pResource->m_Dependencies.Get(nDependency)->c_str(), nReferences, bDependencies))
				bSuccess = false;
		}
	}
	return bSuccess;
}

void CStreamingBuilder::ClearResourceCache()
{
	for (TResourceMap::iterator iResource = m_ResourceCache.begin(); iResource != m_ResourceCache.end(); ++iResource)
		delete iResource->second;
	m_ResourceCache.clear();
}

void CStreamingBuilder::ReadAssetList(const char* pszWorldName)
{
	std::string sPath;
	m_pSource->GetFullPath(pszWorldName, sPath);
	CResExtUtil::SetFileExtension(sPath, "Asset00");
	std::ifstream AssetFile(sPath.c_str());
	if (!AssetFile.good())
	{
		Report(1, "Failed to open asset list %s for reading. The file may either not exist or may be in use by another application.",
			sPath.c_str());
		return;
	}

	CStreamingRegion* pRegion = NULL;
	std::string sLine;
	int32 nLine = 0;
	while (ReadAssetLine(AssetFile, sLine))
	{
		nLine++;
		TrimAssetLine(sLine);
		if (sLine.empty())
			continue;

		const char* pszLine = sLine.c_str();
		if (IsAssetSection(pszLine))
			pRegion = FindAssetSection(sLine.c_str(), nLine);
		else if (!pRegion)
			Report(1, "Asset List (%d): Found resource that did not have an associated streaming region. This resource will be ignored.", nLine);
		else
			AddResource(pRegion, sLine.c_str(), CRegionAssetList::eManual, false);
	}
}

void CStreamingBuilder::AddPolyResource(CEditPoly* pPoly, const LTMatrix& Transform, bool bMaterial, uint8 bSky)
{
	if (!pPoly)
		return;
	if (!pPoly->m_pMaterial || !*pPoly->m_pMaterial)
		return;

	static std::vector<LTVector> Points;
	Points.resize(pPoly->NumVerts());
	for (uint32 nPoint = 0; nPoint < pPoly->NumVerts(); ++nPoint)
	{
		const LTVector& vPoint = Transform * pPoly->Pt(nPoint);
		Points[nPoint] = vPoint;
	}

	uint32 nMatches = 0;
	uint32 nRegion = 0;
	LTVector vWorldNormal;

	// Preserve the retail order of additions before rounding each component.
	vWorldNormal.x = pPoly->Normal().x * Transform.m[0][0]
		+ (Transform.m[0][1] * pPoly->Normal().y + Transform.m[0][2] * pPoly->Normal().z);
	vWorldNormal.y = Transform.m[1][1] * pPoly->Normal().y
		+ (Transform.m[1][2] * pPoly->Normal().z + Transform.m[1][0] * pPoly->Normal().x);
	vWorldNormal.z = Transform.m[2][1] * pPoly->Normal().y
		+ (Transform.m[2][2] * pPoly->Normal().z + Transform.m[2][0] * pPoly->Normal().x);

	if (m_pData->m_Regions.GetSize() > 0)
	{
		do
		{
			CStreamingRegion* pRegion = m_pData->m_Regions.Get(nRegion);

			bool bIntersect = false;
			for (uint32 nLink = 0; !bIntersect && nLink < pRegion->m_Links.GetSize(); ++nLink)
			{
				const CLinkingRegion* pLink = pRegion->m_Links.Get(nLink);
				for (uint32 nVolume = 0; nVolume < pLink->m_Regions.GetSize(); ++nVolume)
				{
					const CConvexRegion* pVolume = pLink->m_Regions.Get(nVolume);
					if (pVolume->Intersects(Points.begin()._Myptr, static_cast<uint32>(Points.size()), vWorldNormal, 0.01f))
					{
						bIntersect = true;
						break;
					}
				}
			}

			if (!bIntersect)
			{
				for (uint32 nVolume = 0; nVolume < pRegion->m_Regions.GetSize(); ++nVolume)
				{
					const CConvexRegion* pVolume = pRegion->m_Regions.Get(nVolume);
					if (pVolume->Intersects(Points.begin()._Myptr, static_cast<uint32>(Points.size()), vWorldNormal, 0.01f))
					{
						bIntersect = true;
						break;
					}
				}
			}

			if (bIntersect)
			{
				++nMatches;

				if (bMaterial)
					AddResource(pRegion, pPoly->m_pMaterial, CRegionAssetList::eAutomatic, true);

				if (bSky)
					pRegion->m_bSkyPortal = true;
			}
		} while (++nRegion < m_pData->m_Regions.GetSize());
	}

	if (!nMatches)
	{
		if (bMaterial)
			AddResource(NULL, pPoly->m_pMaterial, CRegionAssetList::eAutomatic, true);
		if (bSky)
			m_pData->m_GlobalRegion.m_bSkyPortal = true;
	}
}

void CStreamingBuilder::CollectBrushResources(CWorldNode* pNode, CWorldNode* pPrefab,
	const LTMatrix& Transform, bool bIncludePrefabs, HCLASSMODULE hModule)
{
	if (!pNode)
		return;

	if (pNode->GetType() == Node_Brush)
	{
		CEditBrush* pBrush = pNode->AsBrush();
		const bool bMaterial = IsRenderableBrush(*pBrush);
		const uint8 bSky = IsSkyPortal(*pBrush, pPrefab);
		if (bMaterial || bSky)
		{
			for (uint32 nPoly = 0; nPoly < pBrush->m_Polies.GetSize(); ++nPoly)
			{
				CEditPoly* pPoly = pBrush->m_Polies.Get(nPoly);
				AddPolyResource(pPoly, Transform, bMaterial, bSky);
			}
		}
	}
	else if (pNode->GetType() == Node_Object)
	{
		const char* pszClass = pNode->GetClassName();
		if (!IsResourceObjectClass(pszClass, hModule))
			return;
	}
	else if (pNode->GetType() == Node_PrefabRef && bIncludePrefabs)
	{
		LTMatrix LocalTransform;
		pNode->GetTransform().ToMatrix(LocalTransform);
		const LTMatrix PrefabTransform = Transform * LocalTransform;
		const CWorldNode* pTree = static_cast<CPrefabRef*>(pNode)->GetPrefabTree();
		CollectBrushResources(const_cast<CWorldNode*>(pTree), pNode, PrefabTransform, bIncludePrefabs, hModule);
	}

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
		CollectBrushResources(pNode->m_Children.GetNext(Pos), pPrefab, Transform, bIncludePrefabs, hModule);
}

void CStreamingBuilder::AddWorldMeshResources(const char* pszWorldName)
{
	std::string sStem(pszWorldName);
	const int32 nExtension = CResExtUtil::GetExtensionIndex(sStem.c_str());
	if (nExtension >= 0)
		sStem.erase(nExtension - 1);

	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		std::string sPath(sStem);
		sPath += '_';
		sPath += m_pData->m_Regions.Get(nRegion)->m_sName;
		CResExtUtil::SetFileExtension(sPath, "Mesh00p");
		AddResource(m_pData->m_Regions.Get(nRegion), sPath.c_str(), CRegionAssetList::eAutomatic, true);
	}
}

void CStreamingBuilder::AddWorldSoundResources(const char* pszWorldName)
{
	std::string sStem(pszWorldName);
	const int32 nExtension = CResExtUtil::GetExtensionIndex(sStem.c_str());
	if (nExtension >= 0)
		sStem.erase(nExtension - 1);

	for (uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); ++nRegion)
	{
		std::string sSoundBank(sStem);
		sSoundBank += '_';
		sSoundBank += m_pData->m_Regions.Get(nRegion)->m_sName;
		CResExtUtil::SetFileExtension(sSoundBank, "xsb");

		std::string sWaveBank(sStem);
		sWaveBank += '_';
		sWaveBank += m_pData->m_Regions.Get(nRegion)->m_sName;
		CResExtUtil::SetFileExtension(sWaveBank, "xwb");

		AddResource(m_pData->m_Regions.Get(nRegion), sSoundBank.c_str(), CRegionAssetList::eAutomatic, true);
		AddResource(m_pData->m_Regions.Get(nRegion), sWaveBank.c_str(), CRegionAssetList::eAutomatic, true);
	}

	// Retail seeds the global sound bank twice.
	std::string sSoundBank(sStem);
	CResExtUtil::SetFileExtension(sSoundBank, "xsb");
	std::string sWaveBank(sStem);
	CResExtUtil::SetFileExtension(sWaveBank, "xsb");
	AddResource(NULL, sSoundBank.c_str(), CRegionAssetList::eAutomatic, true);
	AddResource(NULL, sWaveBank.c_str(), CRegionAssetList::eAutomatic, true);
}

void CStreamingBuilder::AddBrushResources(CWorldNode* pNode, CStreamingRegion* pRegion,
	bool bIncludePrefabs, HCLASSMODULE hModule)
{
	if (!pNode)
		return;

	if (pNode->GetType() == Node_Brush)
	{
		CEditBrush* pBrush = pNode->AsBrush();
		if (IsRenderableBrush(*pBrush))
		{
			for (uint32 nPoly = 0; nPoly < pBrush->m_Polies.GetSize(); ++nPoly)
			{
				const CEditPoly* pPoly = pBrush->m_Polies.Get(nPoly);
				const char* pszMaterial = pPoly->m_pMaterial;
				AddResource(pRegion, pszMaterial, CRegionAssetList::eOptional, true);
			}
		}
	}
	else if (pNode->GetType() == Node_Object)
	{
		const char* pszClass = pNode->GetClassName();
		if (!IsResourceObjectClass(pszClass, hModule))
			return;
	}
	else if (pNode->GetType() == Node_PrefabRef && bIncludePrefabs)
		AddBrushResources(const_cast<CWorldNode*>(static_cast<CPrefabRef*>(pNode)->GetPrefabTree()),
			pRegion, bIncludePrefabs, hModule);

	GPOS Pos = pNode->m_Children.GetHeadPosition();
	while (Pos)
		AddBrushResources(pNode->m_Children.GetNext(Pos), pRegion, bIncludePrefabs, hModule);
}

bool CStreamingBuilder::BuildData(CWorldNode* pRoot, bool bIncludePrefabs, const char* pszWorldName,
	HCLASSMODULE hModule, const CPreSectorList* pVisibility)
{
	bool bFoundStreamingInfo = false;
	LTMatrix Transform;
	Transform.Identity();
	if (!CollectRegions(pRoot, NULL, NULL, NULL, Transform, bIncludePrefabs, bFoundStreamingInfo))
		return false;

	if (!bFoundStreamingInfo)
		Report(1, "Failed to find any streaming info objects. Make sure that one is placed within the level.");
	if (!m_pData->FindStartRegion(m_pData->m_vStart))
		Report(1, "Streaming info object is not located within any streaming region so no streaming region will be loaded by default.");

	if (!ValidateRegions())
		return false;
	if (!RemoveEmptyRegions())
		return false;
	if (!ResolveLinks())
		return false;
	if (!BuildTree())
		return false;

	CollectBrushResources(pRoot, NULL, LTMatrix::GetIdentity(), bIncludePrefabs, hModule);
	AddWorldMeshResources(pszWorldName);
	AddWorldSoundResources(pszWorldName);
	ReadAssetList(pszWorldName);
	CObjectResourceGatherer Gatherer;
	if (!Gatherer.Gather(pRoot, hModule, this, bIncludePrefabs, pszWorldName))
		return false;
	if (pVisibility)
		AssignSectors(*pVisibility);
	PromoteGlobalAssets();
	RemoveGlobalAssetsFromRegions();
	return true;
}

CStreamingData* CStreamingBuilder::Build(CWorldNode* pRoot, bool bIncludePrefabs, const char* pszWorldName,
	HCLASSMODULE hModule, const CPreSectorList* pVisibility, const LTVector& vWorldOffset,
	IStreamingResourceSource& Source)
{
	m_pSource = &Source;
	m_vWorldOffset = vWorldOffset;
	m_pData = new CStreamingData;
	if (!m_pData)
	{
		Report(3, "Unable to allocate memory for the main streaming object");

		return NULL;
	}


	if (!BuildData(pRoot, bIncludePrefabs, pszWorldName, hModule, pVisibility))
	{
		ClearResourceCache();
		delete m_pData;
		m_pData = NULL;
		m_pSource = NULL;
		return NULL;
	}
	ClearResourceCache();
	m_pSource = NULL;
	return m_pData;


}
