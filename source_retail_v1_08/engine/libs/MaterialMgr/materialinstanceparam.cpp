#include "MaterialInstanceParam.h"
#include "iltinstream.h"
#include "iltoutstream.h"
#include "ltstrutils.h"
#include <string.h>
#include <windows.h>

CMaterialInstanceParam::CMaterialInstanceParam() : m_pszName(0), m_pszDescription(0)
{
}

CMaterialInstanceParam::CMaterialInstanceParam(const CMaterialInstanceParam& Other)
	: m_pszName(0), m_pszDescription(0)
{
	SetName(Other.m_pszName);
	SetDescription(Other.m_pszDescription);
}

CMaterialInstanceParam::~CMaterialInstanceParam()
{
	delete[] m_pszName;
	delete[] m_pszDescription;
}

const char* CMaterialInstanceParam::GetName() const
{
	return m_pszName;
}

const char* CMaterialInstanceParam::GetDescription() const
{
	return m_pszDescription;
}

bool CMaterialInstanceParam::Compare(const CMaterialInstanceParam* pOther) const
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (GetType() == eOtherType && strcmp(m_pszName, pOther->m_pszName) == 0)
		return true;
	return false;
}

CMaterialInstanceParam_Texture::CMaterialInstanceParam_Texture()
	: m_pszFilename(0), m_nMapping(0), m_nTextureLayer(0), m_bPreviewTexture(false)
{
}

CMaterialInstanceParam_Texture::CMaterialInstanceParam_Texture(const CMaterialInstanceParam_Texture& Other)
	: CMaterialInstanceParam(Other), m_pszFilename(0), m_nMapping(Other.m_nMapping),
	  m_nTextureLayer(Other.m_nTextureLayer), m_bPreviewTexture(Other.m_bPreviewTexture)
{
	SetFilename(Other.m_pszFilename);
}

CMaterialInstanceParam_Texture::~CMaterialInstanceParam_Texture()
{
	delete[] m_pszFilename;
}

EMaterialInstanceParamType CMaterialInstanceParam_Texture::GetType() const
{
	return eMatParamType_Texture;
}

const char* CMaterialInstanceParam_Texture::GetFilename() const
{
	return m_pszFilename;
}

void CMaterialInstanceParam_Texture::SetMapping(uint32 nMapping)
{
	m_nMapping = nMapping;
}

uint32 CMaterialInstanceParam_Texture::GetMapping() const
{
	return m_nMapping;
}

uint32 CMaterialInstanceParam_Texture::GetTextureLayer() const
{
	return m_nTextureLayer;
}

bool CMaterialInstanceParam_Texture::IsPreviewTexture() const
{
	return m_bPreviewTexture;
}

void CMaterialInstanceParam_Texture::SetTextureLayer(uint32 nLayer)
{
	m_nTextureLayer = nLayer;
}

void CMaterialInstanceParam_Texture::SetPreviewTexture(bool bPreview)
{
	m_bPreviewTexture = bPreview;
}

bool CMaterialInstanceParam_Texture::Save(ILTOutStream& OutStream) const
{
	return OutStream.WriteString(m_pszFilename ? m_pszFilename : "") == LT_OK;
}

void CMaterialInstanceParam::SetName(const char* pszName)
{
	delete[] m_pszName;
	m_pszName = LTStrDup(pszName);
}

void CMaterialInstanceParam::SetDescription(const char* pszDesc)
{
	delete[] m_pszDescription;
	m_pszDescription = LTStrDup(pszDesc);
}

void CMaterialInstanceParam_Texture::SetFilename(const char* pszFilename)
{
	delete[] m_pszFilename;
	m_pszFilename = LTStrDup(pszFilename);
}

bool CMaterialInstanceParam_Texture::Load(ILTInStream& InStream)
{
	char szFilename[MAX_PATH + 1];
	if (InStream.ReadString(szFilename, LTARRAYSIZE(szFilename)) == LT_OK)
	{
		if (strlen(szFilename))
			SetFilename(szFilename);
		else
		{
			delete[] m_pszFilename;
			m_pszFilename = 0;
		}
		return true;
	}
	return false;
}

bool CMaterialInstanceParam_Texture::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		SetFilename(static_cast<const CMaterialInstanceParam_Texture*>(pOther)->m_pszFilename);
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Texture::Clone() const
{
	return new CMaterialInstanceParam_Texture(*this);
}

CMaterialInstanceParam_Float::CMaterialInstanceParam_Float() : m_fValue(0.0f)
{
}

CMaterialInstanceParam_Float::CMaterialInstanceParam_Float(const CMaterialInstanceParam_Float& Other)
	: CMaterialInstanceParam(Other), m_fValue(Other.m_fValue)
{
}

CMaterialInstanceParam_Float::~CMaterialInstanceParam_Float()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Float::GetType() const
{
	return eMatParamType_Float;
}

bool CMaterialInstanceParam_Float::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_fValue, sizeof(m_fValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_fValue, sizeof(m_fValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_fValue = static_cast<const CMaterialInstanceParam_Float*>(pOther)->m_fValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Float::Clone() const
{
	return new CMaterialInstanceParam_Float(*this);
}

CMaterialInstanceParam_Bool::CMaterialInstanceParam_Bool() : m_bValue(false)
{
}

CMaterialInstanceParam_Bool::CMaterialInstanceParam_Bool(const CMaterialInstanceParam_Bool& Other)
	: CMaterialInstanceParam(Other), m_bValue(Other.m_bValue)
{
}

CMaterialInstanceParam_Bool::~CMaterialInstanceParam_Bool()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Bool::GetType() const
{
	return eMatParamType_Bool;
}

bool CMaterialInstanceParam_Bool::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_bValue, sizeof(m_bValue)) == LT_OK;
}

bool CMaterialInstanceParam_Bool::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_bValue, sizeof(m_bValue)) == LT_OK;
}

bool CMaterialInstanceParam_Bool::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_bValue = static_cast<const CMaterialInstanceParam_Bool*>(pOther)->m_bValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Bool::Clone() const
{
	return new CMaterialInstanceParam_Bool(*this);
}

CMaterialInstanceParam_Int::CMaterialInstanceParam_Int() : m_nValue(0)
{
}

CMaterialInstanceParam_Int::CMaterialInstanceParam_Int(const CMaterialInstanceParam_Int& Other)
	: CMaterialInstanceParam(Other), m_nValue(Other.m_nValue)
{
}

CMaterialInstanceParam_Int::~CMaterialInstanceParam_Int()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Int::GetType() const
{
	return eMatParamType_Int;
}

bool CMaterialInstanceParam_Int::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_nValue, sizeof(m_nValue)) == LT_OK;
}

bool CMaterialInstanceParam_Int::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_nValue, sizeof(m_nValue)) == LT_OK;
}

bool CMaterialInstanceParam_Int::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_nValue = static_cast<const CMaterialInstanceParam_Int*>(pOther)->m_nValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Int::Clone() const
{
	return new CMaterialInstanceParam_Int(*this);
}

CMaterialInstanceParam_Float3::CMaterialInstanceParam_Float3()
{
	m_vValue.Init();
}

CMaterialInstanceParam_Float3::CMaterialInstanceParam_Float3(const CMaterialInstanceParam_Float3& Other)
	: CMaterialInstanceParam(Other)
{
	memcpy(&m_vValue, &Other.m_vValue, sizeof(m_vValue));
}

CMaterialInstanceParam_Float3::~CMaterialInstanceParam_Float3()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Float3::GetType() const
{
	return eMatParamType_Float3;
}

bool CMaterialInstanceParam_Float3::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_vValue, sizeof(m_vValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float3::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_vValue, sizeof(m_vValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float3::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_vValue = static_cast<const CMaterialInstanceParam_Float3*>(pOther)->m_vValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Float3::Clone() const
{
	return new CMaterialInstanceParam_Float3(*this);
}

CMaterialInstanceParam_Float4::CMaterialInstanceParam_Float4()
{
	m_vValue.Init();
}

CMaterialInstanceParam_Float4::CMaterialInstanceParam_Float4(const CMaterialInstanceParam_Float4& Other)
	: CMaterialInstanceParam(Other)
{
	memcpy(&m_vValue, &Other.m_vValue, sizeof(m_vValue));
}

CMaterialInstanceParam_Float4::~CMaterialInstanceParam_Float4()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Float4::GetType() const
{
	return eMatParamType_Float4;
}

bool CMaterialInstanceParam_Float4::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_vValue, sizeof(m_vValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float4::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_vValue, sizeof(m_vValue)) == LT_OK;
}

bool CMaterialInstanceParam_Float4::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_vValue = static_cast<const CMaterialInstanceParam_Float4*>(pOther)->m_vValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Float4::Clone() const
{
	return new CMaterialInstanceParam_Float4(*this);
}

CMaterialInstanceParam_Matrix::CMaterialInstanceParam_Matrix()
{
	m_mValue.Identity();
}

CMaterialInstanceParam_Matrix::CMaterialInstanceParam_Matrix(const CMaterialInstanceParam_Matrix& Other)
	: CMaterialInstanceParam(Other)
{
	m_mValue = Other.m_mValue;
}

CMaterialInstanceParam_Matrix::~CMaterialInstanceParam_Matrix()
{
}

EMaterialInstanceParamType CMaterialInstanceParam_Matrix::GetType() const
{
	return eMatParamType_Matrix;
}

bool CMaterialInstanceParam_Matrix::Load(ILTInStream& InStream)
{
	return InStream.Read(&m_mValue, sizeof(m_mValue)) == LT_OK;
}

bool CMaterialInstanceParam_Matrix::Save(ILTOutStream& OutStream) const
{
	return OutStream.Write(&m_mValue, sizeof(m_mValue)) == LT_OK;
}

bool CMaterialInstanceParam_Matrix::CopyValue(const CMaterialInstanceParam* pOther)
{
	EMaterialInstanceParamType eOtherType = pOther->GetType();
	if (eOtherType == GetType())
	{
		m_mValue = static_cast<const CMaterialInstanceParam_Matrix*>(pOther)->m_mValue;
		return true;
	}
	return false;
}

CMaterialInstanceParam* CMaterialInstanceParam_Matrix::Clone() const
{
	return new CMaterialInstanceParam_Matrix(*this);
}
