// CArchiveTreeStream: IUnknown of the two streams. File and class names are ours
#ifndef __ARCHIVETREESTREAM_H__
#define __ARCHIVETREESTREAM_H__

#include <objidl.h>

class CArchiveTreeStream : public IStream
{
public:
	CArchiveTreeStream() : m_nRef(0) {}
	virtual ~CArchiveTreeStream() {}

	STDMETHOD(QueryInterface)(REFIID riid, void** ppvObject)
	{
		if(!ppvObject)
			return E_POINTER;
		if(riid == IID_IUnknown)
		{
			*ppvObject = this;
			AddRef();
			return S_OK;
		}
		if(riid == IID_IStream)
		{
			*ppvObject = this;
			AddRef();
			return S_OK;
		}
		*ppvObject = NULL;
		return E_NOINTERFACE;
	}

	STDMETHOD_(ULONG, AddRef)()
	{
		return InterlockedIncrement(&m_nRef);
	}

	STDMETHOD_(ULONG, Release)()
	{
		ULONG nRef = InterlockedDecrement(&m_nRef);
		if(!nRef)
			delete this;
		return nRef;
	}

protected:
	LONG	m_nRef;
};

#endif
