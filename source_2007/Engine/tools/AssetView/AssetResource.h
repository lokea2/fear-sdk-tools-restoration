// AssetResource.h : a resource of the game
//

#ifndef __ASSETRESOURCE_H__
#define __ASSETRESOURCE_H__

#include "ToolsPlatform.h"

class CAssetViewDoc;
class CAssetProperty;
class CAssetDependency;

class CAssetResource : public CCmdTarget
{
public:
	CAssetResource();
	virtual ~CAssetResource();

protected:
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()

	//the methods of IAssetResource
	afx_msg BSTR GetName();
	afx_msg BSTR GetType();
	afx_msg BSTR GetShortName();
	afx_msg BSTR GetSourceFile();
	afx_msg ULONG GetPropertyCount();
	afx_msg IDispatch* GetProperty(ULONG nProperty);
	afx_msg ULONG GetDependsOnCount();
	afx_msg IDispatch* GetDependsOn(ULONG nDependency);
	afx_msg ULONG GetUsedByCount();
	afx_msg IDispatch* GetUsedBy(ULONG nDependency);
	afx_msg IDispatch* GetThisSize(ULONG nPlatform);
	afx_msg IDispatch* GetAllSize(ULONG nPlatform);
	afx_msg VARIANT_BOOL ExistsAsResource();
	afx_msg VARIANT_BOOL DependsOn(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive);
	afx_msg VARIANT_BOOL UsedBy(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive);
	enum
	{
		dispidGetName = 1L,
		dispidGetType = 2L,
		dispidGetShortName = 3L,
		dispidGetSourceFile = 4L,
		dispidGetPropertyCount = 5L,
		dispidGetProperty = 6L,
		dispidGetDependsOnCount = 7L,
		dispidGetDependsOn = 8L,
		dispidGetUsedByCount = 9L,
		dispidGetUsedBy = 10L,
		dispidGetThisSize = 11L,
		dispidGetAllSize = 12L,
		dispidExistsAsResource = 13L,
		dispidDependsOn = 14L,
		dispidUsedBy = 15L
	};

public:

	typedef std::vector<CAssetProperty*>	TPropertyList;
	typedef std::vector<CAssetDependency*>	TDependencyList;

	//the resources that a recursive search has been at, sorted
	typedef std::vector<CAssetResource*>	TResourceSet;

	struct SPlatformSize
	{
		uint64	m_nThisSize;		//the file itself
		uint64	m_nAllSize;			//with everything it depends on
	};

	VARIANT_BOOL		DependsOnInternal(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive, TResourceSet& VisitedList);
	VARIANT_BOOL		UsedByInternal(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive, TResourceSet& VisitedList);

	CAssetViewDoc*	m_pDocument;

	//strings of the document
	uint32			m_nName;
	uint32			m_nType;
	uint32			m_nShortName;
	uint32			m_nSourceFile;

	bool			m_bVisible;		//passes the filter
	bool			m_bExists;		//is in the libraries itself, not only as a dependency

	SPlatformSize	m_PlatformSize[eToolsPlatformCount];

	TPropertyList	m_PropertyList;
	TDependencyList	m_DependencyFromList;
	TDependencyList	m_DependencyToList;
};

#endif  // __ASSETRESOURCE_H__
