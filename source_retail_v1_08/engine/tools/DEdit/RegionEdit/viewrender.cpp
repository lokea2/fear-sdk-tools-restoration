

#include "bdefs.h"
#include "viewrender.h"
#include "regiondoc.h"
#include "regionview.h"
#include "optionsdisplay.h"


CViewRender::CViewRender()
{
	InitViewDefs();
	m_pDrawMgr = NULL;


	m_pViewDef = m_ViewDefs[VM_TOP];
	m_nViewMode = VM_TOP;

	//setup the number of clipping planes for each view type
	m_nClipPlanesToUse = (m_pViewDef->ViewType() == PERSPECTIVE_VIEWTYPE) ? 6 : 4;
}


CViewRender::~CViewRender()
{
	if(m_pDrawMgr)
	{
		delete m_pDrawMgr;
		m_pDrawMgr = NULL;
	}
}


void CViewRender::SetViewRenderRegionView(CRegionView *pView)
{
	m_pView = pView;
}


void CViewRender::DrawRect()
{
	InitFrame();
	
	if(m_pDrawMgr)
	{
		m_pDrawMgr->Draw();
	}
}


void CViewRender::RestartRender(bool bDraw)
{
	if(m_pDrawMgr)
	{
		delete m_pDrawMgr;
		m_pDrawMgr = NULL;
	}

	m_pDrawMgr = dm_CreateDirect3dDrawMgr(m_pView);
	if(m_pDrawMgr && bDraw)
		DrawRect();
}


void CViewRender::SetupNewSize(int width, int height)
{
	m_ViewDefInfo.SetDims(width, height);

	m_PerspectiveView.UpdateSize();

	if(m_pDrawMgr)
	{
		m_pDrawMgr->Resize(width, height);
	}
}


void CViewRender::InitFrame()
{
	// Setup the transformation.	
	Nav().PutInMatrix( m_Transform, FALSE );
	m_Transform.m[0][3]  = -m_Transform.m[0][3];
	m_Transform.m[1][3]  = -m_Transform.m[1][3];
	m_Transform.m[2][3]  = -m_Transform.m[2][3];

	// Setup frustum planes.
	m_pViewDef->SetupFrustumPlanes( m_ClipPlanes );
}


void CViewRender::InitViewDefs()
{
	int				i, defaultDrawSize;
	CReal			defDist;
	CViewDef		*pDef;
	

	defaultDrawSize = 24 * 256;
	defDist = (CReal)defaultDrawSize;
	
	m_ViewDefs[6] = &m_PerspectiveView;
	for( i=0; i < 6; i++ )
		m_ViewDefs[i] = &m_ParallelViews[i];

	for( i=0; i < NUM_VIEWDEFS; i++ )
	{
		m_ViewDefs[i]->m_Magnify	= 1.0f;
		m_ViewDefs[i]->m_pInfo		= ViewDefInfo();
		m_ViewDefs[i]->m_NearZ		= 1.0f;
		m_ViewDefs[i]->m_FarZ		= 10000.0f;
	}

	m_PerspectiveView.m_FarZ = (float)GetApp()->GetOptions().GetDisplayOptions()->GetPerspectiveFarZ();
	m_PerspectiveView.SetupCamera(	GetApp()->GetOptions().GetDisplayOptions()->GetViewAngle(), 
									GetApp()->GetOptions().GetDisplayOptions()->IsUseAspectRatio());

	m_pViewDef = &m_PerspectiveView;

	// Init the perspective view.
	pDef = &m_PerspectiveView;
	pDef->InitGrid( 0, 0, 0,    0, 1, 0,    0, 0, 1,    defaultDrawSize );
	pDef->InitNav( 0.0f, 200.1f, -200.1f,   0, 1, 0,    1, 0, 0,    0.0f, 0.0f, 0.0f );
	pDef->m_Nav.UpdateViewerDistance();
	pDef->m_Nav.UpdateLooking();

	// Top.
	m_ViewDefs[VM_TOP]->InitGrid( 0, 0, 0,   0, 1, 0,    0, 0, 1,    defaultDrawSize );
	m_ViewDefs[VM_TOP]->InitNav( 0.0f, defDist, 0.0f,   0, -1, 0,   0, 0, 1,    0.0f, 0.0f, 0.0f );

	// Bottom.
	m_ViewDefs[VM_BOTTOM]->InitGrid( 0, 0, 0,   0, 1, 0,    0, 0, 1,    defaultDrawSize );
	m_ViewDefs[VM_BOTTOM]->InitNav( 0.0f, -defDist, 0.0f,   0, 1, 0,   0, 0, 1,    0.0f, 0.0f, 0.0f );

	// Left.
	m_ViewDefs[VM_LEFT]->InitGrid( 0, 0, 0,   1, 0, 0,    0, 1, 0,    defaultDrawSize );
	m_ViewDefs[VM_LEFT]->InitNav( -defDist, 0.0f, 0.0f,   1, 0, 0,   0, 1, 0,    0.0f, 0.0f, 0.0f );

	// Right.
	m_ViewDefs[VM_RIGHT]->InitGrid( 0, 0, 0,   1, 0, 0,    0, 1, 0,    defaultDrawSize );
	m_ViewDefs[VM_RIGHT]->InitNav( defDist, 0.0f, 0.0f,   -1, 0, 0,   0, 1, 0,    0.0f, 0.0f, 0.0f );

	// Front.
	m_ViewDefs[VM_FRONT]->InitGrid( 0, 0, 0,   0, 0, 1,    0, 1, 0,    defaultDrawSize );
	m_ViewDefs[VM_FRONT]->InitNav( 0.0f, 0.0f, -defDist,   0, 0, 1,   0, 1, 0,    0.0f, 0.0f, 0.0f );

	// Back.
	m_ViewDefs[VM_BACK]->InitGrid( 0, 0, 0,   0, 0, 1,    0, 1, 0,    defaultDrawSize );
	m_ViewDefs[VM_BACK]->InitNav( 0.0f, 0.0f, defDist,   0, 0, -1,   0, 1, 0,    0.0f, 0.0f, 0.0f );
}









void CViewRender::SetViewMode( uint32 nMode )
{
	ASSERT( nMode < NUM_VIEWDEFS );
	
	m_pViewDef = m_ViewDefs[nMode];
	m_nViewMode = nMode;

	RestartRender(true);
	
	//setup the number of clipping planes for each view type
	m_nClipPlanesToUse = (m_pViewDef->ViewType() == PERSPECTIVE_VIEWTYPE) ? 6 : 4;
}


uint32 CViewRender::GetViewMode()
{
	return m_nViewMode;
}

BOOL CViewRender::ClipLineToFrustum(TLVertex *pVerts, uint32 nClipMask)
{
	DWORD i;
	BOOL in[2];
	float dot[2];
	TLVertex *pDest;
	float t;

	for( i=0; i < m_nClipPlanesToUse; i++ )
	{
		//see if this plane is in our clip mask
		if(!(nClipMask & (1 << i)))
			continue;


		dot[0] = m_ClipPlanes[i].DistTo(pVerts[0].m_Vec);
		dot[1] = m_ClipPlanes[i].DistTo(pVerts[1].m_Vec);
		in[0] = dot[0] > 0.0f;
		in[1] = dot[1] > 0.0f;

		//see if they are different
		if( in[0] != in[1] )
		{
			//they are different, this needs to be clipped
			pDest = &pVerts[in[0]];

			t = -dot[0] / (dot[1] - dot[0]);
			pDest->m_Vec = pVerts[0].m_Vec.Lerp(pVerts[1].m_Vec, t);
			TLVertex::ClipExtra(pDest, &pVerts[0], &pVerts[1], t);
		}
		else
		{
			//they are the same...see if one is out (meaning they are both out)
			if(!in[0])
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}


BOOL CViewRender::TransformAndProjectInFrustum( CVector &vec, CPoint &point )
{
	CVector		transformed;

	
	m_Transform.Apply( vec, transformed );
	if( !InsideFrustum(transformed) )
		return FALSE;

	m_pViewDef->ProjectPt( transformed, point );
	return TRUE;
}


// The projected point keeps its depth.
BOOL CViewRender::TransformAndProjectInFrustum( CVector &vec, CVector &projected )
{
	m_Transform.Apply( vec, projected );
	if( !InsideFrustum(projected) )
		return FALSE;

	m_pViewDef->ProjectPt( projected, projected );
	return TRUE;
}


// This is specifically for the case where a selection box causes the screen to scroll
// and push items out of the frustum - don't use this if you don't know what you're doing.

BOOL CViewRender::TransformAndProject( CVector &vec, CPoint &point )
{
	CVector		transformed;

	
	m_Transform.Apply( vec, transformed );

	m_pViewDef->ProjectPt( transformed, point );
	return TRUE;
}


