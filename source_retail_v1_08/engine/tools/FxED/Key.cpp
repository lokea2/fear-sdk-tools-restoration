//------------------------------------------------------------------
//
//   MODULE  : KEY.CPP
//
//   PURPOSE : Implements class CKey
//
//   CREATED : On 11/9/98 At 4:54:01 PM
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "Key.h"

//------------------------------------------------------------------
//
//   FUNCTION : CKey()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CKey::CKey(const CEffectTypeDesc *pTypeDesc) :
	CEffectPropertySet(pTypeDesc),
	m_dwUniqueID(0),
	m_nTrack(0),
	m_tmStart(0),
	m_tmEnd(0),
	m_bSelected(false),
	m_nAnchorOffset(0),
	m_nAnchorLength(0),
	m_bLinkedToKey(false),
	m_dwLinkedKeyID(0)
{
}

//------------------------------------------------------------------
//
//   FUNCTION : CKey()
//
//   PURPOSE  : Copy constructor
//
//------------------------------------------------------------------

CKey::CKey(const CKey &Other) :
	CEffectPropertySet(Other),
	m_dwUniqueID(Other.m_dwUniqueID),
	m_nTrack(Other.m_nTrack),
	m_tmStart(Other.m_tmStart),
	m_tmEnd(Other.m_tmEnd),
	m_bSelected(Other.m_bSelected),
	m_nAnchorOffset(Other.m_nAnchorOffset),
	m_nAnchorLength(Other.m_nAnchorLength),
	m_bLinkedToKey(Other.m_bLinkedToKey),
	m_dwLinkedKeyID(Other.m_dwLinkedKeyID)
{
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CKey
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CKey::~CKey()
{
}

//------------------------------------------------------------------
//
//   FUNCTION : Clone()
//
//   PURPOSE  : Creates a copy of this key
//
//------------------------------------------------------------------

CKey* CKey::Clone() const
{
	return new CKey(*this);
}

//------------------------------------------------------------------
//
//   FUNCTION : SetMotionLink()
//
//   PURPOSE  : Links the motion of this key to another key
//
//------------------------------------------------------------------

void CKey::SetMotionLink(uint32 dwLinkedKeyID)
{
	m_bLinkedToKey  = true;
	m_dwLinkedKeyID = dwLinkedKeyID;
}

//------------------------------------------------------------------
//
//   FUNCTION : ClearMotionLink()
//
//   PURPOSE  : Removes the motion link
//
//------------------------------------------------------------------

void CKey::ClearMotionLink()
{
	m_bLinkedToKey  = false;
	m_dwLinkedKeyID = 0;
}
