// The attribute data (schema side) of the value type Memo
#include "stdafx.h"
#include "GDBEditTypeMemo.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataMemo::CGDBEditSchemaAttribDataMemo(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_nMaxLength = -1;
	ParseData(Params.m_szData, L';');
}

void CGDBEditSchemaAttribDataMemo::ParseDataItem(const wchar_t* szItem)
{
	wchar_t szMax[] = L"max=";
	if (LTSubStrICmp(szItem, szMax, 4) == 0)
		m_nMaxLength = _wtoi(szItem + 4);
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_MEMO, CGDBEditSchemaAttribDataMemo::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataMemo::Clone() const
{
	CGDBEditSchemaAttribDataMemo* pData = new CGDBEditSchemaAttribDataMemo;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataMemo::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataMemo* pData = new CGDBEditSchemaAttribDataMemo(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
