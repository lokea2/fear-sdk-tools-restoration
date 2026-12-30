// ----------------------------------------------------------------------- //
//
// MODULE  : BrushContext.cpp
//
// PURPOSE : The contexts that a brush can be used in
//
// ----------------------------------------------------------------------- //

#include "bdefs.h"
#include "brushcontext.h"
#include "editbrush.h"
#include "edithelpers.h"
#include "mainfrm.h"
#include "regiondoc.h"
#include "regionview.h"

// Returns the type of the brush, that is the value of its type property
static inline const char* GetBrushType(const CEditBrush* pBrush)
{
	CBaseProp* pProp = ((CEditBrush*)pBrush)->GetPropertyList()->GetProp("Type");
	if(!pProp)
		return "Normal";

	if(pProp->GetType() != LT_PT_STRING)
		return "Normal";

	return ((CStringProp*)pProp)->GetString();
}

// Sets the type property of the brush
static inline void SetBrushType(CEditBrush* pBrush, const char* pszType)
{
	CBaseProp* pProp = pBrush->GetPropertyList()->GetProp("Type");
	if(pProp && (pProp->GetType() == LT_PT_STRING))
	{
		((CStringProp*)pProp)->SetString(pszType);
		pBrush->AsNode()->OnPropertyChanged(pProp, false, NULL);
	}
}

// Determines if the node or one of its parents is an object of the class
static bool IsBoundToObject(const CWorldNode* pNode, const char* pszClass)
{
	while(pNode)
	{
		if((pNode->GetType() == Node_Object) && LTStrIEquals(pNode->AsObject()->GetClassName(), pszClass))
			return true;

		pNode = pNode->GetParent();
	}

	return false;
}

//----------------------------------ALL----------------------------------
CBrushContext_All::CBrushContext_All() :
	IBrushContext("All", 0, true, eBrushContext_All)
{
}

bool CBrushContext_All::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	return true;
}

bool CBrushContext_All::SetupBrush(CEditBrush* pBrush) const
{
	return false;
}

//----------------------------------VISIBILITY----------------------------------
CBrushContext_Visibility::CBrushContext_Visibility() :
	IBrushContext("Visibility", 2, false, eBrushContext_Visibility)
{
}

bool CBrushContext_Visibility::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	const char* pszType = GetBrushType(pBrush);

	if(LTStrIEquals(pszType, "Sector") ||
		LTStrIEquals(pszType, "ExtrudeSector") ||
		LTStrIEquals(pszType, "SemiExtrudeSector"))
		return true;

	return false;
}

bool CBrushContext_Visibility::SetupBrush(CEditBrush* pBrush) const
{
	// Only a polygon is drawn in geometry mode, so it has to be extruded to a volume
	if(GetMainFrame()->GetWorldEditMode() == GEOMETRY_EDITMODE)
		SetBrushType(pBrush, "ExtrudeSector");
	else
		SetBrushType(pBrush, "Sector");

	return true;
}

//----------------------------------SOLID----------------------------------
CBrushContext_Solid::CBrushContext_Solid() :
	IBrushContext("Solid", 4, false, eBrushContext_Solid)
{
}

bool CBrushContext_Solid::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	const char* pszType = GetBrushType(pBrush);

	if(nContexts & (eBrushContext_AINavMesh | eBrushContext_StreamingRegion))
		return false;

	if(LTStrIEquals(pszType, "Normal") ||
		LTStrIEquals(pszType, "Blocker"))
		return true;

	return false;
}

bool CBrushContext_Solid::SetupBrush(CEditBrush* pBrush) const
{
	return true;
}

//----------------------------------VISUALIZATION----------------------------------
CBrushContext_Visualization::CBrushContext_Visualization() :
	IBrushContext("Visualization", 5, false, eBrushContext_Visualization)
{
}

bool CBrushContext_Visualization::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	if(LTStrIEquals(GetBrushType(pBrush), "Visualization"))
		return true;

	return false;
}

bool CBrushContext_Visualization::SetupBrush(CEditBrush* pBrush) const
{
	return false;
}

//----------------------------------AI NAVMESH----------------------------------
CBrushContext_AINavMesh::CBrushContext_AINavMesh() :
	IBrushContext("AINavMesh", 6, false, eBrushContext_AINavMesh)
{
}

bool CBrushContext_AINavMesh::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	// The brush has to be bound to an object of this class
	return IsBoundToObject(pBrush->GetParent(), "AINavMesh");
}

bool CBrushContext_AINavMesh::SetupBrush(CEditBrush* pBrush) const
{
	return true;
}

//----------------------------------AI NAVMESH CARVER----------------------------------
CBrushContext_AINavMeshCarver::CBrushContext_AINavMeshCarver() :
	IBrushContext("AINavMeshCarver", 3, false, eBrushContext_AINavMeshCarver)
{
}

bool CBrushContext_AINavMeshCarver::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	if(LTStrIEquals(GetBrushType(pBrush), "AINavMeshCarver"))
		return true;

	return false;
}

bool CBrushContext_AINavMeshCarver::SetupBrush(CEditBrush* pBrush) const
{
	return true;
}

//----------------------------------STREAMING REGION----------------------------------
CBrushContext_StreamingRegion::CBrushContext_StreamingRegion() :
	IBrushContext("StreamingRegion", 6, false, eBrushContext_StreamingRegion)
{
}

bool CBrushContext_StreamingRegion::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	// The brush has to be bound to an object of this class
	return IsBoundToObject(pBrush->GetParent(), "StreamingRegion");
}

bool CBrushContext_StreamingRegion::SetupBrush(CEditBrush* pBrush) const
{
	return true;
}

//----------------------------------DEFAULT----------------------------------
CBrushContext_Default::CBrushContext_Default() :
	IBrushContext("Default", 1, false, eBrushContext_Default)
{
}

bool CBrushContext_Default::IsInContext(const CEditBrush* pBrush, uint32 nContexts) const
{
	// The brushes that don't belong to any other context
	return nContexts ? false : true;
}

bool CBrushContext_Default::SetupBrush(CEditBrush* pBrush) const
{
	return false;
}
