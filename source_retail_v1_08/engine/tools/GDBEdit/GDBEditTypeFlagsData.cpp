// The attribute data (schema side) of the value type Flags
#include "stdafx.h"
#include "GDBEditTypeFlags.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditSchemaAttribDataFlags::TAttribDataList CGDBEditSchemaAttribDataFlags::s_aAttribData;

CGDBEditSchemaAttribDataFlags::CGDBEditSchemaAttribDataFlags(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	ParseData(Params.m_szData, L';');
	s_aAttribData.push_back(this);
}

CGDBEditSchemaAttribDataFlags::~CGDBEditSchemaAttribDataFlags()
{
	TAttribDataList::iterator it = std::find(s_aAttribData.begin(), s_aAttribData.end(), this);
	if (it != s_aAttribData.end())
		s_aAttribData.erase(it);
}

// Flag1=name|description
void CGDBEditSchemaAttribDataFlags::ParseDataItem(const wchar_t* szItem)
{
	int nFlag;
	wchar_t szName[129] = { 0 };
	wchar_t szHelpText[257] = { 0 };
	if (swscanf(szItem, L"Flag%d=%128[^|]|%256[^\n]", &nFlag, szName, szHelpText) < 2)
		return;
	if (nFlag <= 0 || nFlag > 32)
	{
		CString sText;
		const wchar_t* szAttribute = m_sName.c_str();
		const wchar_t* szSchema = m_pSchema->GetName();
		sText.Format(L"Invalid 'Flag%d' index detected.  The valid index range is [1,32].\n\nSchema:\t %s\nAttribute:\t %s", nFlag, szSchema, szAttribute);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Index", MB_ICONERROR);
	}
	else
	{
		std::vector<SFlag>::iterator end = m_aFlags.end();
		std::vector<SFlag>::iterator it = std::find(m_aFlags.begin(), end, nFlag);
		if (it != end)
		{
			CString sText;
			const wchar_t* szAttribute = m_sName.c_str();
			const wchar_t* szSchema = m_pSchema->GetName();
			sText.Format(L"Duplicate 'Flag%d' descriptions have been detected.\n\nSchema:\t %s\nAttribute:\t %s", nFlag, szSchema, szAttribute);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Duplicate Entries", MB_ICONERROR);
		}
		else
			m_aFlags.push_back(SFlag(nFlag, szName, szHelpText));
	}
}

static SGDBEditAttribDataRegister s_RegisterAttribData(TYPENAME_FLAGS, CGDBEditSchemaAttribDataFlags::Create);

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFlags::Clone() const
{
	CGDBEditSchemaAttribDataFlags* pData = new CGDBEditSchemaAttribDataFlags;
	if (!pData)
		return NULL;
	pData->CGDBEditSchemaAttribData::operator=(*this);	// the names of the flags are not copied
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataFlags::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataFlags* pData = new CGDBEditSchemaAttribDataFlags(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}
