// The attribute data (schema side) of the value type Color
#include "stdafx.h"
#include "GDBEditTypeColor.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
#include "ltvector.h"
static SGDBEditAttribDataRegister s_RegisterData(L"Color", CGDBEditSchemaAttribDataColor::Create);

CGDBEditSchemaAttribDataColor::CGDBEditSchemaAttribDataColor(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_eFormat = Int_ABGR;
	ParseData(Params.m_szData, L';');
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataColor::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataColor* pData = new CGDBEditSchemaAttribDataColor(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataColor::Clone() const
{
	CGDBEditSchemaAttribDataColor* pData = new CGDBEditSchemaAttribDataColor;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

void CGDBEditSchemaAttribDataColor::ParseDataItem(const wchar_t* szItem)
{
	if (!LTStrICmp(szItem, L"Float_RGB"))
		m_eFormat = Float_RGB;
	else if (!LTStrICmp(szItem, L"Float_ARGB"))
		m_eFormat = Float_ARGB;
	else if (!LTStrICmp(szItem, L"Float_RGBA"))
		m_eFormat = Float_RGBA;
	else if (!LTStrICmp(szItem, L"Int_XRGB"))
		m_eFormat = Int_XRGB;
	else if (!LTStrICmp(szItem, L"Int_ARGB"))
		m_eFormat = Int_ARGB;
	else if (LTStrIEquals(szItem, L"Int_RGBA"))
		m_eFormat = Int_RGBA;
	else if (LTStrIEquals(szItem, L"Int_RGBX"))
		m_eFormat = Int_RGBX;
	else if (LTStrIEquals(szItem, L"Int_XBGR"))
		m_eFormat = Int_XBGR;
	else if (LTStrIEquals(szItem, L"Int_ABGR"))
		m_eFormat = Int_ABGR;
	else if (LTStrIEquals(szItem, L"Int_BGRA"))
		m_eFormat = Int_BGRA;
	else if (LTStrIEquals(szItem, L"Int_BGRX"))
		m_eFormat = Int_BGRX;
}
