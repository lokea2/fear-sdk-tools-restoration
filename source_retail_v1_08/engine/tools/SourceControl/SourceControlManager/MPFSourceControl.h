// MPFSourceControl.h
// What MIDL makes of MPFSourceControl.idl
// The names, values, GUIDs and help strings are the authors' own (from the type library in the resources of the DLL);
// the names of this file and of the headers made of it are ours.
#ifndef __MPFSOURCECONTROL_H__
#define __MPFSOURCECONTROL_H__

#include "..\SourceControlProvider.h"

enum eVersionManagerInfo
{
	MPSourceControlManager_Version = 0x00010000
};

EXTERN_C const IID LIBID_MPFSourceControl;

EXTERN_C const IID IID_ISourceControlManager;

MIDL_INTERFACE("1e0403ad-4adb-44c4-baa0-1e28ba708c78")
ISourceControlManager : public IDispatch
{
public:
	virtual HRESULT STDMETHODCALLTYPE EnumerateProviders(/* [out] */ SAFEARRAY **pszDescription, /* [out] */ SAFEARRAY **ppGUID) = 0;
	virtual HRESULT STDMETHODCALLTYPE CreateProvider(/* [in] */ GUID guidProvider, /* [out] */ ISourceControlProvider **ppProvider) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetDefaultProvider(/* [out] */ GUID *pguidProvider) = 0;
};

EXTERN_C const CLSID CLSID_SourceControlManager;

class DECLSPEC_UUID("7309236b-ff62-49d1-a7d6-bf7bb7ac9eed") SourceControlManager;

#endif  // __MPFSOURCECONTROL_H__
