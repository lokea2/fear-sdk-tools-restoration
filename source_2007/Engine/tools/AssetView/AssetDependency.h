// AssetDependency.h : the use of resources by other resources
//

#ifndef __ASSETDEPENDENCY_H__
#define __ASSETDEPENDENCY_H__

class CAssetViewDoc;
class CAssetResource;

//the strings of a dependency as the library has them (the name is ours)
struct SAssetLink
{
	uint32	m_nSource;
	uint32	m_nResource;
	uint32	m_nResourceType;
	uint32	m_nFile;
};

class CAssetDependency : public CCmdTarget
{
public:
	CAssetDependency();
	virtual ~CAssetDependency();

protected:
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()

	//the methods of IAssetDependency
	afx_msg BSTR GetType();
	afx_msg ULONG GetPlatformFlags();
	afx_msg ULONG GetUseCount();
	afx_msg ULONG GetResourceFromCount();
	afx_msg IDispatch* GetResourceFrom(ULONG nResource);
	afx_msg ULONG GetResourceToCount();
	afx_msg IDispatch* GetResourceTo(ULONG nResource);
	enum
	{
		dispidGetType = 1L,
		dispidGetPlatformFlags = 2L,
		dispidGetUseCount = 3L,
		dispidGetResourceFromCount = 4L,
		dispidGetResourceFrom = 5L,
		dispidGetResourceToCount = 6L,
		dispidGetResourceTo = 7L
	};

public:

	typedef std::vector<CAssetResource*> TResourceList;

	CAssetViewDoc*	m_pDocument;

	//what is to be connected, only while the database is read
	SAssetLink*		m_pLink;

	//string of the document
	uint32			m_nType;

	uint32			m_nPlatformFlags;
	uint32			m_nUseCount;

	//the resources that use, and those that are used
	TResourceList	m_SourceList;
	TResourceList	m_ResourceList;
};

#endif  // __ASSETDEPENDENCY_H__
