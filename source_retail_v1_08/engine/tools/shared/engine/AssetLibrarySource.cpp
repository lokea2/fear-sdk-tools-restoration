// AssetLibrarySource.cpp: the text form of the asset library, the resources of the game and
// what they depend on
//
//////////////////////////////////////////////////////////////////////

#include "bdefs.h"
#include "assetlibrarysource.h"
#include "ltautil.h"
#include "ltanode.h"
#include "ltanodebuilder.h"
#include "ltaparseutils.h"

//the version of the text files
#define ASSETLIBRARYSOURCE_VERSION		1

CAssetLibrarySource::CAssetLibrarySource()
{
}

CAssetLibrarySource::~CAssetLibrarySource()
{
	for(uint32 nCurrResource = 0; nCurrResource < m_ResourceList.size(); nCurrResource++)
	{
		SResource* pResource = m_ResourceList[nCurrResource];
		if(!pResource)
			continue;

		for(uint32 nCurrParam = 0; nCurrParam < pResource->m_ParamList.size(); nCurrParam++)
		{
			delete pResource->m_ParamList[nCurrParam];
		}

		delete pResource;
	}

	for(uint32 nCurrDependency = 0; nCurrDependency < m_DependencyList.size(); nCurrDependency++)
	{
		delete m_DependencyList[nCurrDependency];
	}
}

CAssetLibrarySource::SResource* CAssetLibrarySource::AddResource(const char* pszName, const char* pszType)
{
	SResource* pResource = new SResource(pszName, pszType);
	if(!pResource)
		return NULL;

	m_ResourceList.push_back(pResource);
	return pResource;
}



















CAssetLibrarySource::SResource* CAssetLibrarySource::GetResource(uint32 nResource)
{
	LTASSERT(nResource < m_ResourceList.size(), "Invalid resource index");
	if(nResource >= m_ResourceList.size())
		return NULL;

	return m_ResourceList[nResource];
}


CAssetLibrarySource::SParameter* CAssetLibrarySource::AddParameter(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform, pszValue);
	if(!pParam)
		return NULL;

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}




CAssetLibrarySource::SParameter* CAssetLibrarySource::AddParameterString(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform);
	if(!pParam)
		return NULL;

	pParam->SetString(pszValue);

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}



CAssetLibrarySource::SParameter* CAssetLibrarySource::AddParameterInt(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, int32 nValue)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform);
	if(!pParam)
		return NULL;

	pParam->SetInt(nValue);

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}



CAssetLibrarySource::SParameter* CAssetLibrarySource::AddParameterFloat(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, float fValue)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform);
	if(!pParam)
		return NULL;

	pParam->SetFloat(fValue);

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}



CAssetLibrarySource::SParameter* CAssetLibrarySource::AddParameterBool(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, bool bValue)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	SParameter* pParam = new SParameter(pszName, pszType, pszPlatform);
	if(!pParam)
		return NULL;

	pParam->SetBool(bValue);

	pResource->m_ParamList.push_back(pParam);
	return pParam;
}



CAssetLibrarySource::SParameter* CAssetLibrarySource::GetParameter(SResource* pResource, uint32 nParam)
{
	LTASSERT(pResource, "Invalid resource object");
	if(!pResource)
		return NULL;

	LTASSERT(nParam < pResource->m_ParamList.size(), "Invalid parameter index");
	if(nParam >= pResource->m_ParamList.size())
		return NULL;

	return pResource->m_ParamList[nParam];
}

CAssetLibrarySource::SDependency* CAssetLibrarySource::AddDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
																	 const char* pszType, const char* pszPlatform, uint32 nCount)
{
	//see if we already have this dependency
	for(uint32 nCurrDependency = 0; nCurrDependency < m_DependencyList.size(); nCurrDependency++)
	{
		SDependency* pCurr = m_DependencyList[nCurrDependency];
		if(!pCurr)
			continue;

		if(	LTStrIEquals(pCurr->m_sSource.c_str(), pszSource ? pszSource : "") &&
			LTStrIEquals(pCurr->m_sResource.c_str(), pszResource ? pszResource : "") &&
			LTStrIEquals(pCurr->m_sResourceType.c_str(), pszResourceType ? pszResourceType : "") &&
			LTStrIEquals(pCurr->m_sType.c_str(), pszType ? pszType : ""))
		{
			pCurr->m_nCount++;
			return pCurr;
		}
	}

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
CAssetLibrarySource::SDependency* CAssetLibrarySource::GetDependency(uint32 nDependency)
{
	LTASSERT(nDependency < m_DependencyList.size(), "Invalid dependency index");
	if(nDependency >= m_DependencyList.size())
		return NULL;

	return m_DependencyList[nDependency];
}

//reads the library from a LTA node
bool CAssetLibrarySource::ImportLTAData(CLTANode* pNode)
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

//writes the library
bool CAssetLibrarySource::ExportLTAData(CLTANodeBuilder& Builder)
{
	Builder.Push("resource-database");

	Builder.Push("version");
	Builder.AddValue((int32)ASSETLIBRARYSOURCE_VERSION);
	Builder.Pop();

	if(!m_ResourceList.empty())
	{
		Builder.Push("resource-list");

		for(uint32 nCurrResource = 0; nCurrResource < m_ResourceList.size(); nCurrResource++)
		{
			SResource* pResource = m_ResourceList[nCurrResource];
			if(!pResource)
				continue;

			Builder.Push("resource");

			if(!pResource->m_sName.empty())
			{
				Builder.Push("name");
				Builder.AddValue(pResource->m_sName.c_str(), true);
				Builder.Pop();
			}

			if(!pResource->m_sType.empty())
			{
				Builder.Push("type");
				Builder.AddValue(pResource->m_sType.c_str(), true);
				Builder.Pop();
			}

			if(!pResource->m_ParamList.empty())
			{
				Builder.Push("parameter-list");

				for(uint32 nCurrParam = 0; nCurrParam < pResource->m_ParamList.size(); nCurrParam++)
				{
					SParameter* pParam = pResource->m_ParamList[nCurrParam];
					if(!pParam)
						continue;

					Builder.Push("parameter");

					if(!pParam->m_sName.empty())
					{
						Builder.Push("name");
						Builder.AddValue(pParam->m_sName.c_str(), true);
						Builder.Pop();
					}

					if(!pParam->m_sType.empty())
					{
						Builder.Push("type");
						Builder.AddValue(pParam->m_sType.c_str(), true);
						Builder.Pop();
					}

					if(!pParam->m_sPlatform.empty())
					{
						Builder.Push("platform");
						Builder.AddValue(pParam->m_sPlatform.c_str(), true);
						Builder.Pop();
					}

					if(!pParam->m_sValue.empty())
					{
						Builder.Push("value");
						Builder.AddValue(pParam->m_sValue.c_str(), true);
						Builder.Pop();
					}

					Builder.Pop();
				}

				Builder.Pop();
			}

			Builder.Pop();
		}

		Builder.Pop();
	}

	if(!m_DependencyList.empty())
	{
		Builder.Push("dependency-list");

		for(uint32 nCurrDependency = 0; nCurrDependency < m_DependencyList.size(); nCurrDependency++)
		{
			SDependency* pDependency = m_DependencyList[nCurrDependency];
			if(!pDependency)
				continue;

			Builder.Push("dependency");

			if(!pDependency->m_sSource.empty())
			{
				Builder.Push("source");
				Builder.AddValue(pDependency->m_sSource.c_str(), true);
				Builder.Pop();
			}

			if(!pDependency->m_sResource.empty())
			{
				Builder.Push("resource");
				Builder.AddValue(pDependency->m_sResource.c_str(), true);
				Builder.Pop();
			}

			if(!pDependency->m_sResourceType.empty())
			{
				Builder.Push("resource-type");
				Builder.AddValue(pDependency->m_sResourceType.c_str(), true);
				Builder.Pop();
			}

			if(!pDependency->m_sType.empty())
			{
				Builder.Push("type");
				Builder.AddValue(pDependency->m_sType.c_str(), true);
				Builder.Pop();
			}

			if(!pDependency->m_sPlatform.empty())
			{
				Builder.Push("platform");
				Builder.AddValue(pDependency->m_sPlatform.c_str(), true);
				Builder.Pop();
			}

			if(pDependency->m_nCount > 1)
			{
				Builder.Push("count");
				Builder.AddValue((int32)pDependency->m_nCount);
				Builder.Pop();
			}

			Builder.Pop();
		}

		Builder.Pop();
	}

	Builder.Pop();
	return true;
}
