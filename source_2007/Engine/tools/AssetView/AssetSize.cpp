// AssetSize.cpp : implementation file
//

#include "stdafx.h"
#include "AssetViewDoc.h"
#include "AssetSize.h"

IMPLEMENT_DYNAMIC(CAssetSize, CCmdTarget)

CAssetSize::CAssetSize(uint32 nSizeLow, uint32 nSizeHigh) :
	m_nSizeLow(nSizeLow),
	m_nSizeHigh(nSizeHigh)
{
	EnableAutomation();
}

CAssetSize::~CAssetSize()
{
}

void CAssetSize::OnFinalRelease()
{
	// When the last reference for an automation object is released
	// OnFinalRelease is called.  The base class will automatically
	// deletes the object.  Add additional cleanup required for your
	// object before calling the base class.

	CCmdTarget::OnFinalRelease();
}

BEGIN_MESSAGE_MAP(CAssetSize, CCmdTarget)
END_MESSAGE_MAP()

BEGIN_DISPATCH_MAP(CAssetSize, CCmdTarget)
	DISP_FUNCTION_ID(CAssetSize, "GetSizeLow", dispidGetSizeLow, GetSizeLow, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetSize, "GetSizeHigh", dispidGetSizeHigh, GetSizeHigh, VT_UI4, VTS_NONE)
END_DISPATCH_MAP()

// {66A794C4-F0DE-4085-90C4-A7E1E3119AEE}
static const IID IID_IAssetSize =
{ 0x66A794C4, 0xF0DE, 0x4085, { 0x90, 0xC4, 0xA7, 0xE1, 0xE3, 0x11, 0x9A, 0xEE } };

BEGIN_INTERFACE_MAP(CAssetSize, CCmdTarget)
	INTERFACE_PART(CAssetSize, IID_IAssetSize, Dispatch)
END_INTERFACE_MAP()

// CAssetSize message handlers

ULONG CAssetSize::GetSizeLow()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nSizeLow;
}

ULONG CAssetSize::GetSizeHigh()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_nSizeHigh;
}
