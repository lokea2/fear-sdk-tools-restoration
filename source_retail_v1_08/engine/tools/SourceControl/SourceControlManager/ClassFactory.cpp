// ClassFactory.cpp
#include "stdafx.h"
#include "SourceControlManager.h"
#include "ClassFactory.h"

STDMETHODIMP_(ULONG) CClassFactory::AddRef()
{
	g_Module.Lock();
	return InterlockedIncrement(&m_nRef);
}

STDMETHODIMP_(ULONG) CClassFactory::Release()
{
	g_Module.Unlock();

	LONG nRef = InterlockedDecrement(&m_nRef);
	if (!nRef)
		delete this;

	return nRef;
}

STDMETHODIMP CClassFactory::QueryInterface(REFIID riid, void** ppvObject)
{
	if (!ppvObject)
		return E_POINTER;

	if (riid == IID_IUnknown)
		*ppvObject = static_cast<IUnknown*>(this);
	else if (riid == IID_IClassFactory)
		*ppvObject = static_cast<IClassFactory*>(this);
	else
	{
		*ppvObject = NULL;
		return E_NOINTERFACE;
	}

	AddRef();
	return S_OK;
}

STDMETHODIMP CClassFactory::CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject)
{
	try
	{
		if (pUnkOuter)
			return CLASS_E_NOAGGREGATION;

		CSourceControlManager* pObject = new CSourceControlManager;

		HRESULT hResult = pObject->QueryInterface(riid, ppvObject);
		if (FAILED(hResult))
			delete pObject;

		return hResult;
	}
	catch (CCOMServerError)
	{
		return E_UNEXPECTED;
	}
}

STDMETHODIMP CClassFactory::LockServer(BOOL fLock)
{
	if (fLock)
		g_Module.Lock();
	else
		g_Module.Unlock();

	return S_OK;
}
