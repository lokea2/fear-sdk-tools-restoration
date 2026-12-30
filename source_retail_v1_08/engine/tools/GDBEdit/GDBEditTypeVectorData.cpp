// The attribute data (schema side) of the value type Vector
#include "stdafx.h"
#include "GDBEditTypeVector.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

static SGDBEditAttribDataRegister s_RegisterAttribData2(TYPENAME_VECTOR2, CGDBEditSchemaAttribDataVector::Create);
static SGDBEditAttribDataRegister s_RegisterAttribData3(TYPENAME_VECTOR3, CGDBEditSchemaAttribDataVector::Create);
static SGDBEditAttribDataRegister s_RegisterAttribData4(TYPENAME_VECTOR4, CGDBEditSchemaAttribDataVector::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataVector::Clone() const
{
	CGDBEditSchemaAttribDataVector* pData = new CGDBEditSchemaAttribDataVector;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataVector::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataVector* pData = new CGDBEditSchemaAttribDataVector(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
