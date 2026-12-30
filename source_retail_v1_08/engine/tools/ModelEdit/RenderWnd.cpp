// RenderWnd.cpp : implementation file
//

#include "precompile.h"
#include "modeledit.h"
#include "renderwnd.h"
#include "modeleditdlg.h"
#include "geomroutines.h"
#include "GL/wglext.h"
#include "mmsystem.h" // for timegettime()
#include "windef.h"   // for max (?)

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


// Externs
extern TCHAR szRegKeyCompany[];
extern TCHAR szRegKeyApp[];
extern TCHAR szRegKeyVer[];


////////////////////////////////////////////////////////////////////////////
// CCamera

CCamera::CCamera()
{
	Reset();
}

void CCamera::Move( const LTVector& vOffset )
{
	float curDist = m_Position.Dist( m_LookAt );

	m_LookAt += m_Right * vOffset.x;
	m_LookAt += m_Up * vOffset.y;
	m_Position = m_LookAt - (LTMAX( 0.1f, curDist + vOffset.z ) * m_Direction);
}

void CCamera::Rotate( float fXZAngle, float fYAngle )
{
	float curDist = m_Position.Dist( m_LookAt );

	LTMatrix mtx, mtx2;

	mtx.SetupRot( m_Right, fYAngle * -0.017453292f );
	mtx2.SetupRot( LTVector(0.0f,1.0f,0.0f), fXZAngle * -0.017453292f );
	mtx2.Apply( mtx );
	mtx.Apply3x3( m_Direction );
	mtx.Apply3x3( m_Right );
	mtx.Apply3x3( m_Up );

	LookAtPoint( m_LookAt );
}

void CCamera::Reset( void )
{
	m_Position.Init( 0.0f, 0.0f, -64.0f );
	m_LookAt.Init( 0.0f, 0.0f, 0.0f );
	m_Direction.Init( 0.0f, 0.0f, 1.0f );
	m_Right.Init( 1.0f, 0.0f, 0.0f );
	m_Up.Init( 0.0f, 1.0f, 0.0f );
}

void CCamera::LookAtPoint( const LTVector& lookAt )
{
	float curDist = m_Position.Dist( m_LookAt );

	m_LookAt = lookAt;
	m_Position = m_LookAt - (curDist * m_Direction);
}



/////////////////////////////////////////////////////////////////////////////
// CRenderWnd

CRenderWnd::CRenderWnd()
{
	m_pModelEditDlg = NULL;

	m_DrawStruct.m_bDrawSkeleton = FALSE;
	m_hContext = NULL;

	m_DrawStruct.m_iLOD = PIECELOD_BASE;
	m_DrawStruct.m_CurrentLODDist = 0.0f ;

	m_DrawStruct.m_bWireframe = FALSE;
	m_bCameraFollow = TRUE;

	m_DrawStruct.m_bDims = FALSE;
	m_DrawStruct.m_bAnimBox = FALSE;

	m_DrawStruct.m_DimsColor.x = m_DrawStruct.m_DimsColor.y = m_DrawStruct.m_DimsColor.z = 255.0f;
	m_DrawStruct.m_ModelBoxColor.x = m_DrawStruct.m_ModelBoxColor.y = m_DrawStruct.m_ModelBoxColor.z = 1.0f;
	m_DrawStruct.m_AnimBoxColor.x = m_DrawStruct.m_AnimBoxColor.y = m_DrawStruct.m_AnimBoxColor.z = 1.0f;

	m_bTracking = FALSE;
	m_ptTracking.x = m_ptTracking.y = 0;
	m_ptTrackingScreen.x = m_ptTrackingScreen.y = 0;

	m_Scale = 1.0f;

	theApp.AddSettingsCallback(SettingsCallback, this);
}



CRenderWnd::~CRenderWnd()
{
	theApp.RemoveSettingsCallback(SettingsCallback, this);
}


BEGIN_MESSAGE_MAP(CRenderWnd, CWnd)
	//{{AFX_MSG_MAP(CRenderWnd)
	ON_WM_ERASEBKGND()
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONUP()
	ON_WM_CHAR()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


void CRenderWnd::InitAnims(LTAnimTracker *pTrackers[NUM_ANIM_INFOS])
{
	DWORD i;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		m_DrawStruct.m_Times[i] = pTrackers[i];
	}
}

// ------------------------------------------------------------------------
// Draw
// use gl to draw the model
// ------------------------------------------------------------------------
void CRenderWnd::Draw()
{
	static LTMatrix IdMat;
	IdMat.Identity();

	static const uint32 k_nNumLights = 3;

	LTVector vLightPos[k_nNumLights];
	LTVector vLightColor[k_nNumLights];
	vLightPos[0].Init(0.0f, 0.0f, -1.0f);
	vLightColor[0].Init(255.0f, 255.0f, 255.0f);
	vLightPos[1].Init(1.0f, 0.0f, 0.0f);
	vLightColor[1].Init(128.0f, 128.0f, 128.0f);
	vLightPos[2].Init(-1.41421356f, 0.0f, 1.41421356f);
	vLightColor[2].Init(64.0f, 64.0f, 64.0f);

	DrawStruct *pStruct;

	pStruct = &m_DrawStruct;

	for(uint32 nLight = 0; nLight < k_nNumLights; nLight++)
	{
		if(m_bCameraFollow)
		{
			pStruct->m_LightPositions[nLight] = m_Camera.m_Right * vLightPos[nLight].x +
												m_Camera.m_Up * vLightPos[nLight].y +
												m_Camera.m_Direction * vLightPos[nLight].z;
		}
		else
		{
			pStruct->m_LightPositions[nLight] = vLightPos[nLight];
		}

		pStruct->m_LightColors[nLight] = vLightColor[nLight];
	}
	pStruct->m_nLights = k_nNumLights;

	pStruct->m_ViewerPos = m_Camera.m_Position;
	pStruct->m_LookAt = m_Camera.m_LookAt;

	SetupViewingParameters((GLMContext*)m_hContext, pStruct );

 	DrawWorldCoordSys();
	
	// if the model exists 
	if (GetModel()  )
	{
		pStruct->m_SelectedPieces = m_SelectedPieces.GetArray();
		pStruct->m_SelectedNodes = m_SelectedNodes.GetArray();

		DrawModel (m_hContext, pStruct);
	}
		
	SwapBuffers( (( GLMContext*)m_hContext)->m_hDC);

}

BOOL CRenderWnd::SetupTransformMaker(TransformMaker *pMaker)
{
	return m_DrawStruct.SetupTransformMaker(pMaker);
}

void CRenderWnd::ResetLocator()
{
	m_Camera.Reset();
}

// Reads the field of view and the background color out of the registry
void CRenderWnd::LoadSettings()
{
	CString sFOV = theApp.GetProfileString("Render", "FOV", "0.0");

	float fFOV = 0.0f;
	sscanf(sFOV, "%f", &fFOV);

	if(!(fFOV > 1.0f))
		fFOV = 1.0f;

	CModelEditDlg::SetFOV(fFOV);
	m_DrawStruct.m_FOV = fFOV;

	BYTE* pData = NULL;
	UINT nSize = 0;
	if(theApp.GetProfileBinary("Render", "bgColor", &pData, &nSize) && (nSize >= sizeof(float) * 3))
	{
		SetGLMBackgroundColor( GetContext() , (float*)pData );	
		delete [] pData;
	}
}

// Creates the window again, for settings that need a new context
void CRenderWnd::RecreateWindow()
{
	DWORD dwStyle	= GetStyle();
	DWORD dwExStyle	= GetExStyle();
	CWnd* pParent	= GetParent();

	RECT rcWindow;
	GetWindowRect(&rcWindow);
	if(pParent)
		pParent->ScreenToClient(&rcWindow);

	DestroyWindow();
	CreateEx(dwExStyle, NULL, "", dwStyle, rcWindow, pParent, (UINT)-1);
}

LRESULT CRenderWnd::SettingsCallback(UINT nMsg, DWORD dwParam, void* pUser)
{
	CRenderWnd* pWnd = (CRenderWnd*)pUser;

	switch(nMsg)
	{
	case CModelEditApp::eSettingsMsg_Changed:
		pWnd->LoadSettings();
		break;
	case CModelEditApp::eSettingsMsg_Recreate:
		pWnd->RecreateWindow();
		break;
	}

	return 0;
}


/////////////////////////////////////////////////////////////////////////////
// CRenderWnd message handlers

int CRenderWnd::OnCreate(LPCREATESTRUCT lpCreateStruct) 
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	int nIntAttributes[] =
	{
		WGL_SAMPLE_BUFFERS_ARB,	GL_FALSE,
		WGL_SAMPLES_ARB,		0,
		WGL_DOUBLE_BUFFER_ARB,	GL_TRUE,
		WGL_ACCELERATION_ARB,	WGL_FULL_ACCELERATION_ARB,
		WGL_DRAW_TO_WINDOW_ARB,	GL_TRUE,
		WGL_SUPPORT_OPENGL_ARB,	GL_TRUE,
		WGL_COLOR_BITS_ARB,		24,
		WGL_ALPHA_BITS_ARB,		8,
		WGL_DEPTH_BITS_ARB,		16,
		WGL_STENCIL_BITS_ARB,	0,
		0, 0
	};
	float fFloatAttributes[] = { 0.0f, 0.0f };

	m_hContext = CreateGLMContext ((void*) GetSafeHwnd(), nIntAttributes, fFloatAttributes);
	if (!m_hContext)
	{
		MessageBox ("Error", "Could not create OpenGL context", MB_OK);
		return -1;
	}

	LoadSettings();

	return 0;
}

void CRenderWnd::OnDestroy() 
{
	DeleteGLMContext (m_hContext);

	CWnd::OnDestroy();
}

BOOL CRenderWnd::OnEraseBkgnd(CDC* pDC) 
{
	CRect rcClient;
	GetClientRect (rcClient);
	pDC->PatBlt (0, 0, rcClient.Width(), rcClient.Height(), BLACKNESS);
	return TRUE;
}

void CRenderWnd::OnLButtonDown(UINT nFlags, CPoint point) 
{
	if (nFlags & MK_RBUTTON)
	{
		return;
	}

	if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) && (!(GetAsyncKeyState(VK_CONTROL) & 0x8000)))
	{
		ResetLocator();
	}
	
	m_bTracking = TRUE;
	m_ptTracking = point;
	m_ptTrackingScreen = point;
	ClientToScreen (&m_ptTrackingScreen);
	SetCapture();
	ShowCursor (FALSE);

	CWnd::OnLButtonDown(nFlags, point);
}

void CRenderWnd::OnLButtonUp(UINT nFlags, CPoint point) 
{
	if (nFlags & MK_RBUTTON)
	{
		return;
	}
	
	if (m_bTracking)
	{
		m_bTracking = FALSE;
		ReleaseCapture();
		ShowCursor (TRUE);
	}

	CWnd::OnLButtonUp(nFlags, point);
}

void CRenderWnd::OnRButtonDown(UINT nFlags, CPoint point) 
{
	if (nFlags & MK_LBUTTON)
	{
		return;
	}

	m_bTracking = TRUE;
	m_ptTracking = point;
	m_ptTrackingScreen = point;
	ClientToScreen (&m_ptTrackingScreen);
	SetCapture();
	ShowCursor (FALSE);

	CWnd::OnRButtonDown(nFlags, point);
}

void CRenderWnd::OnRButtonUp(UINT nFlags, CPoint point) 
{
	if (nFlags & MK_LBUTTON)
	{
		return;
	}

	if (m_bTracking)
	{
		m_bTracking = FALSE;
		ReleaseCapture();
		ShowCursor (TRUE);
	}

	CWnd::OnRButtonUp(nFlags, point);
}

void CRenderWnd::OnMouseMove(UINT nFlags, CPoint point) 
{
	float xzAdd, yAdd;
	static float turnSpeed = 0.3f;
	static float distanceSpeed = 0.3f;

	static DWORD lastTick = 0;
	DWORD holdTime;
	float timeAdjust;

	if ((point != m_ptTracking) && (m_bTracking))
	{
		if (!lastTick)
			lastTick = timeGetTime();
		holdTime = timeGetTime();
		timeAdjust = LTMAX((float)(holdTime - lastTick) * 0.1f, 1.0f);
		lastTick = holdTime;
	}

	if (m_bTracking && (nFlags & MK_LBUTTON) && (nFlags & MK_RBUTTON) && point != m_ptTracking)
	{
		LTVector vOffset;
		vOffset.x = (float)(m_ptTracking.x - point.x) * (1.0f / timeAdjust) * m_Scale;
		vOffset.y = (float)(m_ptTracking.y - point.y) * (1.0f / timeAdjust) * m_Scale;
		vOffset.z = 0.0f;
		m_Camera.Move(vOffset);
		
		SetCursorPos (m_ptTrackingScreen.x, m_ptTrackingScreen.y);
	}
	else if (m_bTracking && (nFlags & MK_LBUTTON) && point != m_ptTracking)
	{
		xzAdd = turnSpeed * (float)(m_ptTracking.x - point.x);
		yAdd = turnSpeed * (float)(point.y - m_ptTracking.y);

		m_Camera.Rotate(xzAdd, yAdd);
		
		SetCursorPos (m_ptTrackingScreen.x, m_ptTrackingScreen.y);
	}
	else if (m_bTracking && (nFlags & MK_RBUTTON) && point.y != m_ptTracking.y)
	{
		m_Camera.Move(LTVector(0.0f, 0.0f, m_Scale * ((float)(point.y - m_ptTracking.y) / timeAdjust * distanceSpeed)));

		SetCursorPos (m_ptTrackingScreen.x, m_ptTrackingScreen.y);
	}

	CWnd::OnMouseMove(nFlags, point);
}
