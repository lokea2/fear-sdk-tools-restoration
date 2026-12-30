// COMServer.h
// The small COM framework that the source control modules share: the module object of the DLL, the class factory and
// the base of the COM classes.
// (Only the name CCOMServerError is the authors' own - it is in the type information of the exceptions; the other names
// here and the names of the files are ours.)
#ifndef __COMSERVER_H__
#define __COMSERVER_H__

// Thrown when the type library of the module isn't registered or lacks the interface
class CCOMServerError
{
};

#include <string>

// The DLL: its instance and the number of objects that are in use
class CCOMModule
{
public:

	CCOMModule();

	void	Lock();
	void	Unlock();
	bool	IsLocked() const					{ return m_nLocks != 0; }

	HINSTANCE	GetInstance() const					{ return m_hInstance; }
	void	SetInstance(HINSTANCE hInstance)	{ m_hInstance = hInstance; }
	bool	GetFileName(std::wstring& sFileName) const;

	bool	RegisterServer(bool bRegister);
	bool	RegisterTypeLibrary(bool bRegister);

private:

	HINSTANCE		m_hInstance;
	volatile LONG	m_nLocks;
};

extern CCOMModule g_Module;

// The base of a COM class: IUnknown, IDispatch by the type library, the version of the interface
template <class TInterface, const IID* pIID, const GUID* pLibID, long nVersion>
class CCOMServer : public ISupportErrorInfo, public IMPVersion, public TInterface
{
public:

	CCOMServer() : m_nRef(0)
	{
		CComPtr<ITypeLib> pTypeLib;
		HRESULT hResult = LoadRegTypeLib(*pLibID, 1, 0, 0, &pTypeLib);
		if (FAILED(hResult))
			throw CCOMServerError();

		CComPtr<ITypeInfo> pTypeInfo;		// (not used)
		hResult = pTypeLib->GetTypeInfoOfGuid(*pIID, &m_pTypeInfo);
		if (FAILED(hResult))
			throw CCOMServerError();
	}

	virtual ~CCOMServer() {}

	// IUnknown

	STDMETHODIMP_(ULONG) AddRef()
	{
		g_Module.Lock();
		return InterlockedIncrement(&m_nRef);
	}

	STDMETHODIMP_(ULONG) Release()
	{
		LONG nRef = InterlockedDecrement(&m_nRef);
		if (!nRef)
			delete this;

		g_Module.Unlock();
		return nRef;
	}

	STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject)
	{
		if (!ppvObject)
			return E_POINTER;

		if (riid == IID_ISupportErrorInfo)
			*ppvObject = static_cast<ISupportErrorInfo*>(this);
		else if (riid == IID_IUnknown)
			*ppvObject = static_cast<IMPVersion*>(this);
		else if (riid == IID_IDispatch)
			*ppvObject = static_cast<IMPVersion*>(this);
		else if (riid == IID_IMPVersion)
			*ppvObject = static_cast<IMPVersion*>(this);
		else if (riid == IID_ISourceControlProvider)
			*ppvObject = static_cast<TInterface*>(this);
		else if (riid == *pIID)
			*ppvObject = static_cast<TInterface*>(this);
		else
		{
			*ppvObject = NULL;
			return E_NOINTERFACE;
		}

		AddRef();
		return S_OK;
	}

	// IDispatch

	STDMETHODIMP GetTypeInfoCount(UINT* pctinfo)
	{
		if (!pctinfo)
			return E_POINTER;

		*pctinfo = 1;
		return S_OK;
	}

	STDMETHODIMP GetTypeInfo(UINT iTInfo, LCID lcid, ITypeInfo** ppTInfo)
	{
		if (iTInfo)
			return TYPE_E_ELEMENTNOTFOUND;

		if (!ppTInfo)
			return E_POINTER;

		m_pTypeInfo.CopyTo(ppTInfo);
		return S_OK;
	}

	STDMETHODIMP GetIDsOfNames(REFIID riid, LPOLESTR* rgszNames, UINT cNames, LCID lcid, DISPID* rgDispId)
	{
		return m_pTypeInfo->GetIDsOfNames(rgszNames, cNames, rgDispId);
	}

	// (the object itself is passed, not its interface)
	STDMETHODIMP Invoke(DISPID dispIdMember, REFIID riid, LCID lcid, WORD wFlags, DISPPARAMS* pDispParams, VARIANT* pVarResult, EXCEPINFO* pExcepInfo, UINT* puArgErr)
	{
		return m_pTypeInfo->Invoke(this, dispIdMember, wFlags, pDispParams, pVarResult, pExcepInfo, puArgErr);
	}

	// ISupportErrorInfo

	STDMETHODIMP InterfaceSupportsErrorInfo(REFIID riid)
	{
		return S_OK;
	}

	// IMPVersion

	STDMETHODIMP GetVersion(GUID* riid, long* pdwVersion)
	{
		if (*pIID == *riid)
		{
			*pdwVersion = nVersion;
			return S_OK;
		}

		return E_NOINTERFACE;
	}

protected:

	LONG				m_nRef;
	CComPtr<ITypeInfo>	m_pTypeInfo;
};

// Makes a safe array of structures that the type library describes
template <class T>
HRESULT CreateRecordArray(const GUID& LibID, const GUID& TypeID, const std::vector<T>& aItems, SAFEARRAY** ppArray)
{
	CComPtr<IRecordInfo> pRecordInfo;
	HRESULT hResult = GetRecordInfoFromGuids(LibID, 1, 0, 0, TypeID, &pRecordInfo);
	if (SUCCEEDED(hResult))
	{
		SAFEARRAYBOUND Bound;
		ULONG nItems = (ULONG)aItems.size();
		Bound.cElements = nItems;
		Bound.lLbound = 0;

		SAFEARRAY* pArray = SafeArrayCreateEx(VT_RECORD, 1, &Bound, pRecordInfo);
		if (pArray)
		{
			for (long i = 0; i < nItems; i++)
			{
				hResult = SafeArrayPutElement(pArray, &i, (void*)&aItems[i]);
				if (FAILED(hResult))
					break;
			}

			*ppArray = pArray;
		}
		else
			hResult = E_OUTOFMEMORY;
	}

	return hResult;
}

#endif  // __COMSERVER_H__
