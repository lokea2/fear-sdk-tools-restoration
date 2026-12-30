// The attribute data (schema side) of the value type Float
#include "stdafx.h"
#include "GDBEditTypeFloat.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataFloat::CGDBEditSchemaAttribDataFloat(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_fMax = FLT_MAX;
	m_fMin = -FLT_MAX;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataFloat::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szMax[] = L"max=";
	wchar_t szMin[] = L"min=";

	if (LTSubStrICmp(szItem, szMin, 4) == 0)
		swscanf(szItem + 4, L"%f", &m_fMin);
	else if (LTSubStrICmp(szItem, szMax, 4) == 0)
		swscanf(szItem + 4, L"%f", &m_fMax);
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_FLOAT, CGDBEditSchemaAttribDataFloat::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFloat::Clone() const
{
	CGDBEditSchemaAttribDataFloat* pData = new CGDBEditSchemaAttribDataFloat;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFloat::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataFloat* pData = new CGDBEditSchemaAttribDataFloat(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
