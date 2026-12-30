#include "stdafx.h"
#include "GDBEditTypeColor.h"
#include "GDBEditTypeColorView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
#include "ltvector.h"

const GUID CGDBEditTypeColor::s_TypeID = { 0xfca72c0e, 0x6547, 0x40c5, { 0xb9, 0xb8, 0x08, 0x95, 0x62, 0xd0, 0x57, 0x1c } };
static SGDBEditTypeRegister s_RegisterType(L"Color", CGDBEditTypeColor::Create);

const GUID& CGDBEditTypeColor::GetTypeID() const { return s_TypeID; }
const wchar_t* CGDBEditTypeColor::GetDisplayTypeName() const { return L"Color"; }
const wchar_t* CGDBEditTypeColor::GetClassTypeName() const { return L"Color"; }

CMPColor CGDBEditTypeColor::GetColor(int nValue)
{
	if (nValue < 0 || (int)m_Values.GetNumValues() <= nValue)
	{
		return static_cast<CGDBEditTypeColor*>(m_pDefault)->GetColor(0);
	}
	int nA = 0, nR = 0, nG = 0, nB = 0;
	swscanf(CGDBEditAttrib::GetValue(nValue), L"%d, %d, %d, %d", &nA, &nR, &nG, &nB);
	return CMPColor(nR, nG, nB, nA);
}

void CGDBEditTypeColor::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData)
{
	int nA = 255, nR = 0, nG = 0, nB = 0;
	swscanf(szDefault, L"%d, %d, %d, %d", &nA, &nR, &nG, &nB);
	nA = LTMIN(nA, 255);
	nR = LTMIN(nR, 255);
	nG = LTMIN(nG, 255);
	nB = LTMIN(nB, 255);
	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d, %d, %d, %d", nA, nR, nG, nB);
	CGDBEditType::Init(szValue, pData);
}

void CGDBEditTypeColor::SetColor(int nValue, CMPColor Color)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[100];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d, %d, %d, %d", Color.GetA(), Color.GetR(), Color.GetG(), Color.GetB());
		CGDBEditType::SetValue(nValue, szValue);
	}
}

bool CGDBEditTypeColor::AddColor(CMPColor Color)
{
	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d, %d, %d, %d", Color.GetA(), Color.GetR(), Color.GetG(), Color.GetB());
	return CGDBEditType::AddValue(szValue);
}


bool CGDBEditTypeColor::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	HATTRIBUTECREATOR hAttribute = NULL;
	CString sPath;
	if (szPrefix && *szPrefix)
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	switch (GetColorAttribData()->m_eFormat)
	{
	case CGDBEditSchemaAttribDataColor::Float_RGB:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector3,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector vColor(Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector3(hAttribute, i, vColor);
		}
		break;
	case CGDBEditSchemaAttribDataColor::Float_ARGB:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector4,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector4 vColor(Color.GetA() * (1.0f / 255.0f), Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector4(hAttribute, i, vColor);
		}
		break;
	case CGDBEditSchemaAttribDataColor::Float_RGBA:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector4,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector4 vColor(Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f), Color.GetA() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector4(hAttribute, i, vColor);
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_XRGB:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetR()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetB());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_ARGB:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetA()) << 24) | (uint32(Color.GetR()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetB());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_RGBA:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetR()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetB()) << 8) | Color.GetA());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_RGBX:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetR()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetB()) << 8));
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_XBGR:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetB()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetR());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_ABGR:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetA()) << 24) | (uint32(Color.GetB()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetR());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_BGRA:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetB()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetR()) << 8) | Color.GetA());
		}
		break;
	case CGDBEditSchemaAttribDataColor::Int_BGRX:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32,
			eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, i, (uint32(Color.GetB()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetR()) << 8));
		}
		break;
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return hAttribute != NULL;
}

bool CGDBEditTypeColor::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 310
	LTASSERT(pDatabaseMgr, "CGDBEditTypeColor::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeColor::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 318
	LTASSERT(GetColorAttribData(), "CGDBEditTypeColor::SaveToOverride");
	if (!GetColorAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	switch (GetColorAttribData()->m_eFormat)
	{
	case CGDBEditSchemaAttribDataColor::Float_RGB:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector3,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector vColor(Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector3(hAttribute, vColor);
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Float_ARGB:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector4,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector4 vColor(Color.GetA() * (1.0f / 255.0f), Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector4(hAttribute, vColor);
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Float_RGBA:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector4,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			LTVector4 vColor(Color.GetR() * (1.0f / 255.0f), Color.GetG() * (1.0f / 255.0f), Color.GetB() * (1.0f / 255.0f), Color.GetA() * (1.0f / 255.0f));
			pDatabaseMgr->SetVector4(hAttribute, vColor);
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_XRGB:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetR()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetB());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_ARGB:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetA()) << 24) | (uint32(Color.GetR()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetB());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_RGBA:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetR()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetB()) << 8) | Color.GetA());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_RGBX:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetR()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetB()) << 8));
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_XBGR:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetB()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetR());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_ABGR:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetA()) << 24) | (uint32(Color.GetB()) << 16) | (uint32(Color.GetG()) << 8) | Color.GetR());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_BGRA:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetB()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetR()) << 8) | Color.GetA());
		}
		break;
	}
	case CGDBEditSchemaAttribDataColor::Int_BGRX:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32,
			(const char*)MPW2A(L"Color"), (const char*)MPW2A(GetColorAttribData()->GetData()), (const char*)MPW2A(GetColorAttribData()->GetHelpText()), true, GetColorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetNumValues(); ++i)
		{
			CMPColor Color = GetColor(i);
			pDatabaseMgr->SetInt32(hAttribute, (uint32(Color.GetB()) << 24) | (uint32(Color.GetG()) << 16) | (uint32(Color.GetR()) << 8));
		}
		break;
	}
	}
	return true;
}
CGDBEditType* CGDBEditTypeColor::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeColor* pType = new CGDBEditTypeColor;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeColor::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeColor* pType = new CGDBEditTypeColor;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

IGDBEditTypeView* CGDBEditTypeColor::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeColorView* pView = new CGDBEditTypeColorView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}
