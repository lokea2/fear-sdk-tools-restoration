#include "stdafx.h"
#include "SpellEdPacker.h"
#include "StringTable.h"
#include "ltassert.h"

bool ConvertSourceToRuntimeFilename(const char* pszSrc, char* pszDst, uint32 nDstLen);

#include "streamsim_fear.h"
#include "iltoutconverter.h"
#include "ltoutnullconverter.h"
#include "ltoutendianconverter.h"

ILTOutConverter* CreateOutConverter(const char* pszPlatform, ILTOutStream* pStream)
{
	if (LTStrICmp(pszPlatform, "PC") == 0)
		return new LTOutNullConverter(*pStream);
	if (LTStrICmp(pszPlatform, "Xenon") == 0)
		return new LTOutEndianConverter(*pStream);
	return NULL;
}

static void WritePropertyKeyData(const CEffectProperty* pProperty, const SEffectPropertyKey* pKey,
	ILTOutConverter& Stream, const CStreamingStringTable& Strings)
{
	switch (pProperty->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int:
			Stream << (int32)pKey->m_uData.m_nIntVal;
			break;

		case CEffectPropertyDesc::ePropType_Float:
			Stream << pKey->m_uData.m_fFloatVal;
			break;

		case CEffectPropertyDesc::ePropType_Vector:
			Stream << pKey->m_uData.m_fVectorVal[0];
			Stream << pKey->m_uData.m_fVectorVal[1];
			Stream << pKey->m_uData.m_fVectorVal[2];
			break;

		case CEffectPropertyDesc::ePropType_Filename:
		{
			uint32 nOffset;
			char szFilename[MAX_PATH];
			ConvertSourceToRuntimeFilename(pKey->m_uData.m_pszStringVal, szFilename, sizeof(szFilename));
			Strings.FindString(szFilename, nOffset);
			Stream << nOffset;
			break;
		}

		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
		{
			uint32 nOffset;
			Strings.FindString(pKey->m_uData.m_pszStringVal, nOffset);
			Stream << nOffset;
			break;
		}

		case CEffectPropertyDesc::ePropType_Enum:
		{
			int32 nValue = FindEnumValue(pProperty->GetDesc()->m_pszInfoString, pKey->m_uData.m_pszStringVal);
			if (nValue == -1)
				nValue = LTMAX(0, FindEnumValue(pProperty->GetDesc()->m_pszInfoString, pProperty->GetDesc()->m_uDefault.m_pszStringVal));
			Stream << (uint32)nValue;
			break;
		}

		case CEffectPropertyDesc::ePropType_Color:
		{
			const float fScale = 1.0f / 255.0f;
			Stream << (float)((uint8)GETR(pKey->m_uData.m_nColorVal) * fScale);
			Stream << (float)((uint8)GETG(pKey->m_uData.m_nColorVal) * fScale);
			Stream << (float)(GETB(pKey->m_uData.m_nColorVal) * fScale);
			Stream << (float)((uint8)GETA(pKey->m_uData.m_nColorVal) * fScale);
			break;
		}

		default:
#line 149 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdPacker.cpp"
			LTERROR("Error: Unexpected property type");
#line 83 "SpellEdPacker.cpp"
			break;
	}
}

class CFunctionCurveData
{
public:
	uint32 FindProperty(const CEffectProperty* pProp) const;
	bool AddProperty(CEffectProperty* pProperty)
	{
		if (FindProperty(pProperty) == (uint32)-1)
		{
			SCurve Curve = { pProperty, (uint32)-1 };
			m_Curves.push_back(Curve);
		}
		return true;
	}
	uint32 GetOffset(CEffectProperty* pProp) const;
	void Write(ILTOutConverter& Stream, uint32& nBytes, const CStreamingStringTable& Strings);

private:
	struct SCurve
	{
		CEffectProperty* m_pProperty;
		uint32 m_nOffset;
	};
	std::vector<SCurve> m_Curves;
};

uint32 CFunctionCurveData::FindProperty(const CEffectProperty* pProp) const
{
#line 227 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdPacker.cpp"
	LTASSERT(pProp && pProp->GetDesc()->m_bFunctionCurve, "Error: Invalid property passed into the function curve data object");
#line 117 "SpellEdPacker.cpp"

	for (uint32 nCurve = 0; nCurve < m_Curves.size(); nCurve++)
	{
		const CEffectProperty* pOther = m_Curves[nCurve].m_pProperty;
		if (pProp->GetDesc()->m_eType != pOther->GetDesc()->m_eType ||
			pProp->GetNumKeys() != pOther->GetNumKeys())
			continue;

		if (pOther == pProp)
			return nCurve;

		bool bMatch = true;
		for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
		{
			const SEffectPropertyKey* pLeft = pProp->GetKey(nKey);
			const SEffectPropertyKey* pRight = pOther->GetKey(nKey);
			if (pLeft->m_fTime != pRight->m_fTime)
			{
				bMatch = false;
				break;
			}

			switch (pProp->GetDesc()->m_eType)
			{
				case CEffectPropertyDesc::ePropType_Int:
					bMatch = pLeft->m_uData.m_nIntVal == pRight->m_uData.m_nIntVal;
					break;
				case CEffectPropertyDesc::ePropType_Float:
					bMatch = pLeft->m_uData.m_fFloatVal == pRight->m_uData.m_fFloatVal;
					break;
				case CEffectPropertyDesc::ePropType_Vector:
					bMatch = pLeft->m_uData.m_fVectorVal[0] == pRight->m_uData.m_fVectorVal[0] &&
						pLeft->m_uData.m_fVectorVal[1] == pRight->m_uData.m_fVectorVal[1] &&
						pLeft->m_uData.m_fVectorVal[2] == pRight->m_uData.m_fVectorVal[2];
					break;
				case CEffectPropertyDesc::ePropType_String:
				case CEffectPropertyDesc::ePropType_Filename:
				case CEffectPropertyDesc::ePropType_Enum:
				case CEffectPropertyDesc::ePropType_Animation:
				case CEffectPropertyDesc::ePropType_ClientFXRef:
					bMatch = LTStrCmp(pLeft->m_uData.m_pszStringVal, pRight->m_uData.m_pszStringVal) == 0;
					break;
				case CEffectPropertyDesc::ePropType_Color:
					bMatch = pLeft->m_uData.m_nColorVal == pRight->m_uData.m_nColorVal;
					break;
				default:
#line 298 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdPacker.cpp"
					LTERROR("Error: Unexpected property type");
#line 166 "SpellEdPacker.cpp"
					break;
			}
			if (!bMatch)
				break;
		}
		if (bMatch)
			return nCurve;
	}
	return (uint32)-1;
}

uint32 CFunctionCurveData::GetOffset(CEffectProperty* pProp) const
{
	uint32 nCurve = FindProperty(pProp);
	return (nCurve == (uint32)-1) ? nCurve : m_Curves[nCurve].m_nOffset;
}

void CFunctionCurveData::Write(ILTOutConverter& Stream, uint32& nBytes, const CStreamingStringTable& Strings)
{
	uint64 nStart = Stream.GetPos();
	for (std::vector<SCurve>::iterator i = m_Curves.begin(); i != m_Curves.end(); ++i)
	{
		i->m_nOffset = (uint32)(Stream.GetPos() - nStart);
		const CEffectProperty* pProperty = i->m_pProperty;
		uint32 nKeys = pProperty->GetNumKeys();
		Stream << nKeys;
		for (uint32 nKey = 0; nKey < nKeys; nKey++)
		{
			const SEffectPropertyKey* pKey = pProperty->GetKey(nKey);
			Stream << pKey->m_fTime;
			WritePropertyKeyData(pProperty, pKey, Stream, Strings);
		}
	}
	nBytes = (uint32)(Stream.GetPos() - nStart);
}

// The disk header is also described in the SDK's ClientFXDB.cpp.
struct SEffectHeader
{
	uint32 m_nFourCC;
	uint32 m_nFileVersion;
	uint32 m_nEffectVersion;
	uint32 m_nStringTableSize;
	uint32 m_nFunctionCurveDataSize;
	uint32 m_nTotalKeys;
	uint32 m_nTotalEffects;
	uint32 m_nNumEffectTypes;
	uint32 m_nStringTableOffset;
	uint32 m_nEffectListOffset;

	void Write(ILTOutConverter& Stream) const
	{
		Stream << m_nFourCC;
		Stream << m_nFileVersion;
		Stream << m_nEffectVersion;
		Stream << m_nStringTableSize;
		Stream << m_nFunctionCurveDataSize;
		Stream << m_nTotalKeys;
		Stream << m_nTotalEffects;
		Stream << m_nNumEffectTypes;
		Stream << m_nStringTableOffset;
		Stream << m_nEffectListOffset;
	}
};

static void CollectEffectData(CSpellMgr& SpellMgr, uint32& nEffects, uint32& nKeys,
	uint32* pTypeCounts, CStreamingStringTable& Strings, CFunctionCurveData& Curves)
{
	nEffects = 0;
	nKeys = 0;

	for (CLinkListNode<CSpell*>* pEffectNode = SpellMgr.GetSpells()->GetHead(); pEffectNode; pEffectNode = pEffectNode->GetNext())
	{
		CSpell* pEffect = pEffectNode->GetData();
		Strings.AddString(pEffect->GetName());
		for (CLinkListNode<CTrack*>* pTrack = pEffect->GetPhase()->GetTracks()->GetHead(); pTrack; pTrack = pTrack->GetNext())
		{
			for (CLinkListNode<CKey*>* pKeyNode = pTrack->GetData()->GetKeys()->GetHead(); pKeyNode; pKeyNode = pKeyNode->GetNext())
			{
				CKey* pKey = pKeyNode->GetData();
				++pTypeCounts[pKey->GetTypeDesc()->m_nIdentifier];
				for (uint32 nProp = 0; nProp < pKey->GetNumProps(); nProp++)
				{
					CEffectProperty* pProp = pKey->GetProperty(nProp);
					Strings.AddString(pProp->GetDesc()->m_pszName);
					CEffectPropertyDesc::EPropType eType = pProp->GetDesc()->m_eType;
					if (eType == CEffectPropertyDesc::ePropType_String ||
						eType == CEffectPropertyDesc::ePropType_Filename ||
						eType == CEffectPropertyDesc::ePropType_Animation ||
						eType == CEffectPropertyDesc::ePropType_ClientFXRef)
					{
						for (uint32 nKey = 0; nKey < pProp->GetNumKeys(); nKey++)
							Strings.AddString(pProp->GetKey(nKey)->m_uData.m_pszStringVal);
					}
					if (pProp->GetDesc()->m_bFunctionCurve)
						Curves.AddProperty(pProp);
				}
				++nKeys;
			}
		}
		++nEffects;
	}
}

static void WritePropertyData(ILTOutConverter& Stream, CEffectProperty* pProperty,
	const CStreamingStringTable& Strings, const CFunctionCurveData& Curves)
{
#line 375 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdPacker.cpp"
	LTASSERT(pProperty && pProperty->GetDesc(), "Error: Invalid property passed to WritePropertyData");
#line 276 "SpellEdPacker.cpp"
	const CEffectPropertyDesc& Desc = *pProperty->GetDesc();
	uint32 nNameOffset;
	Strings.FindString(Desc.m_pszName, nNameOffset);
	Stream << nNameOffset;
	const uint64 nOffset = Stream.GetPos();
	Stream << (uint32)0;

	ValidateProperty(pProperty);
	if (pProperty->GetDesc()->m_bFunctionCurve)
	{
		uint32 nCurveIndex = Curves.GetOffset(pProperty);
#line 394 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\SpellEdPacker.cpp"
		LTASSERT(nCurveIndex != (uint32)-1, "Error: Unable to find property curve index when packing!");
#line 290 "SpellEdPacker.cpp"
		Stream << nCurveIndex;
	}
	else
		WritePropertyKeyData(pProperty, pProperty->GetKey(0), Stream, Strings);

	const uint64 nEnd = Stream.GetPos();
	Stream.SeekTo(nOffset);
	Stream << (uint32)nEnd;
	Stream.SeekTo(nEnd);
}

static void WriteKey(CKey* pKey, ILTOutConverter& Stream,
	const CStreamingStringTable& Strings, const CFunctionCurveData& Curves)
{
	Stream << pKey->GetTypeDesc()->m_nIdentifier;
	Stream << (float)(pKey->GetStartTime() * 0.001f);
	Stream << (float)(pKey->GetEndTime() * 0.001f);
	Stream << pKey->GetID();
	Stream << (pKey->IsLinked() ? pKey->GetLinkedID() : pKey->GetID());

	uint32 nProps = 0;
	for (uint32 nProp = 0; nProp < pKey->GetNumProps(); nProp++)
	{
		if (IsValidProperty(pKey->GetProperty(nProp)))
			++nProps;
	}
	Stream << nProps;
	for (uint32 nProp = 0; nProp < pKey->GetNumProps(); nProp++)
	{
		CEffectProperty* pProperty = pKey->GetProperty(nProp);
		if (IsValidProperty(pProperty))
			WritePropertyData(Stream, pProperty, Strings, Curves);
	}
}

static void WriteEffectList(ILTOutConverter& Stream, CSpellMgr& SpellMgr,
	const CStreamingStringTable& Strings, const CFunctionCurveData& Curves)
{
	for (CLinkListNode<CSpell*>* pEffectNode = SpellMgr.GetSpells()->GetHead(); pEffectNode; pEffectNode = pEffectNode->GetNext())
	{
		CSpell* pEffect = pEffectNode->GetData();
		uint32 nNameOffset;
		Strings.FindString(pEffect->GetName(), nNameOffset);
		Stream << nNameOffset;
		Stream << pEffect->GetPhase()->GetPhaseLength();

		uint32 nKeys = 0;
		for (CLinkListNode<CTrack*>* pTrack = pEffect->GetPhase()->GetTracks()->GetHead(); pTrack; pTrack = pTrack->GetNext())
			nKeys += pTrack->GetData()->GetKeys()->GetSize();
		Stream << nKeys;
		for (CLinkListNode<CTrack*>* pTrack = pEffect->GetPhase()->GetTracks()->GetHead(); pTrack; pTrack = pTrack->GetNext())
		{
			for (CLinkListNode<CKey*>* pKey = pTrack->GetData()->GetKeys()->GetHead(); pKey; pKey = pKey->GetNext())
				WriteKey(pKey->GetData(), Stream, Strings, Curves);
		}
	}
}

bool PackEffectFile(const char* pszFilename, CSpellMgr& SpellMgr, const CFxMgr& FxMgr)
{
	CWaitCursor WaitCursor;
	if (!pszFilename || !FxMgr.IsLoaded())
		return false;

	uint32 nNumTypes = FxMgr.GetNumFX();
	uint32* pTypeCounts = new uint32[nNumTypes];
	if (!pTypeCounts)
		return false;
	memset(pTypeCounts, 0, nNumTypes * sizeof(uint32));

	ILTOutStream* pFileStream = OpenOutFile(pszFilename);
	if (!pFileStream)
	{
		delete[] pTypeCounts;
		return false;
	}

	ILTOutConverter* pConverter = CreateOutConverter("PC", pFileStream);
	if (!pConverter)
	{
		delete[] pTypeCounts;
		LTSafeRelease(pFileStream);
		return false;
	}

	ILTOutConverter& Stream = *pConverter;
	SEffectHeader Header = { 0x5846544C, 2, FxMgr.GetVersion(), 0, 0, 0, 0, FxMgr.GetNumFX(), 0, 0 };
	Header.Write(Stream);
	CStreamingStringTable Strings;
	CFunctionCurveData Curves;
	CollectEffectData(SpellMgr, Header.m_nTotalEffects, Header.m_nTotalKeys, pTypeCounts, Strings, Curves);
	for (uint32 nType = 0; nType < nNumTypes; nType++)
		Stream << pTypeCounts[nType];
	delete[] pTypeCounts;

	Header.m_nStringTableOffset = (uint32)Stream.GetPos();
	const char* pStringData;
	Strings.GetData(Header.m_nStringTableSize, pStringData);
	for (uint32 nByte = 0; nByte < Header.m_nStringTableSize; ++nByte)
		Stream << (int8)pStringData[nByte];
	Curves.Write(Stream, Header.m_nFunctionCurveDataSize, Strings);
	WriteEffectList(Stream, SpellMgr, Strings, Curves);

	Header.m_nEffectListOffset = (uint32)Stream.GetPos();
	for (CLinkListNode<CSpell*>* pEffect = SpellMgr.GetSpells()->GetHead(); pEffect; pEffect = pEffect->GetNext())
	{
		uint32 nNameOffset;
		Strings.FindString(pEffect->GetData()->GetName(), nNameOffset);
		Stream << nNameOffset;
	}

	Stream.SeekTo(0);
	Header.Write(Stream);
	pConverter->Release();
	return true;
}
