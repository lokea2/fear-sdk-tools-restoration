#include "bdefs.h"
#include "detectors.h"
#include "deditinternal.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
//-------------------------------------HELPERS----------------------------------------------
bool GetBoolProp(CPropList* pList, const char* pPropName, bool bDefault = false)
{
	ASSERT(pList);

	CBaseProp* pProp = pList->GetProp(pPropName);

	if((pProp == NULL) || (pProp->GetType() != LT_PT_BOOL))
		return bDefault;

	return ((CBoolProp*)pProp)->m_Value ? true : false;
}

CReal GetRealProp(CPropList* pList, const char* pPropName, CReal fDefault = 0.0f)
{
	ASSERT(pList);

	CBaseProp* pProp = pList->GetProp(pPropName);

	if(pProp == NULL)
		return fDefault;

	if((pProp->GetType() == LT_PT_REAL) || (pProp->GetType() == LT_PT_LONGINT))
		return ((CRealProp*)pProp)->m_Value;

	//not a valid type
	return fDefault;
}

LTVector GetVectorProp(CPropList* pList, const char* pPropName, LTVector vDefault = LTVector(0, 0, 0))
{
	ASSERT(pList);

	CBaseProp* pProp = pList->GetProp(pPropName);

	if(pProp == NULL)
		return vDefault;

	if(pProp->GetType() == LT_PT_VECTOR)
		return ((CVectorProp*)pProp)->m_Vector;

	//not a valid type
	return vDefault;
}

const char* GetStringProp(CPropList* pList, const char* pPropName, const char* pszDefault = "")
{
	ASSERT(pList);

	CBaseProp* pProp = pList->GetProp(pPropName);

	if((pProp == NULL) || (pProp->GetType() != LT_PT_STRING))
		return pszDefault;

	return ((CStringProp*)pProp)->m_String;
}

enum EBrushType
{
	eBrush_Normal,
	eBrush_SkyPortal,
	eBrush_RenderOnly,
	eBrush_Blocker,
	eBrush_NonSolid,
	eBrush_ParticleBlocker,
	eBrush_Sector,
	eBrush_SemiExtrudeSector,
	eBrush_ExtrudeSector,
	eBrush_AINavMeshCarver,
	eBrush_ShadowMaker
};

static EBrushType GetBrushType(CEditBrush* pBrush)
{
	const EBrushType keDefBrushType = eBrush_Normal;

	//find the lighting string
	CBaseProp* pProp = pBrush->m_PropList.GetProp("Type");

	if(!pProp)
		return keDefBrushType;

	if(pProp->GetType() != LT_PT_STRING)
		return keDefBrushType;

	const char* pszStr = ((CStringProp*)pProp)->m_String;

	//convert the string
	if(LTStrIEquals(pszStr, "Normal"))
		return eBrush_Normal;
	else if(LTStrIEquals(pszStr, "SkyPortal"))
		return eBrush_SkyPortal;
	else if(LTStrIEquals(pszStr, "RenderOnly"))
		return eBrush_RenderOnly;
	else if(LTStrIEquals(pszStr, "Blocker"))
		return eBrush_Blocker;
	else if(LTStrIEquals(pszStr, "NonSolid"))
		return eBrush_NonSolid;
	else if(LTStrIEquals(pszStr, "ParticleBlocker"))
		return eBrush_ParticleBlocker;
	else if(LTStrIEquals(pszStr, "Sector"))
		return eBrush_Sector;
	else if(LTStrIEquals(pszStr, "SemiExtrudeSector"))
		return eBrush_SemiExtrudeSector;
	else if(LTStrIEquals(pszStr, "ExtrudeSector"))
		return eBrush_ExtrudeSector;
	else if(LTStrIEquals(pszStr, "AINavMeshCarver"))
		return eBrush_AINavMeshCarver;
	else if(LTStrIEquals(pszStr, "ShadowMaker"))
		return eBrush_ShadowMaker;

	return keDefBrushType;
}

//----------------------------------CONCAVE POLY DETECTOR----------------------------------
CConcavePolyDetector::CConcavePolyDetector()	: 
	CErrorDetector("Detects concave polygons in a scene")	
{
	m_bNotifyPoly  = true;
}

bool CConcavePolyDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	if(pPoly->IsConcave())
	{
		AddNewError("Concave Poly", ERRORSEV_CRITICAL, pReportNode,
					"This brush was found to have concave polygons. This means that the poly has an indentation. To resolve this issue, it should be split so that all points lie on each side of the polygon\'s forming planes.");
		return false;
	}
	return true;
}

//----------------------------------NONPLANAR DETECTOR----------------------------------
CNonplanarDetector::CNonplanarDetector()	: 
	CErrorDetector("Detects non-planar polygons in a scene")	
{
	m_bNotifyPoly  = true;
}

bool CNonplanarDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	if(!pPoly->IsCoplanar())
	{
		AddNewError("Non-Planar Poly", ERRORSEV_CRITICAL, pReportNode,
					"This brush was found to have non-planar polygons. This means that the poly does not lie within a single plane. This polygon must either be subdivided into coplanar pieces, or have its vertices moved into the plane");
		return false;
	}
	return true;
}

//----------------------------------POLY EDGE LENGTH----------------------------------
CPolyEdgeLenDetector::CPolyEdgeLenDetector()	: 
	CErrorDetector("Detects polygon edges that are less than one unit long")	
{
	m_bNotifyPoly  = true;
}

bool CPolyEdgeLenDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	uint32 nNumPts = pPoly->NumVerts();

	if(nNumPts < 3)
		return true;

	uint32 nPrevPt = nNumPts - 1;
	for(uint32 nCurrPt = 0; nCurrPt < nNumPts; nPrevPt = nCurrPt, nCurrPt++)
	{
		CReal fLen = (pPoly->m_pBrush->m_Points[pPoly->Index(nPrevPt)] - pPoly->m_pBrush->m_Points[pPoly->Index(nCurrPt)]).Mag();

		if(fLen < 0.1f)
		{
			AddNewError("Invalid Polygon Edge", ERRORSEV_CRITICAL, pReportNode,
						"This brush was found to have a polygon with an edge of only %.2f cm. It is not recommended to have edges this small as they can cause issues to arise at processing time. The edge should either be removed or expanded.",
						fLen);
			return false;
		}
		else if(fLen < 0.2f)
		{
			AddNewError("Short Polygon Edge", ERRORSEV_LOW, pReportNode,
						"This brush was found to have a polygon with an edge of only %.2f cm. It is not recommended to have edges this small as they can cause issues to arise at processing time. The edge should either be removed or expanded.",
						fLen);
			return false;
		}
	}

	return true;
}

//----------------------------------POINTS OFF GRID DETECTOR----------------------------------
CPointsOffGridDetector::CPointsOffGridDetector()	: 
	CErrorDetector("Detects brushes that have vertices that do not lie on the grid")	
{
	m_bNotifyBrush = true;
}

void CPointsOffGridDetector::OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode)
{
	for(uint32 nCurrPt = 0; nCurrPt < pBrush->m_Points.GetSize(); nCurrPt++)
	{
		//see how far away this point is from a grid version
		LTVector vPt = pBrush->m_Points[nCurrPt];
		vPt.x = fabs(vPt.x);
		vPt.y = fabs(vPt.y);
		vPt.z = fabs(vPt.z);
		LTVector vDist(vPt.x - (int)(vPt.x + 0.5f), vPt.y - (int)(vPt.y + 0.5f), vPt.z - (int)(vPt.z + 0.5f));

		if(vDist.MagSqr() > 0.01)
		{
			AddNewError("Points Off Grid", ERRORSEV_LOW, pReportNode,
						"This brush was found to have points off of the grid. This can cause issues such as polygons dropping off during processing, nonplanar surfaces, concavity and other errors. It is recommended that all points on this brush be moved onto the grid.");
			//don't want to add this brush over and over, so bail
			return;
		}
	}
}

//----------------------------------REDUNDANT POINTS DETECTOR----------------------------------
CRedundantPointsDetector::CRedundantPointsDetector()	: 
	CErrorDetector("Detects brushes that have redundant points")	
{
	m_bNotifyBrush = true;
}

void CRedundantPointsDetector::OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode)
{
	//points that are closer than this are the same
	static const float kfPointDist = 0.1f;

	for(uint32 nCurrPt = 0; nCurrPt < pBrush->m_Points.GetSize(); nCurrPt++)
	{
		//compare this to all the other points
		for(uint32 nTestPt = 0; nTestPt < pBrush->m_Points.GetSize(); nTestPt++)
		{
			//don't test against the same one
			if(nTestPt == nCurrPt)
				continue;

			//see if it is the same point
			if((pBrush->m_Points[nTestPt] - pBrush->m_Points[nCurrPt]).MagSqr() < (kfPointDist * kfPointDist))
			{
				AddNewError("Redundant Points", ERRORSEV_HIGH, pReportNode,
						"This brush was found to have multiple points in the same position (within %.3f cm). This could be caused potentially by a very short polygon edge or by bad brush construction. It is recommended that this brush be recreated.",
						kfPointDist);
				return;
			}
		}
	}
}

//----------------------------------SMALL POLY SIZE----------------------------------
CSmallPolySizeDetector::CSmallPolySizeDetector()	: 
	CErrorDetector("Detects polygons with an area less than 4 square units")	
{
	m_bNotifyPoly  = true;
}

bool CSmallPolySizeDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	CReal fArea = pPoly->GetSurfaceArea();

	if(fArea < 0.01f)
	{
		AddNewError("Invalid Poly Size", ERRORSEV_CRITICAL, pReportNode,
					"This brush was found to have a polygon with surface area of only %.2f cm^2. Small polygons can often be corrupted during processing time and cause issues in levels with regards to physics. Typically this can be caused by polygons that have all of their vertices in a straight line or an invalid edge.",
					fArea);
	}
	else if(fArea < 0.5f)
	{
		AddNewError("Small Poly Size", ERRORSEV_LOW, pReportNode,
					"This brush was found to have a polygon with surface area of only %.2f cm^2. Small polygons can often be corrupted during processing time and cause issues in levels with regards to physics. It is recommended that this polygon be removed or enlarged.",
					fArea);
	}

	return true;
}

//----------------------------------INVALID POLY COUNT DETECTOR----------------------------------
CInvalidPolyCountDetector::CInvalidPolyCountDetector()	: 
	CErrorDetector("Detects brushes that have an invalid number of polygons associated with it")	
{
	m_bNotifyBrush = true;
}

void CInvalidPolyCountDetector::OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode)
{
	uint32 nNumPolies = pBrush->m_Polies.GetSize();

	//the number of polygons should be at least 1
	if(nNumPolies == 0)
	{
		AddNewError("Invalid Poly Count", ERRORSEV_CRITICAL, pReportNode,
					"This brush was found to have no polygons. The number of polygons must be at least 1.");
	}
}

//---------------------------OBJECTS OUTSIDE LEVEL DETECTOR------------------------------
CObjectsOutsideLevelDetector::CObjectsOutsideLevelDetector()	: 
	CErrorDetector("Detects objects that are outside of the level\'s bounding box. (ignores static sunlight and outside definition objects)")	
{
}


bool CObjectsOutsideLevelDetector::InternalBuildErrorList(CRegionDoc* pDoc)
{
	m_vBoxMin.Init((CReal)MAX_CREAL, (CReal)MAX_CREAL, (CReal)MAX_CREAL);
	m_vBoxMax = -m_vBoxMin;

	//first build the bounding box
	m_bNotifyBrush	= true;
	m_bNotifyObject = false;
	if(CErrorDetector::InternalBuildErrorList(pDoc) == false)
		return false;

	//now do the checking for outside objects
	m_bNotifyBrush	= false;
	m_bNotifyObject = true;
	return CErrorDetector::InternalBuildErrorList(pDoc);
}

void CObjectsOutsideLevelDetector::OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode)
{
	//adjust the bounding box to encompass all brush points
	for(uint32 nCurrPt = 0; nCurrPt < pBrush->m_Points.GetSize(); nCurrPt++)
	{
		m_vBoxMin.Min(pBrush->m_Points[nCurrPt]);
		m_vBoxMax.Max(pBrush->m_Points[nCurrPt]);
	}	
}

void CObjectsOutsideLevelDetector::OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode)
{
	//see if this object is within the level bounding box
	LTVector vPos = pObj->GetPos();

	if(	(vPos.x < m_vBoxMin.x) || (vPos.x > m_vBoxMax.x) ||
		(vPos.y < m_vBoxMin.y) || (vPos.y > m_vBoxMax.y) ||
		(vPos.z < m_vBoxMin.z) || (vPos.z > m_vBoxMax.z))
	{
		//outside the level
		AddNewError("Object Outside World", ERRORSEV_MEDIUM, pReportNode,
					"This object was detected as being outside of the world\'s bounding box. This object should be moved into the world unless it is used only for the purpose of specifying level properties.");
	}
}

//----------------------------------MULTIPLE SKY CAMERAS DETECTOR--------------------------------
CMultipleSkyCamerasDetector::CMultipleSkyCamerasDetector() :
	CErrorDetector("Detects if there are multiple sky objects in the level with sky dims")
{
	m_bNotifyObject = true;
}

bool CMultipleSkyCamerasDetector::InternalBuildErrorList(CRegionDoc* pDoc)
{
	m_bHitSkyCamera = false;
	return CErrorDetector::InternalBuildErrorList(pDoc);
}

void CMultipleSkyCamerasDetector::OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode)
{
	if(LTStrICmp(pObj->GetClassName(), "SkyCamera") == 0)
	{
		if(m_bHitSkyCamera)
		{
			AddNewError("Multiple Sky Cameras Set", ERRORSEV_MEDIUM, pReportNode,
				"This is an additional sky camera object. Only one sky camera is allowed per level, and this can cause other sky cameras to be ignored.");
		}
		m_bHitSkyCamera = true;
	}
}

//----------------------------------DUPLICATE OBJECT NAME DETECTOR--------------------------------
CDuplicateObjectNameDetector::CDuplicateObjectNameDetector() :
	CErrorDetector("Detects if there are objects that share the same name")
{
}

bool CDuplicateObjectNameDetector::InternalBuildErrorList(CRegionDoc* pDoc)
{
	//we need to run through all objects
	CEditRegion* pRegion = pDoc->GetRegion();

	for(uint32 nCurrObj = 0; nCurrObj < pRegion->m_Objects.GetSize(); nCurrObj++)
	{
		const char* pszName = pRegion->m_Objects[nCurrObj]->GetName();

		for(uint32 nTestObj = nCurrObj + 1; nTestObj < pRegion->m_Objects.GetSize(); nTestObj++)
		{
			if(LTStrICmp(pszName, pRegion->m_Objects[nTestObj]->GetName()) == 0)
			{
				//we have a duplicate
				AddNewError("Duplicate Object Name", ERRORSEV_MEDIUM, pRegion->m_Objects[nTestObj],
					"This object has the exact same name (%s) as another object in the level. This can cause issues with game code as well as the engine. The name should be modified in order to ensure that it is unique. Note that object names are case insensitive.",
					pszName);
			}
		}
	}

	return true;
}

//----------------------------------POLIES MISSING MATERIAL DETECTOR--------------------------------
CPoliesMissingMaterialDetector::CPoliesMissingMaterialDetector() :
	CErrorDetector("Detects polygons that do not have a material associated with them")
{
	m_bNotifyPoly = true;
}

//determines if the polygons of the brush are rendered in the game, and so need a material
static bool IsRenderedBrush(EBrushType eType)
{
	switch(eType)
	{
	case eBrush_Normal:
	case eBrush_RenderOnly:
	case eBrush_NonSolid:
		return true;
	}

	return false;
}

bool CPoliesMissingMaterialDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	if((pPoly->m_pMaterial == NULL) && IsRenderedBrush(GetBrushType(pBrush)))
	{
		AddNewError("Poly Missing Material", ERRORSEV_MEDIUM, pReportNode,
					"This brush contains a polygon that does not have a material associated with it.");
		return false;
	}
	return true;
}

//----------------------------------MISSING MATERIALS DETECTOR--------------------------------
CMissingMaterialsDetector::CMissingMaterialsDetector() :
	CErrorDetector("Detects polygons that have references to materials that do not exist on disk")
{
	m_bNotifyPoly = true;
}

bool CMissingMaterialsDetector::OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode)
{
	if(pPoly->m_pMaterial && (pPoly->m_pMaterialFile == NULL) && IsRenderedBrush(GetBrushType(pBrush)))
	{
		AddNewError("Missing Material", ERRORSEV_MEDIUM, pReportNode,
					"This brush contains a polygon that refers to a material '%s' that cannot be found. Often this is caused by moving a material around in the directory structure, or by deleting materials. This polygon should have a material associated with it or it could result in several rendering issues.",
					pPoly->m_pMaterial);
		return false;
	}
	return true;
}

//----------------------------------INVALID STRING VALUE DETECTOR--------------------------------
CInvalidStringValueDetector::CInvalidStringValueDetector() :
	CErrorDetector("Detects properties that have a value in a drop down selection that are no longer specified by the object")
{
	m_bNotifyBrush	= true;
	m_bNotifyObject = true;
}

void CInvalidStringValueDetector::OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode)
{
	CheckProperties(pBrush, pReportNode);
}

void CInvalidStringValueDetector::OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode)
{
	CheckProperties(pObj, pReportNode);
}

void CInvalidStringValueDetector::CheckProperties(CWorldNode* pNode, CWorldNode* pReportNode)
{
	CPropList* pPropList = pNode->GetPropertyList();

	for(uint32 nCurrProp = 0; nCurrProp < pPropList->GetSize(); nCurrProp++)
	{
		CBaseProp* pProp = pPropList->GetAt(nCurrProp);

		//we can only check the properties that have a static list of strings
		if(!pProp || !pProp->m_pPropDef)
			continue;

		const DEditInternal* pStrings = pProp->m_pPropDef->m_pDEditInternal;

		if(!pStrings)
			continue;

		if((pProp->GetType() != LT_PT_STRING) || !(pProp->m_PropFlags & PF_STATICLIST))
			continue;

		const char* pszValue = ((CStringProp*)pProp)->m_String;

		bool bFound = false;
		for(uint32 nCurrString = 0; nCurrString < pStrings->m_cStrings; nCurrString++)
		{
			if(LTStrIEquals(pszValue, pStrings->m_aszStrings[nCurrString]))
			{
				bFound = true;
				break;
			}
		}

		if(!bFound)
		{
			AddNewError("Invalid String Value", ERRORSEV_HIGH, pReportNode,
						"This object has the property %s set to an invalid value of %s. Please check this object and change the property to a valid value",
						pProp->GetName(), ((CStringProp*)pProp)->m_String);
		}
	}
}

//----------------------------------INVALID OBJECT CLASS DETECTOR--------------------------------
CInvalidObjectClassDetector::CInvalidObjectClassDetector() :
	CErrorDetector("Detects if there are any objects in the level with an invalid class")
{
	m_bNotifyObject = true;
}

void CInvalidObjectClassDetector::OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode)
{
	if(GetProject()->FindClassDef(pObj->GetClassName()) == NULL)
	{
		AddNewError("Invalid Object Class", ERRORSEV_HIGH, pReportNode,
					"This object has the class '%s' associated with it that cannot be found. Please verify that this class has been removed, and if so, remove these objects from the level.",
					pObj->GetClassName());
	}
}

//----------------------------------CONFLICTING RENDER TARGET DETECTOR---------------------------
CConflictingRenderTargetDetector::CConflictingRenderTargetDetector() :
	CErrorDetector("Detects if there are multiple render targets referring to the same material parameter")
{
	m_bNotifyObject = true;
}

bool CConflictingRenderTargetDetector::InternalBuildErrorList(CRegionDoc* pDoc)
{
	bool bResult = CErrorDetector::InternalBuildErrorList(pDoc);

	//we don't need the list any more
	m_RenderTargets.clear();

	return bResult;
}

void CConflictingRenderTargetDetector::OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode)
{
	if(LTStrICmp(pObj->GetClassName(), "RenderTarget") != 0)
		return;

	const char* pszMaterial  = GetStringProp(&pObj->m_PropList, "Material");
	const char* pszParameter = GetStringProp(&pObj->m_PropList, "Parameter");

	//see if there is another render target that is used for the same parameter
	for(TRenderTargetList::const_iterator it = m_RenderTargets.begin(); it != m_RenderTargets.end(); it++)
	{
		if((LTStrICmp(pszMaterial, it->m_szMaterial) == 0) && (LTStrICmp(pszParameter, it->m_szParameter) == 0))
		{
			AddNewError("Conflicting Render Target", ERRORSEV_CRITICAL, pReportNode,
						"This object is a render target that is referring to the same material (%s) and parameter (%s) as another render target in the level. This means that both render targets will try to render when this material is visible resulting in very poor performance and incorrect results",
						pszMaterial, pszParameter);
			return;
		}
	}

	//add this render target
	SRenderTarget Target;
	LTStrCpy(Target.m_szMaterial, pszMaterial, LTARRAYSIZE(Target.m_szMaterial));
	LTStrCpy(Target.m_szParameter, pszParameter, LTARRAYSIZE(Target.m_szParameter));
	m_RenderTargets.push_back(Target);
}
