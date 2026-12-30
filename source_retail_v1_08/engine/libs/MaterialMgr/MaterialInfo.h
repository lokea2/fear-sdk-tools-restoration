#ifndef __MATERIALINFO_H__
#define __MATERIALINFO_H__

#include "ltbasedefs.h"
#include "VertexFormatMgr.h"
#include "MaterialInstanceParam.h"
#include "PackMaterial.h"
#include <vector>

typedef const char* D3DXHANDLE;

enum D3DXPARAMETER_CLASS
{
	D3DXPC_SCALAR         = 0,
	D3DXPC_VECTOR         = 1,
	D3DXPC_MATRIX_ROWS    = 2,
	D3DXPC_MATRIX_COLUMNS = 3,
	D3DXPC_OBJECT         = 4,
	D3DXPC_STRUCT         = 5,
};

enum D3DXPARAMETER_TYPE
{
	D3DXPT_VOID    = 0,
	D3DXPT_BOOL    = 1,
	D3DXPT_INT     = 2,
	D3DXPT_FLOAT   = 3,
	D3DXPT_STRING  = 4,
	D3DXPT_TEXTURE = 5,
};

struct D3DXPARAMETER_DESC
{
	const char*         Name;
	const char*         Semantic;
	D3DXPARAMETER_CLASS Class;
	D3DXPARAMETER_TYPE  Type;
	uint32              Rows;
	uint32              Columns;
	uint32              Elements;
	uint32              Annotations;
	uint32              StructMembers;
	uint32              Flags;
	uint32              Bytes;
};

struct D3DXMACRO
{
	const char* Name;
	const char* Definition;
};

struct ID3DXInclude;

struct ID3DXUnknown
{
	virtual long __stdcall QueryInterface(const void* riid, void** ppvObj) = 0;
	virtual unsigned long __stdcall AddRef() = 0;
	virtual unsigned long __stdcall Release() = 0;
};

struct ID3DXBuffer : public ID3DXUnknown
{
	virtual void* __stdcall GetBufferPointer() = 0;
	virtual unsigned long __stdcall GetBufferSize() = 0;
};

struct ID3DXEffectCompiler : public ID3DXUnknown
{
	virtual long __stdcall GetDesc(void* pDesc) = 0;
	virtual long __stdcall GetParameterDesc(D3DXHANDLE hParameter, D3DXPARAMETER_DESC* pDesc) = 0;
	virtual long __stdcall GetTechniqueDesc(D3DXHANDLE hTechnique, void* pDesc) = 0;
	virtual long __stdcall GetPassDesc(D3DXHANDLE hPass, void* pDesc) = 0;
	virtual long __stdcall GetFunctionDesc(D3DXHANDLE hShader, void* pDesc) = 0;
	virtual D3DXHANDLE __stdcall GetParameter(D3DXHANDLE hParameter, unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetParameterByName(D3DXHANDLE hParameter, const char* pName) = 0;
	virtual D3DXHANDLE __stdcall GetParameterBySemantic(D3DXHANDLE hParameter, const char* pSemantic) = 0;
	virtual D3DXHANDLE __stdcall GetParameterElement(D3DXHANDLE hParameter, unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetTechnique(unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetTechniqueByName(const char* pName) = 0;
	virtual D3DXHANDLE __stdcall GetPass(D3DXHANDLE hTechnique, unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetPassByName(D3DXHANDLE hTechnique, const char* pName) = 0;
	virtual D3DXHANDLE __stdcall GetFunction(unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetFunctionByName(const char* pName) = 0;
	virtual D3DXHANDLE __stdcall GetAnnotation(D3DXHANDLE hObject, unsigned int Index) = 0;
	virtual D3DXHANDLE __stdcall GetAnnotationByName(D3DXHANDLE hObject, const char* pName) = 0;
	virtual long __stdcall SetValue(D3DXHANDLE hParameter, const void* pData, unsigned int Bytes) = 0;
	virtual long __stdcall GetValue(D3DXHANDLE hParameter, void* pData, unsigned int Bytes) = 0;
	virtual long __stdcall SetBool(D3DXHANDLE hParameter, int b) = 0;
	virtual long __stdcall GetBool(D3DXHANDLE hParameter, int* pb) = 0;
	virtual long __stdcall SetBoolArray(D3DXHANDLE hParameter, const int* pb, unsigned int Count) = 0;
	virtual long __stdcall GetBoolArray(D3DXHANDLE hParameter, int* pb, unsigned int Count) = 0;
	virtual long __stdcall SetInt(D3DXHANDLE hParameter, int n) = 0;
	virtual long __stdcall GetInt(D3DXHANDLE hParameter, int* pn) = 0;
	virtual long __stdcall SetIntArray(D3DXHANDLE hParameter, const int* pn, unsigned int Count) = 0;
	virtual long __stdcall GetIntArray(D3DXHANDLE hParameter, int* pn, unsigned int Count) = 0;
	virtual long __stdcall SetFloat(D3DXHANDLE hParameter, float f) = 0;
	virtual long __stdcall GetFloat(D3DXHANDLE hParameter, float* pf) = 0;
	virtual long __stdcall SetFloatArray(D3DXHANDLE hParameter, const float* pf, unsigned int Count) = 0;
	virtual long __stdcall GetFloatArray(D3DXHANDLE hParameter, float* pf, unsigned int Count) = 0;
	virtual long __stdcall SetVector(D3DXHANDLE hParameter, const void* pVector) = 0;
	virtual long __stdcall GetVector(D3DXHANDLE hParameter, void* pVector) = 0;
	virtual long __stdcall SetVectorArray(D3DXHANDLE hParameter, const void* pVector, unsigned int Count) = 0;
	virtual long __stdcall GetVectorArray(D3DXHANDLE hParameter, void* pVector, unsigned int Count) = 0;
	virtual long __stdcall SetMatrix(D3DXHANDLE hParameter, const void* pMatrix) = 0;
	virtual long __stdcall GetMatrix(D3DXHANDLE hParameter, void* pMatrix) = 0;
	virtual long __stdcall SetMatrixArray(D3DXHANDLE hParameter, const void* pMatrix, unsigned int Count) = 0;
	virtual long __stdcall GetMatrixArray(D3DXHANDLE hParameter, void* pMatrix, unsigned int Count) = 0;
	virtual long __stdcall SetMatrixPointerArray(D3DXHANDLE hParameter, const void** ppMatrix, unsigned int Count) = 0;
	virtual long __stdcall GetMatrixPointerArray(D3DXHANDLE hParameter, void** ppMatrix, unsigned int Count) = 0;
	virtual long __stdcall SetMatrixTranspose(D3DXHANDLE hParameter, const void* pMatrix) = 0;
	virtual long __stdcall GetMatrixTranspose(D3DXHANDLE hParameter, void* pMatrix) = 0;
	virtual long __stdcall SetMatrixTransposeArray(D3DXHANDLE hParameter, const void* pMatrix, unsigned int Count) = 0;
	virtual long __stdcall GetMatrixTransposeArray(D3DXHANDLE hParameter, void* pMatrix, unsigned int Count) = 0;
	virtual long __stdcall SetMatrixTransposePointerArray(D3DXHANDLE hParameter, const void** ppMatrix, unsigned int Count) = 0;
	virtual long __stdcall GetMatrixTransposePointerArray(D3DXHANDLE hParameter, void** ppMatrix, unsigned int Count) = 0;
	virtual long __stdcall SetString(D3DXHANDLE hParameter, const char* pString) = 0;
	virtual long __stdcall GetString(D3DXHANDLE hParameter, const char** ppString) = 0;
};

extern "C" long __stdcall D3DXCreateEffectCompilerFromFileA(
	const char* pSrcFile,
	const D3DXMACRO* pDefines,
	ID3DXInclude* pInclude,
	unsigned long Flags,
	ID3DXEffectCompiler** ppEffectCompiler,
	ID3DXBuffer** ppParseErrors);

class CMaterialInfo
{
public:
	CMaterialInfo();
	~CMaterialInfo();

	bool Load(const char* pszFilename, ID3DXInclude* pInclude);
	void Free();

	const char* GetFilename() const;
	const char* GetDescription() const;
	const char* GetDocumentationLink() const;
	uint32 GetNumTextureMaps() const;
	uint32 GetNumTexturesUsingMap(uint32 nMap) const;
	uint32 GetNumInstanceParams() const;
	uint32 GetNumVertexDeclElements() const;
	const CMaterialInstanceParam* GetInstanceParam(uint32 nIndex) const;
	const SVertexDeclElement* GetVertexDecl() const;

private:
	void ResetMembers();
	bool SetFilename(const char* pszFilename);

	bool LoadInstanceParams(ID3DXEffectCompiler* pEffectCompiler);
	bool LoadVertexDecl(ID3DXEffectCompiler* pEffectCompiler);
	bool LoadDescription(ID3DXEffectCompiler* pEffectCompiler);
	bool LoadDocumentationLink(ID3DXEffectCompiler* pEffectCompiler);
	bool LoadParentMaterials(ID3DXEffectCompiler* pEffectCompiler);
	bool LoadParentMaterial(ID3DXEffectCompiler* pEffectCompiler, D3DXHANDLE hParam, const char* pszBasePath);
	bool MergeInstanceParams(const CMaterialInfo* pParent);
	bool MergeVertexDecl(const CMaterialInfo* pParent);
	bool BuildTextureMappingTable();

	typedef std::vector<CMaterialInstanceParam*> TParamList;
	typedef std::vector<SVertexDeclElement> TVertexDecl;

	char*       m_pszFilename;
	TParamList  m_InstanceParams;
	TVertexDecl m_VertexDecl;
	char*       m_pszDescription;
	char*       m_pszDocLink;
	uint32      m_nNumTextureMaps;
	uint32*     m_pTexturesUsingMaps;
	float       m_fDefaultWidth;
	float       m_fDefaultHeight;
};

#endif
