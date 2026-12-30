// AssetProperty.h : a property of a resource
//

#ifndef __ASSETPROPERTY_H__
#define __ASSETPROPERTY_H__

class CAssetViewDoc;

class CAssetProperty : public CCmdTarget
{
public:
	CAssetProperty();
	virtual ~CAssetProperty();

protected:
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()

	//the methods of IAssetProperty
	afx_msg BSTR GetName();
	afx_msg BSTR GetType();
	afx_msg BSTR GetValue();
	afx_msg ULONG GetPlatformFlags();
	enum
	{
		dispidGetName = 1L,
		dispidGetType = 2L,
		dispidGetValue = 3L,
		dispidGetPlatformFlags = 4L
	};

public:

	CAssetViewDoc*	m_pDocument;

	//strings of the document
	uint32			m_nName;
	uint32			m_nType;
	uint32			m_nValue;

	uint32			m_nPlatformFlags;
};

#endif  // __ASSETPROPERTY_H__
