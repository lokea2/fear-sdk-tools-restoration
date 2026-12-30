#include "bdefs.h"
#include "MaterialInfo.h"
#include "MaterialInfoMgr.h"
#include "IncludeResolver.h"
#include "ltstrutils.h"
#include "ltstlutils.h"
#include <stdlib.h>
#include <string.h>

enum
{
	D3DDECLTYPE_FLOAT1    = 0,
	D3DDECLTYPE_FLOAT2    = 1,
	D3DDECLTYPE_FLOAT3    = 2,
	D3DDECLTYPE_FLOAT4    = 3,
	D3DDECLTYPE_D3DCOLOR  = 4,
	D3DDECLTYPE_UBYTE4    = 5,
	D3DDECLTYPE_SHORT2    = 6,
	D3DDECLTYPE_SHORT4    = 7,
	D3DDECLTYPE_UBYTE4N   = 8,
	D3DDECLTYPE_SHORT2N   = 9,
	D3DDECLTYPE_SHORT4N   = 10,
	D3DDECLTYPE_USHORT2N  = 11,
	D3DDECLTYPE_USHORT4N  = 12,
	D3DDECLTYPE_UDEC3     = 13,
	D3DDECLTYPE_DEC3N     = 14,
	D3DDECLTYPE_FLOAT16_2 = 15,
	D3DDECLTYPE_FLOAT16_4 = 16,
	D3DDECLTYPE_UNUSED    = 17,
};

enum
{
	D3DDECLMETHOD_DEFAULT = 0,
};

enum
{
	D3DDECLUSAGE_POSITION     = 0,
	D3DDECLUSAGE_BLENDWEIGHT  = 1,
	D3DDECLUSAGE_BLENDINDICES = 2,
	D3DDECLUSAGE_NORMAL       = 3,
	D3DDECLUSAGE_PSIZE        = 4,
	D3DDECLUSAGE_TEXCOORD     = 5,
	D3DDECLUSAGE_TANGENT      = 6,
	D3DDECLUSAGE_BINORMAL     = 7,
	D3DDECLUSAGE_TESSFACTOR   = 8,
	D3DDECLUSAGE_POSITIONT    = 9,
	D3DDECLUSAGE_COLOR        = 10,
	D3DDECLUSAGE_FOG          = 11,
	D3DDECLUSAGE_DEPTH        = 12,
	D3DDECLUSAGE_SAMPLE       = 13,
};

template <typename T>
inline void SafeRelease(T*& pObj)
{
	if( pObj )
	{
		pObj->Release();
		pObj = NULL;
	}
}

static EMaterialInstanceParamType GetInstanceParamType(const D3DXPARAMETER_DESC& Desc)
{
	if( (Desc.Class == D3DXPC_VECTOR) && (Desc.Type == D3DXPT_FLOAT) )
	{
		uint32 nSize = LTMAX(Desc.Columns, Desc.Rows);
		if( nSize == 3 )
			return eMatParamType_Float3;
		if( nSize == 4 )
			return eMatParamType_Float4;
	}
	if( (Desc.Class == D3DXPC_OBJECT) && (Desc.Type == D3DXPT_TEXTURE) )
		return eMatParamType_Texture;
	if( (Desc.Class == D3DXPC_MATRIX_ROWS) && (Desc.Type == D3DXPT_FLOAT) && (Desc.Rows == 4) && (Desc.Columns == 4) )
		return eMatParamType_Matrix;
	if( Desc.Class == D3DXPC_SCALAR )
	{
		if( Desc.Type == D3DXPT_INT )
			return eMatParamType_Int;
		if( Desc.Type == D3DXPT_FLOAT )
			return eMatParamType_Float;
		if( Desc.Type == D3DXPT_BOOL )
			return eMatParamType_Bool;
	}
	return eMatParamType_Invalid;
}
static bool IsInstanceParam(ID3DXEffectCompiler* pEffectCompiler, const D3DXHANDLE& hParam, const D3DXPARAMETER_DESC& Desc)
{
	if( GetInstanceParamType(Desc) == eMatParamType_Invalid )
		return false;

	D3DXHANDLE hInstanceParam = pEffectCompiler->GetAnnotationByName(hParam, "InstanceParam");
	if( !hInstanceParam )
		return false;

	int bInstanceParam = 0;
	if( pEffectCompiler->GetBool(hInstanceParam, &bInstanceParam) < 0 )
		return false;

	if( bInstanceParam )
		return true;

	return false;
}
static CMaterialInstanceParam* CreateMaterialInstanceParameter(ID3DXEffectCompiler* pEffectCompiler, const D3DXHANDLE& hParam, const D3DXPARAMETER_DESC& Desc)
{
	EMaterialInstanceParamType eType = GetInstanceParamType(Desc);
	if( eType == eMatParamType_Invalid )
		return NULL;
	D3DXHANDLE hDefault = pEffectCompiler->GetAnnotationByName(hParam, "Default");
	CMaterialInstanceParam* pParam = NULL;
	switch( eType )
	{
	case eMatParamType_Texture:
		{
			CMaterialInstanceParam_Texture* pTexParam = new CMaterialInstanceParam_Texture;
			pParam = pTexParam;
			if( pTexParam )
			{
				if( hDefault )
				{
					const char* pszDefault;
					if( pEffectCompiler->GetString(hDefault, &pszDefault) >= 0 )
						pTexParam->SetFilename(pszDefault);
				}
				D3DXHANDLE hMapping = pEffectCompiler->GetAnnotationByName(hParam, "Mapping");
				if( hMapping )
				{
					int nMapping;
					if( pEffectCompiler->GetInt(hMapping, &nMapping) >= 0 )
						pTexParam->SetMapping(nMapping);
				}
				D3DXHANDLE hTexLayer = pEffectCompiler->GetAnnotationByName(hParam, "TextureLayer");
				if( hTexLayer )
				{
					int nTexLayer;
					if( pEffectCompiler->GetInt(hTexLayer, &nTexLayer) >= 0 )
						pTexParam->SetTextureLayer(nTexLayer);
				}
				D3DXHANDLE hPreview = pEffectCompiler->GetAnnotationByName(hParam, "PreviewTexture");
				if( hPreview )
				{
					int bPreview;
					if( pEffectCompiler->GetBool(hPreview, &bPreview) >= 0 )
						pTexParam->SetPreviewTexture(bPreview != 0);
				}
			}
		}
		break;
	case eMatParamType_Float3:
		{
			CMaterialInstanceParam_Float3* pVec3Param = new CMaterialInstanceParam_Float3;
			pParam = pVec3Param;
			if( pVec3Param )
			{
				if( hDefault )
					pEffectCompiler->GetFloatArray(hDefault, pVec3Param->GetValuePtr(), 3);
			}
		}
		break;
	case eMatParamType_Float4:
		{
			CMaterialInstanceParam_Float4* pVec4Param = new CMaterialInstanceParam_Float4;
			pParam = pVec4Param;
			if( pVec4Param )
			{
				if( hDefault )
					pEffectCompiler->GetFloatArray(hDefault, pVec4Param->GetValuePtr(), 4);
			}
		}
		break;
	case eMatParamType_Int:
		{
			CMaterialInstanceParam_Int* pIntParam = new CMaterialInstanceParam_Int;
			pParam = pIntParam;
			if( pIntParam )
			{
				if( hDefault )
					pEffectCompiler->GetInt(hDefault, (int*)pIntParam->GetValuePtr());
			}
		}
		break;
	case eMatParamType_Float:
		{
			CMaterialInstanceParam_Float* pFloatParam = new CMaterialInstanceParam_Float;
			pParam = pFloatParam;
			if( pFloatParam )
			{
				if( hDefault )
					pEffectCompiler->GetFloat(hDefault, pFloatParam->GetValuePtr());
			}
		}
		break;
	case eMatParamType_Bool:
		{
			CMaterialInstanceParam_Bool* pBoolParam = new CMaterialInstanceParam_Bool;
			pParam = pBoolParam;
			if( pBoolParam )
			{
				if( hDefault )
				{
					int bVal = 0;
					if( pEffectCompiler->GetBool(hDefault, &bVal) >= 0 )
						pBoolParam->m_bValue = (bVal != 0);
				}
			}
		}
		break;
	case eMatParamType_Matrix:
		{
			CMaterialInstanceParam_Matrix* pMatParam = new CMaterialInstanceParam_Matrix;
			pParam = pMatParam;
			if( pMatParam )
			{
				if( hDefault )
					pEffectCompiler->GetFloatArray(hDefault, pMatParam->GetValuePtr(), 16);
			}
		}
		break;
	default:
		LTERROR("Error: Unknown instance parameter type");
		break;
	}

	if( pParam )
	{
		D3DXHANDLE hDesc = pEffectCompiler->GetAnnotationByName(hParam, "Description");
		if( hDesc )
		{
			const char* pszDesc;
			if( pEffectCompiler->GetString(hDesc, &pszDesc) >= 0 )
				pParam->SetDescription(pszDesc);
		}
		pParam->SetName(Desc.Name);
	}

	return pParam;
}

struct SSemanticEntry
{
	const char* m_pszName;
	uint32      m_nLength;
	uint32      m_nUsage;
};

bool GetSemanticUsage(const char* pszSemantic, uint32& nUsage, uint32& nUsageIndex)
{
	if( !pszSemantic )
		return false;

	static const SSemanticEntry aSemantics[] =
	{
		{ "PositionT",    strlen("PositionT"),    D3DDECLUSAGE_POSITIONT },
		{ "Position",     strlen("Position"),     D3DDECLUSAGE_POSITION },
		{ "BlendWeight",  strlen("BlendWeight"),  D3DDECLUSAGE_BLENDWEIGHT },
		{ "BlendIndices", strlen("BlendIndices"), D3DDECLUSAGE_BLENDINDICES },
		{ "Normal",       strlen("Normal"),       D3DDECLUSAGE_NORMAL },
		{ "PSize",        strlen("PSize"),        D3DDECLUSAGE_PSIZE },
		{ "TexCoord",     strlen("TexCoord"),     D3DDECLUSAGE_TEXCOORD },
		{ "Tangent",      strlen("Tangent"),      D3DDECLUSAGE_TANGENT },
		{ "Binormal",     strlen("Binormal"),     D3DDECLUSAGE_BINORMAL },
		{ "TessFactor",   strlen("TessFactor"),   D3DDECLUSAGE_TESSFACTOR },
		{ "Color",        strlen("Color"),        D3DDECLUSAGE_COLOR },
		{ "Fog",          strlen("Fog"),          D3DDECLUSAGE_FOG },
		{ "Depth",        strlen("Depth"),        D3DDECLUSAGE_DEPTH },
		{ "Sample",       strlen("Sample"),       D3DDECLUSAGE_SAMPLE },
	};

	uint32 nCurSemantic = 0;
	for( ; nCurSemantic < LTARRAYSIZE(aSemantics); ++nCurSemantic )
	{
		if( strnicmp(pszSemantic, aSemantics[nCurSemantic].m_pszName, aSemantics[nCurSemantic].m_nLength) == 0 )
			break;
	}

	if( nCurSemantic == LTARRAYSIZE(aSemantics) )
		return false;

	nUsage = aSemantics[nCurSemantic].m_nUsage;
	nUsageIndex = atoi(pszSemantic + aSemantics[nCurSemantic].m_nLength);

	if( nUsageIndex > 8 )
	{










		ASSERT(!"Invalid usage index found");
		nUsageIndex = 0;
	}

	return true;
}

static uint32 GetVertexDeclTypeSize(uint32 nType)
{
	switch( nType )
	{
	case D3DDECLTYPE_FLOAT1:
	case D3DDECLTYPE_D3DCOLOR:
	case D3DDECLTYPE_UBYTE4:
	case D3DDECLTYPE_SHORT2:
	case D3DDECLTYPE_UBYTE4N:
	case D3DDECLTYPE_SHORT2N:
	case D3DDECLTYPE_USHORT2N:
	case D3DDECLTYPE_UDEC3:
	case D3DDECLTYPE_DEC3N:
	case D3DDECLTYPE_FLOAT16_2:
		return 4;
	case D3DDECLTYPE_FLOAT2:
	case D3DDECLTYPE_SHORT4:
	case D3DDECLTYPE_SHORT4N:
	case D3DDECLTYPE_USHORT4N:
	case D3DDECLTYPE_FLOAT16_4:
		return 8;
	case D3DDECLTYPE_FLOAT3:
		return 12;
	case D3DDECLTYPE_FLOAT4:
		return 16;
	default:
		return 0;
	}
}

static bool GetVertexDeclType(
	D3DXPARAMETER_TYPE eType,
	uint32 nElementSize,
	uint32 nComponents,
	uint32& nDeclType,
	uint32 nUsage)
{
	if( (nComponents > 4) || (nComponents < 1) )
		return false;

	switch( nUsage )
	{
	case D3DDECLUSAGE_BLENDINDICES:
		nDeclType = D3DDECLTYPE_UBYTE4;
		return true;
	case D3DDECLUSAGE_COLOR:
		nDeclType = D3DDECLTYPE_D3DCOLOR;
		return true;
	default:
		break;
	}

	switch( eType )
	{
	case D3DXPT_BOOL:
	case D3DXPT_INT:
		switch( nElementSize )
		{
		case 1:
			nDeclType = D3DDECLTYPE_UBYTE4;
			return true;
		case 2:
			switch( nComponents )
			{
			case 2: nDeclType = D3DDECLTYPE_SHORT2; return true;
			case 4: nDeclType = D3DDECLTYPE_SHORT4; return true;
			}
			break;
		}
		return false;

	case D3DXPT_FLOAT:
		switch( nElementSize )
		{
		case 4:
			switch( nComponents )
			{
			case 1: nDeclType = D3DDECLTYPE_FLOAT1; return true;
			case 2: nDeclType = D3DDECLTYPE_FLOAT2; return true;
			case 3: nDeclType = D3DDECLTYPE_FLOAT3; return true;
			case 4: nDeclType = D3DDECLTYPE_FLOAT4; return true;
			}
			return false;
		case 2:
			switch( nComponents )
			{
			case 2: nDeclType = D3DDECLTYPE_FLOAT16_2; return true;
			case 4: nDeclType = D3DDECLTYPE_FLOAT16_4; return true;
			}
			return false;
		}
		return false;

	default:
		return false;
	}
}

CMaterialInfo::CMaterialInfo()
{
	ResetMembers();
}
CMaterialInfo::~CMaterialInfo()
{
	Free();
}
inline void CMaterialInfo::ResetMembers()
{
	m_pszFilename = NULL;
	m_nNumTextureMaps = 0;
	m_pTexturesUsingMaps = NULL;
	m_pszDescription = NULL;
	m_pszDocLink = NULL;
	m_fDefaultWidth = 100.0f;
	m_fDefaultHeight = 100.0f;
}

void CMaterialInfo::Free()
{
	for( uint32 i = 0; i < m_InstanceParams.size(); ++i )
	{
		delete m_InstanceParams[i];
	}
	m_InstanceParams.clear();
	m_VertexDecl.clear();
	delete[] m_pszFilename;
	delete[] m_pTexturesUsingMaps;
	delete[] m_pszDescription;
	delete[] m_pszDocLink;
	ResetMembers();
}
const char* CMaterialInfo::GetFilename() const
{
	return m_pszFilename;
}
uint32 CMaterialInfo::GetNumInstanceParams() const
{
	return m_InstanceParams.size();
}
uint32 CMaterialInfo::GetNumVertexDeclElements() const
{
	return m_VertexDecl.size();
}
const CMaterialInstanceParam* CMaterialInfo::GetInstanceParam(uint32 nIndex) const
{
	if( nIndex >= m_InstanceParams.size() )
		return NULL;
	return m_InstanceParams[nIndex];
}
const SVertexDeclElement* CMaterialInfo::GetVertexDecl() const
{
	if( m_VertexDecl.empty() )
		return NULL;
	return &m_VertexDecl[0];
}
inline bool CMaterialInfo::SetFilename(const char* pszFilename)
{
	delete[] m_pszFilename;
	m_pszFilename = LTStrDup(pszFilename);
	return true;
}
bool CMaterialInfo::Load(const char* pszFilename, ID3DXInclude* pInclude)
{
	Free();
	SetFilename(pszFilename);
	ID3DXBuffer* pErrors = NULL;
	ID3DXEffectCompiler* pEffectCompiler = NULL;
	if( D3DXCreateEffectCompilerFromFileA(pszFilename, NULL, pInclude, 0, &pEffectCompiler, &pErrors) < 0 )
	{
		pErrors->GetBufferPointer();
		SafeRelease(pErrors);
		Free();
		return false;
	}
	ASSERT(pEffectCompiler);
	if( !LoadInstanceParams(pEffectCompiler) )
	{
		SafeRelease(pEffectCompiler);
		Free();
		return false;
	}
	bool bVertexLoaded = false;
	if( LoadVertexDecl(pEffectCompiler) )
		bVertexLoaded = true;
	if( !bVertexLoaded )
	{
		SafeRelease(pEffectCompiler);
		Free();
		return false;
	}

	if( bVertexLoaded && !LoadDescription(pEffectCompiler) )
	{
		SafeRelease(pEffectCompiler);
		Free();
		return false;
	}
	if( !LoadDocumentationLink(pEffectCompiler) )
	{
		SafeRelease(pEffectCompiler);
		Free();
		return false;
	}
	if( !LoadParentMaterials(pEffectCompiler) )
	{
		SafeRelease(pEffectCompiler);
		Free();
		return false;
	}

	SafeRelease(pEffectCompiler);

	if( !BuildTextureMappingTable() )
	{
		Free();
		return false;
	}

	return true;
}

bool CMaterialInfo::MergeInstanceParams(const CMaterialInfo* pParent)
{
	if( !pParent )
		return false;

	for( uint32 nParentParam = 0; nParentParam < pParent->GetNumInstanceParams(); ++nParentParam )
	{
		const CMaterialInstanceParam* pParentParam = pParent->GetInstanceParam(nParentParam);

		bool bFound = false;
		for( uint32 nCurrParam = 0; nCurrParam < GetNumInstanceParams(); ++nCurrParam )
		{
			if( GetInstanceParam(nCurrParam)->Compare(pParentParam) )
			{
				bFound = true;
				break;
			}
		}

		if( !bFound )
		{
			CMaterialInstanceParam* pClone = pParentParam->Clone();
			if( !pClone )
				return false;
			m_InstanceParams.push_back(pClone);
		}
	}

	return true;
}

bool CMaterialInfo::LoadInstanceParams(ID3DXEffectCompiler* pEffectCompiler)
{
	uint32 nParamIndex = 0;
	D3DXHANDLE hParam = pEffectCompiler->GetParameter(NULL, nParamIndex++);
	while( hParam )
	{
		D3DXPARAMETER_DESC Desc;
		if( (pEffectCompiler->GetParameterDesc(hParam, &Desc) >= 0) && IsInstanceParam(pEffectCompiler, hParam, Desc) )
		{
			CMaterialInstanceParam* pParam = CreateMaterialInstanceParameter(pEffectCompiler, hParam, Desc);
			if( !pParam )
				return false;

			m_InstanceParams.push_back(pParam);
		}

		hParam = pEffectCompiler->GetParameter(NULL, nParamIndex++);
	}

	return true;
}

bool CMaterialInfo::LoadVertexDecl(ID3DXEffectCompiler* pEffectCompiler)
{
	D3DXHANDLE hVertexDef = pEffectCompiler->GetParameterByName(NULL, "MaterialVertexDef");
	if( !hVertexDef )
	{
		SVertexDeclElement EndElem = { 0xFF, 0, D3DDECLTYPE_UNUSED, 0, 0, 0 };
		m_VertexDecl.push_back(EndElem);
		return true;
	}

	if( hVertexDef )
	{
		D3DXPARAMETER_DESC StructDesc;
		if( (pEffectCompiler->GetParameterDesc(hVertexDef, &StructDesc) >= 0) && (StructDesc.Class == D3DXPC_STRUCT) )
		{
			m_VertexDecl.reserve(StructDesc.StructMembers);
			uint32 nCurrOffset = 0;
			for( uint32 nCurrMember = 0; nCurrMember < StructDesc.StructMembers; ++nCurrMember )
			{
				D3DXHANDLE hMember = pEffectCompiler->GetParameter(hVertexDef, nCurrMember);
				D3DXPARAMETER_DESC MemberDesc;
				pEffectCompiler->GetParameterDesc(hMember, &MemberDesc);
				uint32 nUsage;
				uint32 nUsageIndex;
				if( !GetSemanticUsage(MemberDesc.Semantic, nUsage, nUsageIndex) )
					return false;

				uint32 nNumElements = MemberDesc.Rows * MemberDesc.Columns;
				if( nNumElements == 0 )
					return false;
				uint32 nDeclType;
				if( !GetVertexDeclType(MemberDesc.Type, MemberDesc.Bytes / nNumElements, nNumElements, nDeclType, nUsage) )
					return false;

				SVertexDeclElement Elem;
				Elem.m_nStream = 0;
				Elem.m_nOffset = (uint16)nCurrOffset;
				Elem.m_nType = (uint8)nDeclType;
				Elem.m_nMethod = D3DDECLMETHOD_DEFAULT;
				Elem.m_nUsage = (uint8)nUsage;
				Elem.m_nUsageIndex = (uint8)nUsageIndex;

				m_VertexDecl.push_back(Elem);
				nCurrOffset += GetVertexDeclTypeSize(nDeclType);
			}
		}
		else
			return false;
	}
	SVertexDeclElement EndElem = { 0xFF, 0, D3DDECLTYPE_UNUSED, 0, 0, 0 };
	m_VertexDecl.push_back(EndElem);
	return true;
}

bool CMaterialInfo::LoadDescription(ID3DXEffectCompiler* pEffectCompiler)
{
	if( !pEffectCompiler )
		return false;

	D3DXHANDLE hDesc = pEffectCompiler->GetParameterByName(NULL, "Description");
	if( hDesc )
	{
		const char* pszDesc = NULL;
		if( pEffectCompiler->GetString(hDesc, &pszDesc) >= 0 )
		{
			m_pszDescription = LTStrDup(pszDesc);
		}
	}

	return true;
}

bool CMaterialInfo::LoadDocumentationLink(ID3DXEffectCompiler* pEffectCompiler)
{
	if( !pEffectCompiler )
		return false;

	D3DXHANDLE hDoc = pEffectCompiler->GetParameterByName(NULL, "DocumentationLink");
	if( hDoc )
	{
		const char* pszDoc = NULL;
		if( pEffectCompiler->GetString(hDoc, &pszDoc) >= 0 )
		{
			m_pszDocLink = LTStrDup(pszDoc);
		}
	}

	return true;
}

bool CMaterialInfo::LoadParentMaterial(ID3DXEffectCompiler* pEffectCompiler, D3DXHANDLE hParam, const char* pszBasePath)
{
	if( !pEffectCompiler || !hParam )
		return true;

	const char* pszParentFile;
	if( pEffectCompiler->GetString(hParam, &pszParentFile) < 0 )
		return false;

	char szFullPath[MAX_PATH + 1];
	ResolvePath(pszBasePath, pszParentFile, szFullPath, LTARRAYSIZE(szFullPath));

	const CMaterialInfo* pParentInfo = CMaterialInfoMgr::GetSingleton().GetMaterialInfo(szFullPath);
	if( !pParentInfo )
		return false;

	if( !MergeInstanceParams(pParentInfo) )
		return false;

	if( !MergeVertexDecl(pParentInfo) )
		return false;

	return true;
}

bool CMaterialInfo::LoadParentMaterials(ID3DXEffectCompiler* pEffectCompiler)
{
	if( !pEffectCompiler )
		return true;

	char szMaterialPath[MAX_PATH + 1];
	ExtractPath(m_pszFilename, szMaterialPath, LTARRAYSIZE(szMaterialPath));

	uint32 nParentIndex = 0;
	char szParamName[64];
	LTSNPrintF(szParamName, LTARRAYSIZE(szParamName), "ParentMaterial%d", nParentIndex);
	D3DXHANDLE hParent = pEffectCompiler->GetParameterByName(NULL, szParamName);
	while( hParent )
	{
		if( !LoadParentMaterial(pEffectCompiler, hParent, szMaterialPath) )
			return false;

		++nParentIndex;
		LTSNPrintF(szParamName, LTARRAYSIZE(szParamName), "ParentMaterial%d", nParentIndex);
		hParent = pEffectCompiler->GetParameterByName(NULL, szParamName);
	}

	const char* pszLODAnnotations[] = { "Fallback", "High", "Medium", "Low" };
	uint32 nCurrTech = 0;
	D3DXHANDLE hTech = pEffectCompiler->GetTechnique(nCurrTech++);
	while( hTech )
	{
		for( uint32 nCurrAnn = 0; nCurrAnn < LTARRAYSIZE(pszLODAnnotations); ++nCurrAnn )
		{
			D3DXHANDLE hAnn = pEffectCompiler->GetAnnotationByName(hTech, pszLODAnnotations[nCurrAnn]);
			if( hAnn )
			{
				if( !LoadParentMaterial(pEffectCompiler, hAnn, szMaterialPath) )
					return false;
			}
		}
		hTech = pEffectCompiler->GetTechnique(nCurrTech++);
	}

	return true;
}

bool CMaterialInfo::MergeVertexDecl(const CMaterialInfo* pParent)
{
	if( !pParent )
		return false;

	SVertexDeclElement EndElem = { 0xFF, 0, D3DDECLTYPE_UNUSED, 0, 0, 0 };

	for( uint32 nParentElem = 0; nParentElem < pParent->m_VertexDecl.size(); ++nParentElem )
	{
		const SVertexDeclElement& ParentElem = pParent->m_VertexDecl[nParentElem];
		if( memcmp(&ParentElem, &EndElem, sizeof(SVertexDeclElement)) == 0 )
			continue;

		bool bFound = false;
		for( uint32 nCurrElem = 0; nCurrElem < m_VertexDecl.size(); ++nCurrElem )
		{
			if( (m_VertexDecl[nCurrElem].m_nUsage == ParentElem.m_nUsage) &&
				(m_VertexDecl[nCurrElem].m_nUsageIndex == ParentElem.m_nUsageIndex) )
			{
				bFound = true;
				break;
			}
		}

		if( !bFound )
		{
			m_VertexDecl.resize(LTMAX(2, (int32)m_VertexDecl.size() + 1));
			m_VertexDecl[m_VertexDecl.size() - 2] = ParentElem;
			m_VertexDecl[m_VertexDecl.size() - 1] = EndElem;
		}
	}

	return true;
}

















bool CMaterialInfo::BuildTextureMappingTable()
{










































































































	ASSERT(!m_pTexturesUsingMaps);

	uint32 nMaxMap = 0;
	for( uint32 nCurrParam = 0; nCurrParam < GetNumInstanceParams(); ++nCurrParam )
	{
		if( GetInstanceParam(nCurrParam)->GetType() == eMatParamType_Texture )
		{
			const CMaterialInstanceParam_Texture* pTex = (const CMaterialInstanceParam_Texture*)GetInstanceParam(nCurrParam);
			uint32 nMap = pTex->GetMapping();
			if( nMaxMap < nMap )
				nMaxMap = nMap;
		}
	}

	m_nNumTextureMaps = nMaxMap + 1;
	m_pTexturesUsingMaps = new uint32[m_nNumTextureMaps];
	if( !m_pTexturesUsingMaps )
		return false;

	memset(m_pTexturesUsingMaps, 0, sizeof(uint32) * m_nNumTextureMaps);

	for( uint32 nCurrParam = 0; nCurrParam < GetNumInstanceParams(); ++nCurrParam )
	{
		if( GetInstanceParam(nCurrParam)->GetType() == eMatParamType_Texture )
		{
			const CMaterialInstanceParam_Texture* pTex = (const CMaterialInstanceParam_Texture*)GetInstanceParam(nCurrParam);
			++m_pTexturesUsingMaps[pTex->GetMapping()];
		}
	}

	return true;
}

const char* CMaterialInfo::GetDescription() const
{
	return m_pszDescription;
}

const char* CMaterialInfo::GetDocumentationLink() const
{
	return m_pszDocLink;
}

uint32 CMaterialInfo::GetNumTextureMaps() const
{
	return m_nNumTextureMaps;
}

uint32 CMaterialInfo::GetNumTexturesUsingMap(uint32 nMap) const
{
	if(nMap >= m_nNumTextureMaps)
		return 0;
	return m_pTexturesUsingMaps[nMap];
}
