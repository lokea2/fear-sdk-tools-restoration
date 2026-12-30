#include "stdafx.h"
#include "OleAsyncDataSource.h"

IMPLEMENT_DYNAMIC(COleAsyncDataSource, COleDataSource)

BEGIN_INTERFACE_MAP(COleAsyncDataSource, COleDataSource)
	INTERFACE_PART(COleAsyncDataSource, IID_IAsyncOperation, AsyncOperation)
	INTERFACE_PART(COleAsyncDataSource, IID_IDataObject, AsyncDataObject)
END_INTERFACE_MAP()

COleAsyncDataSource::COleAsyncDataSource()
{
	m_bInOperation = false;
	m_bAsyncMode = false;
	m_bClipboard = false;
}

COleAsyncDataSource::~COleAsyncDataSource()
{
}

HRESULT COleAsyncDataSource::OnEndOperation(HRESULT hResult, DWORD dwEffects)
{
	return S_OK;
}

void COleAsyncDataSource::SetClipboard()
{
	m_bClipboard = true;
	COleDataSource::SetClipboard();
}

//------------------------------------------------------------------
// IAsyncOperation
//------------------------------------------------------------------

STDMETHODIMP_(ULONG) COleAsyncDataSource::XAsyncOperation::AddRef()
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	return pThis->ExternalAddRef();
}

STDMETHODIMP_(ULONG) COleAsyncDataSource::XAsyncOperation::Release()
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	return pThis->ExternalRelease();
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::QueryInterface(REFIID iid, LPVOID* ppvObj)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	return pThis->ExternalQueryInterface(&iid, ppvObj);
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::EndOperation(HRESULT hResult, IBindCtx* pbcReserved, DWORD dwEffects)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	pThis->m_bInOperation = false;
	return pThis->OnEndOperation(hResult, dwEffects);
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::GetAsyncMode(BOOL* pbIsOpAsync)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	if(!pbIsOpAsync)
		return E_POINTER;

	*pbIsOpAsync = pThis->m_bAsyncMode ? VARIANT_TRUE : VARIANT_FALSE;
	return S_OK;
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::InOperation(BOOL* pbInAsyncOp)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	if(!pbInAsyncOp)
		return E_POINTER;

	*pbInAsyncOp = pThis->m_bInOperation ? VARIANT_TRUE : VARIANT_FALSE;
	return S_OK;
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::SetAsyncMode(BOOL bDoOpAsync)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	pThis->m_bAsyncMode = bDoOpAsync != FALSE;
	return S_OK;
}

STDMETHODIMP COleAsyncDataSource::XAsyncOperation::StartOperation(IBindCtx* pbcReserved)
{
	METHOD_PROLOGUE_EX_(COleAsyncDataSource, AsyncOperation)
	pThis->m_bInOperation = true;
	return pThis->OnStartOperation();
}

//------------------------------------------------------------------
// IDataObject
//------------------------------------------------------------------

STDMETHODIMP_(ULONG) COleAsyncDataSource::XAsyncDataObject::AddRef()
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	return pThis->ExternalAddRef();
}

STDMETHODIMP_(ULONG) COleAsyncDataSource::XAsyncDataObject::Release()
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	return pThis->ExternalRelease();
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::QueryInterface(REFIID iid, LPVOID* ppvObj)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	return pThis->ExternalQueryInterface(&iid, ppvObj);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::GetData(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->GetData(pFormatEtc, pStgMedium);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::GetDataHere(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->GetDataHere(pFormatEtc, pStgMedium);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::QueryGetData(LPFORMATETC pFormatEtc)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->QueryGetData(pFormatEtc);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::GetCanonicalFormatEtc(LPFORMATETC pFormatEtcIn, LPFORMATETC pFormatEtcOut)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->GetCanonicalFormatEtc(pFormatEtcIn, pFormatEtcOut);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::SetData(LPFORMATETC pFormatEtc, LPSTGMEDIUM pStgMedium, BOOL bRelease)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	HRESULT hResult = pDataObject->SetData(pFormatEtc, pStgMedium, bRelease);

	// a format that COleDataSource does not know: keep the data, so that the shell can report the drop effect
	if(hResult == DV_E_FORMATETC)
	{
		pThis->CacheData(pFormatEtc->cfFormat, pStgMedium, pFormatEtc);
		hResult = pThis->OnSetData(pFormatEtc, pStgMedium, bRelease);
	}

	return hResult;
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::EnumFormatEtc(DWORD dwDirection, LPENUMFORMATETC* ppEnumFormatEtc)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->EnumFormatEtc(dwDirection, ppEnumFormatEtc);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::DAdvise(LPFORMATETC pFormatEtc, DWORD dwFlags, LPADVISESINK pAdvSink, LPDWORD pdwConnection)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->DAdvise(pFormatEtc, dwFlags, pAdvSink, pdwConnection);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::DUnadvise(DWORD dwConnection)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->DUnadvise(dwConnection);
}

STDMETHODIMP COleAsyncDataSource::XAsyncDataObject::EnumDAdvise(LPENUMSTATDATA* ppEnumAdvise)
{
	METHOD_PROLOGUE_EX(COleAsyncDataSource, AsyncDataObject)
	LPDATAOBJECT pDataObject = &pThis->m_xDataObject;
	return pDataObject->EnumDAdvise(ppEnumAdvise);
}
