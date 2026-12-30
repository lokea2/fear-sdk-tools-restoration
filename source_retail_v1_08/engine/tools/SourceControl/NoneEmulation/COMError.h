// COMError.h
// (the names are ours)
#ifndef __COMERROR_H__
#define __COMERROR_H__

// Describes an error for the caller and returns its code
inline HRESULT SetCOMError(HRESULT hResult, LPCSTR pszDescription)
{
	ICreateErrorInfo* pCreateErrorInfo = NULL;
	if (FAILED(CreateErrorInfo(&pCreateErrorInfo)))
		return hResult;

	pCreateErrorInfo->SetDescription(CComBSTR(pszDescription));
	pCreateErrorInfo->SetGUID(GUID_NULL);

	IErrorInfo* pErrorInfo;
	if (SUCCEEDED(pCreateErrorInfo->QueryInterface(IID_IErrorInfo, (void**)&pErrorInfo)))
	{
		SetErrorInfo(0, pErrorInfo);
		pErrorInfo->Release();
	}

	pCreateErrorInfo->Release();
	return hResult;
}

#endif  // __COMERROR_H__
