#ifndef __MATERIALINSTANCEPARAM_H__
#define __MATERIALINSTANCEPARAM_H__

#include "ltbasedefs.h"
#include "ltvector.h"
#include "ltmatrix.h"

class ILTInStream;
class ILTOutStream;

enum EMaterialInstanceParamType
{
	eMatParamType_Invalid = 0,
	eMatParamType_Texture = 1,
	eMatParamType_Float3  = 2,
	eMatParamType_Float4  = 3,
	eMatParamType_Int     = 4,
	eMatParamType_Float   = 5,
	eMatParamType_Bool    = 6,
	eMatParamType_Matrix  = 7,
};

class CMaterialInstanceParam
{
public:
	CMaterialInstanceParam();
	virtual ~CMaterialInstanceParam();

	virtual bool Load(ILTInStream& InStream) = 0;
	virtual bool Save(ILTOutStream& OutStream) const = 0;
	virtual EMaterialInstanceParamType GetType() const = 0;
	virtual CMaterialInstanceParam* Clone() const = 0;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther) = 0;

	bool Compare(const CMaterialInstanceParam* pOther) const;

	const char* GetName() const;
	const char* GetDescription() const;
	void SetName(const char* pszName);
	void SetDescription(const char* pszDesc);

protected:
	CMaterialInstanceParam(const CMaterialInstanceParam& Other);

	char* m_pszName;
	char* m_pszDescription;
};

class CMaterialInstanceParam_Texture : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Texture();
	CMaterialInstanceParam_Texture(const CMaterialInstanceParam_Texture& Other);
	virtual ~CMaterialInstanceParam_Texture();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	void SetFilename(const char* pszFilename);
	const char* GetFilename() const;

	void SetMapping(uint32 nMapping);
	uint32 GetMapping() const;

	void SetTextureLayer(uint32 nLayer);
	uint32 GetTextureLayer() const;
	void SetPreviewTexture(bool bPreview);
	bool IsPreviewTexture() const;

protected:
	char*  m_pszFilename;
	uint32 m_nMapping;
	uint32 m_nTextureLayer;
	bool   m_bPreviewTexture;
};

class CMaterialInstanceParam_Float3 : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float3();
	CMaterialInstanceParam_Float3(const CMaterialInstanceParam_Float3& Other);
	virtual ~CMaterialInstanceParam_Float3();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_vValue.x; }

	LTVector m_vValue;
};

class CMaterialInstanceParam_Float4 : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float4();
	CMaterialInstanceParam_Float4(const CMaterialInstanceParam_Float4& Other);
	virtual ~CMaterialInstanceParam_Float4();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_vValue.x; }

	LTVector4 m_vValue;
};

class CMaterialInstanceParam_Int : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Int();
	CMaterialInstanceParam_Int(const CMaterialInstanceParam_Int& Other);
	virtual ~CMaterialInstanceParam_Int();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	int32* GetValuePtr() { return &m_nValue; }
	int32 GetValue() const { return m_nValue; }

	int32 m_nValue;
};

class CMaterialInstanceParam_Float : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Float();
	CMaterialInstanceParam_Float(const CMaterialInstanceParam_Float& Other);
	virtual ~CMaterialInstanceParam_Float();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_fValue; }

	float m_fValue;
};

class CMaterialInstanceParam_Bool : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Bool();
	CMaterialInstanceParam_Bool(const CMaterialInstanceParam_Bool& Other);
	virtual ~CMaterialInstanceParam_Bool();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);


	bool m_bValue;
};

class CMaterialInstanceParam_Matrix : public CMaterialInstanceParam
{
public:
	CMaterialInstanceParam_Matrix();
	CMaterialInstanceParam_Matrix(const CMaterialInstanceParam_Matrix& Other);
	virtual ~CMaterialInstanceParam_Matrix();

	virtual bool Load(ILTInStream& InStream);
	virtual bool Save(ILTOutStream& OutStream) const;
	virtual EMaterialInstanceParamType GetType() const;
	virtual CMaterialInstanceParam* Clone() const;
	virtual bool CopyValue(const CMaterialInstanceParam* pOther);

	float* GetValuePtr() { return &m_mValue.m[0][0]; }

	LTMatrix m_mValue;
};

#endif
