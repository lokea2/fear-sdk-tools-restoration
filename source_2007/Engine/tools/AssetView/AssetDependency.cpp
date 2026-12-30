// AssetDependency.cpp : implementation file
//

#include "stdafx.h"
#include "AssetViewDoc.h"
#include "AssetDependency.h"
#include "AssetResource.h"

CAssetDependency::CAssetDependency()
{
	EnableAutomation();

	// To keep the application running as long as an OLE automation
	//	object is active, the constructor calls AfxOleLockApp.

	AfxOleLockApp();
}

CAssetDependency::~CAssetDependency()
{
	// To terminate the application when all objects created with
	// 	with OLE automation, the destructor calls AfxOleUnlockApp.

	AfxOleUnlockApp();
}

BEGIN_DISPATCH_MAP(CAssetDependency, CCmdTarget)
	DISP_FUNCTION_ID(CAssetDependency, "GetType", dispidGetType, GetType, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetDependency, "GetPlatformFlags", dispidGetPlatformFlags, GetPlatformFlags, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetDependency, "GetUseCount", dispidGetUseCount, GetUseCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetDependency, "GetResourceFromCount", dispidGetResourceFromCount, GetResourceFromCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetDependency, "GetResourceFrom", dispidGetResourceFrom, GetResourceFrom, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetDependency, "GetResourceToCount", dispidGetResourceToCount, GetResourceToCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetDependency, "GetResourceTo", dispidGetResourceTo, GetResourceTo, VT_DISPATCH, VTS_UI4)
END_DISPATCH_MAP()

// {E1891845-4E5C-42DB-8B1B-15C74AB05B3D}
static const IID IID_IAssetDependency =
{ 0xE1891845, 0x4E5C, 0x42DB, { 0x8B, 0x1B, 0x15, 0xC7, 0x4A, 0xB0, 0x5B, 0x3D } };

BEGIN_INTERFACE_MAP(CAssetDependency, CCmdTarget)
	INTERFACE_PART(CAssetDependency, IID_IAssetDependency, Dispatch)
END_INTERFACE_MAP()

// CAssetDependency message handlers

BSTR CAssetDependency::GetType()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nType);

	return strResult.AllocSysString();
}

ULONG CAssetDependency::GetPlatformFlags()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nPlatformFlags;
}

ULONG CAssetDependency::GetUseCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nUseCount;
}

ULONG CAssetDependency::GetResourceFromCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_SourceList.size();
}

IDispatch* CAssetDependency::GetResourceFrom(ULONG nResource)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 102
	LTASSERT(nResource < m_SourceList.size(), "Invalid source resource index");
	if(nResource >= m_SourceList.size())
		return NULL;

	CAssetResource* pResource = m_SourceList[nResource];
	if(!pResource)
		return NULL;

	return pResource->GetIDispatch(TRUE);
}

ULONG CAssetDependency::GetResourceToCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_ResourceList.size();
}

IDispatch* CAssetDependency::GetResourceTo(ULONG nResource)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 125
	LTASSERT(nResource < m_ResourceList.size(), "Invalid source resource index");
	if(nResource >= m_ResourceList.size())
		return NULL;

	CAssetResource* pResource = m_ResourceList[nResource];
	if(!pResource)
		return NULL;

	return pResource->GetIDispatch(TRUE);
}
