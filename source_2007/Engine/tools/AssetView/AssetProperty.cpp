// AssetProperty.cpp : implementation file
//

#include "stdafx.h"
#include "AssetViewDoc.h"
#include "AssetProperty.h"

CAssetProperty::CAssetProperty()
{
	EnableAutomation();

	// To keep the application running as long as an OLE automation
	//	object is active, the constructor calls AfxOleLockApp.

	AfxOleLockApp();
}

CAssetProperty::~CAssetProperty()
{
	// To terminate the application when all objects created with
	// 	with OLE automation, the destructor calls AfxOleUnlockApp.

	AfxOleUnlockApp();
}

BEGIN_DISPATCH_MAP(CAssetProperty, CCmdTarget)
	DISP_FUNCTION_ID(CAssetProperty, "GetName", dispidGetName, GetName, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetProperty, "GetType", dispidGetType, GetType, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetProperty, "GetValue", dispidGetValue, GetValue, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetProperty, "GetPlatformFlags", dispidGetPlatformFlags, GetPlatformFlags, VT_UI4, VTS_NONE)
END_DISPATCH_MAP()

// {7CD95573-512A-4CBC-9695-88EB2EDCB863}
static const IID IID_IAssetProperty =
{ 0x7CD95573, 0x512A, 0x4CBC, { 0x96, 0x95, 0x88, 0xEB, 0x2E, 0xDC, 0xB8, 0x63 } };

BEGIN_INTERFACE_MAP(CAssetProperty, CCmdTarget)
	INTERFACE_PART(CAssetProperty, IID_IAssetProperty, Dispatch)
END_INTERFACE_MAP()

// CAssetProperty message handlers

BSTR CAssetProperty::GetName()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nName);

	return strResult.AllocSysString();
}

BSTR CAssetProperty::GetType()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nType);

	return strResult.AllocSysString();
}

BSTR CAssetProperty::GetValue()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nValue);

	return strResult.AllocSysString();
}

ULONG CAssetProperty::GetPlatformFlags()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nPlatformFlags;
}
