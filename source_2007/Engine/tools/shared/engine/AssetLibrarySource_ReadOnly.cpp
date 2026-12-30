// AssetLibrarySource_ReadOnly.cpp: the text form of the asset library for programs that only
// read it
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "assetlibrarysource_readonly.h"
#include "ltautil.h"
#include "ltanode.h"
#include "ltanodebuilder.h"
#include "ltaparseutils.h"

//the version of the text files
#define ASSETLIBRARYSOURCE_VERSION		1

CAssetLibrarySourceReadOnly::CAssetLibrarySourceReadOnly()
{
}

CAssetLibrarySourceReadOnly::~CAssetLibrarySourceReadOnly()
{
	for(uint32 nCurrResource = 0; nCurrResource < m_ResourceList.size(); nCurrResource++)
	{
		SResource* pResource = m_ResourceList[nCurrResource];
		if(!pResource)
			continue;

		for(uint32 nCurrParam = 0; nCurrParam < pResource->m_ParamList.size(); nCurrParam++)
		{
			SParameter* pParam = pResource->m_ParamList[nCurrParam];
			if(pParam)
				delete pParam;
		}

		delete pResource;
	}

	for(uint32 nCurrDependency = 0; nCurrDependency < m_DependencyList.size(); nCurrDependency++)
	{
		SDependency* pDependency = m_DependencyList[nCurrDependency];
		if(pDependency)
			delete pDependency;
	}
}

CAssetLibrarySourceReadOnly::SResource* CAssetLibrarySourceReadOnly::AddResource(const char* pszName, const char* pszType)
{
	SResource* pResource = new SResource(pszName, pszType);
	if(!pResource)
		return NULL;

	m_ResourceList.push_back(pResource);
	return pResource;
}

CAssetLibrarySourceReadOnly::SResource* CAssetLibrarySourceReadOnly::GetResourceInternal(uint32 nResource)
{
#line 77
	LTASSERT(nResource < m_ResourceList.size(), "Invalid resource index");
	if(nResource >= m_ResourceList.size())
		return NULL;

	return m_ResourceList[nResource];
}

CAssetLibrarySourceReadOnly::SParameter* CAssetLibrarySourceReadOnly::AddParameter(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue)
{
#line 87
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform, pszValue);
	if(!pParam)
		return NULL;

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}

CAssetLibrarySourceReadOnly::SDependency* CAssetLibrarySourceReadOnly::AddDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
																	 const char* pszType, const char* pszPlatform, uint32 nCount)
{
	SDependency* pDependency = new SDependency(	pszSource ? pszSource : "",
												pszResource ? pszResource : "",
												pszResourceType ? pszResourceType : "",
												pszType ? pszType : "",
												pszPlatform ? pszPlatform : "",
												(nCount < 1) ? 1 : nCount);
	if(!pDependency)
		return NULL;

	m_DependencyList.push_back(pDependency);
	return pDependency;
}

CAssetLibrarySourceReadOnly::SDependency* CAssetLibrarySourceReadOnly::GetDependencyInternal(uint32 nDependency)
{
#line 129
	LTASSERT(nDependency < m_DependencyList.size(), "Invalid dependency index");
	if(nDependency >= m_DependencyList.size())
		return NULL;

	return m_DependencyList[nDependency];
}

//reads the library from a LTA node
bool CAssetLibrarySourceReadOnly::ImportLTAData(CLTANode* pNode)
{
	if(!LTStrIEquals(pNode->GetElement(0)->GetValue(), "resource-database"))
		return false;

	CLTANode* pVersion		= CLTAUtil::ShallowFindList(pNode, "version");
	CLTANode* pResources	= CLTAUtil::ShallowFindList(pNode, "resource-list");
	CLTANode* pDependencies	= CLTAUtil::ShallowFindList(pNode, "dependency-list");

	if(!pVersion || !pVersion->IsList() || (GetInt32(pVersion->GetElement(1)) != ASSETLIBRARYSOURCE_VERSION))
		return false;

	if(pResources)
	{
		std::vector<CLTANode*> ResourceNodes;
		CLTAUtil::ShallowFindAll(ResourceNodes, pResources, "resource");

		for(uint32 nCurrResource = 0; nCurrResource < ResourceNodes.size(); nCurrResource++)
		{
			CLTANode* pCurr = ResourceNodes[nCurrResource];
			if(!pCurr)
				continue;

			CLTANode* pName		= CLTAUtil::ShallowFindList(pCurr, "name");
			CLTANode* pType		= CLTAUtil::ShallowFindList(pCurr, "type");
			CLTANode* pParams	= CLTAUtil::ShallowFindList(pCurr, "parameter-list");

			SResource* pResource = AddResource(	pName ? pName->GetElement(1)->GetValue() : "",
												pType ? pType->GetElement(1)->GetValue() : "");
			if(pResource)
			{
				std::vector<CLTANode*> ParamNodes;
				CLTAUtil::ShallowFindAll(ParamNodes, pParams, "parameter");

				for(uint32 nCurrParam = 0; nCurrParam < ParamNodes.size(); nCurrParam++)
				{
					CLTANode* pParam = ParamNodes[nCurrParam];
					if(!pParam)
						continue;

					CLTANode* pParamName		= CLTAUtil::ShallowFindList(pParam, "name");
					CLTANode* pParamType		= CLTAUtil::ShallowFindList(pParam, "type");
					CLTANode* pParamPlatform	= CLTAUtil::ShallowFindList(pParam, "platform");
					CLTANode* pParamValue		= CLTAUtil::ShallowFindList(pParam, "value");

					AddParameter(	pResource,
									pParamName ? pParamName->GetElement(1)->GetValue() : "",
									pParamType ? pParamType->GetElement(1)->GetValue() : "",
									pParamPlatform ? pParamPlatform->GetElement(1)->GetValue() : "",
									pParamValue ? pParamValue->GetElement(1)->GetValue() : "");
				}
			}
		}
	}

	if(pDependencies)
	{
		std::vector<CLTANode*> DependencyNodes;
		CLTAUtil::ShallowFindAll(DependencyNodes, pDependencies, "dependency");

		for(uint32 nCurrDependency = 0; nCurrDependency < DependencyNodes.size(); nCurrDependency++)
		{
			CLTANode* pCurr = DependencyNodes[nCurrDependency];
			if(!pCurr)
				continue;

			CLTANode* pSource		= CLTAUtil::ShallowFindList(pCurr, "source");
			CLTANode* pResource		= CLTAUtil::ShallowFindList(pCurr, "resource");
			CLTANode* pResourceType	= CLTAUtil::ShallowFindList(pCurr, "resource-type");
			CLTANode* pType			= CLTAUtil::ShallowFindList(pCurr, "type");
			CLTANode* pPlatform		= CLTAUtil::ShallowFindList(pCurr, "platform");
			CLTANode* pCount		= CLTAUtil::ShallowFindList(pCurr, "count");

			AddDependency(	pSource ? pSource->GetElement(1)->GetValue() : "",
							pResource ? pResource->GetElement(1)->GetValue() : "",
							pResourceType ? pResourceType->GetElement(1)->GetValue() : "",
							pType ? pType->GetElement(1)->GetValue() : "",
							pPlatform ? pPlatform->GetElement(1)->GetValue() : "",
							pCount ? GetInt32(pCount->GetElement(1)) : 0);
		}
	}

	return true;
}
