// AssetResource.cpp : implementation file
//

#include "stdafx.h"
#include "AssetViewDoc.h"
#include "AssetResource.h"
#include "AssetProperty.h"
#include "AssetDependency.h"
#include "AssetSize.h"
#include <atlrx.h>
#include <algorithm>

CAssetResource::CAssetResource() :
	m_pDocument(NULL),
	m_nName(0),
	m_nShortName(0),
	m_nSourceFile(0),
	m_bVisible(true),
	m_bExists(true)
{
	EnableAutomation();

	// To keep the application running as long as an OLE automation
	//	object is active, the constructor calls AfxOleLockApp.

	AfxOleLockApp();
}

CAssetResource::~CAssetResource()
{
	// To terminate the application when all objects created with
	// 	with OLE automation, the destructor calls AfxOleUnlockApp.

	AfxOleUnlockApp();
}

BEGIN_DISPATCH_MAP(CAssetResource, CCmdTarget)
	DISP_FUNCTION_ID(CAssetResource, "GetName", dispidGetName, GetName, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetType", dispidGetType, GetType, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetShortName", dispidGetShortName, GetShortName, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetSourceFile", dispidGetSourceFile, GetSourceFile, VT_BSTR, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetPropertyCount", dispidGetPropertyCount, GetPropertyCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetProperty", dispidGetProperty, GetProperty, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetResource, "GetDependsOnCount", dispidGetDependsOnCount, GetDependsOnCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetDependsOn", dispidGetDependsOn, GetDependsOn, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetResource, "GetUsedByCount", dispidGetUsedByCount, GetUsedByCount, VT_UI4, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "GetUsedBy", dispidGetUsedBy, GetUsedBy, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetResource, "GetThisSize", dispidGetThisSize, GetThisSize, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetResource, "GetAllSize", dispidGetAllSize, GetAllSize, VT_DISPATCH, VTS_UI4)
	DISP_FUNCTION_ID(CAssetResource, "ExistsAsResource", dispidExistsAsResource, ExistsAsResource, VT_BOOL, VTS_NONE)
	DISP_FUNCTION_ID(CAssetResource, "DependsOn", dispidDependsOn, DependsOn, VT_BOOL, VTS_BSTR VTS_BOOL VTS_BOOL VTS_BOOL)
	DISP_FUNCTION_ID(CAssetResource, "UsedBy", dispidUsedBy, UsedBy, VT_BOOL, VTS_BSTR VTS_BOOL VTS_BOOL VTS_BOOL)
END_DISPATCH_MAP()

// {BF5D6E7D-3DC6-48CC-B450-AE696B7D1743}
static const IID IID_IAssetResource =
{ 0xBF5D6E7D, 0x3DC6, 0x48CC, { 0xB4, 0x50, 0xAE, 0x69, 0x6B, 0x7D, 0x17, 0x43 } };

BEGIN_INTERFACE_MAP(CAssetResource, CCmdTarget)
	INTERFACE_PART(CAssetResource, IID_IAssetResource, Dispatch)
END_INTERFACE_MAP()

// CAssetResource message handlers

BSTR CAssetResource::GetName()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nName);

	return strResult.AllocSysString();
}

BSTR CAssetResource::GetType()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nType);

	return strResult.AllocSysString();
}

BSTR CAssetResource::GetShortName()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nShortName);

	return strResult.AllocSysString();
}

BSTR CAssetResource::GetSourceFile()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	CString strResult;

	if(m_pDocument)
		strResult = m_pDocument->GetString(m_nSourceFile);

	return strResult.AllocSysString();
}

ULONG CAssetResource::GetPropertyCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_PropertyList.size();
}

IDispatch* CAssetResource::GetProperty(ULONG nProperty)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 159
	LTASSERT(nProperty < m_PropertyList.size(), "Invalid property index");
	if(nProperty >= m_PropertyList.size())
		return NULL;

	CAssetProperty* pProperty = m_PropertyList[nProperty];
	if(!pProperty)
		return NULL;

	return pProperty->GetIDispatch(TRUE);
}

ULONG CAssetResource::GetDependsOnCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_DependencyFromList.size();
}

IDispatch* CAssetResource::GetDependsOn(ULONG nDependency)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 182
	LTASSERT(nDependency < m_DependencyFromList.size(), "Invalid dependency index");
	if(nDependency >= m_DependencyFromList.size())
		return NULL;

	CAssetDependency* pDependency = m_DependencyFromList[nDependency];
	if(!pDependency)
		return NULL;

	return pDependency->GetIDispatch(TRUE);
}

ULONG CAssetResource::GetUsedByCount()
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return (ULONG)m_DependencyToList.size();
}

IDispatch* CAssetResource::GetUsedBy(ULONG nDependency)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

#line 205
	LTASSERT(nDependency < m_DependencyToList.size(), "Invalid dependency index");
	if(nDependency >= m_DependencyToList.size())
		return NULL;

	CAssetDependency* pDependency = m_DependencyToList[nDependency];
	if(!pDependency)
		return NULL;

	return pDependency->GetIDispatch(TRUE);
}

IDispatch* CAssetResource::GetThisSize(ULONG nPlatform)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	if(nPlatform >= eToolsPlatformCount)
	{
#line 221
		LTASSERT(nPlatform < eToolsPlatformCount, "Invalid platform index");
		return NULL;
	}

	uint32 nSizeLow = (uint32)(m_PlatformSize[nPlatform].m_nThisSize & 0xffffffff);
	uint32 nSizeHigh = (uint32)(m_PlatformSize[nPlatform].m_nThisSize >> 32);
	CAssetSize* pSize = new CAssetSize(nSizeLow, nSizeHigh);
	return pSize->GetIDispatch(FALSE);
}

IDispatch* CAssetResource::GetAllSize(ULONG nPlatform)
{
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	if(nPlatform >= eToolsPlatformCount)
	{
#line 237
		LTASSERT(nPlatform < eToolsPlatformCount, "Invalid platform index");
		return NULL;
	}

	uint32 nSizeLow = (uint32)(m_PlatformSize[nPlatform].m_nAllSize & 0xffffffff);
	uint32 nSizeHigh = (uint32)(m_PlatformSize[nPlatform].m_nAllSize >> 32);
	CAssetSize* pSize = new CAssetSize(nSizeLow, nSizeHigh);
	return pSize->GetIDispatch(FALSE);
}

//MFC tests the whole of eax when a method of a dispatch map returns VT_BOOL, but a VARIANT_BOOL
//sets only its low half; without this the scripts see garbage in the upper half as true.
//(The names are ours. The assembler is the authors': the exe calls a destructor that is only
//"xor eax, eax / ret" at the end of the three methods returning VARIANT_BOOL, which no destructor in C++ gives.)
class CClearReturnRegister
{
public:

	CClearReturnRegister()	{}
	~CClearReturnRegister()	{ __asm xor eax, eax }
};

VARIANT_BOOL CAssetResource::ExistsAsResource()
{
	CClearReturnRegister ClearReturn;
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	return m_bExists ? VARIANT_TRUE : VARIANT_FALSE;
}

//determines whether the name of a resource contains the text (the name is ours)
bool IsMatch(CAssetViewDoc* pDocument, uint32 nName, LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive)
{
	LPCTSTR pszName = pDocument->GetString(nName);

	if(bWholeWord)
	{
		CAtlRegExp<> RegExp;

		CString sExpression;
		sExpression.Format("{[^a-zA-Z0-9]}%s{[^a-zA-Z0-9]}", szObject);
		RegExp.Parse(sExpression, bCaseSensitive ? TRUE : FALSE);

		CAtlREMatchContext<> Context;
		if(!RegExp.Match(pszName, &Context))
			return false;

		return true;
	}

	if(bCaseSensitive)
		return strstr(pszName, szObject) != NULL;

	CString sName(pszName);
	CString sObject(szObject);
	sName.MakeLower();
	sObject.MakeLower();
	return strstr(sName, sObject) != NULL;
}

VARIANT_BOOL CAssetResource::DependsOnInternal(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive, TResourceSet& VisitedList)
{
	//don't go round in circles
	TResourceSet::iterator it = std::lower_bound(VisitedList.begin(), VisitedList.end(), this);
	if((it != VisitedList.end()) && (*it == this))
		return VARIANT_FALSE;

	VisitedList.insert(it, this);

	uint32 nNumDependencies = (uint32)m_DependencyFromList.size();
	for(uint32 nCurrDependency = 0; nCurrDependency < nNumDependencies; nCurrDependency++)
	{
		CAssetDependency* pDependency = m_DependencyFromList[nCurrDependency];
		if(!pDependency)
			continue;

		uint32 nNumResources = (uint32)pDependency->m_ResourceList.size();
		for(uint32 nCurrResource = 0; nCurrResource < nNumResources; nCurrResource++)
		{
			CAssetResource* pResource = pDependency->m_ResourceList[nCurrResource];
			if(!pResource)
				continue;

			if(IsMatch(m_pDocument, pResource->m_nName, szObject, bWholeWord, bCaseSensitive))
				return VARIANT_TRUE;

			if((bRecursive == VARIANT_TRUE) && (pResource->DependsOnInternal(szObject, bWholeWord, bCaseSensitive, bRecursive, VisitedList) == VARIANT_TRUE))
				return VARIANT_TRUE;
		}
	}

	return VARIANT_FALSE;
}

VARIANT_BOOL CAssetResource::UsedByInternal(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive, TResourceSet& VisitedList)
{
	//don't go round in circles
	TResourceSet::iterator it = std::lower_bound(VisitedList.begin(), VisitedList.end(), this);
	if((it != VisitedList.end()) && (*it == this))
		return VARIANT_FALSE;

	VisitedList.insert(it, this);

	uint32 nNumDependencies = (uint32)m_DependencyToList.size();
	for(uint32 nCurrDependency = 0; nCurrDependency < nNumDependencies; nCurrDependency++)
	{
		CAssetDependency* pDependency = m_DependencyToList[nCurrDependency];
		if(!pDependency)
			continue;

		uint32 nNumResources = (uint32)pDependency->m_SourceList.size();
		for(uint32 nCurrResource = 0; nCurrResource < nNumResources; nCurrResource++)
		{
			CAssetResource* pResource = pDependency->m_SourceList[nCurrResource];
			if(!pResource)
				continue;

			if(IsMatch(m_pDocument, pResource->m_nName, szObject, bWholeWord, bCaseSensitive))
				return VARIANT_TRUE;

			if(bRecursive && (pResource->UsedByInternal(szObject, bWholeWord, bCaseSensitive, bRecursive, VisitedList) == VARIANT_TRUE))
				return VARIANT_TRUE;
		}
	}

	return VARIANT_FALSE;
}

VARIANT_BOOL CAssetResource::DependsOn(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive)
{
	CClearReturnRegister ClearReturn;
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	TResourceSet VisitedList;
	return DependsOnInternal(szObject, bWholeWord, bCaseSensitive, bRecursive, VisitedList);
}

VARIANT_BOOL CAssetResource::UsedBy(LPCTSTR szObject, VARIANT_BOOL bWholeWord, VARIANT_BOOL bCaseSensitive, VARIANT_BOOL bRecursive)
{
	CClearReturnRegister ClearReturn;
	AFX_MANAGE_STATE(AfxGetAppModuleState());

	TResourceSet VisitedList;
	return UsedByInternal(szObject, bWholeWord, bCaseSensitive, bRecursive, VisitedList);
}
