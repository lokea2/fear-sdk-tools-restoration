#include "PackMaterial.h"
#include "MaterialInfo.h"
#include "MaterialInfoMgr.h"
#include "iltinstream.h"
#include "ltstrutils.h"
#include <string.h>
#include <windows.h>

CMaterialFile::CMaterialFile()
	: m_pMaterialInfo(0), m_ppInstanceParams(0), m_nInstanceParams(0), m_pszMaterialName(0)
{
}

const CMaterialInstanceParam* CMaterialFile::GetInstanceParam(uint32 nIndex) const
{
	if (nIndex >= m_nInstanceParams)
		return 0;
	return m_ppInstanceParams[nIndex];
}

CMaterialFile::~CMaterialFile()
{
	Free();
}


void CMaterialFile::Free()
{
	for (uint32 nCurrParam = 0; nCurrParam < m_nInstanceParams; nCurrParam++)
	{
		delete m_ppInstanceParams[nCurrParam];
	}
	delete[] m_ppInstanceParams;
	m_ppInstanceParams = 0;
	m_nInstanceParams = 0;

	delete[] m_pszMaterialName;
	m_pszMaterialName = 0;
}

bool CMaterialFile::SetMaterialName(const char* pszName)
{
	delete[] m_pszMaterialName;
	if (pszName)
	{
		m_pszMaterialName = LTStrDup(pszName);
		return m_pszMaterialName != 0;
	}

	m_pszMaterialName = 0;
	return true;
}

bool CMaterialFile::SetMaterialInfo(const CMaterialInfo* pMaterialInfo, bool bPreserveValues)
{
	if (!pMaterialInfo)
	{
		m_pMaterialInfo = 0;
		return true;
	}

	CMaterialInstanceParam** ppNewParams = new CMaterialInstanceParam*[pMaterialInfo->GetNumInstanceParams()];
	if (!ppNewParams)
		return false;

	for (uint32 nCurrParam = 0; nCurrParam < pMaterialInfo->GetNumInstanceParams(); nCurrParam++)
	{
		const CMaterialInstanceParam* pSrcParam = pMaterialInfo->GetInstanceParam(nCurrParam);
		ppNewParams[nCurrParam] = 0;

		if (bPreserveValues)
		{
			for (uint32 nOldParam = 0; nOldParam < m_nInstanceParams; nOldParam++)
			{
				if (m_ppInstanceParams[nOldParam] &&
					(m_ppInstanceParams[nOldParam]->GetType() == pSrcParam->GetType()) &&
					(strcmp(m_ppInstanceParams[nOldParam]->GetName(), pSrcParam->GetName()) == 0))
				{
					ppNewParams[nCurrParam] = m_ppInstanceParams[nOldParam];
					m_ppInstanceParams[nOldParam] = 0;
				}
			}
			if (ppNewParams[nCurrParam])
				continue;
		}

		ppNewParams[nCurrParam] = pSrcParam->Clone();
		if (!ppNewParams[nCurrParam])
		{
			for (uint32 nFreeParam = 0; nFreeParam < nCurrParam; nFreeParam++)
				delete ppNewParams[nCurrParam];
			delete[] ppNewParams;
			return false;
		}
	}

	Free();
	m_ppInstanceParams = ppNewParams;
	m_nInstanceParams = pMaterialInfo->GetNumInstanceParams();
	m_pMaterialInfo = pMaterialInfo;

	const char* pszFilename = pMaterialInfo->GetFilename();
	SetMaterialName(pszFilename);
	return true;
}

bool CMaterialFile::SetMaterial(const char* pszMaterial, CMaterialInfoMgr& MaterialInfoMgr, bool bPreserveValues)
{
	const CMaterialInfo* pMaterialInfo = MaterialInfoMgr.GetMaterialInfo(pszMaterial);
	if (pMaterialInfo)
		return SetMaterialInfo(pMaterialInfo, bPreserveValues);

	m_pMaterialInfo = 0;
	SetMaterialName(pszMaterial);
	return true;
}

bool CMaterialFile::Load(ILTInStream& InFile, CMaterialInfoMgr& MaterialInfoMgr)
{
	Free();

	uint32 nFileID = 0;
	InFile >> nFileID;
	if (nFileID != 0x494D544C)
		return false;

	uint32 nVersion = 0;
	InFile >> nVersion;
	if (nVersion != 1)
		return false;

	char pszMaterialName[MAX_PATH + 1];
	InFile.ReadString(pszMaterialName, LTARRAYSIZE(pszMaterialName));
	if (strlen(pszMaterialName))
		SetMaterial(pszMaterialName, MaterialInfoMgr, false);

	uint32 nNumParams = 0;
	InFile >> nNumParams;
	for (uint32 nCurrParam = 0; nCurrParam < nNumParams; nCurrParam++)
	{
		uint32 nType = 0;
		InFile >> nType;
		char pszParamName[256];
		InFile.ReadString(pszParamName, LTARRAYSIZE(pszParamName));

		for (uint32 nParam = 0; nParam < m_nInstanceParams; nParam++)
		{
			if ((nType == m_ppInstanceParams[nParam]->GetType()) &&
				(strcmp(pszParamName, m_ppInstanceParams[nParam]->GetName()) == 0))
			{
				m_ppInstanceParams[nParam]->Load(InFile);
			}
		}
	}
	return true;
}

bool CMaterialFile::Save(ILTOutStream& OutFile) const
{
	uint32 nMagic = 0x494d544c;
	OutFile.Write(&nMagic, sizeof(nMagic));
	uint32 nVersion = 1;
	OutFile.Write(&nVersion, sizeof(nVersion));

	OutFile.WriteString(m_pszMaterialName ? m_pszMaterialName : "");

	OutFile.Write(&m_nInstanceParams, sizeof(m_nInstanceParams));
	for (uint32 nParam = 0; nParam < m_nInstanceParams; nParam++)
	{
		uint32 nType = m_ppInstanceParams[nParam]->GetType();
		OutFile.Write(&nType, sizeof(nType));
		OutFile.WriteString(m_ppInstanceParams[nParam]->GetName());
		m_ppInstanceParams[nParam]->Save(OutFile);
	}
	return true;
}

bool CMaterialFile::HasMaterialName() const
{
	return m_pszMaterialName != NULL;
}

const char* CMaterialFile::GetMaterialName() const
{
	return m_pszMaterialName;
}

const CMaterialInfo* CMaterialFile::GetMaterialInfo() const
{
	return m_pMaterialInfo;
}

uint32 CMaterialFile::GetNumInstanceParams() const
{
	return m_nInstanceParams;
}

