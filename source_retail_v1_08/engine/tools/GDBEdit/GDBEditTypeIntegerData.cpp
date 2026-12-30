// The attribute data (schema side) of the value type Integer
#include "stdafx.h"
#include "GDBEditTypeInteger.h"
#include "ValidationCore.h"
#include <limits.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataInteger::CGDBEditSchemaAttribDataInteger(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_nMax = INT_MAX;
	m_nMin = INT_MIN;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataInteger::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szMax[] = L"max=";
	wchar_t szMin[] = L"min=";

	if (LTSubStrICmp(szItem, szMax, 4) == 0)
		m_nMax = _wtoi(szItem + 4);
	else if (LTSubStrICmp(szItem, szMin, 4) == 0)
		m_nMin = _wtoi(szItem + 4);
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_INTEGER, CGDBEditSchemaAttribDataInteger::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataInteger::Clone() const
{
	CGDBEditSchemaAttribDataInteger* pData = new CGDBEditSchemaAttribDataInteger;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataInteger::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataInteger* pData = new CGDBEditSchemaAttribDataInteger(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
