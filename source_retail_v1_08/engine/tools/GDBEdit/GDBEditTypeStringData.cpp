// The attribute data (schema side) of the value type String
#include "stdafx.h"
#include "GDBEditTypeString.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataString::CGDBEditSchemaAttribDataString(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_nMaxLength = -1;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataString::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szMax[] = L"max=";
	if (LTSubStrICmp(szItem, szMax, 4) == 0)
		m_nMaxLength = _wtoi(szItem + 4);
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_STRING, CGDBEditSchemaAttribDataString::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataString::Clone() const
{
	CGDBEditSchemaAttribDataString* pData = new CGDBEditSchemaAttribDataString;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataString::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataString* pData = new CGDBEditSchemaAttribDataString(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
