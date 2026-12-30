// The value type Vector. See GDBEditTypeVector.h about the names.
#include "stdafx.h"
#include "GDBEditTypeVector.h"
#include "GDBEditTypeVectorView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {B4235961-ED7B-4A7E-9A00-944085526814}
const GUID CGDBEditTypeVector::s_TypeID = { 0xb4235961, 0xed7b, 0x4a7e, { 0x9a, 0x00, 0x94, 0x40, 0x85, 0x52, 0x68, 0x14 } };

static SGDBEditTypeRegister s_RegisterType2(TYPENAME_VECTOR2, CGDBEditTypeVector::Create2);
static SGDBEditTypeRegister s_RegisterType3(TYPENAME_VECTOR3, CGDBEditTypeVector::Create3);
static SGDBEditTypeRegister s_RegisterType4(TYPENAME_VECTOR4, CGDBEditTypeVector::Create4);

CGDBEditType* CGDBEditTypeVector::Create2(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeVector* pType = new CGDBEditTypeVector;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->InitVector(szDefault, pSchemaData, VECTOR_2);
	return pType;
}

CGDBEditType* CGDBEditTypeVector::Create3(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeVector* pType = new CGDBEditTypeVector;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->InitVector(szDefault, pSchemaData, VECTOR_3);
	return pType;
}

CGDBEditType* CGDBEditTypeVector::Create4(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeVector* pType = new CGDBEditTypeVector;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->InitVector(szDefault, pSchemaData, VECTOR_4);
	return pType;
}

LTVector4 CGDBEditTypeVector::GetVector(int nValue)
{
	if (nValue >= 0 && (int)m_Values.GetValueList().size() > nValue)
	{
		LTVector4 vValue;
		vValue.Init();
		swscanf(CGDBEditAttrib::GetValue(nValue), L"%f, %f, %f, %f", &vValue.x, &vValue.y, &vValue.z, &vValue.w);
		return vValue;
	}
	return static_cast<CGDBEditTypeVector*>(m_pDefault)->GetVector(0);
}

CGDBEditAttrib& CGDBEditTypeVector::operator=(const CGDBEditAttrib& Other)
{
	m_eVectorKind = static_cast<const CGDBEditTypeVector&>(Other).m_eVectorKind;
	CGDBEditType::operator=(Other);
	return *this;
}

const wchar_t* CGDBEditTypeVector::GetClassTypeName() const
{
	switch (m_eVectorKind)
	{
	case VECTOR_2:
		return TYPENAME_VECTOR2;
	case VECTOR_4:
		return TYPENAME_VECTOR4;
	default:
		return TYPENAME_VECTOR3;
	}
}

CGDBEditType* CGDBEditTypeVector::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeVector* pType = new CGDBEditTypeVector;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->m_eVectorKind = m_eVectorKind;
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeVector::InitVector(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, EVectorKind eKind)
{
	m_eVectorKind = eKind;
	LTVector4 vValue;
	vValue.Init();
	swscanf(szDefault, L"%f, %f, %f, %f", &vValue.x, &vValue.y, &vValue.z, &vValue.w);

	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f, %f, %f", vValue.x, vValue.y, vValue.z, vValue.w);
	CGDBEditType::Init(szValue, pSchemaData);
}

bool CGDBEditTypeVector::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	HATTRIBUTECREATOR hAttribute = NULL;
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();

	switch (m_eVectorKind)
	{
	case VECTOR_INVALID:
		return false;
	case VECTOR_2:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector2, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vValue;
			vValue = GetVector(i);
			LTVector2 vVector(vValue.x, vValue.y);
			pDatabaseMgr->SetVector2(hAttribute, i, vVector);
		}
		break;
	case VECTOR_3:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector3, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vValue;
			vValue = GetVector(i);
			LTVector vVector(vValue.x, vValue.y, vValue.z);
			pDatabaseMgr->SetVector3(hAttribute, i, vVector);
		}
		break;
	case VECTOR_4:
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector4, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vVector;
			vVector = GetVector(i);
			pDatabaseMgr->SetVector4(hAttribute, i, vVector);
		}
		break;
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return hAttribute != NULL;
}

bool CGDBEditTypeVector::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 273
	LTASSERT(pDatabaseMgr, "CGDBEditTypeVector::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeVector::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 281
	LTASSERT(GetVectorAttribData(), "CGDBEditTypeVector::SaveToOverride");
	if (!GetVectorAttribData())
		return false;

	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	switch (m_eVectorKind)
	{
	case VECTOR_INVALID:
		return false;
	case VECTOR_2:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector2, (const char*)MPW2A(TYPENAME_VECTOR),
			(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetVectorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vValue;
			vValue = GetVector(i);
			LTVector2 vVector(vValue.x, vValue.y);
			pDatabaseMgr->SetVector2(hAttribute, vVector);
		}
		break;
	}
	case VECTOR_3:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector3, (const char*)MPW2A(TYPENAME_VECTOR),
			(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetVectorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vValue;
			vValue = GetVector(i);
			LTVector vVector(vValue.x, vValue.y, vValue.z);
			pDatabaseMgr->SetVector3(hAttribute, vVector);
		}
		break;
	}
	case VECTOR_4:
	{
		HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector4, (const char*)MPW2A(TYPENAME_VECTOR),
			(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetVectorAttribData()->GetNumValues());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			LTVector4 vVector;
			vVector = GetVector(i);
			pDatabaseMgr->SetVector4(hAttribute, vVector);
		}
		break;
	}
	}
	return true;
}

void CGDBEditTypeVector::SetVector(int nValue, LTVector4 vValue)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[200];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f, %f, %f", vValue.x, vValue.y, vValue.z, vValue.w);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

IGDBEditTypeView* CGDBEditTypeVector::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeVectorView* pView = new CGDBEditTypeVectorView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeVector::GetTypeID() const
{
	return s_TypeID;
}
