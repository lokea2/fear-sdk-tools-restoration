// COleAsyncDataSource: a COleDataSource that can hand over its data in the background (IAsyncOperation)
#ifndef __OLEASYNCDATASOURCE_H__
#define __OLEASYNCDATASOURCE_H__

#include <afxole.h>
#include <shlobj.h>
#include <shldisp.h>

// The class name is from the runtime class, the other names are ours
class COleAsyncDataSource : public COleDataSource
{
	DECLARE_DYNAMIC(COleAsyncDataSource)

public:
	COleAsyncDataSource();
	virtual ~COleAsyncDataSource();

	virtual HRESULT	OnEndOperation(HRESULT hResult, DWORD dwEffects);
	virtual HRESULT	OnStartOperation() { return S_OK; }

	virtual bool	IsClipboard() { return m_bClipboard; }
	virtual bool	InOperation() { return m_bInOperation; }

	virtual void	SetClipboard();

protected:
	bool			m_bInOperation;
	bool			m_bAsyncMode;
	bool			m_bClipboard;

	DECLARE_INTERFACE_MAP()

public:
	BEGIN_INTERFACE_PART(AsyncOperation, IAsyncOperation)
		STDMETHOD(SetAsyncMode)(BOOL bDoOpAsync);
		STDMETHOD(GetAsyncMode)(BOOL* pbIsOpAsync);
		STDMETHOD(StartOperation)(IBindCtx* pbcReserved);
		STDMETHOD(InOperation)(BOOL* pbInAsyncOp);
		STDMETHOD(EndOperation)(HRESULT hResult, IBindCtx* pbcReserved, DWORD dwEffects);
	END_INTERFACE_PART(AsyncOperation)

	// passes everything on to the data object of COleDataSource, but takes any data in SetData
	BEGIN_INTERFACE_PART(AsyncDataObject, IDataObject)
		STDMETHOD(GetData)(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium);
		STDMETHOD(GetDataHere)(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium);
		STDMETHOD(QueryGetData)(LPFORMATETC pFormatEtc);
		STDMETHOD(GetCanonicalFormatEtc)(LPFORMATETC pFormatEtcIn, LPFORMATETC pFormatEtcOut);
		STDMETHOD(SetData)(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium, BOOL bRelease);
		STDMETHOD(EnumFormatEtc)(DWORD dwDirection, LPENUMFORMATETC* ppEnumFormatEtc);
		STDMETHOD(DAdvise)(LPFORMATETC pFormatEtc, DWORD dwFlags, LPADVISESINK pAdvSink, LPDWORD pdwConnection);
		STDMETHOD(DUnadvise)(DWORD dwConnection);
		STDMETHOD(EnumDAdvise)(LPENUMSTATDATA* ppEnumAdvise);
	END_INTERFACE_PART(AsyncDataObject)
};

#endif
