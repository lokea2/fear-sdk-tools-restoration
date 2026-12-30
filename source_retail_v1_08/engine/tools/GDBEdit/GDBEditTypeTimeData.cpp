// The attribute data (schema side) of the value type Time
#include "stdafx.h"
#include "GDBEditTypeTime.h"
#include "GDBEditCategory.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataTime::CGDBEditSchemaAttribDataTime(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_bAllowNegative = false;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataTime::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szAllowNegative[] = L"AllowNegative";
	if (LTStrICmp(szItem, szAllowNegative) == 0)
		m_bAllowNegative = true;
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_TIME, CGDBEditSchemaAttribDataTime::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataTime::Clone() const
{
	CGDBEditSchemaAttribDataTime* pData = new CGDBEditSchemaAttribDataTime;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataTime::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataTime* pData = new CGDBEditSchemaAttribDataTime(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
