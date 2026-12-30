// ClassFactory.h
// (the names are ours)
#ifndef __CLASSFACTORY_H__
#define __CLASSFACTORY_H__

// The class factory of the source control manager
class CClassFactory : public IClassFactory
{
public:

	CClassFactory() : m_nRef(0) {}

	// IUnknown

	STDMETHODIMP			QueryInterface(REFIID riid, void** ppvObject);
	STDMETHODIMP_(ULONG)	AddRef();
	STDMETHODIMP_(ULONG)	Release();

	// IClassFactory

	STDMETHODIMP			CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject);
	STDMETHODIMP			LockServer(BOOL fLock);

private:

	LONG	m_nRef;
};

#endif  // __CLASSFACTORY_H__
