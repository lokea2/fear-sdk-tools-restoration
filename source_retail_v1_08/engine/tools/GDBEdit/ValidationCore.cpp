// The check of the database and what it has found. See ValidationCore.h about the names.
#include "stdafx.h"
#include "ValidationCore.h"
#include "GDBEdit.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditType.h"
#include "ltstrutils.h"

bool CValidationCore::IsEmpty() const
{
	return m_Results.empty();
}

SValidationResult::SValidationResult(int nSeverity, const wchar_t* szError, const wchar_t* szDescription, CGDBEditType* pAttrib, int nValue)
{
	m_nSeverity = nSeverity;
	m_sError = szError;
	m_sDescription = szDescription;
	m_pAttrib = pAttrib;
	m_nValue = nValue;
	if (m_pAttrib)
		m_pAttrib->AddRef();
}

SValidationResult::SValidationResult(const SValidationResult& src)
{
	*this = src;
}

SValidationResult& SValidationResult::operator=(const SValidationResult& src)
{
	m_nSeverity = src.m_nSeverity;
	m_sError = src.m_sError;
	m_sDescription = src.m_sDescription;
	m_pAttrib = src.m_pAttrib;
	m_nValue = src.m_nValue;
	if (m_pAttrib)
		m_pAttrib->AddRef();
	return *this;
}

// Writes a Unicode text with the columns separated by "|"
bool CValidationCore::Save(const wchar_t* pszFile)
{
	const wchar_t* aSeverity[] = { L"Warning", L"Critical" };
	FILE* pFile = _wfopen(pszFile, L"wb");
	if (!pFile)
		return false;
	uint32 nByteOrder = 0xFEFF;
	fwrite(&nByteOrder, sizeof(wchar_t), 1, pFile);
	uint32 chSeparator = L'|';
	wchar_t szNewLine[] = L"\r\n";
	std::wstring sPath;
	for (uint32 i = 0; i < m_Results.size(); ++i)
	{
		const wchar_t* szSeverity = aSeverity[m_Results[i].m_nSeverity];
		fwrite(szSeverity, sizeof(wchar_t), LTStrLen(szSeverity), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		fwrite(m_Results[i].m_sError.c_str(), sizeof(wchar_t), LTStrLen(m_Results[i].m_sError.c_str()), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		const wchar_t* szType = m_Results[i].m_pAttrib->GetDisplayTypeName();
		if (szType)
			fwrite(szType, sizeof(wchar_t), LTStrLen(szType), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		theApp.m_GDBEditMgr.GetRecordPath(m_Results[i].m_pAttrib->m_pParentRecord, sPath);
		fwrite(sPath.c_str(), sizeof(wchar_t), LTStrLen(sPath.c_str()), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		const wchar_t* szName = m_Results[i].m_pAttrib->GetName();
		if (szName)
			fwrite(szName, sizeof(wchar_t), LTStrLen(szName), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		wchar_t szValue[16];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", m_Results[i].m_nValue);
		fwrite(szValue, sizeof(wchar_t), LTStrLen(szValue), pFile);
		fwrite(&chSeparator, sizeof(wchar_t), 1, pFile);
		fwrite(m_Results[i].m_sDescription.c_str(), sizeof(wchar_t), LTStrLen(m_Results[i].m_sDescription.c_str()), pFile);
		fwrite(szNewLine, sizeof(wchar_t), LTStrLen(szNewLine), pFile);
	}
	fclose(pFile);
	return true;
}

bool CValidationCore::Validate(int nBuild)
{
	bool bResult = true;
	m_Results.resize(0);
	m_nErrors = 0;
	m_nWarnings = 0;
	m_nBuild = nBuild;
	for (uint32 i = 0; i < theApp.m_GDBEditMgr.m_aCategories.size(); ++i)
	{
		if (!theApp.m_GDBEditMgr.m_aCategories[i]->Validate(this))
			bResult = false;
	}
	if (!theApp.m_sLogFile.IsEmpty())
		Save(theApp.m_sLogFile);
	return bResult;
}
