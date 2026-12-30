
#include "bdefs.h"
#include "drawbase.h"
#include "regiondoc.h"
#include "regionview.h"
#include "edithelpers.h"
#include "projectbar.h"
#include "geomroutines.h"
#include "ltbeziercurve.h"
#include "optionsmodels.h"
#include "optionsprefabs.h"
#include "texture.h"
#include "deditmaterialinstancemgr.h"
#include "brushcontextmgr.h"
#include "ltrotation.h"
#include "lttransform.h"

// Reads a property, the default is returned if there is none (implemented in prophelpers.cpp)
extern float GetRealProp(CPropList* pList, const char* pszName, float fDefault);

#define NORMAL_LINE_LENGTH		15

//Rendering flags, used to control how the scene is drawn

//control how brushes should be rendered
#define RENDERFLAG_BRUSHNOFILL			0x0001
#define RENDERFLAG_BRUSHNOWIREFRAME		0x0002
#define RENDERFLAG_BRUSHONLYSELECTED	0x0004
#define RENDERFLAG_BRUSHNOTSELECTED		0x0008

//only the brushes that belong to the active contexts
#define RENDERFLAG_BRUSHCONTEXTS		0x0010

//control how objects are rendered
#define RENDERFLAG_OBJECTNOBASE			0x0100
#define RENDERFLAG_OBJECTNOEXTRA		0x0200

//the brushes of the sectors and of the streaming regions
#define RENDERFLAG_NOVOLUMEBRUSH		0x1000
#define RENDERFLAG_ONLYVOLUMEBRUSH		0x2000

//disable certain types of objects
#define RENDERFLAG_NOOBJECT				0x4000
#define RENDERFLAG_NOPREFABREF			0x8000
#define RENDERFLAG_NOPHYSICS			0x10000

// The most objects with the same name that a line is drawn to
#define MAX_OBJECTLINK_OBJECTS		64

//the most points of a polygon
#define MAX_POLY_VERTS				128


// Used while drawing paths.
class PathInfo
{
public:
	CBaseEditObj	*m_pObj;
	DVector			m_ObjPos;
	DVector			m_PrevTangent;
	DVector			m_NextTangent;
};

//structure to hold decal specific information, so that it can be bundled up nicely
//for passing to the decal rendering
class CDecalInfo
{
public:

	LTVector		m_vForward;

	//the corner of the texture, and how it changes along the decal
	LTVector		m_vPos;
	LTVector		m_vTexU;
	LTVector		m_vTexV;

	DFileIdent*		m_pTexture;

	CBoundingSphere	m_BSphere;
	LTPlane			m_Frustum[6];
};






// ------------------------------------------------------------------------------------ //
// Helpers.
// ------------------------------------------------------------------------------------ //

inline void DrawBase::SetPolyVerts(LTVector *pVerts, 
	const LTVector &v1, const LTVector &v2, const LTVector &v3, const LTVector &v4, LTVector &normal)
{
	pVerts[0] = v1;
	pVerts[1] = v2;
	pVerts[2] = v3;
	pVerts[3] = v4;

	normal = (v2-v1).Cross(v3-v1);
	normal.Normalize();
}




//A templatized clipping function that will take a series of points, and a plane,
//and will clip the polygon to the part that is in front of the plane. Will
//return false if no part is in front of the plane. The new vertices will
//be in the list, with the new start and end point inidices filled out
template<class T>
bool ClipPolyToPlaneTemplate(LTPlane *pPlane, T *pPoints, WORD &pointStart, WORD &pointEnd)	
{
	uint32	i, nInputPoints, nOutside;
	uint32	iStart, iEnd;
	CReal	pointDots[100], *pPointDot;
	T		*pInput, *pOutput, *pCurPoint;
	bool	inCodes[100];
	bool	*pCurInCode;
	CReal	t;
	uint8	rParts[3], gParts[3], bParts[3];
	// Find out where all the points are.
	nOutside = pointStart;
	pCurInCode = inCodes;
	pPointDot = pointDots;
	pCurPoint = pPoints + pointStart;
	for( i=pointStart; i < pointEnd; i++ )
	{
		*pPointDot = (pPlane->m_Normal).Dot(pCurPoint->m_Vec) - pPlane->m_Dist;
		if( *pPointDot > 0.0f )
		{
			*pCurInCode++ = true;
		}
		else
		{
			*pCurInCode++ = false;
			nOutside++;
		}
		++pPointDot;
		++pCurPoint;
	}
	// Trivial accept or reject.
	if( nOutside == pointEnd )
		return false;
	else if( nOutside == pointStart )
		return true;
	// Clip...
	pInput	= &pPoints[pointStart];
	pOutput = &pPoints[pointEnd];
	nInputPoints = pointEnd - pointStart;
	iStart = nInputPoints - 1;
	for( iEnd=0; iEnd < nInputPoints; iEnd++ )
	{
		if( inCodes[iStart] )
			*pOutput++ = pInput[iStart];
		if( inCodes[iStart] != inCodes[iEnd] )
		{
			T &v1 = pInput[iStart];	
			T &v2 = pInput[iEnd];	
			t = -pointDots[iStart] / (pointDots[iEnd] - pointDots[iStart]);
			pOutput->m_Vec.x = v1.m_Vec.x + ((v2.m_Vec.x - v1.m_Vec.x) * t);
			pOutput->m_Vec.y = v1.m_Vec.y + ((v2.m_Vec.y - v1.m_Vec.y) * t);
			pOutput->m_Vec.z = v1.m_Vec.z + ((v2.m_Vec.z - v1.m_Vec.z) * t);
			T::ClipExtra(&v1, &v2, pOutput, t);	
			pOutput++;
		}
		iStart = iEnd;
	}
	pointStart	= pointEnd;
	pointEnd	= pOutput - pPoints;
	ASSERT( (pointEnd - pointStart) >= 3 );

	return true;
}





// ------------------------------------------------------------------------------------ //
// DrawBase.
// ------------------------------------------------------------------------------------ //

DrawBase::DrawBase(CRegionView *pView)
{
	m_nCookie			= (uint16)-1;
	m_pView				= pView;
	m_pViewDef			= NULL;
	m_pDisplayOptions	= NULL;
}


//determines the flags that depend on the settings of the view
uint32 DrawBase::GetViewRenderFlags()
{
	uint32 nFlags = 0;

	if(!m_pView->IsShowObjects())
		nFlags |= RENDERFLAG_NOOBJECT;

	if(!m_pView->IsShowPhysics())
		nFlags |= RENDERFLAG_NOPHYSICS;

	if(!m_pView->IsPerspectiveViewType() || (m_pView->GetShadeMode() == SM_WIREFRAME))
		nFlags |= RENDERFLAG_BRUSHNOFILL;

	if(m_pDisplayOptions->IsRenderBrushContexts())
		nFlags |= RENDERFLAG_BRUSHCONTEXTS;

	return nFlags;
}


void DrawBase::Draw()
{
	//cache our display options
	m_pDisplayOptions = GetApp()->GetOptions().GetDisplayOptions();

	SetZMode(m_pView->IsPerspectiveViewType() ? eZMode_ReadWrite : eZMode_None);

	// Draw the edit plane.
	if(m_pView->IsShowGrid())
	{
		DrawEditGrid(&m_pView->EditGrid());
	}

	//setup the flags for rendering the world....This needs to be handled differently
	//depending on if lines are Z buffered or not
	if(m_pView->IsPerspectiveViewType())
	{
		if(m_pDisplayOptions->IsZBufferLines())
		{
			//lines are Z buffered, we can render however we want.
			m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_NOVOLUMEBRUSH;

			// Draw the contents of the node tree
			DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);

			// Draw all the decals
			DrawDecals();

			// the volumes are transparent, so they must come last
			m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_ONLYVOLUMEBRUSH | RENDERFLAG_NOOBJECT;
			DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);

			//draw the selection box
			if( (m_pView->GetEditMode() == BRUSH_EDITMODE || m_pView->GetEditMode() == OBJECT_EDITMODE) && (m_pView->GetRegion()->GetNumSelections() > 0) )
			{
				DrawSelectedBrushBox();
			}
		}
		else
		{
			//we don't have the luxury of Z buffered lines, so first we need to draw all of the
			//solids...
			m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_BRUSHNOWIREFRAME | RENDERFLAG_OBJECTNOEXTRA | RENDERFLAG_NOVOLUMEBRUSH;
			DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);

			// Draw the decals
			DrawDecals();

			if( (m_pView->GetEditMode() == BRUSH_EDITMODE || m_pView->GetEditMode() == OBJECT_EDITMODE) && (m_pView->GetRegion()->GetNumSelections() > 0) )
			{
				DrawSelectedBrushBox();
			}

			//now that solid stuff has been rendered, render the wireframes
			m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_BRUSHNOFILL | RENDERFLAG_OBJECTNOBASE;
			DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);
		}
	}
	else
	{
		//we are in ortho view.... we can make some optimizations on this
		
		//draw the normal world brushes
		m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_BRUSHNOTSELECTED | RENDERFLAG_OBJECTNOEXTRA;
		DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);

		if( (m_pView->GetEditMode() == BRUSH_EDITMODE || m_pView->GetEditMode() == OBJECT_EDITMODE) && (m_pView->GetRegion()->GetNumSelections() > 0) )
		{
			DrawSelectedBrushBox();
		}
	
		//now draw all the selections and object extras so that they lie on top
		m_nRenderFlags = GetViewRenderFlags() | RENDERFLAG_BRUSHONLYSELECTED | RENDERFLAG_OBJECTNOBASE;
		DrawNode(m_pView->GetRegion()->GetRootNode(), NULL);
	}

	DrawDrawingPoly();
	DrawPaths();
	DrawSelections();

	// Show marker crosshair...
	if( m_pView->IsShowMarker() )
		DrawMarker();

	DrawOrigin();	

	// Draw the handles of the selected brush or object if we are in brush mode or object mode
	if ((m_pView->GetEditMode() == BRUSH_EDITMODE || m_pView->GetEditMode() == OBJECT_EDITMODE) && !m_pView->IsPerspectiveViewType())
	{
		DrawHandles();
	}
}


void DrawBase::TransformAndDrawVert(CVector &pos, DWORD borderColor, DWORD fillColor, int nSize)
{
	CVector newPos;

	m_pView->m_Transform.Apply(pos, newPos);
	if(m_pView->InsideFrustum(newPos))
	{
		m_pViewDef->ProjectPt(newPos, newPos);
		DrawVert(newPos, borderColor, fillColor, nSize);
	}
}


BOOL DrawBase::DrawEditGrid(CEditGrid *pGrid)
{
	CReal majorGridSpacing, scale, widthScale, heightScale;
	uint32 nGridSpacing, nMajorGridSpacing;
	uint32 i, count, spacing;
	DVector curPos, endPos, curPosAdd;
	uint32 dwMinorLineColor, dwMajorLineColor;

	if( pGrid->m_DrawSize == 0 )
		return TRUE;

	nGridSpacing = m_pView->GetGridSpacing();
	nMajorGridSpacing = LTMAX(m_pView->GetMajorGridSpacing(), nGridSpacing);

	// adjust grid spacing so it isn't drawn too small
	scale = m_pView->ViewDef()->m_Magnify * (CReal)nGridSpacing;
	while ( scale < 3 )
	{
		uint32 nNextSpacing = m_pView->GetNextGridSpacing(nGridSpacing, true);
		if(nNextSpacing == nGridSpacing)
			return TRUE;

		nGridSpacing = nNextSpacing;
		scale = m_pView->ViewDef()->m_Magnify * (CReal)nGridSpacing;
	}

	if ( m_pView->IsParallelViewType() )
	{	// width and height of view ajusted for zoom factor
		widthScale = m_pView->m_ViewDefInfo.m_fProjectHalfWidth / m_pView->m_pViewDef->m_Magnify;
		heightScale = m_pView->m_ViewDefInfo.m_fProjectHalfHeight / m_pView->m_pViewDef->m_Magnify;
	}
	else
	{	// width and height of grid piece to draw
		widthScale = heightScale = pGrid->m_DrawSize;
	}

	// make them multiples of grid, and make sure they'll go to/past the screen edges
	majorGridSpacing = (CReal)nMajorGridSpacing;
	widthScale = majorGridSpacing * ceilf(1 + widthScale/majorGridSpacing);
	heightScale = majorGridSpacing * ceilf(1 + heightScale/majorGridSpacing);

	spacing = ( nGridSpacing >= nMajorGridSpacing ) ? 1 : nMajorGridSpacing / nGridSpacing;
	
	// X axis lines.
	curPos = m_pView->Nav().Pos();
	// snap position of view to major grid and kill 3rd dimension
	for ( i=0; i<3; i++ )
	{	curPos[i] = majorGridSpacing * floorf(curPos[i]/majorGridSpacing);
		if ( pGrid->Forward()[i] != 0 )
			curPos[i] = 0;
	}
	curPos = curPos - pGrid->Right()*widthScale + pGrid->Up()*heightScale;
	endPos = curPos	+ pGrid->Right()*(2.0f*widthScale);
	curPosAdd = -pGrid->Up() * (CReal)nGridSpacing;

	dwMinorLineColor = GetDisplayColorD3D(COptionsDisplay::kColorMinorGrid);
	dwMajorLineColor = GetDisplayColorD3D(COptionsDisplay::kColorMajorGrid);

	count = 2*(uint32)heightScale / nGridSpacing + 1;
	for( i=0; i < count; i++ )
	{
		if( (i % spacing) != 0)
		{	
			DrawLine(curPos, endPos, dwMinorLineColor);
		}
		else
		{	
			DrawLine(curPos, endPos, dwMajorLineColor);
		}

		curPos += curPosAdd;
		endPos += curPosAdd;
	}

	// Y axis lines.
	curPos = m_pView->Nav().Pos();
	// snap position of view to grid
	for ( i=0; i<3; i++ )
	{	curPos[i] = majorGridSpacing * floorf(curPos[i]/majorGridSpacing);
		if ( pGrid->Forward()[i] != 0 )
			curPos[i] = 0;
	}
	curPos = curPos - pGrid->Right()*(widthScale) + pGrid->Up()*(heightScale);
	endPos = curPos - pGrid->Up()*(2.0f*heightScale);
	curPosAdd = pGrid->Right() * (CReal)nGridSpacing;
	
	count = 2*(uint32)widthScale / nGridSpacing + 1;
	for( i=0; i < count; i++ )
	{
		if( (i % spacing) != 0 )
		{	
			DrawLine(curPos, endPos, dwMinorLineColor);
		}
		else
		{	
			DrawLine(curPos, endPos, dwMajorLineColor);
		}

		curPos += curPosAdd;
		endPos += curPosAdd;
	}

	return TRUE;
}







void DrawBase::DrawPolyLines(CEditPoly *pPoly, uint32 lineColor)
{
	CEditVert *pVerts = pPoly->m_pBrush->m_Points.GetArray();

	if(pPoly->NumVerts() >= 2)
	{
		uint32* pStart = pPoly->m_Indices.GetArray();
		uint32* pEnd = pStart + pPoly->NumVerts();

		uint32* pPrevIndex = pEnd - 1;

		uint32 minIndex, maxIndex;
		CPointConnections* pPos;
		
		for(uint32* pIndex = pStart; pIndex < pEnd; pPrevIndex = pIndex, pIndex++)
		{
			if(*pPrevIndex < *pIndex)
			{
				minIndex = *pPrevIndex;
				maxIndex = *pIndex;
			}
			else
			{
				minIndex = *pIndex;
				maxIndex = *pPrevIndex;
			}
			ASSERT(m_PointToPoint.GetSize() > minIndex);
			pPos	= &m_PointToPoint[minIndex];

			//determine if we have already rendered this line, and if not, update our connection map
			bool bRenderLine = true;

			CLineConnection* pEndConn = pPos->m_Connections + CPointConnections::MAX_VERT_CONNECTIONS;
			for(CLineConnection* pConn = pPos->m_Connections; pConn < pEndConn; pConn++)
			{
				if(pConn->m_nCookie != m_nCookie)
				{
					//store it...
					pConn->m_nCookie = m_nCookie;
					pConn->m_nConnectTo = maxIndex;

					break;
				}

				if(pConn->m_nConnectTo == maxIndex)
				{
					bRenderLine = false;
					break;
				}
			}

			if(bRenderLine)
			{
				//we still need to render this line, so lets do so
				DrawLine(pVerts[minIndex], pVerts[maxIndex], lineColor);
			}
		}
	}
}

bool DrawBase::ClipPolyToPlane(LTPlane *pPlane, TLVertex *pPoints, WORD &pointStart, WORD &pointEnd)
{
	return ClipPolyToPlaneTemplate(pPlane, pPoints, pointStart, pointEnd);
}
uint16 DrawBase::InitPointToPointMap(uint32 nPoints)
{
	if(m_PointToPoint.GetSize() < nPoints)
	{
		m_PointToPoint.SetSize(nPoints);
	}

	//clear out the cookie when it wraps. This prevents possible errors when you have a HUGE brush that
	//happens to be rendered 65k brushes apart...
	if(m_nCookie == (uint16)-1)
	{
		memset(m_PointToPoint.GetArray(), 0xFFFFFFFF, m_PointToPoint.GetSize() * sizeof(CPointConnections));
	}

	return m_nCookie++;
}


void DrawBase::GetBoxPoints(const LTVector &min, const LTVector &max, LTVector *pPoints)
{

	pPoints[0].Init( max.x, max.y, max.z );
	pPoints[1].Init( max.x, max.y, min.z );
	pPoints[2].Init( min.x, max.y, min.z );
	pPoints[3].Init( min.x, max.y, max.z );

	pPoints[4].Init( min.x, min.y, min.z );
	pPoints[5].Init( min.x, min.y, max.z );
	pPoints[6].Init( max.x, min.y, max.z );
	pPoints[7].Init( max.x, min.y, min.z );
}


void DrawBase::DrawFlatPoly(CEditPoly *pPoly, uint32 color)
{
	static LTVector points[MAX_POLY_VERTS];

	uint32 nNumVerts = LTMIN(MAX_POLY_VERTS, (int)pPoly->NumVerts());

	for(uint32 i=0; i < nNumVerts; i++)
	{
		points[i] = pPoly->Pt(i);
	}

	//get the normal
	LTVector vNormal = (points[pPoly->NumVerts() - 1] - points[0]).Cross(points[1] - points[0]);
	vNormal.Normalize();

	DrawFlatPoly2(points, nNumVerts, vNormal, color);
}










































//recursive function that will draw a decal node on a world tree and all the contained
//prefabs
void DrawBase::DrawDecalOnNode(CWorldNode* pNode, CDecalInfo& Info, LTMatrix& TransMat)
{
	if(!pNode)
		return;

	if(pNode->GetType() == Node_Brush)
	{
		CBoundingSphere& Sphere = pNode->AsBrush()->m_BoundingSphere;
		//only the brushes that can be seen in the game
		if(	!pNode->IsFlagSet(NODEFLAG_HIDDEN) &&
			!(pNode->IsFlagSet(NODEFLAG_FROZEN) && m_pDisplayOptions->IsHideFrozenNodes()) &&
			pNode->IsFlagSet(NODEFLAG_RENDERED) &&
			Info.m_BSphere.IntersectsSphere(TransMat * Sphere.GetPos(), Sphere.GetRadius()))
		{
			//our point buffer. Note that this is a static buffer, and this is a recursive
			//function, so the results of this buffer cannot be used across recursive calls.
			//Not an issue with this implementation, but an important thing to note.
			static TLVertex VertBuff[256];

			CEditBrush* pBrush = pNode->AsBrush();

			//the spheres intersect, lets test each polygon
			for(uint32 nCurrPoly = 0; nCurrPoly < pBrush->m_Polies.GetSize(); nCurrPoly++)
			{
				CEditPoly* pPoly = pBrush->m_Polies[nCurrPoly];

				//easy back face cull
				if(pPoly->Normal().Dot(Info.m_vForward) > -0.01f)
					continue;

				//the clipping needs some more vertices
				uint32 nNumVerts = LTMIN(pPoly->NumVerts(), (uint32)250);

				//calculate the extrude amount
				LTVector vExtrude = pPoly->Normal() * 0.5f;

				//now convert this polygon into a vertex buffer
				for(uint32 nCurrVert = 0; nCurrVert < nNumVerts; nCurrVert++)
				{
					LTVector vPt = TransMat * (pPoly->Pt(nCurrVert) + vExtrude);

					VertBuff[nCurrVert].m_Vec = vPt;
					VertBuff[nCurrVert].color = 0xFFFFFFFF;

					VertBuff[nCurrVert].SetTCoordsRaw(	(vPt - Info.m_vPos).Dot(Info.m_vTexU),
														(vPt - Info.m_vPos).Dot(Info.m_vTexV));
				}

				//clip the polygon to our frustum
				WORD nVertStart = 0;
				WORD nVertEnd	  = nNumVerts;
				for(uint32 nCurrPlane = 0; nCurrPlane < 6; nCurrPlane++)
				{
					if(!ClipPolyToPlane(&Info.m_Frustum[nCurrPlane], VertBuff, nVertStart, nVertEnd))
					{
						nVertEnd = nVertStart;
						break;
					}
				}

				if(nVertEnd - nVertStart >= 3)
				{
					//now draw the polygon
					DrawTexturedPoly(&VertBuff[nVertStart], nVertEnd - nVertStart, Info.m_pTexture);
				}
			}
		}
	}
	else if(pNode->GetType() == Node_PrefabRef)
	{
		//this is a prefab, we need to recurse into it's world
		CPrefabRef* pPrefabRef = (CPrefabRef*)pNode;
		CWorldNode* pTree = (CWorldNode*)pPrefabRef->GetPrefabTree();
		if(pTree)
		{
			//create the transform for it...
			LTMatrix mTranslate;
			mTranslate.Identity();
			mTranslate.SetTranslation(pPrefabRef->GetPos());

			LTMatrix mRotation;
			mRotation.Identity();
			gr_SetupMatrixEuler(pNode->GetOr(), mRotation.m);

			LTMatrix mNewTrans = TransMat * mTranslate * mRotation;
			DrawDecalOnNode(pTree, Info, mNewTrans);
		}
	}

	//we need to run through the node's children and recurse on them
	GPOS ChildPos = pNode->m_Children;
	while(ChildPos)
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(ChildPos);
		DrawDecalOnNode(pChild, Info, TransMat);
	}
}
//draws a single decal object. Assumes that the passed in node is a decal
void DrawBase::DrawDecal(CWorldNode* pNode)
{
	//we have a decal object, what must be done first is to gather information,
	//create a frustum, find all intersecting brushes, clip polygons to frustum,
	//and render those portions.

	//Gathering info:
	CDecalInfo Info;

	//first get the object space
	LTVector vPos = pNode->GetPos();

	LTMatrix mObjTrans;
	gr_SetupMatrixEuler(pNode->GetOr(), mObjTrans.m);

	LTVector vRight, vUp, vForward;
	mObjTrans.GetBasisVectors(&vRight, &vUp, &vForward);

	//now we need to get the material and frustum of the decal 
	CPropList* pProps = pNode->GetPropertyList();
	CBaseProp* pProp;

	//material
	const char* pszMaterial;
	pProp = pProps->GetProp("Material");
	if((pProp == NULL) || (pProp->GetType() != LT_PT_STRING))
		return;
	pszMaterial = ((CStringProp*)pProp)->GetString();

	//frustum dims
	LTVector vDims;
	pProp = pProps->GetProp("ProjectDims");
	if((pProp == NULL) || (pProp->GetType() != LT_PT_VECTOR))
		return;
	vDims = ((CVectorProp*)pProp)->m_Vector;

	//near clip plane (not required)
	float fNearPlane = 0.0f;
	pProp = pProps->GetProp("NearClip");
	if((pProp != NULL) || (pProp->GetType() == LT_PT_VECTOR))
		fNearPlane = ((CRealProp*)pProp)->m_Value;

	//build a quick bounding sphere for the volume
	LTVector vBSphereCenter = vPos + vForward * ((vDims.z - fNearPlane) / 2.0f + fNearPlane);
	float fBSphereRadius = (vPos + vDims - vBSphereCenter).Mag();

	//the placement of the texture
	char szProp[256];

	LTSNPrintF(szProp, LTARRAYSIZE(szProp), "UOffset%d", GetCurrMapping());
	float fUOffset = GetRealProp(pProps, szProp, 0.0f);

	LTSNPrintF(szProp, LTARRAYSIZE(szProp), "VOffset%d", GetCurrMapping());
	float fVOffset = GetRealProp(pProps, szProp, 0.0f);

	LTSNPrintF(szProp, LTARRAYSIZE(szProp), "URepeats%d", GetCurrMapping());
	float fURepeats = GetRealProp(pProps, szProp, 1.0f);

	LTSNPrintF(szProp, LTARRAYSIZE(szProp), "VRepeats%d", GetCurrMapping());
	float fVRepeats = GetRealProp(pProps, szProp, 1.0f);

	//see if it is visible
	LTVector vTransCenter;
	m_pView->m_Transform.Apply(vBSphereCenter, vTransCenter);
	if(!m_pView->SphereInsideFrustum(vTransCenter, fBSphereRadius))
		return;
	//far plane
	Info.m_Frustum[0].Init(-vForward, vPos + vForward * vDims.z);
	//near plane
	Info.m_Frustum[1].Init(vForward, vPos + vForward * fNearPlane);
	//left
	Info.m_Frustum[2].Init(vRight, vPos - vRight * vDims.x / 2.0f);
	//right
	Info.m_Frustum[3].Init(-vRight, vPos + vRight * vDims.x / 2.0f);
	//top
	Info.m_Frustum[4].Init(-vUp, vPos + vUp * vDims.y / 2.0f);
	//bottom
	Info.m_Frustum[5].Init(vUp, vPos - vUp * vDims.y / 2.0f);
	Info.m_BSphere.Init(vBSphereCenter, fBSphereRadius);
	//get our texture
	CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pszMaterial);
	if(!pMaterial)
		return;
	Info.m_pTexture = pMaterial->GetTexture(GetCurrMapping(), GetCurrTexture());
	Info.m_vForward = vForward;
	Info.m_vPos		= vPos + vRight * vDims.x * (fUOffset / fURepeats - 0.5f) - vUp * vDims.y * (fVOffset / fVRepeats - 0.5f);
	Info.m_vTexU	= vRight / (vDims.x / fURepeats);
	Info.m_vTexV	= -vUp / (vDims.y / fVRepeats);
	//get our region
	CEditRegion* pRegion = m_pView->GetRegion();
	//create an identity matrix to start
	LTMatrix mIdent;
	mIdent.Identity();
	//now recurse on the world so we can draw decals on all brushes and prefabs
	DrawDecalOnNode(pRegion->GetRootNode(), Info, mIdent);
}
//draws all decals in the world based upon the settings specified by the user
void DrawBase::DrawDecals()
{
	//bail if we aren't supposed to render the decals
	if(!GetApp()->GetOptions().GetDisplayOptions()->IsShowSelectedDecals())
		return;
	//bail out if this isn't a perspective view!
	if(m_pView->IsParallelViewType() || (m_pView->GetShadeMode() == SM_WIREFRAME))
		return;
	//get our region
	CEditRegion* pRegion = m_pView->GetRegion();
	//first off, we need to run through the list of selections, and determine if any
	//of them are decals or not
	for(uint32 nCurrSel = 0; nCurrSel < pRegion->GetNumSelections(); nCurrSel++)
	{
		CWorldNode* pNode = pRegion->GetSelection(nCurrSel);
		//ignore if it isn't an object
		if(pNode->GetType() != Node_Object)
			continue;
		//ignore if it isn't of the appropriate class
		if(stricmp(pNode->GetClassName(), "Decal") != 0)
			continue;
		//ok, we have a valid decal object, proceed to render it
		DrawDecal(pNode);
	}
}
void DrawBase::DrawNode(CWorldNode *pNode, CNodeStackInfo *pInfo)
{
	//sanity check
	if(pNode == NULL)
	{
		return;
	}
	switch (pNode->GetType())
	{
		case Node_Null:
			break;
		case Node_Object:
			DrawObject(pNode, pInfo);
			break;
		case Node_Brush:
			DrawBrush(pNode, pInfo);
			break;
		case Node_PrefabRef:
			DrawPrefab(pNode, pInfo);
			break;
	}
	//now draw the node's children
	DrawNodeChildren(pNode, pInfo);
}
void DrawBase::DrawNodeChildren(CWorldNode *pNode, CNodeStackInfo *pInfo)
{
	GPOS iCurChild = pNode->m_Children.GetHeadPosition();
	while (iCurChild)
	{
		DrawNode(pNode->m_Children.GetNext(iCurChild), pInfo);
	}
}
void DrawBase::DrawPolyVerts(CEditPoly *pPoly, uint32 lineColor, uint32 fillColor)
{
	// Draw the vertices.
	for(uint32 i=0; i < pPoly->NumVerts(); i++ )
	{
		LTVector vProjected;
		if( m_pView->TransformAndProjectInFrustum(pPoly->Pt(i), vProjected) )
		{
			DrawVert(vProjected, lineColor, fillColor, GetVertexSize());
		}
	}
}
//generates the normal for a polygon, meant for use with GetDrawingPolyColor, 
//very slow, but pretty accurate
static LTVector GetEditBrushNormal(CEditBrush* pBrush)
{
	//find the normal of the polygon
	LTVector vNormal(0, 0, 0);
	for(uint32 nCurrPt = 2; nCurrPt < pBrush->m_Points.GetSize(); nCurrPt++)
	{
		//try and set this as the normal
		vNormal = (pBrush->m_Points[1] - pBrush->m_Points[0]).Cross(
						pBrush->m_Points[nCurrPt] - pBrush->m_Points[0]);
		//check the mag
		if(vNormal.Mag() > 0.01f)
		{
			vNormal.Normalize();
			break;
		}
	}
	return vNormal;
}
//determines the color for the drawing polygon. This will pick a color based
//upon the status of the drawing polygon, wheter it is valid, concave, or
//self intersecting
DWORD DrawBase::GetDrawingPolyColor(CEditBrush* pBrush)
{
	ASSERT(pBrush);
	
	//the colors that we can possibly return
	DWORD nValidColor		= GetDisplayColorD3D(COptionsDisplay::kColorBrushDrawLines);
	DWORD nConcaveColor		= GetDisplayColorD3D(COptionsDisplay::kColorBrushDrawLinesConcave);
	DWORD nIntersectColor	= GetDisplayColorD3D(COptionsDisplay::kColorBrushDrawLinesIntersect);


	uint32 nNumPts = pBrush->m_Points.GetSize();

	//if it is a triangle or less, it can only be valid
	if(nNumPts < 4)
	{
		return nValidColor;
	}

	//find the normal of the polygon
	LTVector vNormal = GetEditBrushNormal(pBrush);

	//see if we found a normal
	if(vNormal.Mag() < 0.9f)
	{
		//no normal, this is just a straight line, assume valid
		return nValidColor;
	}	

	BOOL bConcave		= FALSE;
	BOOL bSelfIntersect = FALSE;

	//remember that this polygon is most not closed, so the last segment
	//always needs to be exempt from testing

	//do a concavity/intersection test
	for(uint32 nCurrPt = 0; nCurrPt < nNumPts - 1; nCurrPt++)
	{
		uint32 nNextPt = (nCurrPt + 1) % nNumPts;

		//just for niceness
		LTVector vCurrPt = pBrush->m_Points[nCurrPt];
		LTVector vNextPt = pBrush->m_Points[nNextPt];

		//the edge that will be tested
		LTVector vCurrEdge = vNextPt - vCurrPt;

		//skip over edges that are too short
		if(vCurrEdge.Mag() < 0.01f)
		{
			continue;
		}

		//find the normal of the edge
		LTVector vEdgeNormal = vCurrEdge.Cross(vNormal);
		vEdgeNormal.Normalize();

		//now we need to test all the other points to make sure they lie on the 
		//back side, and that their edges don't intersect
		uint32 nEndPt = nCurrPt;

		//was the previous point out?
		uint32	nStartPt	= (nNextPt + 1) % nNumPts;
		uint32  nPrevTestPt = nNextPt;

		float	fPrevDot	= 0.0f;
		BOOL	bPrevOut	= FALSE;

		for(uint32 nTestPt = nStartPt; nTestPt != nEndPt; nTestPt = (nTestPt + 1) % nNumPts)
		{
			//is this point out?
			BOOL bOut	= FALSE;
			float fDot	= vEdgeNormal.Dot(pBrush->m_Points[nTestPt] - vCurrPt);

			//make sure that this lies on the back side of the line
			if(fDot > 0.005f)
			{
				//we have a concave brush
				bConcave	= TRUE;
				bOut		= TRUE;				
			}

			//see if we have the edge crossing over the current edge, don't bother
			//processing the final edge, since it doesn't really exist yet
			if((bOut != bPrevOut) && (nTestPt != nStartPt))
			{
				//we do, now find the point where it crosses
				float fWeight = fDot / (fDot - fPrevDot);

				LTVector vHitPt =	pBrush->m_Points[nPrevTestPt] * fWeight + 
									pBrush->m_Points[nTestPt] * (1.0f - fWeight);

				//see the distance until we hit the intersection point
				float fHitDist = (vHitPt - vCurrPt).Mag();

				//see if this intersects with the original segment
				if( (fHitDist < ((vNextPt - vCurrPt).Mag() - 1.0f)) &&
					((vHitPt - vCurrPt).Dot(vNextPt - vCurrPt) > 0.0f))
				{
					bSelfIntersect = TRUE;
				}
			}

			//update for the next iteration
			bPrevOut	= bOut;
			nPrevTestPt = nTestPt;
			fPrevDot	= fDot;
		}
	}


	//self intersection is the most severe, report that first
	if(bSelfIntersect)
	{
		return nIntersectColor;
	}

	//now report if it is concave
	if(bConcave)
	{
		return nConcaveColor;
	}

	return nValidColor;
}

void DrawBase::DrawDrawingPoly()
{
	uint32 i;
	CVector vertexPos;
	CRect rect;
	CEditBrush *pBrush;
	CEditVert *pVert;
	EZMode eOld;


	eOld = GetZMode();
	SetZMode(eZMode_None);


	if( m_pView->DrawingBrush().m_Points > 0 )
	{
		// Draw the lines.
		pBrush = &m_pView->DrawingBrush();

		DWORD nColor = GetDrawingPolyColor(pBrush);

		for(i=0; i < pBrush->m_Points-1; i++)
		{
			DrawLine(pBrush->m_Points[i], pBrush->m_Points[i+1], nColor);
		}


		// Draw the points.
		pVert = pBrush->m_Points.GetArray();
		for( i=0; i < pBrush->m_Points; i++ )
		{			
			TransformAndDrawVert(*pVert, GetDisplayColorD3D(COptionsDisplay::kColorVertexOutline), GetDisplayColorD3D(COptionsDisplay::kColorVertexFill), GetVertexSize());		
			++pVert;
		}
	}


	SetZMode(eOld);
}


void DrawBase::InternalDrawBox(CVector *pPoints, BOOL bFilled, uint32 color)
{
	if(bFilled && m_pView->IsPerspectiveViewType())
	{
		LTVector normal;
		LTVector verts[4];

		// Draw the 6 polies.

		// Top
		SetPolyVerts(verts, pPoints[0], pPoints[1], pPoints[5], pPoints[4], normal);
		DrawFlatPoly2(verts, 4, normal, color);

		// Bottom
		SetPolyVerts(verts, pPoints[7], pPoints[6], pPoints[2], pPoints[3], normal);
		DrawFlatPoly2(verts, 4, normal, color);

		// Left
		SetPolyVerts(verts, pPoints[0], pPoints[4], pPoints[7], pPoints[3], normal);
		DrawFlatPoly2(verts, 4, normal, color);

		// Right
		SetPolyVerts(verts, pPoints[5], pPoints[1], pPoints[2], pPoints[6], normal);
		DrawFlatPoly2(verts, 4, normal, color);

		// Front
		SetPolyVerts(verts, pPoints[1], pPoints[0], pPoints[3], pPoints[2], normal);
		DrawFlatPoly2(verts, 4, normal, color);

		// Back
		SetPolyVerts(verts, pPoints[4], pPoints[5], pPoints[6], pPoints[7], normal);
		DrawFlatPoly2(verts, 4, normal, color);
	}
	else
	{
		uint32 i;

		for( i=0; i < 4; i++ )
		{
			DrawLine(pPoints[i], pPoints[(i==3)?0:(i+1)], color);
		}
		
		for( i=4; i < 8; i++ )
		{
			DrawLine(pPoints[i], pPoints[(i==7)?4:(i+1)], color);
		}

		for( i=0; i < 4; i++ )
		{
			DrawLine(pPoints[i], pPoints[i+4], color);
		}
	}
}


void DrawBase::DrawRotatedBox(CVector *pPos, CVector *pDims, CVector &right, CVector &up, CVector &forward, BOOL bFilled, uint32 color)
{
	CVector points[8];
	DWORD i;

	points[0] = *pPos - right*pDims->x + up*pDims->y + forward*pDims->z;
	points[1] = *pPos + right*pDims->x + up*pDims->y + forward*pDims->z;
	points[2] = *pPos + right*pDims->x - up*pDims->y + forward*pDims->z;
	points[3] = *pPos - right*pDims->x - up*pDims->y + forward*pDims->z;

	points[4] = *pPos - right*pDims->x + up*pDims->y - forward*pDims->z;
	points[5] = *pPos + right*pDims->x + up*pDims->y - forward*pDims->z;
	points[6] = *pPos + right*pDims->x - up*pDims->y - forward*pDims->z;
	points[7] = *pPos - right*pDims->x - up*pDims->y - forward*pDims->z;

	InternalDrawBox(points, bFilled, color);
}


//draws a box that has the orientation of the world, also when it is in a prefab
void DrawBase::DrawBox(CNodeStackInfo *pInfo, CVector *pPos, CVector *pDims, BOOL bFilled, uint32 color)
{
	CVector right(1.0f, 0.0f, 0.0f);
	CVector up(0.0f, 1.0f, 0.0f);
	CVector forward(0.0f, 0.0f, 1.0f);

	if(pInfo)
	{
		const LTMatrix& mTransform = pInfo->m_Transform;
		right.Init(mTransform.El(0, 0), mTransform.El(0, 1), mTransform.El(0, 2));
		up.Init(mTransform.El(1, 0), mTransform.El(1, 1), mTransform.El(1, 2));
		forward.Init(mTransform.El(2, 0), mTransform.El(2, 1), mTransform.El(2, 2));
	}

	DrawRotatedBox(pPos, pDims, right, up, forward, bFilled, color);
}


void DrawBase::DrawCircle(const LTVector& vCenter, const LTVector& vRight, const LTVector& vUp, float fRadius, uint32 nLineSegs, uint32 color)
{
	if((nLineSegs < 3) || (fabsf(fRadius) < 0.001f))
		return;

	LTVector vScaledUp		= vUp * fRadius;
	LTVector vScaledRight	= vRight * fRadius;

	float fAngleInc = MATH_CIRCLE / (float)nLineSegs;
	float fAngle = fAngleInc;

	LTVector vPrevPt = vCenter + vScaledUp;
	for(uint32 i = 1; i <= nLineSegs; i++)
	{
		LTVector vPt = vCenter + vScaledUp * cosf(fAngle) + vScaledRight * sinf(fAngle);
		DrawLine(vPrevPt, vPt, color);

		vPrevPt = vPt;
		fAngle += fAngleInc;
	}
}


//draws a circle around each axis
void DrawBase::DrawSphere(const LTVector& vCenter, const LTVector& vRight, const LTVector& vUp, const LTVector& vForward, float fRadius, uint32 nLineSegs)
{
	DrawCircle(vCenter, vForward, vUp, fRadius, nLineSegs, GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationX));
	DrawCircle(vCenter, vForward, vRight, fRadius, nLineSegs, GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationY));
	DrawCircle(vCenter, vRight, vUp, fRadius, nLineSegs, GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationZ));
}


void DrawBase::DrawFieldOfView(DVector *pPos, const LTMatrix& mOrientation, 
	float fov, float length, uint32 color)
{
	DVector right, up, forward;
	DWORD i, nPoints;
	float circleRadius;


	// Convert to radians..
	fov = MATH_DEGREES_TO_RADIANS(fov);

	mOrientation.GetBasisVectors(&right, &up, &forward);

	float fHalfFov = fov * 0.5f;

	circleRadius = (((sinf(fHalfFov)) / (cosf(fHalfFov))) * length);
	DVector centerPos = *pPos + forward * length;
	DVector prevPos = centerPos + right * circleRadius;

	nPoints = 6;
	for(i=1; i <= nPoints; i++)
	{
		float angle = ((float)i / nPoints) * MATH_CIRCLE;
		DVector curPos = centerPos + right*((float)cos(angle)*circleRadius) + up*((float)sin(angle)*circleRadius);

		DrawLine(prevPos, curPos, color);
		DrawLine(*pPos, curPos, color);

		prevPos = curPos;
	}
}


//draws the frustum of a light or a camera
void DrawBase::DrawRectFieldOfView(DVector *pPos, const LTMatrix& mOrientation, 
	float fFovX, float fFovY, float fNearZ, float fFarZ, uint32 color)
{
	LTVector vRight, vUp, vForward;
	mOrientation.GetBasisVectors(&vRight, &vUp, &vForward);

	LTVector vNearCenter	= *pPos + vForward * fNearZ;
	LTVector vFarCenter		= *pPos + vForward * fFarZ;

	float fScaleX = (tanf(MATH_DEGREES_TO_RADIANS(fFovX) * 0.5f));
	float fScaleY = (tanf(MATH_DEGREES_TO_RADIANS(fFovY) * 0.5f));

	LTVector vNearRight		= vRight * fScaleX * fNearZ;
	LTVector vNearUp		= vUp * fScaleY * fNearZ;
	LTVector vFarRight			= vRight * fScaleX * fFarZ;
	LTVector vFarUp		= vUp * fScaleY * fFarZ;

	LTVector vPoints[8];
	vPoints[0] = vNearCenter + vNearRight + vNearUp;
	vPoints[1] = vNearCenter + vNearRight - vNearUp;
	vPoints[2] = vNearCenter - vNearRight - vNearUp;
	vPoints[3] = vNearCenter - vNearRight + vNearUp;

	vPoints[4] = vFarCenter + vFarRight + vFarUp;
	vPoints[5] = vFarCenter + vFarRight - vFarUp;
	vPoints[6] = vFarCenter - vFarRight - vFarUp;
	vPoints[7] = vFarCenter - vFarRight + vFarUp;

	InternalDrawBox(vPoints, FALSE, color);
}
void DrawBase::DrawArrowLine(const LTVector *pSrc, const LTVector *pDest, uint32 color, float headSize)
{
	DVector vecs[3], up, right, headBase;
	DVector points[4];
	DWORD i, iPrev;
	DVector dir = *pDest - *pSrc;
	if(dir.Mag() < 0.01f)
		return;
	gr_BuildFrameOfReference(&dir, NULL, &vecs[0], &vecs[1], &vecs[2]);
	DrawLine(*pSrc, *pDest, color);
	// Draw the head.
	up = vecs[1] * headSize;
	right = vecs[0] * headSize;
	headBase = *pDest - vecs[2] * headSize;
	points[0] = headBase - right - up;
	points[1] = headBase + right - up;
	points[2] = headBase + right + up;
	points[3] = headBase - right + up;
	iPrev = 3;
	for(i=0; i < 4; i++)
	{
		DrawLine(*pDest, points[i], color);
		DrawLine(points[iPrev], points[i], color);
		iPrev = i;
	}
}
void DrawBase::DrawLineToObjects(CBaseEditObj *pSrcObject, const char *pDestName, uint32 color)
{
	if (!pSrcObject)
	{
		ASSERT(FALSE);
		return;
	}

	CBaseEditObj *objects[MAX_OBJECTLINK_OBJECTS];
	DWORD i, nObjects;
	
	CVector vObject=pSrcObject->GetPos();

	nObjects = m_pView->m_pRegion->FindObjectsByName(pDestName, false, objects, MAX_OBJECTLINK_OBJECTS);
	for(i=0; i < nObjects; i++)
	{
		// Make sure that we don't try to draw a line to ourself
		if (objects[i] == pSrcObject)
		{
			continue;
		}

		DrawArrowLine(&vObject, &objects[i]->GetPos(), color, 16.0f);
	}
}












// Draws the orientation arrows.
void DrawBase::DrawOrientation(CBaseEditObj *pObj, const LTVector& vDims, const LTVector& vRight, const LTVector& vUp, const LTVector& vForward)
{
	DrawLine(pObj->GetPos(), pObj->GetPos() + vRight * (5 + vDims.x),	GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationX));
	DrawLine(pObj->GetPos(), pObj->GetPos() + vUp * (5 + vDims.y),		GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationY));
	DrawLine(pObj->GetPos(), pObj->GetPos() + vForward * (5 + vDims.z),	GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationZ));
}
void DrawBase::DrawObject(CWorldNode *pNode, CNodeStackInfo *pInfo)
{
	if(IsRenderFlag(RENDERFLAG_NOOBJECT))
		return;

	//bail if the object is hidden
	if (pNode->IsFlagSet(NODEFLAG_HIDDEN) || pNode->IsFlagSet(NODEFLAG_FILTERED) ||
		(pNode->IsFlagSet(NODEFLAG_FROZEN) && m_pDisplayOptions->IsHideFrozenNodes()))
	{
		return;
	}
	
	CBaseEditObj *pObj = pNode->AsObject();

	COptionsDisplay* pDisplayOptions = GetApp()->GetOptions().GetDisplayOptions();

	uint32		color;
	bool		bColorFound			= false;
	bool		bDrawDims			= true;

	ASSERT( pObj );	
	
	// Initialize the dims if needed
	if (pObj->ShouldSearchForDims())
	{
		pObj->InitDims();
	}

	CVector pos(pObj->GetPos());

	BOOL bSelected	= pObj->IsFlagSet(NODEFLAG_SELECTED);
	BOOL bFrozen	= pObj->IsFlagSet(NODEFLAG_FROZEN);

	//allow the info structure to do some overriding
	if(pInfo)
	{
		bSelected	= pInfo->m_bSelected;
		bFrozen		= pInfo->m_bFrozen;
		pInfo->m_Transform.Apply(pos);
	}

	//determine the tint color
	BOOL bTint = TRUE;
	uint32 nTintColor;

	if(bSelected && pDisplayOptions->IsTintSelected())
		nTintColor = GetDisplayColorD3D(COptionsDisplay::kColorSelectedBrush);
	else if(bFrozen && pDisplayOptions->IsTintFrozen())
		nTintColor = GetDisplayColorD3D(COptionsDisplay::kColorFrozenBrush);
	else
		bTint = FALSE;

	bool bDrawExtra = bSelected && !IsRenderFlag(RENDERFLAG_OBJECTNOEXTRA);

	// Only draw the object if it is in the view
	if(!bSelected)
	{
		LTVector vTransformed;
		m_pView->m_Transform.Apply4x4(pos, vTransformed);
		if(!m_pView->SphereInsideFrustum(vTransformed, pObj->GetVisibleRadius()))
			return;
	}

	if (bSelected)
	{
		color=GetDisplayColorD3D(COptionsDisplay::kColorSelectedObject);
	}
	else
	{
		color=GetDisplayColorD3D(COptionsDisplay::kColorObject);
	}		

	// Store the max dims here
	LTVector vMaxDims(pObj->GetMaxDims());
	vMaxDims.Max(LTVector(6.0f, 6.0f, 6.0f));

	CVector vObjPos = pObj->GetPos();

	LTVector vObjAngles(pObj->GetOr());
	LTMatrix mObjTrans;
	gr_SetupMatrixEuler(vObjAngles, mObjTrans.m);
	mObjTrans.SetTranslation(vObjPos);

	CVector up, right, forward;
	mObjTrans.GetBasisVectors(&right, &up, &forward);

	//the shapes of the physics have their own way to be drawn
	bool bDrawRadius = true;
	if(	IsRenderFlag(RENDERFLAG_NOPHYSICS) &&
		(	LTStrIEquals(pNode->GetClassName(), "PhysicsShapeCapsule") ||
			LTStrIEquals(pNode->GetClassName(), "PhysicsShapeOBB") ||
			LTStrIEquals(pNode->GetClassName(), "PhysicsShapeSphere")))
	{
		bDrawExtra = false;
	}
	else if(bDrawExtra && LTStrIEquals(pNode->GetClassName(), "PhysicsShapeCapsule"))
	{
		RenderShapeCapsule(pNode);
		bDrawRadius = false;
	}

	float		fFarZ				= 300.0f;
	float		fNearZ				= 0.0f;
	bool		bConeFov			= false;
	bool		bRectFov			= false;
	float		fFovX				= 90.0f;
	CBaseProp	*pModelProp			= NULL;
	float		fFovY				= 90.0f;

	// Search thru the props for color, dims and radius...
	for(uint32 nCurrProp = 0; nCurrProp < pObj->m_PropList.m_Props.GetSize( ); nCurrProp++ )
	{
		CBaseProp* pProp = pObj->m_PropList.m_Props[nCurrProp];
		if( !pProp )
			continue;

		// Handle color...
		// There can be only one...
		if( pProp->m_Type == LT_PT_COLOR && !bColorFound )
		{
			bColorFound = true;

			LTVector *pVec = &((CColorProp *)pProp)->m_Vector;				
			color = D3DRGB_255((uint32)pVec->x, (uint32)pVec->y, (uint32)pVec->z );
		}

		//handle the model property type
		if( pProp->m_PropFlags & PF_MODEL)
		{
			pModelProp = pProp;
		}

		//handle an orientation that is relative to the object
		if((pProp->m_PropFlags & PF_RELATIVEORIENTATION) && bDrawExtra && (pProp->m_Type == LT_PT_ROTATION))
		{
			LTVector& vAngles = ((CRotationProp*)pProp)->GetEulerAngles();
			LTRotation rAngles(vAngles.x, vAngles.y, vAngles.z);
			LTVector vEnd(mObjTrans * (rAngles.Forward() * 20.0f));
			DrawArrowLine(&vObjPos, &vEnd, GetDisplayColorD3D(COptionsDisplay::kColorObjectLink), 6.0f);
		}

		// Handle the PF_RADIUS properties...
		// There can be many...
		if( (pProp->m_PropFlags & PF_RADIUS) && bDrawExtra && bDrawRadius && (pProp->m_Type == LT_PT_STRING || pProp->m_Type == LT_PT_REAL))
		{
			CReal fRadius=0.0f;

			// Get the radius from the string
			if (pProp->m_Type == LT_PT_STRING)
			{
				char *pString=((CStringProp *)pProp)->m_String;
				if (pString && LTStrLen(pString) > 0)
				{
					fRadius = atof(pString);
				}
			}
			else if (pProp->m_Type == LT_PT_REAL )
			{
				fRadius = (( CRealProp * )pProp )->m_Value;
			}

			if(m_pDisplayOptions->IsShow3dObjectRadius())
			{
				DrawSphere(vObjPos, right, up, forward, fRadius, 32);
			}
			else
			{
				uint32 nRadiusColor = GetDisplayColorD3D(COptionsDisplay::kColorObjectRadius);
				LTVector vCircleRight(m_pView->m_pViewDef->m_Nav.Right());
				LTVector vCircleUp = m_pView->m_pViewDef->m_Nav.Up();

				//the circle must look at the camera from inside of the prefab
				if(pInfo)
				{
					MatVMul_InPlace_Transposed3x3(&pInfo->m_Transform, &vCircleRight);
					MatVMul_InPlace_Transposed3x3(&pInfo->m_Transform, &vCircleUp);
				}

				DrawCircle(vObjPos, vCircleRight, vCircleUp, fRadius, 32, nRadiusColor);
			}
		}

		//handle the fields of view
		if((pProp->m_PropFlags & PF_CONEFOV) && (pProp->m_Type == LT_PT_REAL))
		{
			bConeFov = true;
			bRectFov = false;
			fFovX = fFovY = ((CRealProp*)pProp)->m_Value;
		}

		if((pProp->m_PropFlags & PF_RECTFOVX) && (pProp->m_Type == LT_PT_REAL))
		{
			bConeFov = false;
			bRectFov = true;
			fFovX = ((CRealProp*)pProp)->m_Value;
		}

		if((pProp->m_PropFlags & PF_RECTFOVY) && (pProp->m_Type == LT_PT_REAL))
		{
			bConeFov = false;
			bRectFov = true;
			fFovY = ((CRealProp*)pProp)->m_Value;
		}

		if((pProp->m_PropFlags & PF_FOVNEARZ) && (pProp->m_Type == LT_PT_REAL))
		{
			fNearZ = ((CRealProp*)pProp)->m_Value;
		}
		else if((pProp->m_PropFlags & PF_FOVFARZ) && (pProp->m_Type == LT_PT_REAL))
		{
			fFarZ = ((CRealProp*)pProp)->m_Value;
		}

		//handle the rendering of orthographic frustums
		if((pProp->m_PropFlags & PF_ORTHOFRUSTUM) && (pProp->m_Type == LT_PT_VECTOR) && bDrawExtra)
		{
			//we need to draw this box emitted from the object
			LTVector vDims = ((CVectorProp*)pProp)->m_Vector / 2.0f;
			LTVector vPos = vObjPos + vDims.z * forward;
			
			DrawRotatedBox(&vPos, &vDims, right, up, forward, false, GetDisplayColorD3D(COptionsDisplay::kColorObjectOrthoFrustum));
		}

		if(bDrawExtra && (pProp->m_PropFlags & PF_OBJECTLINK) && (pProp->m_Type == LT_PT_STRING))
		{
			// Draw a line to the object.
			const char* pszLink = ((CStringProp*)pProp)->m_String;

			//skip the reference to the prefab above
			if(LTSubStrEquals(pszLink, "#.", 2))
				pszLink = 2 + pszLink;

			DrawLineToObjects(pObj, pszLink, GetDisplayColorD3D(COptionsDisplay::kColorObjectLink));
		}
	}

	//draw the constraints of the physics
	if(!IsRenderFlag(RENDERFLAG_NOPHYSICS) && bDrawExtra)
	{
		const char* pszClassName = pNode->GetClassName();
		if(LTStrICmp(pszClassName, "ConstraintRagdoll") == 0)
			RenderConstraintRagdoll(pNode);
		else if(LTStrICmp(pszClassName, "ConstraintLimitedHinge") == 0)
			RenderConstraintLimitedHinge(pNode);
		else if(LTStrIEquals(pszClassName, "ConstraintWheel"))
			RenderConstraintWheel(pNode);
		else if(LTStrIEquals(pszClassName, "ConstraintPrismatic"))
			RenderConstraintPrismatic(pNode);
	}

































	//see if we actually are going to render the model for this node
	if(pModelProp)
	{
		//the options for the model rendering
		COptionsModels* pOptions = ::GetApp()->GetOptions().GetModelsOptions();
		ASSERT(pOptions);

		bool bShowModel = bSelected || !pOptions->IsShowSelectedModels();

		if((pModelProp->m_Type == LT_PT_STRING) && bShowModel)
		{
			//see if this object has a valid handle
			CModelHandle& hModel = pObj->GetModelHandle();
			if(hModel.IsValid())
			{
				//get the bounding box for this model
				LTVector vBoundingMin, vBoundingMax;
				GetApp()->GetModelMgr().GetBoundingBox(hModel, vBoundingMin, vBoundingMax);

				//expand the dimensions of the object to encompass the bounding box
				vMaxDims.x = LTMAX_I(vMaxDims.x, fabsf(vBoundingMin.x));
				vMaxDims.x = LTMAX_I(vMaxDims.x, fabsf(vBoundingMax.x));
				vMaxDims.y = LTMAX_I(vMaxDims.y, fabsf(vBoundingMin.y));
				vMaxDims.y = LTMAX_I(vMaxDims.y, fabsf(vBoundingMax.y));
				vMaxDims.z = LTMAX_I(vMaxDims.z, fabsf(vBoundingMin.z));
				vMaxDims.z = LTMAX_I(vMaxDims.z, fabsf(vBoundingMax.z));

				//find the center and dims
				LTVector vCenter;
				vCenter = pObj->GetPos();

				uint32 nMode;
				if(m_pView->IsParallelViewType())
				{
					nMode = pOptions->GetOrthoMode();
				}
				else
				{
					nMode = pOptions->GetPerspectiveMode();

					//see if we need to convert this to a box though due to distance
					if(	pOptions->IsRenderBoxAtDist() && 
						((pos - m_pViewDef->m_Nav.Pos()).Mag() >= pOptions->GetRenderBoxDist()))
					{
						nMode = COptionsModels::VIEWMODEL_BOX;
					}
				}

				if(nMode != COptionsModels::VIEWMODEL_BOX)
				{
					//see if this object has a model associated with it
					CMeshShapeList* pShapeList = NULL;

					if(GetApp()->GetModelMgr().GetShapeList(hModel, &pShapeList))
					{
						if(bTint)
							EnableFog(nTintColor);

						//we successfully got the model. We now need to render it
						DrawModel(pObj, nMode, pShapeList, mObjTrans, color);

						if(bTint)
							DisableFog();

						//we need to unlock the shape list
						GetApp()->GetModelMgr().ReleaseShapeList(hModel);

						//we also don't want the default box to be drawn
						bDrawDims = false;
					}
				}
			}
		}
	}

	// Draw the FOV if there is one..
	if(bDrawExtra)
	{
		if(bConeFov)
			DrawFieldOfView(&vObjPos, mObjTrans, fFovX, fFarZ, GetDisplayColorD3D(COptionsDisplay::kColorObjectFOV));
		else if(bRectFov)
			DrawRectFieldOfView(&vObjPos, mObjTrans, fFovX, fFovY, fNearZ, fFarZ, GetDisplayColorD3D(COptionsDisplay::kColorObjectFOV));
	}

	if(IsRenderFlag(RENDERFLAG_OBJECTNOBASE) || !bDrawDims)
	{ // the original has a branch of its own here, it left no code: what stood in it is not known
	}
	else
	{
		// Draw the dims from the object if it has any
		// Get the color to draw the dims in
		uint32 dwDimsColor;
		if (bDrawExtra)
		{
			dwDimsColor = GetDisplayColorD3D(COptionsDisplay::kColorObjectDims);
		}
		else
		{
			dwDimsColor = color;
		}
		if(bTint)
			EnableFog(nTintColor);
		if( pObj->GetNumDims() > 0)
		{
			// Draw each dims box
			for (uint32 nCurrDim = 0; nCurrDim < pObj->GetNumDims(); nCurrDim++)
			{	
				// Get the dim
				LTVector *pDim=pObj->GetDim(nCurrDim);

				// Check the dims flag for this dim
				if (pObj->GetDimsFlags(nCurrDim) & PF_LOCALDIMS)
				{
					DrawRotatedBox(&vObjPos, pDim, right, up, forward, TRUE, dwDimsColor);
				}
				else
				{
					DrawBox(pInfo, &vObjPos, pDim, TRUE, dwDimsColor);
				}
			}
		}
		else
		{
			// Draw the default dims
			DrawRotatedBox(&vObjPos, &vMaxDims, right, up, forward, TRUE, dwDimsColor);
		}
		if(bTint)
			DisableFog();
	}

	if(!IsRenderFlag(RENDERFLAG_OBJECTNOEXTRA))
	{
		DrawOrientation(pObj, vMaxDims, right, up, forward);
	}

	//update the radius of the object so it is a better fit
	pObj->SetVisibleRadius(vMaxDims.Mag());
}

















void DrawBase::DrawPrefab(CWorldNode *pNode, CNodeStackInfo *pInfo)
{
	if(IsRenderFlag(RENDERFLAG_NOPREFABREF))
		return;
	ASSERT(pNode->GetType() == Node_PrefabRef);

	if (pNode->IsFlagSet(NODEFLAG_HIDDEN) ||
		(pNode->IsFlagSet(NODEFLAG_FROZEN) && m_pDisplayOptions->IsHideFrozenNodes()))
	{
		return;
	}

	CPrefabRef *pPrefabRef = (CPrefabRef*)pNode;

	//build up the transformation matrix for this sub world
	LTMatrix mObjTrans;
	mObjTrans.Identity();
	mObjTrans.SetTranslation(pPrefabRef->GetPos());

	LTMatrix mRotation;
	mRotation.Identity();
	gr_SetupMatrixEuler(pNode->GetOr(), mRotation.m);

	mObjTrans = mObjTrans * mRotation;

	//build up the final matrix
	CNodeStackInfo Info;
	if(pInfo)
	{
		Info.m_Transform		= pInfo->m_Transform * mObjTrans;
		Info.m_bFrozen			= pInfo->m_bFrozen;
		Info.m_bSelected		= pInfo->m_bSelected;
	}
	else
	{
		Info.m_Transform		= mObjTrans;
		Info.m_bFrozen			= pNode->IsFlagSet(NODEFLAG_FROZEN);
		Info.m_bSelected		= pNode->IsFlagSet(NODEFLAG_SELECTED);
	}	

	//get the options for the prefabs settings
	const COptionsPrefabs *pDrawOptions = GetApp()->GetOptions().GetPrefabsOptions();
	COptionsPrefabs::EViewMode eDrawContents = pDrawOptions->GetContentsView();

	//see if it is within the view frustum
	LTVector vDims		= pPrefabRef->GetPrefabDims();
	LTVector vCenter	= Info.m_Transform * pPrefabRef->GetPrefabCenter();

	//try and cull it out, unless it is selected and not a box (because light radii, etc
	// can show through)
	if (!Info.m_bSelected || (eDrawContents != COptionsPrefabs::VIEWPREFAB_CONTENTS))
	{
		//we can cull
		LTVector vTemp;
		m_pView->m_Transform.Apply(vCenter, vTemp);

		if(!m_pView->SphereInsideFrustum(vTemp, vDims.Mag()))
			return;
	}

	if(eDrawContents == COptionsPrefabs::VIEWPREFAB_CONTENTS)
	{
		//draw the prefab's elements in their own space
		LTMatrix mOldTransform;
		GetWorldTransform(mOldTransform);
		SetWorldTransform(Info.m_Transform);

		if(pPrefabRef->GetPrefabTree())
			DrawNode((CWorldNode*)pPrefabRef->GetPrefabTree(), &Info);

		SetWorldTransform(mOldTransform);
	}
	
	LTVector vRight, vUp, vForward;
	mRotation.GetBasisVectors(&vRight, &vUp, &vForward);

	//the the box surrounding it (solid if we are doing it as a box only)
	uint32 nDimsColor;
	if (Info.m_bSelected)
	{
		nDimsColor = GetDisplayColorD3D(COptionsDisplay::kColorObjectDims);
	}
	else
	{
		nDimsColor = GetDisplayColorD3D(COptionsDisplay::kColorObject);
	}

	LTVector vBoxCenter = mObjTrans * pPrefabRef->GetPrefabCenter();
	
	if (eDrawContents == COptionsPrefabs::VIEWPREFAB_BOX)
		DrawRotatedBox(&vBoxCenter, &vDims, vRight, vUp, vForward, true, nDimsColor);
	else if (pDrawOptions->IsShowOutline())
		DrawRotatedBox(&vBoxCenter, &vDims, vRight, vUp, vForward, false, nDimsColor);

	// Draw the orientation arrows.
	if (pDrawOptions->IsShowOrientation())
	{
		DrawLine(vBoxCenter, vBoxCenter+(vRight*(5 + vDims.x)),	GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationX));
		DrawLine(vBoxCenter, vBoxCenter+(vUp*(5 + vDims.y)),		GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationY));
		DrawLine(vBoxCenter, vBoxCenter+(vForward*(5 + vDims.z)),	GetDisplayColorD3D(COptionsDisplay::kColorObjectOrientationZ));
	}
}

//draws the polygons of a brush as it is specified by the shading mode of the view
void DrawBase::DrawFilledBrush(CEditBrush *pBrush)
{
	uint32 nPolyLoop;

	switch (m_pView->GetShadeMode())
	{
		case SM_TEXTURED :
		{
			for (nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
			{
				DrawTexturedPoly(pBrush->m_Polies[nPolyLoop], 0xFF);
			}
		}
		break;
		case SM_FLAT :
		{
			// Draw the brush flat-shaded
			for (nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
			{
				uint32 dwColor = 0xFF000000 | (((uint32)pBrush->m_Polies[nPolyLoop])*6345440);

				DrawFlatPoly(pBrush->m_Polies[nPolyLoop], dwColor);
			}
		}
		break;
		case SM_VERTEXCOLOR :
		{
			for (nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
			{
				DrawVertexShadedPoly(pBrush->m_Polies[nPolyLoop], false);
			}
		}
		break;
		case SM_VERTEXALPHA :
		{
			for (nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
			{
				DrawVertexShadedPoly(pBrush->m_Polies[nPolyLoop], true);
			}
		}
		break;
	}
}

//draws the transparent polygons of a sector or a streaming region
void DrawBase::DrawVolumeBrush(CEditBrush *pBrush)
{
	SetCull(pBrush->IsFlagSet(NODEFLAG_SEMIEXTRUDE) != 0);
	SetBlendMode(eBlendMode_Add);
	SetZMode(eZMode_ReadOnly);
	SetDepthBias(-0.1f, 0.0f);

	for (uint32 nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
	{
		uint32 dwColor = 0x80000000 | ((((uint32)pBrush)*6345440) & 0xFFFFFF);
		DrawFlatPoly(pBrush->m_Polies[nPolyLoop], dwColor);
	}

	SetDepthBias(0.0f, 0.0f);
	SetCull(true);
	SetBlendMode(eBlendMode_None);
	SetZMode(eZMode_ReadWrite);
}

void DrawBase::DrawBrush(CWorldNode *pNode, CNodeStackInfo *pInfo)
{
	CEditBrush *pBrush = pNode->AsBrush();

	BOOL bStreaming	= pBrush->IsFlagSet(NODEFLAG_STREAMING);
	BOOL bSector	= pBrush->IsFlagSet(NODEFLAG_SECTOR);
	BOOL bFrozen	= pBrush->IsFlagSet(NODEFLAG_FROZEN);
	bool bVolume	= bStreaming || bSector;

	//bail if we don't want to render brushes...
	if(IsRenderFlag(RENDERFLAG_ONLYVOLUMEBRUSH) && !bVolume)
		return;
	if(IsRenderFlag(RENDERFLAG_NOVOLUMEBRUSH) && bVolume)
		return;

	if (pNode->IsFlagSet(NODEFLAG_HIDDEN) || (bFrozen && m_pDisplayOptions->IsHideFrozenNodes()))
	{
		return;
	}

	if(IsRenderFlag(RENDERFLAG_BRUSHCONTEXTS) && !CBrushContextMgr::GetSingleton().IsBrushActive(pBrush))
		return;

	//setup the brush
	SetupBrush(pBrush, pInfo);
	if (!pBrush->IsVisible())
		return;

	BOOL bSelected	= pBrush->IsFlagSet(NODEFLAG_SELECTED);

	if(pInfo)
	{
		bFrozen		= pInfo->m_bFrozen;
		bSelected	= pInfo->m_bSelected;
	}

	if(IsRenderFlag(RENDERFLAG_BRUSHONLYSELECTED) && !bSelected)
		return;
	if(IsRenderFlag(RENDERFLAG_BRUSHNOTSELECTED) && bSelected)
		return;

	COptionsDisplay* pDisplayOptions = m_pDisplayOptions;

	// Figure out if we need to draw in wireframe
	bool bDrawWireframe = false;
	if(!IsRenderFlag(RENDERFLAG_BRUSHNOWIREFRAME))
	{
		bDrawWireframe = bVolume || bFrozen || bSelected ||
			(m_pView->GetShadeMode() == SM_WIREFRAME) ||
			(m_pView->IsShowWireframe()) ||
			(pDisplayOptions->GetVertexDrawRule() == COptionsDisplay::kVertexDrawAll);
	}

	//determine the tint color
	bool bTint = true;
	uint32 nTintColor = 0;

	if(bSelected && pDisplayOptions->IsTintSelected())
		nTintColor = GetDisplayColorD3D(COptionsDisplay::kColorSelectedBrush);
	else if(bFrozen && pDisplayOptions->IsTintFrozen())
		nTintColor = GetDisplayColorD3D(COptionsDisplay::kColorFrozenBrush);
	else
		bTint = false;

	if(!bVolume)
	{
		if(!IsRenderFlag(RENDERFLAG_BRUSHNOFILL))
		{
			if(bTint)
			{
				EnableFog(nTintColor);
				DrawFilledBrush(pBrush);
				DisableFog();
			}
			else
			{
				DrawFilledBrush(pBrush);
			}
		}
	}
	else if(m_pView->IsShowSolidSectors() && m_pView->IsPerspectiveViewType())
	{
		if(bTint)
		{
			EnableFog(nTintColor);
			DrawVolumeBrush(pBrush);
			DisableFog();
		}
		else
		{
			DrawVolumeBrush(pBrush);
		}
	}

	if (bDrawWireframe)
	{
		uint32 nWireframeColor;

		if (pBrush->r == 255 && pBrush->g == 255 && pBrush->b == 255)
		{
			//determine the wireframe color
			if(bSelected)
				nWireframeColor = GetDisplayColorD3D(COptionsDisplay::kColorSelectedBrush);
			else if(bFrozen)
				nWireframeColor = GetDisplayColorD3D(COptionsDisplay::kColorFrozenBrush);
			else if(bSector)
				nWireframeColor = GetDisplayColorD3D(COptionsDisplay::kColorSectorBrush);
			else if(bStreaming)
				nWireframeColor = GetDisplayColorD3D(COptionsDisplay::kColorStreamingRegionBrush);
			else
				nWireframeColor = GetDisplayColorD3D(COptionsDisplay::kColorBrushDrawLines);
		}
		else
			nWireframeColor = D3DRGB_255(pBrush->r, pBrush->g, pBrush->b);

		InitPointToPointMap(pBrush->m_Points.GetSize());
		for (uint32 nPolyLoop = 0; nPolyLoop < pBrush->m_Polies.GetSize(); ++nPolyLoop)
		{
			DrawPolyLines(pBrush->m_Polies[nPolyLoop], nWireframeColor);
		}
	}
}

void DrawBase::DrawPaths()
{
	uint32		i, iPath, nSubDiv, curIndex, count;
	CWorldNode	*pNode;
	CWorldNode	*pChild;
	CVector		prevPos, curPos;
	GPOS		pos;
	char		*pName;
	CVectorProp *pProp;
	float		t, mul;
	BOOL		bBezier;
	PathInfo	tempPath;
	uint32		dwColor;
	uint32		dwColorComp[3];
	float		endDiff[3];
	uint32		segColor[3];
	static		CMoArray<PathInfo> sortedList;

	LTVector curveCurPos, curvePrevPos;
	LTVector prevCtrl, curCtrl;
	LTVector curTangent, prevTangent(0, 0, 0);

	for(iPath=0; iPath < m_pView->m_pRegion->m_PathNodes; iPath++)
	{
		pNode = m_pView->m_pRegion->m_PathNodes[iPath];

		if (pNode->IsFlagSet(NODEFLAG_HIDDEN))
			continue;


		// Make sure our list is large enough.
		if(sortedList.GetSize() < pNode->m_Children.GetSize())
		{
			if(!sortedList.SetSize(pNode->m_Children.GetSize()))
				return;
		}
		
		// Figure out what the tangents are.
		count = 0;
		bBezier = FALSE;
		for(pos=pNode->m_Children; pos; )
		{
			pChild = pNode->m_Children.GetNext(pos);

			if(pChild->GetType() == Node_Object)
			{
				sortedList[count].m_pObj = pChild->AsObject();
				sortedList[count].m_ObjPos = pChild->GetPos();
				sortedList[count].m_PrevTangent = sortedList[count].m_ObjPos;
				sortedList[count].m_NextTangent = sortedList[count].m_ObjPos;

				//the tangents are relative to the object
				LTVector vAngles = pChild->GetOr();
				LTRigidTransform tObject(sortedList[count].m_ObjPos, LTRotation(vAngles.x, vAngles.y, vAngles.z));

				if(pProp = (CVectorProp*)pChild->m_PropList.GetPropByFlagsAndType(PF_BEZIERPREVTANGENT, LT_PT_VECTOR))
				{
					sortedList[count].m_PrevTangent = tObject * pProp->m_Vector;
					bBezier = TRUE;
				}

				if(pProp = (CVectorProp*)pChild->m_PropList.GetPropByFlagsAndType(PF_BEZIERNEXTTANGENT, LT_PT_VECTOR))
				{
					sortedList[count].m_NextTangent = tObject * pProp->m_Vector;
					bBezier = TRUE;
				}

				count++;
			}
		}


		// Sort by name.
		if(count < 2)
			continue;

		for(curIndex=0; curIndex < (count-1); curIndex++)
		{
			if(LTStrCmp(sortedList[curIndex].m_pObj->GetName(), sortedList[curIndex+1].m_pObj->GetName()) == 1)
			{
				tempPath = sortedList[curIndex];
				sortedList[curIndex] = sortedList[curIndex+1];
				sortedList[curIndex+1] = tempPath;

				if(curIndex == 0)
					curIndex--;
				else
					curIndex -= 2;
			}
		}
		
		dwColor = GetDisplayColorD3D(COptionsDisplay::kColorPath);
		dwColorComp[0] = D3DRGB_GETR(dwColor);
		dwColorComp[1] = D3DRGB_GETG(dwColor);
		dwColorComp[2] = D3DRGB_GETB(dwColor);
		endDiff[0] = (float)(0xFF - dwColorComp[0]);
		endDiff[1] = (float)(0xFF - dwColorComp[1]);
		endDiff[2] = (float)(0xFF - dwColorComp[2]);

		for(curIndex=0; curIndex < count; curIndex++)
		{
			if(curIndex == 0)
			{
				prevPos = sortedList[curIndex].m_ObjPos;
				prevTangent = sortedList[curIndex].m_NextTangent;
			}
			else
			{
				curPos = sortedList[curIndex].m_ObjPos;

				if(bBezier)
				{
					curTangent = sortedList[curIndex].m_PrevTangent;
					
					// Draw from (prevPos,prevTangent) to (curPos,curTangent).
					curvePrevPos = prevPos;
					prevCtrl = prevTangent;
					curCtrl = curTangent;
					
					nSubDiv = 25;
					mul = 1.0f / nSubDiv;
					for(i=1; i <= nSubDiv; i++)
					{
						t = (float)i * mul;
						
						segColor[0] = dwColorComp[0] + (DWORD)(endDiff[0] * t);
						segColor[1] = dwColorComp[1] + (DWORD)(endDiff[1] * t);
						segColor[2] = dwColorComp[2] + (DWORD)(endDiff[2] * t);
						
						Bezier_Evaluate(curveCurPos, prevPos, prevCtrl, curCtrl, curPos, t);
						DrawLine(curvePrevPos, curveCurPos, D3DRGB_255(segColor[0], segColor[1], segColor[2]));

						curvePrevPos = curveCurPos;
					}

					prevTangent = sortedList[curIndex].m_NextTangent;
				}
				else
				{		
					DrawLine(prevPos, curPos, dwColor);
				}

				prevPos = curPos;
			}
		}


		// Draw the tangents (this comes last so they overlap the lines).
		if(bBezier)
		{
			for(i=0; i < count; i++)
			{
				pChild = sortedList[i].m_pObj;

				if(!(pChild->IsFlagSet(NODEFLAG_SELECTED)))
					continue;

				DrawArrowLine(&sortedList[i].m_ObjPos, &sortedList[i].m_PrevTangent, dwColor, 16.0f);
				DrawArrowLine(&sortedList[i].m_ObjPos, &sortedList[i].m_NextTangent, D3DRGB_255(0xFF, 0xFF, 0xFF), 16.0f);
			}
		}
	}
}


void DrawBase::DrawSelections()
{
	uint32 i;
	CEditPoly *pPoly;
	CVertRefArray *pTaggedVerts;

	//now draw the geometry mode specific selections (verts, edges, etc)
	if(m_pView->GetEditMode() == GEOMETRY_EDITMODE)
	{
		// Draw the immediate polygon.
		CPolyRefArray &taggedPolies=m_pView->TaggedPolies();
		for(i=0; i < taggedPolies; i++)
		{
			if(taggedPolies[i].IsValid())
			{
				pPoly = taggedPolies[i]();

				//don't bother if it isn't visible
				if(!pPoly->m_pBrush->IsVisible())
					continue;

				InitPointToPointMap(pPoly->m_pBrush->m_Points.GetSize());
				DrawPolyLines(pPoly, GetDisplayColorD3D(COptionsDisplay::kColorSelectedFace));
			
				DrawPolyVerts(pPoly, GetDisplayColorD3D(COptionsDisplay::kColorVertexOutline), GetDisplayColorD3D(COptionsDisplay::kColorVertexFill));
			}
		}


		// Draw the immediate edge.
		if(m_pView->IEdge().IsValid())
		{
			DrawLine(m_pView->IEdge().Vert1(), m_pView->IEdge().Vert2(), GetDisplayColorD3D(COptionsDisplay::kColorSelectedEdge));
		}

		// Draw tagged verts.
		LTVector vProjected;
		pTaggedVerts = &m_pView->TaggedVerts();
		for(uint32 nCurrVert=0; nCurrVert < pTaggedVerts->GetSize(); nCurrVert++)
		{
			CVertRef &VertRef = (*pTaggedVerts)[nCurrVert];

			if(VertRef.m_pBrush->IsVisible() && m_pView->TransformAndProjectInFrustum(VertRef(), vProjected))
			{				
				DrawVert(vProjected, GetDisplayColorD3D(COptionsDisplay::kColorTaggedVerticeOutline), GetDisplayColorD3D(COptionsDisplay::kColorTaggedVerticeFill), GetVertexSize());
			}
		}


		// Draw the immediate vert.		
		CRegionView *pView = m_pView;
		if(pView->IVert().IsValid())
		{
			if(pView->IVert().m_pBrush->IsVisible())
			{
				CEditVert &vert = m_pView->IVert()();
				if(m_pView->TransformAndProjectInFrustum(vert, vProjected))
				{
					DrawVert(vProjected, GetDisplayColorD3D(COptionsDisplay::kColorImmediateVertice), 
						GetDisplayColorD3D(COptionsDisplay::kColorImmediateVertice), GetVertexSize());
				}
			}
		}
	}
}


void DrawBase::DrawSelectedBrushBox()
{
	const LTVector& vMin = m_pView->GetRegionDoc()->m_SelectionMin;
	const LTVector& vMax = m_pView->GetRegionDoc()->m_SelectionMax;
	uint32 nColor = GetDisplayColorD3D(COptionsDisplay::kColorBoundingBox);
	LTVector vCenter = (vMin + vMax) * 0.5f;
	LTVector vDims = (vMax - vMin) * 0.5f;
	DrawBox(NULL, &vCenter, &vDims, FALSE, nColor);
}

void DrawBase::DrawHandles()
{
	// Get the region
	CEditRegion *pRegion=m_pView->GetRegion();

	// Don't draw if there aren't any selections
	if (pRegion->GetNumSelections() <= 0)
	{
		return;
	}

	// Make sure we have a non-null node selected
	bool bNonNull = false;
	for (uint32 nFindNonNull = 0; nFindNonNull < pRegion->GetNumSelections(); ++nFindNonNull)
	{
		if (pRegion->GetSelection(nFindNonNull)->GetType() != Node_Null) 
		{
			bNonNull = true;
			break;
		}
	}

	if (!bNonNull)
		return;

	// Draw the move handles.
	DWORD lineColor = GetDisplayColorD3D(COptionsDisplay::kColorHandleOutline);
	DWORD fillColor = GetDisplayColorD3D(COptionsDisplay::kColorHandleFill);

	CVector &boxMiddle = m_pView->m_BoxMiddle;
	CVector &boxHalf = m_pView->m_BoxHalf;

	CVector &min = m_pView->GetRegionDoc()->m_SelectionMin;
	CVector &max = m_pView->GetRegionDoc()->m_SelectionMax;

	boxMiddle = min + (max - min) * 0.5f;
	boxHalf = (max - min) * 0.5f;

	// X plane
	m_pView->m_BoxHandles[0].Init(boxMiddle.x+boxHalf.x, boxMiddle.y,           boxMiddle.z );
	m_pView->m_BoxHandles[1].Init(boxMiddle.x-boxHalf.x, boxMiddle.y,           boxMiddle.z );

	// Y plane
	m_pView->m_BoxHandles[2].Init(boxMiddle.x,           boxMiddle.y+boxHalf.y, boxMiddle.z );
	m_pView->m_BoxHandles[3].Init(boxMiddle.x,           boxMiddle.y-boxHalf.y, boxMiddle.z );

	// Z plane
	m_pView->m_BoxHandles[4].Init(boxMiddle.x,           boxMiddle.y,           boxMiddle.z+boxHalf.z );
	m_pView->m_BoxHandles[5].Init(boxMiddle.x,           boxMiddle.y,           boxMiddle.z-boxHalf.z );

	// XY handles
	m_pView->m_BoxHandles[6].Init(boxMiddle.x+boxHalf.x, boxMiddle.y+boxHalf.y, boxMiddle.z );
	m_pView->m_BoxHandles[7].Init(boxMiddle.x-boxHalf.x, boxMiddle.y+boxHalf.y, boxMiddle.z );	
	m_pView->m_BoxHandles[8].Init(boxMiddle.x+boxHalf.x, boxMiddle.y-boxHalf.y, boxMiddle.z );
	m_pView->m_BoxHandles[9].Init(boxMiddle.x-boxHalf.x, boxMiddle.y-boxHalf.y, boxMiddle.z );	

	// XZ handles
	m_pView->m_BoxHandles[10].Init(boxMiddle.x+boxHalf.x, boxMiddle.y, boxMiddle.z+boxHalf.z );
	m_pView->m_BoxHandles[11].Init(boxMiddle.x-boxHalf.x, boxMiddle.y, boxMiddle.z+boxHalf.z );	
	m_pView->m_BoxHandles[12].Init(boxMiddle.x+boxHalf.x, boxMiddle.y, boxMiddle.z-boxHalf.z);
	m_pView->m_BoxHandles[13].Init(boxMiddle.x-boxHalf.x, boxMiddle.y, boxMiddle.z-boxHalf.z);	

	// YZ handles
	m_pView->m_BoxHandles[14].Init(boxMiddle.x, boxMiddle.y+boxHalf.y, boxMiddle.z+boxHalf.z );
	m_pView->m_BoxHandles[15].Init(boxMiddle.x, boxMiddle.y-boxHalf.y, boxMiddle.z+boxHalf.z );	
	m_pView->m_BoxHandles[16].Init(boxMiddle.x, boxMiddle.y+boxHalf.y, boxMiddle.z-boxHalf.z);
	m_pView->m_BoxHandles[17].Init(boxMiddle.x, boxMiddle.y-boxHalf.y, boxMiddle.z-boxHalf.z);	

	int i;
	for( i=0; i < NUM_BOX_HANDLES; i++ )
	{
		m_pView->m_HandlesInFrustum[i] = 
			m_pView->TransformAndProjectInFrustum(m_pView->m_BoxHandles[i], m_pView->m_HandlePos[i]);
		
		if(m_pView->m_HandlesInFrustum[i] )
		{
			TransformAndDrawVert(m_pView->m_BoxHandles[i], lineColor, fillColor, GetHandleSize());
		}
	}
}

void DrawBase::DrawOrigin()
{
	LTVector	verts[2];
	LTVector	originPos;
	DWORD		nColor = GetDisplayColorD3D(COptionsDisplay::kColorOrigin);

	originPos = m_pView->GetRegion()->m_vMarker;

	verts[0].Init(originPos.x - ORIGIN_LINE_SIZE, originPos.y, originPos.z);
	verts[1].Init(originPos.x + ORIGIN_LINE_SIZE, originPos.y, originPos.z);
	DrawLine(verts[0], verts[1], nColor);

	verts[0].Init(originPos.x, originPos.y - ORIGIN_LINE_SIZE, originPos.z);
	verts[1].Init(originPos.x, originPos.y + ORIGIN_LINE_SIZE, originPos.z);
	DrawLine(verts[0], verts[1], nColor);

	verts[0].Init(originPos.x, originPos.y, originPos.z - ORIGIN_LINE_SIZE);
	verts[1].Init(originPos.x, originPos.y, originPos.z + ORIGIN_LINE_SIZE);
	DrawLine(verts[0], verts[1], nColor);
}


void DrawBase::DrawMarker()
{
	LTVector	verts[2];
	CReal		fLength, widthScale, heightScale;
	LTVector	center;
	DWORD		nColor = GetDisplayColorD3D(COptionsDisplay::kColorMarker);
	int i;

	if ( m_pView->IsParallelViewType() )
	{
		// width and height of view ajusted for zoom factor
		widthScale = m_pView->m_ViewDefInfo.m_fProjectHalfWidth / m_pView->m_pViewDef->m_Magnify;
		heightScale = m_pView->m_ViewDefInfo.m_fProjectHalfHeight / m_pView->m_pViewDef->m_Magnify;
		fLength = ( widthScale >= heightScale ) ? widthScale : heightScale;
		center = m_pView->Nav().Pos();
	}
	else
	{	fLength = m_pView->EditGrid().m_DrawSize / 2.0f;
		center = m_pView->GetRegion()->m_vMarker;
	}

	for ( i = 0; i < 3; i++ )
	{	
		verts[0] = verts[1] = m_pView->GetRegion()->m_vMarker;

		verts[0][i] = verts[1][i] = center[i];
		verts[0][i] -= fLength;
		verts[1][i] += fLength;

		DrawLine(verts[0], verts[1], nColor);
	}
}

//determines if the brush is in the frustum
bool DrawBase::SetupBrush(CEditBrush* pBrush, CNodeStackInfo *pInfo)
{
	LTMatrix mTrans = m_pView->m_Transform;
	
	if(pInfo)
	{
		mTrans = mTrans * pInfo->m_Transform;
	}

	//need to transform the bounding sphere center into the view
	LTVector vBSCenter;
	mTrans.Apply4x4(pBrush->m_BoundingSphere.GetPos(), vBSCenter);

	float fSphereRadius = pBrush->m_BoundingSphere.GetRadius();

	float fDist;
	for(uint32 i=0; i < m_pView->m_nClipPlanesToUse; i++ )
	{
		fDist = m_pView->m_ClipPlanes[i].m_Normal.Dot(vBSCenter) - m_pView->m_ClipPlanes[i].m_Dist;
		
		//check for the sphere being entirely clipped
		if(fDist < -fSphereRadius)
		{
			pBrush->SetVisible(FALSE);
			return false;
		}
	}

	//we are visible
	pBrush->SetVisible( TRUE );

	return true;
}

BOOL DrawBase::InitFrame()
{
	//cache our display options
	m_pDisplayOptions = GetApp()->GetOptions().GetDisplayOptions();

	if(!m_pView || !m_pView->m_pRegion)
		return FALSE;

	m_pViewDef = m_pView->ViewDef();

	return TRUE;
}



