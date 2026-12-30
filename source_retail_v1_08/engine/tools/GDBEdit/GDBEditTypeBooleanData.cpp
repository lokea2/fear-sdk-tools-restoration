// The attribute data (schema side) of the value type Boolean
#include "stdafx.h"
#include "GDBEditTypeBoolean.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_BOOLEAN, CGDBEditSchemaAttribDataBoolean::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataBoolean::Clone() const
{
	CGDBEditSchemaAttribDataBoolean* pData = new CGDBEditSchemaAttribDataBoolean;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataBoolean::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataBoolean* pData = new CGDBEditSchemaAttribDataBoolean(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
