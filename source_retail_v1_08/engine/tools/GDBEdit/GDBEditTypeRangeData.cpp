// The attribute data (schema side) of the value type Range
#include "stdafx.h"
#include "GDBEditTypeRange.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataRange::CGDBEditSchemaAttribDataRange(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_fMin = -FLT_MAX;
	m_fMax = FLT_MAX;
	m_bInteger = false;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataRange::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szMax[] = L"max=";
	wchar_t szMin[] = L"min=";
	wchar_t szInt[] = L"int";
	if (LTSubStrICmp(szItem, szMin, 4) == 0)
		swscanf(szItem + 4, L"%f", &m_fMin);
	else if (LTSubStrICmp(szItem, szMax, 4) == 0)
		swscanf(szItem + 4, L"%f", &m_fMax);
	else if (LTStrICmp(szItem, szInt) == 0)
		m_bInteger = true;
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_RANGE, CGDBEditSchemaAttribDataRange::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataRange::Clone() const
{
	CGDBEditSchemaAttribDataRange* pData = new CGDBEditSchemaAttribDataRange;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataRange::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataRange* pData = new CGDBEditSchemaAttribDataRange(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
