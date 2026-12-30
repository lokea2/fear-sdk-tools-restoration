// AssetLibrarySource.h: the text form of the asset library, the resources of the game and
// what they depend on
//
//////////////////////////////////////////////////////////////////////

#ifndef __ASSETLIBRARYSOURCE_H__
#define __ASSETLIBRARYSOURCE_H__

#include <string>
#include <vector>

class CLTANode;
class CLTANodeBuilder;

//the interface of a library (its name is ours, and so is ImportLTAData; ExportLTAData stands in the AssetView.exe of 2007)
class IAssetLibrary
{
public:
	virtual bool	ImportLTAData(CLTANode* pNode) = 0;
	virtual bool	ExportLTAData(CLTANodeBuilder& Builder) = 0;
};

class CAssetLibrarySource : public IAssetLibrary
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
		SParameter(const char* pszName, const char* pszType, const char* pszPlatform) :
			m_eType(eParamType_Unknown)
		{
			m_sName		= pszName ? pszName : "";
			m_sType		= pszType ? pszType : "";
			m_sPlatform	= pszPlatform ? pszPlatform : "";
		}

		SParameter(const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue) :
			m_eType(eParamType_Unknown)
		{
			m_sName		= pszName ? pszName : "";
			m_sType		= pszType ? pszType : "";
			m_sPlatform	= pszPlatform ? pszPlatform : "";
			m_sValue	= pszValue ? pszValue : "";
		}

		void SetString(const char* pszValue)
		{
			m_eType		= eParamType_String;
			m_sValue	= pszValue;
		}

		void SetInt(int32 nValue)
		{
			m_eType = eParamType_Int;

			char szValue[32] = "";
			itoa(nValue, szValue, 10);
			m_sValue	= szValue;
			m_nValue	= nValue;
		}

		void SetFloat(float fValue)
		{
			m_eType = eParamType_Float;

			char szValue[32];
			LTSNPrintF(szValue, LTARRAYSIZE(szValue), "0x%.8d", *(const uint32*)&fValue);
			m_sValue	= szValue;
			m_fValue	= fValue;
		}

		void SetBool(bool bValue)
		{
			m_eType		= eParamType_Bool;
			m_sValue	= bValue ? "True" : "False";
		}

		EParameterType	m_eType;
		std::string		m_sName;
		std::string		m_sType;
		std::string		m_sPlatform;
		std::string		m_sValue;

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
			m_sName		= pszName ? pszName : "";
			m_sType		= pszType ? pszType : "";
		}

		std::string		m_sName;
		std::string		m_sType;
		TParameterList	m_ParamList;
	};
	typedef std::vector<SResource*> TResourceList;

	//a source that uses a resource
	struct SDependency
	{
		SDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
					const char* pszType, const char* pszPlatform, uint32 nCount) :
			m_sSource(pszSource),
			m_sResource(pszResource),
			m_sResourceType(pszResourceType),
			m_sType(pszType),
			m_sPlatform(pszPlatform),
			m_nCount(nCount)
		{
		}

		std::string		m_sSource;
		std::string		m_sResource;
		std::string		m_sResourceType;
		std::string		m_sType;
		std::string		m_sPlatform;
		uint32			m_nCount;
	};
	typedef std::vector<SDependency*> TDependencyList;

	CAssetLibrarySource();

	//reads the library from a LTA node, or writes it
	virtual bool	ImportLTAData(CLTANode* pNode);
	virtual bool	ExportLTAData(CLTANodeBuilder& Builder);

	virtual ~CAssetLibrarySource();

	//the resources
	SResource*		AddResource(const char* pszName, const char* pszType);
	SResource*		GetResource(uint32 nResource);

	//the parameters of a resource
	SParameter*		AddParameter(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue);
	SParameter*		AddParameterString(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, const char* pszValue);
	SParameter*		AddParameterInt(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, int32 nValue);
	SParameter*		AddParameterFloat(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, float fValue);
	SParameter*		AddParameterBool(SResource* pResource, const char* pszName, const char* pszType, const char* pszPlatform, bool bValue);
	SParameter*		GetParameter(SResource* pResource, uint32 nParam);

	//the dependencies. The same dependency is only stored once, with a count
	SDependency*	AddDependency(const char* pszSource, const char* pszResource, const char* pszResourceType,
								  const char* pszType, const char* pszPlatform, uint32 nCount);
	SDependency*	GetDependency(uint32 nDependency);

private:

	TResourceList	m_ResourceList;
	TDependencyList	m_DependencyList;
};

#endif  // __ASSETLIBRARYSOURCE_H__
