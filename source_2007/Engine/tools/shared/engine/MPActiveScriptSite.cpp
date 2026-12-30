//------------------------------------------------------------------
// MPActiveScriptSite.cpp
//------------------------------------------------------------------
#include "stdafx.h"
#include "MPActiveScriptSite.h"
#include "resourceextensions.h"
#include "sys/win/mpstrconv.h"
#include <atlbase.h>
#include <algorithm>

#define RELEASE(p)	if(p) { (p)->Release(); (p) = NULL; }

IMPLEMENT_DYNAMIC(CMPActiveScriptSite, CCmdTarget)

BEGIN_INTERFACE_MAP(CMPActiveScriptSite, CCmdTarget)
	INTERFACE_PART(CMPActiveScriptSite, IID_IActiveScriptSite, ActiveScriptSite)
END_INTERFACE_MAP()


CMPActiveScriptSite::CMPActiveScriptSite() :
	m_pActiveScript(NULL),
	m_pActiveScriptParse(NULL)
{
}

CMPActiveScriptSite::~CMPActiveScriptSite()
{
	DestroyScriptEngine();
}

bool CMPActiveScriptSite::CreateScriptEngineFromFile(LPCTSTR szScriptFile)
{
	CLSID clsid;
	if(!GetClassFromExtension(szScriptFile, clsid))
	{
		LPCTSTR szExtension = "[unknown]";
		int32 nExtension = CResExtUtil::GetExtensionIndex(szScriptFile);
		if(nExtension != -1)
			szExtension = szScriptFile + nExtension - 1;

		CString sError;
		sError.Format("Failed to locate an ActiveScript engine for the %s file extension.", szExtension);
		AfxMessageBox(sError, MB_ICONERROR);
		return false;
	}

	return CreateScriptEngine(clsid);
}

bool CMPActiveScriptSite::GetLanguageFromExtension(LPCTSTR szScriptFile, CString& sLanguage)
{
#line 110
	LTASSERT(szScriptFile, "Invalid script path");
	if(!szScriptFile)
		return false;

	int32 nExtension = CResExtUtil::GetExtensionIndex(szScriptFile);
	if(nExtension == -1)
		return false;

	//the class of the files
	LPCTSTR szExtension = szScriptFile + nExtension - 1;
	CRegKey Key;
	if(Key.Open(HKEY_CLASSES_ROOT, szExtension, KEY_READ) != ERROR_SUCCESS)
		return false;

	char szType[128];
	ULONG nLength = LTARRAYSIZE(szType);
	if(Key.QueryStringValue(NULL, szType, &nLength) != ERROR_SUCCESS)
		return false;
	Key.Close();

	//the engine for it
	CString sKey(szType);
	sKey += "\\ScriptEngine";
	if(Key.Open(HKEY_CLASSES_ROOT, sKey, KEY_READ) != ERROR_SUCCESS)
		return false;

	char szEngine[128];
	nLength = LTARRAYSIZE(szEngine);
	if(Key.QueryStringValue(NULL, szEngine, &nLength) != ERROR_SUCCESS)
		return false;

	sLanguage = szEngine;
	Key.Close();
	return true;
}

bool CMPActiveScriptSite::GetClassFromExtension(LPCTSTR szScriptFile, CLSID& clsid)
{
	CString sLanguage;
	if(!GetLanguageFromExtension(szScriptFile, sLanguage))
		return false;

	HRESULT hResult = CLSIDFromProgID(MPT2W(sLanguage), &clsid);
	if(FAILED(hResult))
		return false;

	return true;
}

bool CMPActiveScriptSite::CreateScriptEngine(const CLSID& clsid)
{
	DestroyScriptEngine();

	if(FAILED(CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, IID_IActiveScript, (void**)&m_pActiveScript)))
	{
		AfxMessageBox("Failed to instantiate requested script engine.", MB_ICONERROR);
		return false;
	}

	if(FAILED(m_pActiveScript->QueryInterface(IID_IActiveScriptParse, (void**)&m_pActiveScriptParse)))
	{
		RELEASE(m_pActiveScript);
		return false;
	}

	IActiveScriptSite* pSite = NULL;
	if(FAILED(ExternalQueryInterface(&IID_IActiveScriptSite, (void**)&pSite)))
	{
		RELEASE(m_pActiveScriptParse);
		RELEASE(m_pActiveScript);
		return false;
	}

	HRESULT hResult = m_pActiveScript->SetScriptSite(pSite);
	pSite->Release();
	if(FAILED(hResult))
	{
		RELEASE(m_pActiveScriptParse);
		RELEASE(m_pActiveScript);
		return false;
	}

	if(FAILED(m_pActiveScriptParse->InitNew()))
	{
		RELEASE(m_pActiveScriptParse);
		RELEASE(m_pActiveScript);
		return false;
	}

	return true;
}

void CMPActiveScriptSite::DestroyScriptEngine()
{
	if(m_pActiveScript)
		m_pActiveScript->Close();

	RELEASE(m_pActiveScript);
	RELEASE(m_pActiveScriptParse);
}

bool CMPActiveScriptSite::ParseScriptText(LPCOLESTR szScript)
{
	if(!m_pActiveScriptParse)
		return false;

	return SUCCEEDED(m_pActiveScriptParse->ParseScriptText(szScript, NULL, NULL, NULL, 0, 0, 0, NULL, NULL));
}

bool CMPActiveScriptSite::ParseScriptFile(LPCTSTR szScriptFile)
{
	HANDLE hFile = CreateFile(szScriptFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return false;

	DWORD nSize = GetFileSize(hFile, NULL);
	BYTE* pBuffer = new BYTE[nSize + sizeof(wchar_t)];
	memset(pBuffer, 0, nSize + sizeof(wchar_t));

	DWORD nRead;
	if(!ReadFile(hFile, pBuffer, nSize, &nRead, NULL))
	{
		delete [] pBuffer;
		CloseHandle(hFile);
		return false;
	}
	CloseHandle(hFile);

	bool bResult;
	if((nSize > 4) && (*(wchar_t*)pBuffer == 0xFEFF))
		bResult = ParseScriptText((LPCOLESTR)pBuffer);
	else
		bResult = ParseScriptText(MPA2W((const char*)pBuffer));

	delete [] pBuffer;
	return bResult;
}

bool CMPActiveScriptSite::AddNamedItem(LPCOLESTR szName, CCmdTarget* pItem, DWORD nFlags)
{
	if(!m_pActiveScript)
		return false;

	TNamedItemList::iterator itItem = std::lower_bound(m_NamedItemList.begin(), m_NamedItemList.end(), szName);
	if((itItem != m_NamedItemList.end()) && (itItem->m_sName.Compare(szName) == 0))
		return false;

	itItem = m_NamedItemList.insert(itItem, SNamedItem(szName, pItem));

	if(FAILED(m_pActiveScript->AddNamedItem(szName, nFlags)))
	{
		m_NamedItemList.erase(itItem);
		return false;
	}

	return true;
}

bool CMPActiveScriptSite::SetScriptState(SCRIPTSTATE eState)
{
	if(!m_pActiveScript)
		return false;

	return SUCCEEDED(m_pActiveScript->SetScriptState(eState));
}

bool CMPActiveScriptSite::AddTypeLib(REFGUID guidTypeLib, DWORD nMajor, DWORD nMinor, DWORD nFlags)
{
	if(!m_pActiveScript)
		return false;

	return SUCCEEDED(m_pActiveScript->AddTypeLib(guidTypeLib, nMajor, nMinor, nFlags));
}

bool CMPActiveScriptSite::InvokeHelperName(LPOLESTR szName, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, ...)
{
	if(!m_pActiveScript)
		return false;

	va_list argList;
	va_start(argList, pbParamInfo);
	bool bResult = InvokeHelperNameV(szName, wFlags, vtRet, pvRet, pbParamInfo, argList);
	va_end(argList);

	return bResult;
}

bool CMPActiveScriptSite::InvokeHelper(DISPID dwDispID, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, ...)
{
	if(!m_pActiveScript)
		return false;

	va_list argList;
	va_start(argList, pbParamInfo);
	bool bResult = InvokeHelperV(dwDispID, wFlags, vtRet, pvRet, pbParamInfo, argList);
	va_end(argList);

	return bResult;
}

bool CMPActiveScriptSite::InvokeHelperNameV(LPOLESTR szName, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, va_list argList)
{
	if(!m_pActiveScript)
		return false;

	bool bResult = false;

	IDispatch* pDispatch = NULL;
	if(SUCCEEDED(m_pActiveScript->GetScriptDispatch(NULL, &pDispatch)))
	{
		DISPID dwDispID;
		if(SUCCEEDED(pDispatch->GetIDsOfNames(IID_NULL, &szName, 1, 0, &dwDispID)))
			bResult = InvokeHelperV(dwDispID, wFlags, vtRet, pvRet, pbParamInfo, argList);

		pDispatch->Release();
	}

	return bResult;
}

//(the code is that of COleDispatchDriver::InvokeHelperV of MFC, without the exception)
bool CMPActiveScriptSite::InvokeHelperV(DISPID dwDispID, WORD wFlags, VARTYPE vtRet, void* pvRet, const char* pbParamInfo, va_list argList)
{
	USES_CONVERSION;

	if (m_pActiveScript == NULL)
		return false;

	IDispatch* pDispatch = NULL;
	if (FAILED(m_pActiveScript->GetScriptDispatch(NULL, &pDispatch)))
		return false;

	DISPPARAMS dispparams;
	memset(&dispparams, 0, sizeof dispparams);

	// determine number of arguments
	if (pbParamInfo != NULL)
		dispparams.cArgs = lstrlenA(pbParamInfo);

	DISPID dispidNamed = DISPID_PROPERTYPUT;
	if (wFlags & (DISPATCH_PROPERTYPUT|DISPATCH_PROPERTYPUTREF))
	{
#line 368
		LTASSERT(dispparams.cArgs > 0, "");
		dispparams.cNamedArgs = 1;
		dispparams.rgdispidNamedArgs = &dispidNamed;
	}

	if (dispparams.cArgs != 0)
	{
		// allocate memory for all VARIANT parameters
		VARIANT* pArg = new VARIANT[dispparams.cArgs];
#line 377
		LTASSERT(pArg != 0, "");
		dispparams.rgvarg = pArg;
		memset(pArg, 0, sizeof(VARIANT) * dispparams.cArgs);

		// get ready to walk vararg list
		const char* pb = pbParamInfo;
		pArg += dispparams.cArgs - 1;   // params go in opposite order

		while (*pb != 0)
		{
#line 387
			LTASSERT(pArg >= dispparams.rgvarg, "");

			pArg->vt = (BYTE)*pb; // set the variant type
			if (pArg->vt & VT_MFCBYREF)
			{
				pArg->vt &= ~VT_MFCBYREF;
				pArg->vt |= VT_BYREF;
			}
			switch (pArg->vt)
			{
			case VT_UI1:
				pArg->bVal = va_arg(argList, BYTE);
				break;
			case VT_UI2:
				pArg->uiVal = va_arg(argList, USHORT);
				break;
			case VT_UI4:
				pArg->ulVal = va_arg(argList, ULONG);
				break;
			case VT_UI8:
				pArg->ullVal = va_arg(argList, ULONGLONG);
				break;
			case VT_I1:
				pArg->cVal = va_arg(argList, char);
				break;
			case VT_I2:
				pArg->iVal = va_arg(argList, short);
				break;
			case VT_I4:
				pArg->lVal = va_arg(argList, long);
				break;
			case VT_I8:
				pArg->llVal = va_arg(argList, LONGLONG);
				break;
			case VT_R4:
				pArg->fltVal = (float)va_arg(argList, double);
				break;
			case VT_R8:
				pArg->dblVal = va_arg(argList, double);
				break;
			case VT_DATE:
				pArg->date = va_arg(argList, DATE);
				break;
			case VT_CY:
				pArg->cyVal = *va_arg(argList, CY*);
				break;
			case VT_BSTR:
				{
					LPCOLESTR lpsz = va_arg(argList, LPOLESTR);
					pArg->bstrVal = ::SysAllocString(lpsz);
					if (lpsz != NULL && pArg->bstrVal == NULL)
						AfxThrowMemoryException();
				}
				break;
			case VT_BSTRA:
				{
					LPCSTR lpsz = va_arg(argList, LPSTR);
					pArg->bstrVal = ::SysAllocString(T2COLE(lpsz));
					if (lpsz != NULL && pArg->bstrVal == NULL)
						AfxThrowMemoryException();
					pArg->vt = VT_BSTR;
				}
				break;
			case VT_DISPATCH:
				pArg->pdispVal = va_arg(argList, LPDISPATCH);
				break;
			case VT_ERROR:
				pArg->scode = va_arg(argList, SCODE);
				break;
			case VT_BOOL:
				V_BOOL(pArg) = (VARIANT_BOOL)(va_arg(argList, BOOL) ? -1 : 0);
				break;
			case VT_VARIANT:
				*pArg = *va_arg(argList, VARIANT*);
				break;
			case VT_UNKNOWN:
				pArg->punkVal = va_arg(argList, LPUNKNOWN);
				break;

			case VT_UI1|VT_BYREF:
				pArg->pbVal = va_arg(argList, BYTE*);
				break;
			case VT_UI2|VT_BYREF:
				pArg->puiVal = va_arg(argList, USHORT*);
				break;
			case VT_UI4|VT_BYREF:
				pArg->pulVal = va_arg(argList, ULONG*);
				break;
			case VT_UI8|VT_BYREF:
				pArg->pullVal = va_arg(argList, ULONGLONG*);
				break;
			case VT_I1|VT_BYREF:
				pArg->pcVal = va_arg(argList, char*);
				break;
			case VT_I2|VT_BYREF:
				pArg->piVal = va_arg(argList, short*);
				break;
			case VT_I4|VT_BYREF:
				pArg->plVal = va_arg(argList, long*);
				break;
			case VT_I8|VT_BYREF:
				pArg->pllVal = va_arg(argList, LONGLONG*);
				break;
			case VT_R4|VT_BYREF:
				pArg->pfltVal = va_arg(argList, float*);
				break;
			case VT_R8|VT_BYREF:
				pArg->pdblVal = va_arg(argList, double*);
				break;
			case VT_DATE|VT_BYREF:
				pArg->pdate = va_arg(argList, DATE*);
				break;
			case VT_CY|VT_BYREF:
				pArg->pcyVal = va_arg(argList, CY*);
				break;
			case VT_BSTR|VT_BYREF:
				pArg->pbstrVal = va_arg(argList, BSTR*);
				break;
			case VT_DISPATCH|VT_BYREF:
				pArg->ppdispVal = va_arg(argList, LPDISPATCH*);
				break;
			case VT_ERROR|VT_BYREF:
				pArg->pscode = va_arg(argList, SCODE*);
				break;
			case VT_BOOL|VT_BYREF:
				{
					// coerce BOOL into VARIANT_BOOL
					BOOL* pboolVal = va_arg(argList, BOOL*);
					*pboolVal = *pboolVal ? MAKELONG(0xffff, 0) : 0;
					pArg->pboolVal = (VARIANT_BOOL*)pboolVal;
				}
				break;
			case VT_VARIANT|VT_BYREF:
				pArg->pvarVal = va_arg(argList, VARIANT*);
				break;
			case VT_UNKNOWN|VT_BYREF:
				pArg->ppunkVal = va_arg(argList, LPUNKNOWN*);
				break;

			default:
#line 529
				LTASSERT(0, "");  // unknown type!
				break;
			}

			--pArg; // get ready to fill next argument
			++pb;
		}
	}

	// initialize return value
	VARIANT* pvarResult = NULL;
	VARIANT vaResult;
	AfxVariantInit(&vaResult);
	if (vtRet != VT_EMPTY)
		pvarResult = &vaResult;

	// initialize EXCEPINFO struct
	EXCEPINFO excepInfo;
	memset(&excepInfo, 0, sizeof excepInfo);

	UINT nArgErr = (UINT)-1;  // initialize to invalid arg

	// make the call
	SCODE sc = pDispatch->Invoke(dwDispID, IID_NULL, 0, wFlags,
		&dispparams, pvarResult, &excepInfo, &nArgErr);

	// cleanup any arguments that need cleanup
	if (dispparams.cArgs != 0)
	{
		VARIANT* pArg = dispparams.rgvarg + dispparams.cArgs - 1;
		const char* pb = pbParamInfo;
		while (*pb != 0)
		{
			switch ((VARTYPE)(BYTE)*pb)
			{
			case VT_BSTRA:
			case VT_BSTR:
				VariantClear(pArg);
				break;
			}
			--pArg;
			++pb;
		}
	}
	delete[] dispparams.rgvarg;

	pDispatch->Release();

	if (FAILED(sc))
	{
		VariantClear(&vaResult);
		return false;
	}

	if (vtRet != VT_EMPTY)
	{
		// convert return value
		if (vtRet != VT_VARIANT)
		{
			SCODE sc = VariantChangeType(&vaResult, &vaResult, 0, vtRet);
			if (FAILED(sc))
			{
				VariantClear(&vaResult);
				AfxThrowOleException(sc);
			}
#line 605
			LTASSERT(vtRet == vaResult.vt, "");
		}

		// copy return value into return spot!
		switch (vtRet)
		{
		case VT_UI1:
			*(BYTE*)pvRet = vaResult.bVal;
			break;
		case VT_UI2:
			*(USHORT*)pvRet = vaResult.uiVal;
			break;
		case VT_UI4:
			*(ULONG*)pvRet = vaResult.ulVal;
			break;
		case VT_UI8:
			*(ULONGLONG*)pvRet = vaResult.ullVal;
			break;
		case VT_I1:
			*(char*)pvRet = vaResult.cVal;
			break;
		case VT_I2:
			*(short*)pvRet = vaResult.iVal;
			break;
		case VT_I4:
			*(long*)pvRet = vaResult.lVal;
			break;
		case VT_I8:
			*(LONGLONG*)pvRet = vaResult.llVal;
			break;
		case VT_R4:
			*(float*)pvRet = vaResult.fltVal;
			break;
		case VT_R8:
			*(double*)pvRet = vaResult.dblVal;
			break;
		case VT_DATE:
			*(double*)pvRet = *(double*)&vaResult.date;
			break;
		case VT_CY:
			*(CY*)pvRet = vaResult.cyVal;
			break;
		case VT_BSTR:
			*(CString*)pvRet = vaResult.bstrVal;
			SysFreeString(vaResult.bstrVal);
			break;
		case VT_DISPATCH:
			*(LPDISPATCH*)pvRet = vaResult.pdispVal;
			break;
		case VT_ERROR:
			*(SCODE*)pvRet = vaResult.scode;
			break;
		case VT_BOOL:
			*(BOOL*)pvRet = (V_BOOL(&vaResult) != 0);
			break;
		case VT_VARIANT:
			*(VARIANT*)pvRet = vaResult;
			break;
		case VT_UNKNOWN:
			*(LPUNKNOWN*)pvRet = vaResult.punkVal;
			break;

		default:
#line 668
			LTASSERT(0, "");  // invalid return type specified
		}
	}

	return true;
}

static bool GetTypeInfoMethods(ITypeInfo* pTypeInfo, CMPActiveScriptSite::TMethodList& MethodList)
{
	TYPEATTR* pTypeAttr = NULL;
	if(FAILED(pTypeInfo->GetTypeAttr(&pTypeAttr)))
		return false;

	for(int nFunc = 0; nFunc < pTypeAttr->cFuncs; nFunc++)
	{
		FUNCDESC* pFuncDesc = NULL;
		if(FAILED(pTypeInfo->GetFuncDesc(nFunc, &pFuncDesc)))
			continue;

		if((pFuncDesc->funckind == FUNC_DISPATCH) && (pFuncDesc->invkind == INVOKE_FUNC))
		{
			BSTR bstrName = NULL;
			UINT nNameCount;
			HRESULT hResult = pTypeInfo->GetNames(pFuncDesc->memid, &bstrName, 1, &nNameCount);
			if(FAILED(hResult))
				continue;

			MethodList.push_back(std::pair<CString, int>((const char*)MPW2A(bstrName), pFuncDesc->cParams));

			SysFreeString(bstrName);
			bstrName = NULL;
		}

		pTypeInfo->ReleaseFuncDesc(pFuncDesc);
	}

	pTypeInfo->ReleaseTypeAttr(pTypeAttr);
	return true;
}

bool CMPActiveScriptSite::GetMethods(TMethodList& MethodList)
{
	if(!m_pActiveScript)
		return false;

	IDispatch* pDispatch = NULL;
	HRESULT hResult = m_pActiveScript->GetScriptDispatch(NULL, &pDispatch);
	if(SUCCEEDED(hResult))
	{
		ITypeInfo* pTypeInfo = NULL;
		hResult = pDispatch->GetTypeInfo(0, GetUserDefaultLCID(), &pTypeInfo);
		if(SUCCEEDED(hResult))
		{
			bool bResult = GetTypeInfoMethods(pTypeInfo, MethodList);
			pTypeInfo->Release();
			return bResult;
				}

		pDispatch->Release();
	}

	return true;
}


//------------------------------------------------------------------
// what the engine calls

STDMETHODIMP_(ULONG) CMPActiveScriptSite::XActiveScriptSite::AddRef()
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)
	return pThis->ExternalAddRef();
}

STDMETHODIMP_(ULONG) CMPActiveScriptSite::XActiveScriptSite::Release()
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)
	return pThis->ExternalRelease();
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::QueryInterface(REFIID iid, void** ppvObj)
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)
	return pThis->ExternalQueryInterface(&iid, ppvObj);
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::GetLCID(LCID* pLCID)
{
	if(!pLCID)
		return E_POINTER;

	*pLCID = GetUserDefaultLCID();
	return S_OK;
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::GetItemInfo(LPCOLESTR pstrName, DWORD dwReturnMask, IUnknown** ppiunkItem, ITypeInfo** ppti)
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)

	if(ppiunkItem)
		*ppiunkItem = NULL;
	if(ppti)
		*ppti = NULL;

	TNamedItemList::iterator itItem = std::lower_bound(pThis->m_NamedItemList.begin(), pThis->m_NamedItemList.end(), pstrName);
	if((itItem == pThis->m_NamedItemList.end()) || (itItem->m_sName.Compare(pstrName) != 0))
		return TYPE_E_ELEMENTNOTFOUND;

	if((dwReturnMask & SCRIPTINFO_IUNKNOWN) && ppiunkItem)
	{
		IDispatch* pDispatch = itItem->m_pItem->GetIDispatch(TRUE);
		if(!pDispatch)
			return E_NOINTERFACE;

		*ppiunkItem = pDispatch;
		pDispatch->AddRef();
	}

	if((dwReturnMask & SCRIPTINFO_ITYPEINFO) && ppti)
	{
		IDispatch* pDispatch = itItem->m_pItem->GetIDispatch(FALSE);
		if(!pDispatch)
			return E_NOINTERFACE;

		HRESULT hResult = pDispatch->GetTypeInfo(0, GetUserDefaultLCID(), ppti);
		if(FAILED(hResult))
			return hResult;
	}

	return S_OK;
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::GetDocVersionString(BSTR* pbstrVersion)
{
	return E_NOTIMPL;
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::OnScriptTerminate(const VARIANT* pvarResult, const EXCEPINFO* pExcepInfo)
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)
	return pThis->OnScriptTerminate();
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::OnStateChange(SCRIPTSTATE eState)
{
	METHOD_PROLOGUE_EX_(CMPActiveScriptSite, ActiveScriptSite)
	return pThis->OnStateChange();
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::OnScriptError(IActiveScriptError* pScriptError)
{
	if(!pScriptError)
		return S_OK;

	EXCEPINFO ExcepInfo;
	pScriptError->GetExceptionInfo(&ExcepInfo);

	CComBSTR bstrLine;
	pScriptError->GetSourceLineText(&bstrLine);

	ULONG nLine;
	LONG nChar;
	pScriptError->GetSourcePosition(NULL, &nLine, &nChar);

	CString sError;
	sError.Format("Line:\t%d\nChar:\t%d\nCode:\t%d\n\n%s\n\n%s", nLine, nChar, ExcepInfo.wCode, (const char*)MPW2A(ExcepInfo.bstrDescription), (const char*)MPW2A(bstrLine));
	AfxGetMainWnd()->MessageBox(sError, MPW2A(ExcepInfo.bstrSource), MB_ICONERROR);

	return S_OK;
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::OnEnterScript()
{
	return E_NOTIMPL;
}

STDMETHODIMP CMPActiveScriptSite::XActiveScriptSite::OnLeaveScript()
{
	return E_NOTIMPL;
}
