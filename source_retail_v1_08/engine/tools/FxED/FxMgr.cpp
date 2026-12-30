//------------------------------------------------------------------
//
//   MODULE  : FXMGR.CPP
//
//   PURPOSE : Implements class CFxMgr
//
//   CREATED : On 10/30/98 At 5:34:43 PM
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "FxMgr.h"

//------------------------------------------------------------------
//
//   FUNCTION : CFxMgr()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CFxMgr::CFxMgr() :
	m_pSystem(NULL),
	m_pfnGetInfo(NULL),
	m_pfnReleaseInfo(NULL),
	m_hInst(NULL)
{
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CFxMgr
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CFxMgr::~CFxMgr()
{
	// Call Term()

	Term();
}

//------------------------------------------------------------------
//
//   FUNCTION : Init()
//
//   PURPOSE  : Loads the client FX dll
//
//------------------------------------------------------------------

bool CFxMgr::Init(const char *sDll)
{
	Term();

	m_hInst = LoadLibrary(sDll);
	if (!m_hInst) return false;

	m_pfnGetInfo     = (TFxEdRuntimeGetInfo)GetProcAddress(m_hInst, FXED_RUNTIME_GET_INFO_FN);
	m_pfnReleaseInfo = (TFxEdRuntimeReleaseInfo)GetProcAddress(m_hInst, FXED_RUNTIME_RELEASE_INFO_FN);

	if (!m_pfnGetInfo || !m_pfnReleaseInfo)
	{
		Term();
		return false;
	}

	m_pfnGetInfo(m_pSystem);

	if (!m_pSystem)
	{
		Term();
		return false;
	}

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : Term()
//
//   PURPOSE  : Terminates class CFxMgr
//
//------------------------------------------------------------------

void CFxMgr::Term()
{
	if (m_pfnReleaseInfo) m_pfnReleaseInfo(m_pSystem);

	FreeLibrary(m_hInst);

	m_hInst          = NULL;
	m_pfnGetInfo     = NULL;
	m_pfnReleaseInfo = NULL;
	m_pSystem        = NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : GetVersion()
//
//   PURPOSE  : Returns the version of the FX system
//
//------------------------------------------------------------------

uint32 CFxMgr::GetVersion() const
{
	return m_pSystem ? m_pSystem->m_nVersion : 0;
}

//------------------------------------------------------------------
//
//   FUNCTION : GetNumFX()
//
//   PURPOSE  : Returns the number of FX types
//
//------------------------------------------------------------------

uint32 CFxMgr::GetNumFX() const
{
	return m_pSystem ? m_pSystem->m_nNumEffectTypes : 0;
}

//------------------------------------------------------------------
//
//   FUNCTION : GetFX()
//
//   PURPOSE  : Returns an FX type given its index
//
//------------------------------------------------------------------

const CEffectTypeDesc* CFxMgr::GetFX(uint32 nIndex) const
{
	if (nIndex >= GetNumFX()) return NULL;

	return &m_pSystem->m_pEffectTypes[nIndex];
}

//------------------------------------------------------------------
//
//   FUNCTION : FindFX()
//
//   PURPOSE  : Locates an FX type given its name
//
//------------------------------------------------------------------

const CEffectTypeDesc* CFxMgr::FindFX(const char *sName) const
{
	if (!m_pSystem) return NULL;

	for (uint32 nType = 0; nType < m_pSystem->m_nNumEffectTypes; nType ++)
	{
		if (stricmp(sName, m_pSystem->m_pEffectTypes[nType].m_pszName) == 0)
			return &m_pSystem->m_pEffectTypes[nType];
	}

	// Failure !!

	return NULL;
}
