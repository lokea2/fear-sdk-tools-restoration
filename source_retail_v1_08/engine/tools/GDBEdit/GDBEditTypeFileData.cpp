// The attribute data (schema side) of the value type File
#include "stdafx.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
static SGDBEditAttribDataRegister s_RegisterFileData(L"File", CGDBEditSchemaAttribDataFile::Create);

CGDBEditSchemaAttribDataFile::CGDBEditSchemaAttribDataFile(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	m_sFilter = Params.m_szData;
}

CGDBEditSchemaAttribDataFile::~CGDBEditSchemaAttribDataFile()
{
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFile::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataFile* pData = new CGDBEditSchemaAttribDataFile(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFile::Clone() const
{
	CGDBEditSchemaAttribDataFile* pData = new CGDBEditSchemaAttribDataFile;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

void CGDBEditSchemaAttribDataFile::ParseDataItem(const wchar_t* szItem)
{
	m_sFilter = szItem;
}
