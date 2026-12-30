//------------------------------------------------------------------
//
//   MODULE  : SPELL.CPP
//
//   PURPOSE : Implements class CSpell
//
//   CREATED : On 10/29/98 At 10:26:25 AM
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "Spell.h"

// Globals....

uint32 g_nSpellIndex = 0;

//------------------------------------------------------------------
//
//   FUNCTION : CSpell()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CSpell::CSpell()
{
	LTSNPrintF(m_sName, sizeof(m_sName), "Untitled FX %d", g_nSpellIndex);
	g_nSpellIndex ++;
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CSpell
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CSpell::~CSpell()
{
}

