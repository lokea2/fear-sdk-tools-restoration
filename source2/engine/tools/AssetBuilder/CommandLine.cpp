#include "stdafx.h"
#include "CommandLine.h"
#include "AssetPackerList.h"
#include "AssetPacker.h"
#include "StringListUtils.h"

// The extensions of all the packers that can be used
static CString GetAllExtensions()
{
	CString sExtensions;
	for(uint32 nPacker = 0; nPacker < CAssetPackerList::GetNumPackers(); nPacker++)
	{
		IAssetPacker* pPacker = CAssetPackerList::GetPacker(nPacker);
		if(pPacker && pPacker->IsAvailable())
		{
			if(!sExtensions.IsEmpty())
				sExtensions += ';';
			sExtensions += pPacker->GetExtensions();
		}
	}
	return sExtensions;
}

// The extensions of the list that there are packers for
static CString GetAllowedExtensions(const char* pszList)
{
	CString sAll = GetAllExtensions();
	CString sResult;

	char szExtension[MAX_PATH];
	uint32 nPos = 0;
	while(GetNextListElement(pszList, nPos, szExtension, sizeof(szExtension)))
	{
		if(!LTStrEmpty(szExtension) && IsInList(szExtension, sAll))
		{
			if(!sResult.IsEmpty())
				sResult += ';';
			sResult += szExtension;
		}
	}
	return sResult;
}

// All the extensions but the ones of the list
static CString GetExtensionsWithout(const char* pszList)
{
	CString sAll = GetAllExtensions();
	CString sResult;

	char szExtension[MAX_PATH];
	uint32 nPos = 0;
	while(GetNextListElement(sAll, nPos, szExtension, sizeof(szExtension)))
	{
		if(!LTStrEmpty(szExtension) && !IsInList(szExtension, pszList))
		{
			if(!sResult.IsEmpty())
				sResult += ';';
			sResult += szExtension;
		}
	}
	return sResult;
}

static CString GetPlatforms(const char* pszList)
{
	CString sResult;

	char szPlatform[MAX_PATH];
	uint32 nPos = 0;
	while(GetNextListElement(pszList, nPos, szPlatform, sizeof(szPlatform)))
	{
		if(!LTStrEmpty(szPlatform) && IsInList(szPlatform, "PC;Xenon"))
		{
			if(!sResult.IsEmpty())
				sResult += ';';
			sResult += szPlatform;
		}
	}
	return sResult;
}

CCommandLine::CCommandLine() :
	m_bFullRebuild(false),
	m_bSourceControl(true),
	m_bLogStream(false)
{
}

CCommandLine::~CCommandLine()
{
}

bool CCommandLine::Parse(uint32 nNumArgs, const char* const* ppszArgs)
{
	for(uint32 nArg = 0; nArg < nNumArgs; nArg++)
	{
		const char* pszArg = ppszArgs[nArg];

		if(LTStrIEquals(pszArg, "-FullRebuild"))
		{
			m_bFullRebuild = true;
		}
		else if(LTStrIEquals(pszArg, "-LogStream"))
		{
			m_bLogStream = true;
		}
		else if(LTStrIEquals(pszArg, "-NoSourceControl"))
		{
			m_bSourceControl = false;
		}
		else if(nArg < nNumArgs - 1)
		{
			const char* pszValue = ppszArgs[nArg + 1];

			if(LTStrIEquals(pszArg, "-Platforms"))
				m_sPlatforms = GetPlatforms(pszValue);
			else if(LTStrIEquals(pszArg, "-ProjectFile"))
				m_sProjectFile = pszValue;
			else if(LTStrIEquals(pszArg, "-LogFile"))
				m_sLogFile = pszValue;
			else if(LTStrIEquals(pszArg, "-AllowFiles"))
				m_sExtensions = GetAllowedExtensions(pszValue);
			else if(LTStrIEquals(pszArg, "-DisableFiles"))
				m_sExtensions = GetExtensionsWithout(pszValue);
		}
	}

	if(m_sProjectFile.IsEmpty() || m_sExtensions.IsEmpty() || m_sPlatforms.IsEmpty())
		return false;
	return true;
}
