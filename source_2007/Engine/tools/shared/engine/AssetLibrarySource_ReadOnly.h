// AssetLibrarySource_ReadOnly.h: the text form of the asset library for programs that only read
// it. The strings are not copied, they stay in the LTA nodes
//
//////////////////////////////////////////////////////////////////////

#ifndef __ASSETLIBRARYSOURCE_READONLY_H__
#define __ASSETLIBRARYSOURCE_READONLY_H__

#include <vector>

class CLTANode;
class CLTANodeBuilder;

//the interface of a library (the name is ours, and so is ImportLTAData; ExportLTAData is the name in the exe)
class IAssetLibrary
{
public:
	virtual bool	ImportLTAData(CLTANode* pNode) = 0;
	virtual bool	ExportLTAData(CLTANodeBuilder& Builder) = 0;
};

class CAssetLibrarySourceReadOnly : public IAssetLibrary
{
public:

	enum EParameterType
	{
		eParamType_Unknown,
		eParamType_String,
		eParamType_Float,
		eParamType_Int,
		eParamType_Bool
	};

	//a parameter of a resource
	struct SParameter
	{
		SParameter(const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue) :
			m_eType(eParamType_Unknown),
			m_pszName(pszName ? pszName : ""),
			m_pszType(pszType ? pszType : ""),
			m_pszPlatform(pszPlatform ? pszPlatform : ""),
			m_pszValue(pszValue ? pszValue : "")
		{
		}

		EParameterType	m_eType;
		const char*		m_pszName;
		const char*		m_pszType;
		const char*		m_pszPlatform;
		const char*		m_pszValue;

		union
		{
			int32		m_nValue;
			float		m_fValue;
		};
	};
	typedef std::vector<SParameter*> TParameterList;

	struct SResource
	{
		SResource(const char* pszName, const char* pszType)
		{
			m_pszName	= pszName ? pszName : "";
			m_pszType	= pszType ? pszType : "";
		}

		const char*		m_pszName;
		const char*		m_pszType;
		TParameterList	m_ParamList;
	};
	typedef std::vector<SResource*> TResourceList;

	//a source that uses a resource
	struct SDependency
	{
		SDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
					const char* pszType, const char* pszPlatform, uint32 nCount) :
			m_pszSource(pszSource),
			m_pszResource(pszResource),
			m_pszResourceType(pszResourceType),
			m_pszType(pszType),
			m_pszPlatform(pszPlatform),
			m_nCount(nCount)
		{
		}

		const char*		m_pszSource;
		const char*		m_pszResource;
		const char*		m_pszResourceType;
		const char*		m_pszType;
		const char*		m_pszPlatform;
		uint32			m_nCount;
	};
	typedef std::vector<SDependency*> TDependencyList;

	CAssetLibrarySourceReadOnly();

	virtual bool	ImportLTAData(CLTANode* pNode);
	virtual bool	ExportLTAData(CLTANodeBuilder& Builder)
	{
#line 115
		LTERROR("CAssetLibrarySourceReadOnlyReadOnly cannot write");
		return false;
	}

	virtual ~CAssetLibrarySourceReadOnly();

	//the resources
	SResource*		AddResource(const char* pszName, const char* pszType);
	uint32			GetResourceCount() const	{ return (uint32)m_ResourceList.size(); }
	SResource*		GetResourceInternal(uint32 nResource);

	//the parameters of a resource
	SParameter*		AddParameter(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue);

	//the dependencies
	SDependency*	AddDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
								  const char* pszType, const char* pszPlatform, uint32 nCount);
	uint32			GetDependencyCount() const	{ return (uint32)m_DependencyList.size(); }
	SDependency*	GetDependencyInternal(uint32 nDependency);

private:

	TResourceList	m_ResourceList;
	TDependencyList	m_DependencyList;
};

#endif  // __ASSETLIBRARYSOURCE_READONLY_H__
