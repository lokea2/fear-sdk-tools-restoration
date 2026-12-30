//  ----------------------------------------------------------------
//  * setup gl rendering context
//  * render the model using open gl
//  * animation to mesh updates
//  ----------------------------------------------------------------
#include "precompile.h"
#pragma warning (disable:4786)

#include "gl_modelrender.h"
#include "gl_physicsrender.h"
#include "Shapes.h"
#include "transformmaker.h"
#include "physicsshapes.h"
#include <GL/wglext.h>
#include <set>
#include <vector>

// from glext.h
#ifndef GL_MULTISAMPLE_ARB
#define GL_MULTISAMPLE_ARB	0x809D
#endif
#ifndef GL_MULTISAMPLE_FILTER_HINT_NV
#define GL_MULTISAMPLE_FILTER_HINT_NV	0x8534
#endif

using namespace std;
// ------------------------------------------------------------------------

//  global ambient color ui definable global ambient color
float g_GlobalAmbientColor[4] = { 0.2f , 0.2f , 0.2f , 1.0f };

#define	GLM_TRI_INDEX0	2
#define	GLM_TRI_INDEX1	1
#define	GLM_TRI_INDEX2	0


// ------------------------------------------------------------------------
// 
// ------------------------------------------------------------------------
static CMoArray<DVector> g_TransformedVerts;
static CMoArray<DVector*> g_PseudoIndices;

GLfloat viewMatrix[16];


// ------------------------------------------------------------------------
// WGLIsExtensionSupported
// Looks for an extension in the list of WGL, or else in the list of OpenGL.
// ------------------------------------------------------------------------
bool WGLIsExtensionSupported(const char* pszExtension)
{
	const size_t nExtLen = LTStrLen(pszExtension);
	const char* pszSupported = NULL;

	// Try to use wglGetExtensionStringARB on the current DC, if possible
	PROC pGetExtString = wglGetProcAddress("wglGetExtensionsStringARB");
	if(pGetExtString)
		pszSupported = ((char*(__stdcall*)(HDC))pGetExtString)(wglGetCurrentDC());

	// If that failed, try the standard OpenGL extensions string
	if(pszSupported == NULL)
		pszSupported = (char*)glGetString(GL_EXTENSIONS);

	if(pszSupported == NULL)
		return false;

	for(const char* p = pszSupported; ; p++)
	{
		p = strstr(p, pszExtension);
		if(p == NULL)
			break;

		// Make sure that the match is at the start of the string or that the previous char
		// is a space, or else it could match "wglFunkywglExtension" = "wglExtension"
		if((p == pszSupported || p[-1] == ' ') && (p[nExtLen] == '\0' || p[nExtLen] == ' '))
			return true;
	}

	return false;
}

// ------------------------------------------------------------------------
// FindMultisampleFormat
// Finds a pixel format with the given WGL attributes. This needs a current
// rendering context, so that a temporary window is made for it.
// ------------------------------------------------------------------------
static bool FindMultisampleFormat(const int* pIntAttributes, const float* pFloatAttributes, int* pFormat)
{
	CWnd wndTemp;
	CRect rTemp(0, 0, 1, 1);

	if(!wndTemp.CreateEx(0, AfxRegisterWndClass(0), "", WS_POPUP, rTemp, NULL, 0))
		return false;

	HDC hDC = wndTemp.GetDC()->GetSafeHdc();

	PIXELFORMATDESCRIPTOR pfd = {
		sizeof(PIXELFORMATDESCRIPTOR),
		1, // Version
		PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
		PFD_TYPE_RGBA,
		24, // Bit depth
		0, 0, 0, 0, 0, 0,
		0, 0,
		0, 0, 0, 0, 0,
		32, // ZBuffer size
		1, // Stencil bits
		0,
		PFD_MAIN_PLANE,
		0,
		0, 0, 0 };

	int nPixelFormat = ChoosePixelFormat(hDC, &pfd);
	if(nPixelFormat == 0)
		return false;

	SetPixelFormat(hDC, nPixelFormat, &pfd);

	HGLRC hRC = wglCreateContext(hDC);
	wglMakeCurrent(hDC, hRC);

	PFNWGLCHOOSEPIXELFORMATARBPROC pChoosePixelFormat = (PFNWGLCHOOSEPIXELFORMATARBPROC)wglGetProcAddress("wglChoosePixelFormatARB");
	if(pChoosePixelFormat)
	{
		int nFormat;
		UINT nNumFormats;
		BOOL bValid = pChoosePixelFormat(hDC, pIntAttributes, pFloatAttributes, 1, &nFormat, &nNumFormats);
		if(bValid && nNumFormats >= 1)
		{
			if(pFormat)
				*pFormat = nFormat;

			wglMakeCurrent(hDC, NULL);
			wglDeleteContext(hRC);
			wndTemp.DestroyWindow();
			return true;
		}
	}

	wglMakeCurrent(hDC, NULL);
	wglDeleteContext(hRC);
	return false;
}

// ------------------------------------------------------------------------
// GetMultisampleTypes
// Finds out which numbers of samples there are pixel formats for.
// ------------------------------------------------------------------------
bool GetMultisampleTypes(std::vector<uint32>& Types)
{
	Types.clear();

	if(!WGLIsExtensionSupported("WGL_ARB_multisample"))
		return false;

	PFNWGLCHOOSEPIXELFORMATARBPROC pChoosePixelFormat = (PFNWGLCHOOSEPIXELFORMATARBPROC)wglGetProcAddress("wglChoosePixelFormatARB");
	if(!pChoosePixelFormat)
		return false;

	HDC hDC = GetDC(NULL);

	uint32 nSamples = 2;
	while(true)
	{
		float aFloatAttributes[] = { 0.0f, 0.0f };
		int aIntAttributes[] =
		{
			WGL_SAMPLES_ARB, 0,		// set below
			WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
			WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
			WGL_ACCELERATION_ARB, WGL_FULL_ACCELERATION_ARB,
			WGL_COLOR_BITS_ARB, 24,
			WGL_ALPHA_BITS_ARB, 8,
			WGL_DEPTH_BITS_ARB, 16,
			WGL_STENCIL_BITS_ARB, 0,
			WGL_DOUBLE_BUFFER_ARB, GL_TRUE,
			WGL_SAMPLE_BUFFERS_ARB, GL_TRUE,
			0, 0
		};		aIntAttributes[1] = nSamples;


		int nFormat;
		UINT nNumFormats;
		if(!pChoosePixelFormat(hDC, aIntAttributes, aFloatAttributes, 1, &nFormat, &nNumFormats) || nNumFormats < 1)
			break;

		Types.push_back(nSamples);
		nSamples += 2;
	}

	ReleaseDC(NULL, hDC);

	return Types.size() != 0;
}

// ------------------------------------------------------------ //
// Set up the pixel format for windoze
// ------------------------------------------------------------ //
BOOL SetDCPixelFormat(HDC hDC)
{
	int nPixelFormat;
	PIXELFORMATDESCRIPTOR pfd = {
		sizeof(PIXELFORMATDESCRIPTOR),
		1, // Version
		PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
		PFD_TYPE_RGBA,
		24, // Bit depth
		0, 0, 0, 0, 0, 0,
		0, 0,
		0, 0, 0, 0, 0,
		32, // ZBuffer size
		1, // Stencil bits
		0,
		PFD_MAIN_PLANE,
		0,
		0, 0, 0 };

	nPixelFormat = ChoosePixelFormat(hDC, &pfd);
	if(nPixelFormat == 0)
		return FALSE;
		
	return SetPixelFormat(hDC, nPixelFormat, &pfd);
}

BOOL SetDCPixelFormat(HDC hDC, const int* pIntAttributes, const float* pFloatAttributes)
{
	int nPixelFormat;
	if(!FindMultisampleFormat(pIntAttributes, pFloatAttributes, &nPixelFormat))
		return SetDCPixelFormat(hDC);

	PIXELFORMATDESCRIPTOR pfd = {
		sizeof(PIXELFORMATDESCRIPTOR),
		1, // Version
		PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL,
		PFD_TYPE_RGBA,
		24, // Bit depth
		0, 0, 0, 0, 0, 0,
		0, 0,
		0, 0, 0, 0, 0,
		32, // ZBuffer size
		1, // Stencil bits
		0,
		PFD_MAIN_PLANE,
		0,
		0, 0, 0 };

	return SetPixelFormat(hDC, nPixelFormat, &pfd);
}

// ------------------------------------------------------------------------
// SetupViewingParameters( GL-context, draw-structure )
// sets up the camera view for the the gl-context, lights and stuff
// ------------------------------------------------------------------------
void SetupViewingParameters(GLMContext *pContext, DrawStruct * pDrawStruct )
{
	RECT rect;
	float aspect;
	GLfloat diffuse[4], lightPos[4];
	int i;

	wglMakeCurrent(pContext->m_hDC, pContext->m_hglrc);

	GetClientRect(pContext->m_hWnd, &rect);
	aspect = (float)(rect.right - rect.left) / (rect.bottom - rect.top);

	// Set the viewport.
	glViewport(0, 0, rect.right, rect.bottom);

	// Setup the projection matrix.
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective((GLdouble)(pDrawStruct->m_FOV), aspect, 0.1f, 5000.0f);

	// Setup the ModelView matrix.
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	gluLookAt(VEC_EXPAND(pDrawStruct->m_ViewerPos),
		VEC_EXPAND(pDrawStruct->m_LookAt), 0.0f, 1.0f, 0.0f);

	// This puts it in Lithtech's (left-handed) coordinate system.
	glScalef(1.0f, 1.0f, -1.0f);	


    glGetFloatv(GL_MODELVIEW_MATRIX, viewMatrix);
    


	// Clear the screen.
	glClearColor(pContext->m_bgColor[0],pContext->m_bgColor[1],
				 pContext->m_bgColor[2],0.0f);

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	
	// Gouraud...
	glShadeModel(GL_SMOOTH);


	// ZBuffering on.
	glEnable(GL_DEPTH_TEST);

	if(pDrawStruct->m_bWireframe)
	{
		glDisable(GL_LIGHTING);

		glDisable(GL_CULL_FACE);

		glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	}
	else
	{
		// Setup lighting.
		glEnable(GL_LIGHTING);

		// Lights!
		for(i=0; i < MAX_GLM_LIGHTS; i++)
		{
			if(i < pDrawStruct->m_nLights)
			{
				diffuse[0] = (pDrawStruct->m_LightColors[i].x / 255.0f) * 0.7f;
				diffuse[1] = (pDrawStruct->m_LightColors[i].y / 255.0f) * 0.7f;
				diffuse[2] = (pDrawStruct->m_LightColors[i].z / 255.0f) * 0.7f;
				diffuse[3] = 1.0f;

				// Directional lights.
				lightPos[0] = pDrawStruct->m_LightPositions[i].x;
				lightPos[1] = pDrawStruct->m_LightPositions[i].y;
				lightPos[2] = -pDrawStruct->m_LightPositions[i].z;
				lightPos[3] = 0.0f;

				glLightfv(GL_LIGHT0+i, GL_AMBIENT, g_GlobalAmbientColor);
				glLightfv(GL_LIGHT0+i, GL_DIFFUSE, diffuse);
				glLightfv(GL_LIGHT0+i, GL_POSITION, lightPos);
				glEnable(GL_LIGHT0+i);
			}
			else
			{
				glDisable(GL_LIGHT0+i);
			}
		}

		// Cull faces.
		glFrontFace(GL_CCW);
		glEnable(GL_CULL_FACE);

		// Set the polygon mode.
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}
}

// ------------------------------------------------------------ //
// CreateGLMContext( anonymous-window )
// Creates a GL-context from a window.
// ------------------------------------------------------------ //
GLM_CONTEXT CreateGLMContext(void *phWnd, const int* pIntAttributes, const float* pFloatAttributes)
{
	GLMContext *pContext;
	HDC hDC;
	HWND hWnd;

	// Set the pixel format.
	hWnd = (HWND)phWnd;
	hDC = GetDC(hWnd);
	if(!SetDCPixelFormat(hDC, pIntAttributes, pFloatAttributes))
	{
		ReleaseDC(hWnd, hDC);
		return NULL;
	}	

	pContext = new GLMContext;
	pContext->m_bgColor[0] = pContext->m_bgColor[1] = pContext->m_bgColor[2] = 0.0f;
	pContext->m_hWnd = hWnd;
	pContext->m_hDC = hDC;
	pContext->m_hglrc = wglCreateContext(pContext->m_hDC);
	wglMakeCurrent(pContext->m_hDC, pContext->m_hglrc);

	glHint(GL_MULTISAMPLE_FILTER_HINT_NV, GL_NICEST);

	return pContext;
}

// ------------------------------------------------------------------------
// Kill gl- context
// ------------------------------------------------------------------------
void DeleteGLMContext(GLM_CONTEXT hContext)
{
	GLMContext *pContext;

	pContext = (GLMContext*)hContext;

	wglMakeCurrent(pContext->m_hDC, NULL);
	wglDeleteContext(pContext->m_hglrc);
	ReleaseDC(pContext->m_hWnd, pContext->m_hDC);

	delete pContext;
}

// ------------------------------------------------------------------------
// DrawBox( color, min, max );
// ------------------------------------------------------------------------
static void DrawBox (DVector *pColor, DVector *pMin, DVector *pMax)
{
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	glColor3f (pColor->x, pColor->y, pColor->z);
	glBegin (GL_LINES);
		// top
		glVertex3f (pMin->x, pMin->y, pMin->z);
		glVertex3f (pMax->x, pMin->y, pMin->z);

		glVertex3f (pMax->x, pMin->y, pMin->z);
		glVertex3f (pMax->x, pMin->y, pMax->z);

		glVertex3f (pMax->x, pMin->y, pMax->z);
		glVertex3f (pMin->x, pMin->y, pMax->z);

		glVertex3f (pMin->x, pMin->y, pMax->z);
		glVertex3f (pMin->x, pMin->y, pMin->z);

		// bottom
		glVertex3f (pMax->x, pMax->y, pMax->z);
		glVertex3f (pMin->x, pMax->y, pMax->z);
		
		glVertex3f (pMin->x, pMax->y, pMax->z);
		glVertex3f (pMin->x, pMax->y, pMin->z);

		glVertex3f (pMin->x, pMax->y, pMin->z);
		glVertex3f (pMax->x, pMax->y, pMin->z);

		glVertex3f (pMax->x, pMax->y, pMin->z);
		glVertex3f (pMax->x, pMax->y, pMax->z);

		// sides

		glVertex3f (pMin->x, pMin->y, pMin->z);
		glVertex3f (pMin->x, pMax->y, pMin->z);

		glVertex3f (pMax->x, pMin->y, pMin->z);
		glVertex3f (pMax->x, pMax->y, pMin->z);

		glVertex3f (pMax->x, pMin->y, pMax->z);
		glVertex3f (pMax->x, pMax->y, pMax->z);

		glVertex3f (pMin->x, pMin->y, pMax->z);
		glVertex3f (pMin->x, pMax->y, pMax->z);

	glEnd();
}

// ------------------------------------------------------------------------
// DrawSphere( color, center, radius, sides, segments )
// draws the meridians and the parallels of a sphere
// ------------------------------------------------------------------------
static void DrawSphere(const LTVector *pColor, const LTVector *pCenter, float fRadius, uint32 nSides, uint32 nSegments)
{
	if(fRadius < 0.1f || nSides < 3 || nSegments < 3)
		return;

	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	glColor3f(VEC_EXPAND(*pColor));

	const LTVector vRight(1.0f, 0.0f, 0.0f);
	const LTVector vUp(0.0f, 1.0f, 0.0f);
	const LTVector vForward(0.0f, 0.0f, 1.0f);

	glBegin(GL_LINES);

		// from pole to pole
		for(uint32 i=0; i < nSides; i++)
		{
			float fSide = (float)i * MATH_CIRCLE / (float)nSides;
			LTVector vDir(cosf(fSide), 0.0f, sinf(fSide));
			LTVector vPrev = *pCenter + vUp * fRadius;

			for(uint32 j=1; j < nSegments; j++)
			{
				float fSegment = (float)j * MATH_PI / (float)(nSegments - 1);
				LTVector vCur = *pCenter + vDir * sinf(fSegment) * fRadius + vUp * cosf(fSegment) * fRadius;

				glVertex3f(VEC_EXPAND(vPrev));
				glVertex3f(VEC_EXPAND(vCur));
				vPrev = vCur;
			}
		}

		// around the up axis
		for(uint32 i=1; i < nSegments - 1; i++)
		{
			float fHeight = cosf((float)i * MATH_PI / (float)(nSegments - 1)) * fRadius;
			LTVector vRing = *pCenter + vUp * fHeight;
			float fRingRadius = sqrtf(fRadius * fRadius - fHeight * fHeight);
			LTVector vPrev = vRing + vRight * fRingRadius;

			for(uint32 j=1; j <= nSides; j++)
			{
				float fSide = (float)j * MATH_CIRCLE / (float)nSides;
				LTVector vCur = vRing + vRight * cosf(fSide) * fRingRadius + vForward * sinf(fSide) * fRingRadius;

				glVertex3f(VEC_EXPAND(vPrev));
				glVertex3f(VEC_EXPAND(vCur));
				vPrev = vCur;
			}
		}

	glEnd();
}

// ------------------------------------------------------------------------
// DrawOrientedBox( transform, half dimensions, color )
// ------------------------------------------------------------------------
static void DrawOrientedBox(const LTRigidTransform *pTransform, const LTVector *pHalfDims, const LTVector *pColor)
{
	LTVector vCorners[8];

	for(uint32 i=0; i < 8; i++)
	{
		float fX = (i & 4) ? -1.0f : 1.0f;
		float fY = (i & 2) ? -1.0f : 1.0f;
		float fZ = (i & 1) ? -1.0f : 1.0f;
		LTVector vCorner = LTVector(fX, fY, fZ) * *pHalfDims;
		vCorners[i] = *pTransform * vCorner;
	}

	// the corners of one side in the order of its outline
	uint32 nOutline[4] = { 0, 1, 3, 2 };

	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	glColor3f(VEC_EXPAND(*pColor));

	glBegin(GL_LINES);
		for(uint32 i=0; i < 4; i++)
		{
			uint32 nNext = (i + 1) % 4;

			glVertex3f(VEC_EXPAND(vCorners[nOutline[i]]));
			glVertex3f(VEC_EXPAND(vCorners[nOutline[nNext]]));

			glVertex3f(VEC_EXPAND(vCorners[nOutline[i] + 4]));
			glVertex3f(VEC_EXPAND(vCorners[nOutline[nNext] + 4]));

			glVertex3f(VEC_EXPAND(vCorners[i]));
			glVertex3f(VEC_EXPAND(vCorners[i + 4]));
		}
	glEnd();
}

// ------------------------------------------------------------------------
// DrawCapsule( color, transform, radius, length, segments, sides )
// ------------------------------------------------------------------------
static void DrawCapsule(const LTVector *pColor, const LTRigidTransform *pTransform, float fRadius, float fLength, uint32 nSegments, uint32 nSides)
{
	if(fRadius <= 0.0f || nSegments < 2 || nSides < 4)
		return;

	LTMatrix mTransform;
	pTransform->ToMatrix(mTransform);

	float gl_mat[16];
	ltmat_to_glmat(mTransform, gl_mat);

	std::vector<LTVector> aVertices;
	CShapes::CreateCapsuleWireframe(fRadius, fLength, nSegments, nSides, &aVertices);

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glMultMatrixf(gl_mat);

	glColor3f(VEC_EXPAND(*pColor));

	glBegin(GL_LINES);
		for(uint32 i=0; i < aVertices.size(); i++)
			glVertex3f(VEC_EXPAND(aVertices[i]));
	glEnd();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
}

// ------------------------------------------------------------------------
// DrawCone
// the tip is at the origin, the cone opens along Z
// ------------------------------------------------------------------------
bool DrawCone(float fRadius, float fHeight, uint32 nSides)
{
	std::vector<LTVector> aVertices;
	if(!CShapes::CreateCone(fRadius, fHeight, nSides, &aVertices, NULL))
		return false;

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// the faces
	{
		StateSet stateOffset(GL_POLYGON_OFFSET_FILL, TRUE);
		glPolygonOffset(1.0f, 1.0f);
		StateSet stateCullFace(GL_CULL_FACE, TRUE);

		glCullFace(GL_FRONT);
		glBegin(GL_TRIANGLE_FAN);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();

		glCullFace(GL_BACK);
		glBegin(GL_TRIANGLE_FAN);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();

		glPolygonOffset(0.0f, 0.0f);
	}

	// the outlines in another shade of the color
	{
		StateSet stateOffsetLine(GL_POLYGON_OFFSET_LINE, FALSE);
		StateSet stateOffsetFill(GL_POLYGON_OFFSET_FILL, FALSE);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		float aColor[4];
		glGetFloatv(GL_CURRENT_COLOR, aColor);
		aColor[0] *= 0.75f;
		aColor[1] *= 0.75f;
		aColor[2] *= 0.75f;
		aColor[3] = 1.0f;
		glColor4fv(aColor);

		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glBegin(GL_TRIANGLE_FAN);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}

	return true;
}

// ------------------------------------------------------------------------
// DrawOpenCylinder
// ------------------------------------------------------------------------
bool DrawOpenCylinder(float fRadius1, float fRadius2, float fHeight, uint32 nSides)
{
	std::vector<LTVector> aVertices;
	if(!CShapes::CreateOpenCylinder(fRadius1, fRadius2, fHeight, nSides, &aVertices, NULL))
		return false;

	std::vector<LTVector> aLines;
	if(!CShapes::CreateOpenCylinderWireframe(fRadius1, fRadius2, fHeight, nSides, &aLines))
		return false;

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// the faces
	{
		StateSet stateOffset(GL_POLYGON_OFFSET_FILL, TRUE);
		glPolygonOffset(1.0f, 1.0f);
		StateSet stateCullFace(GL_CULL_FACE, TRUE);

		glCullFace(GL_FRONT);
		glBegin(GL_TRIANGLE_STRIP);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();

		glCullFace(GL_BACK);
		glBegin(GL_TRIANGLE_STRIP);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();

		glPolygonOffset(0.0f, 0.0f);
	}

	// the outlines in another shade of the color
	{
		StateSet stateOffsetLine(GL_POLYGON_OFFSET_LINE, FALSE);
		StateSet stateOffsetFill(GL_POLYGON_OFFSET_FILL, FALSE);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		float aColor[4];
		glGetFloatv(GL_CURRENT_COLOR, aColor);
		aColor[0] *= 1.75f;
		aColor[1] *= 1.75f;
		aColor[2] *= 1.75f;
		aColor[3] = 1.0f;
		glColor4fv(aColor);

		glBegin(GL_LINES);
			for(uint32 i=0; i < aLines.size(); i++)
				glVertex3f(VEC_EXPAND(aLines[i]));
		glEnd();
	}

	return true;
}

// ------------------------------------------------------------------------
// DrawFlatArc
// in the XY plane, the angles are in radians
// ------------------------------------------------------------------------
bool DrawFlatArc(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 nSides)
{
	std::vector<LTVector> aVertices;
	if(!CShapes::CreateFlatArc(fStartAngle, fEndAngle, fRadius1, fRadius2, nSides, &aVertices, NULL))
		return false;

	std::vector<LTVector> aLines;
	if(!CShapes::CreateFlatArcWireframe(fStartAngle, fEndAngle, fRadius1, fRadius2, nSides, &aLines))
		return false;

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// the faces
	{
		StateSet stateOffset(GL_POLYGON_OFFSET_FILL, TRUE);
		glPolygonOffset(1.0f, 1.0f);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		glBegin(GL_TRIANGLE_STRIP);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));
		glEnd();

		glPolygonOffset(0.0f, 0.0f);
	}

	// the outlines in another shade of the color
	{
		StateSet stateOffsetLine(GL_POLYGON_OFFSET_LINE, FALSE);
		StateSet stateOffsetFill(GL_POLYGON_OFFSET_FILL, FALSE);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		float aColor[4];
		glGetFloatv(GL_CURRENT_COLOR, aColor);
		aColor[0] *= 0.75f;
		aColor[1] *= 0.75f;
		aColor[2] *= 0.75f;
		aColor[3] = 1.0f;
		glColor4fv(aColor);

		glBegin(GL_LINES);
			for(uint32 i=0; i < aLines.size(); i++)
				glVertex3f(VEC_EXPAND(aLines[i]));
		glEnd();
	}

	return true;
}

// ------------------------------------------------------------------------
// DrawPlaneYZ
// ------------------------------------------------------------------------
bool DrawPlaneYZ(float fWidth, float fHeight, uint32 nWidthSegments, uint32 nHeightSegments)
{
	std::vector<LTVector> aVertices;
	std::vector<LTVector> aNormals;
	if(!CShapes::CreatePlaneYZ(fWidth, fHeight, nWidthSegments, nHeightSegments, &aVertices, &aNormals))
		return false;

	std::vector<LTVector> aLines;
	if(!CShapes::CreatePlaneYZWireframe(fWidth, fHeight, nWidthSegments, nHeightSegments, &aLines))
		return false;

	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateTexture2D(GL_TEXTURE_2D, FALSE);
	StateSet stateTexture1D(GL_TEXTURE_1D, FALSE);
	StateSet stateBlend(GL_BLEND, TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// the faces
	{
		StateSet stateOffset(GL_POLYGON_OFFSET_FILL, TRUE);
		glPolygonOffset(1.0f, 1.0f);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		glBegin(GL_TRIANGLE_STRIP);
			for(uint32 i=0; i < aVertices.size(); i++)
				glVertex3f(VEC_EXPAND(aVertices[i]));

		glPolygonOffset(0.0f, 0.0f);
		glEnd();
	}

	// the outlines in another shade of the color
	{
		StateSet stateOffsetLine(GL_POLYGON_OFFSET_LINE, FALSE);
		StateSet stateOffsetFill(GL_POLYGON_OFFSET_FILL, FALSE);
		StateSet stateCullFace(GL_CULL_FACE, FALSE);

		float aColor[4];
		glGetFloatv(GL_CURRENT_COLOR, aColor);
		aColor[0] *= 0.75f;
		aColor[1] *= 0.75f;
		aColor[2] *= 0.75f;
		aColor[3] = 1.0f;
		glColor4fv(aColor);

		glBegin(GL_LINES);
			for(uint32 i=0; i < aLines.size(); i++)
				glVertex3f(VEC_EXPAND(aLines[i]));
		glEnd();
	}

	return true;
}

// ------------------------------------------------------------------------
// Draw an LOD piece 
// 
// ------------------------------------------------------------------------
static void DrawPiece(PieceLOD *pPiece, TVert *pVerts, DrawStruct* pStruct)
{
	DWORD count;
	ModelTri *pCurTri;
	DVector *v[3];
	uint32 i;

#line 521
	LTASSERT(pPiece, "DrawPiece");
	LTASSERT(pVerts, "DrawPiece");
	LTASSERT(pStruct, "DrawPiece");
	if(!pPiece || !pVerts || !pStruct)
		return;

	// Draw the tris.
	pCurTri = pPiece->m_Tris.GetArray();
	count = pPiece->m_Tris.GetSize();

	while(count)
	{
		count--;
        
		v[0] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX0]].m_vPos;
		v[1] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX1]].m_vPos;
		v[2] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX2]].m_vPos;
		
		for(i=0; i < 3; i++)
		{
			glNormal3f(VEC_EXPAND(pVerts[pCurTri->m_Indices[2-i]].m_vNormal));
			glVertex3f(VEC_EXPAND(*v[i]));
		}
		
		pCurTri++;
	}
}


// ------------------------------------------------------------------------
// Draw an LOD piece 
// 
// ------------------------------------------------------------------------
static void DrawPieceVertexColors(PieceLOD *pPiece, TVert *pVerts, DrawStruct* pStruct)
{
	DWORD count;
	ModelTri *pCurTri;
	DVector *v[3], *c[3];
	uint32 i;

	// Draw the tris.
	pCurTri = pPiece->m_Tris.GetArray();
	count = pPiece->m_Tris.GetSize();

	while(count)
	{
		count--;
        
		v[0] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX0]].m_vPos;
		v[1] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX1]].m_vPos;
		v[2] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX2]].m_vPos;
		c[0] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX0]].m_vColor;
		c[1] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX1]].m_vColor;
		c[2] = &pVerts[pCurTri->m_Indices[GLM_TRI_INDEX2]].m_vColor;
		
		for(i=0; i < 3; i++)
		{
			glColor3f(VEC_EXPAND(*c[i]));
			glNormal3f(VEC_EXPAND(pVerts[pCurTri->m_Indices[2-i]].m_vNormal));
			glVertex3f(VEC_EXPAND(*v[i]));
		}
		
		pCurTri++;
	}
}							

// ------------------------------------------------------------------------
// set-vertex-color-based-on-bone-weight( model, render-data, bone-index)
// sets a grey intensity based on the vertex weight for bone index. 
// ------------------------------------------------------------------------
BOOL SetVertexColorBasedOnBoneWeight(Model     *pModel,
 									 GVPStruct *pStruct, 
									 set<int> &requested_bones )
{
	DWORD       i, j, k;
	ModelPiece *pPiece;
	TVert      *pCurOut;
	ModelVert  *pVert;
	PieceLOD   *pLOD;
	NewVertexWeight *pWeight;
	
	// was pstruct set up right?
	if(!pStruct->m_Vertices)
		return FALSE;

	// Copy the vertex positions over.
	pCurOut = (TVert*)pStruct->m_Vertices;


	for(i=0; i < pModel->NumPieces(); i++)
	{
		pPiece = pModel->GetPiece(i);
		pLOD = pPiece->GetLOD(pStruct->m_CurrentLODDist);

		for(j=0; j < pLOD->m_Verts; j++)
		{
			pVert = &pLOD->m_Verts[j];
			// Create Color based on vertex weight and selected bone        
			if(pVert->m_nWeights > 0)
			{
				pCurOut->m_vColor.Init(0.0f,0.0f,0.0f);

				for(k=0; k < pVert->m_nWeights; k++)
				{
					pWeight = &pVert->m_Weights[k];
#line 627
					ASSERT(pWeight->m_iNode < pModel->NumNodes());

					// if the weight influence is in the requested bone set, create a color 
					// for it on the vertex. 
					if( requested_bones.find( pWeight->m_iNode ) != requested_bones.end())
					{	
						LTVector intensity(pWeight->m_Vec[3],pWeight->m_Vec[3],pWeight->m_Vec[3]);

						// turn the vector red if weight is over one.
						if( pWeight->m_Vec[3] > 1.0 )
							intensity.y = intensity.z = 0.0f ;
						
						pCurOut->m_vColor += intensity;
					}
				}	
			}
			pCurOut ++ ;
		}// for every vertex
	}// for every piece

	return TRUE;
}
// ------------------------------------------------------------------------
// DrawModelPolies( )
// ------------------------------------------------------------------------
void DrawModelPolies(AnimTracker **pTrackers,
							DWORD nTrackers, 
							DMatrix *pRootTransform,
							DrawStruct* pStruct,
							bool bAttachment)
{
	DWORD i, j, nWantedVerts;
	ModelPiece *pPiece;
	TVert *pCurVert;
	PieceLOD *pLOD;
	DVector v1, v2;
	Model *pModel;

	nTrackers = DMIN(nTrackers, MAX_GVP_ANIMS);
	if(nTrackers == 0)
		return;

	pModel = pTrackers[0]->m_TimeRef.m_pModel;
	if(!pModel)
		return;

	GVPStruct gvp;
	static CMoArray<TVert> tVerts;

	float current_lod_dist = pStruct->m_CurrentLODDist ;

	// Size our list.
	nWantedVerts = pModel->GetTotalNumVerts() * 2;
	if(tVerts.GetSize() < nWantedVerts)
	{
		if(!tVerts.SetSize(nWantedVerts))
			return;
	}

	// Use the model code to setup the vertices.
	gvp.m_nAnims = 0;
	for(i=0; i < nTrackers; i++)
	{
		gvp.m_Anims[i] = pTrackers[i]->m_TimeRef;
		gvp.m_nAnims++;
	}

	gvp.m_VertexStride = sizeof(TVert);
	gvp.m_Vertices = tVerts.GetArray();
	gvp.m_BaseTransform = *pRootTransform;
	gvp.m_iLOD = pStruct->m_iLOD;
	gvp.m_CurrentLODDist = pStruct->m_CurrentLODDist ;

	TVert* pEndVert;

	if(!pModel->AlternateGetVertexPositions(&gvp, true, true, pStruct->m_bDrawOriginalModel != FALSE, pStruct->m_bMovementEncoding, (void**)&pEndVert))
		return;

	if( pStruct->m_bDrawVertexWeights && !bAttachment )
	{
		set<int> selected_nodes ;
		// find the selected nodes 
		for( i = 0 ; i < pModel->NumNodes() ; i ++ )
		{
			if( pStruct->m_SelectedNodes[ i ] )
			{
				selected_nodes.insert( i );
			}
		}	

		SetVertexColorBasedOnBoneWeight(pModel, &gvp, selected_nodes  );
	}

// defaults 
	static GLfloat ambient[4] = {0.2f, 0.2f, 0.2f,1.0f} ;
	static GLfloat diffuse[4] = {0.8f, 0.8f, 0.8f,1.0f} ;
	static GLfloat spec[4]    = {0.0f, 0.0f, 0.0f,1.0f};
	static GLfloat emiss[4]   = {0.0f, 0.0f, 0.0f,1.0f}; 
	static GLfloat shine      = 0.0f;

	pCurVert  = tVerts.GetArray() ;
	int NumPieces = pModel->NumPieces() ;
	
	// for every piece 
	if( pStruct->m_bDrawModel )
	{
		for( int iPieceCnt = 0 ; iPieceCnt < NumPieces ; iPieceCnt++ )
		{
			pPiece = pModel->GetPiece( iPieceCnt );
			if( !pPiece )
				continue;
 
			// get the current draw lod
			pLOD = pPiece->GetLOD( current_lod_dist );
			if( !pLOD )
				continue;

			// ------------------------------------------------------------------------
			// If we want to draw the vertex weights instead of the effect of light on 
			// the model we turn off lights, and material.
			// ------------------------------------------------------------------------
			if( pStruct->m_bDrawVertexWeights )
			{
				glDisable(GL_LIGHTING);
				glDisable(GL_CULL_FACE);	

				glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
				glBegin( GL_TRIANGLES );
				DrawPieceVertexColors( pLOD, pCurVert, pStruct );
				glEnd();
			}
			else
			{
				glMaterialfv( GL_FRONT, GL_DIFFUSE, diffuse );
				glMaterialfv( GL_FRONT, GL_AMBIENT, ambient );
				glMaterialfv( GL_FRONT, GL_SPECULAR, spec );
				glMaterialfv( GL_FRONT, GL_SHININESS, &shine );
				glMaterialfv( GL_FRONT, GL_EMISSION, emiss );
				// draw the geometry normally
				glBegin( GL_TRIANGLES );
				DrawPiece( pLOD, pCurVert, pStruct );
				glEnd();
			}

			// step on to the next lump
			pCurVert += pLOD->NumVerts() ;
		}
	}

	if( bAttachment )
		return;

	// Draw vertex normals.
	if(pStruct->m_bNormals)
	{
		StateSet stateLighting(GL_LIGHTING, FALSE);
		StateSet stateCull(GL_CULL_FACE, FALSE);
		glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glColor3f(0.0f, 1.0f, 0.0f);

		pCurVert = tVerts.GetArray();
		for(i=0; i < pModel->NumPieces(); i++)
		{
			pPiece = pModel->GetPiece(i);
			if( !pPiece )
				continue;

			pLOD = pPiece->GetLOD( current_lod_dist );
			if( pLOD == NULL ) break ;

			for(j=0; j < pLOD->NumVerts(); j++)
			{
				v1 = pCurVert->m_vPos;
				v2 = v1 + pCurVert->m_vNormal * 5.0f;

				glBegin(GL_LINES);
					glVertex3f(VEC_EXPAND(v1));
					glVertex3f(VEC_EXPAND(v2));
				glEnd();

				pCurVert++;
			}
		}
	}

	// If there are any selections, draw those too.
	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateDepth(GL_DEPTH_TEST, FALSE);
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	if(pStruct->m_SelectedPieces)
	{
		glColor3f(1.0f, 1.0f, 0.0f);
		glBegin(GL_TRIANGLES);

			pCurVert = tVerts.GetArray();
			for(i=0; i < pModel->NumPieces(); i++)
			{
				pPiece = pModel->GetPiece(i);
				if( !pPiece )
					continue;

				pLOD = pPiece->GetLOD( current_lod_dist);
				if( !pLOD )
					continue;
				
				if(pStruct->m_SelectedPieces[i])
				{
					DrawPiece(pLOD, pCurVert, pStruct );
				}

				pCurVert += pLOD->NumVerts();
			}

		glEnd();
	}
}

// ------------------------------------------------------------------------
// Draw a line 
// ------------------------------------------------------------------------
void DrawArrow(float r, float g, float b, DVector pos, DVector vec, float length)
{
	DVector pos2;

	glColor3f(r, g, b);

	pos2 = pos + vec*length;
	glBegin(GL_LINES);
		glVertex3f(VEC_EXPAND(pos));
		glVertex3f(VEC_EXPAND(pos2));
	glEnd();
}

// ------------------------------------------------------------------------
// DrawCoordSys
// draw the rotation basis at pos, r/g/b = X/Y/Z
// ------------------------------------------------------------------------
static void DrawCoordSys(DMatrix *pMat, float arrowLength)
{
	DVector up, right, forward;
	DVector pos;
	StateSet stateDepthTest(GL_DEPTH_TEST, FALSE);
	StateSet Lighting( GL_LIGHTING, FALSE );

	pMat->GetBasisVectors(&right, &up, &forward);
	pos.x = pMat->m[0][3];
	pos.y = pMat->m[1][3];
	pos.z = pMat->m[2][3];

	DrawArrow(1.0f, 0.0f, 0.0f, pos, right, arrowLength);
	DrawArrow(0.0f, 1.0f, 0.0f, pos, up, arrowLength);
	DrawArrow(0.0f, 0.0f, 1.0f, pos, forward, arrowLength);
}

// ------------------------------------------------------------------------
// RecurseAndDrawSkeleton()
// ------------------------------------------------------------------------
void RecurseAndDrawSkeleton(DrawStruct *pStruct, 
							ModelNode  *pNode, 
							LTVector    curNodePos, 
							BOOL       bChainStarted)
{
	DVector myPos;
	DWORD i;
	Model *pModel;
	BYTE nSelected;
	LTMatrix mat ;
	float fEvaledVal;

	pModel = pStruct->GetModel();

	// Transform the position.
	if( !pStruct->m_bDrawOriginalModel )
		mat = *pModel->GetTransform(pNode->GetNodeIndex());
	else
		mat = pNode->GetGlobalTransform();

	mat.GetTranslation( myPos );

	if(bChainStarted)
	{
		// The chain has already started so draw a line.
		glBegin(GL_LINES);
			glColor3f(1.0f, 1.0f, 1.0f);
			glVertex3f(VEC_EXPAND(curNodePos));
			glColor3f(0.2f, 0.2f, 0.2f);
			glVertex3f(VEC_EXPAND(myPos));
		glEnd();
	}

	// Draw a point, a large one if the node is selected
	nSelected = pStruct->m_SelectedNodes[pNode->GetNodeIndex()];
	fEvaledVal= pNode->m_EvalState == ModelNode::kIgnore ? 0.5f : 1.0f ;

	if(nSelected & 2)
	{
		glEnable(GL_POINT_SMOOTH);
		glPointSize(16.0f);
	}
	else if(nSelected & 1)
	{
		glDisable(GL_POINT_SMOOTH);
		glPointSize(8.0f);
	}
	else
	{
		glDisable(GL_POINT_SMOOTH);
		glPointSize(4.0f);
	}

	glBegin(GL_POINTS);

	if(nSelected & 2)
	{
		// purple
		glColor3f(fEvaledVal, 0.0f, fEvaledVal);
	}
	else if(nSelected & 1)
	{
		// yellow
		glColor3f(fEvaledVal, 1.0f, 0.0f);
	}
	else
	{
		// not yellow
		glColor3f(0.0f, 1.0f, fEvaledVal);
	}

	glVertex3f(VEC_EXPAND(myPos));

	glEnd();

	if((nSelected & 3) == 3)
	{
		glDisable(GL_POINT_SMOOTH);
		glPointSize(8.0f);
		glBegin(GL_POINTS);
			glColor3f(fEvaledVal, 1.0f, 0.0f);
			glVertex3f(VEC_EXPAND(myPos));
		glEnd();
	}

	if(nSelected)
		DrawCoordSys( &mat, 6.0f );

	// Go into the children.
	for(i=0; i < pNode->m_Children; i++)
	{
		RecurseAndDrawSkeleton(pStruct, pNode->m_Children[i], myPos, TRUE);
	}
}

// ------------------------------------------------------------------------
// DrawSkeleton( draw-struct );
// recursively draws the skeleton, showing selected nodes with a large point and
// a coord-sys representation.
// ------------------------------------------------------------------------
void DrawSkeleton(DrawStruct *pStruct)
{
	StateSet stateLighting(GL_LIGHTING, FALSE);
	StateSet stateCull(GL_CULL_FACE, FALSE);
	StateSet stateDepth(GL_DEPTH_TEST, FALSE);
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	
	LTVector curNodePos;
	curNodePos.Init();
	RecurseAndDrawSkeleton(pStruct, pStruct->GetModel()->GetRootNode(), curNodePos, FALSE);
}

// ------------------------------------------------------------------------
// ltmat_to_glmat( lt-mat in, gl-mat out)
//
// convert a lithtech mat to a gl mat. basically transposes the matrix.
// ------------------------------------------------------------------------
void ltmat_to_glmat( const LTMatrix &mat, float *gl_mat )
{
	int cnt = 0 ;

	for( int row = 0 ; row < 4 ; row ++ )
	for( int col = 0 ; col < 4 ; col++ )
	{
		gl_mat[cnt] = mat.m[col][row];
		cnt ++ ;
	}
}

// ------------------------------------------------------------------------
// DrawPhysicsShapes( model )
// Draw the physics shapes of all the nodes.
// ------------------------------------------------------------------------
void DrawPhysicsShapes(Model *pModel)
{
	const LTVector vColor(1.0f, 1.0f, 1.0f);
	const LTVector vSelectedColor(1.0f, 1.0f, 0.0f);

	for(uint32 i=0; i < pModel->NumNodes(); i++)
	{
		ModelNode *pNode = pModel->GetNode(i);
		if(pNode->m_Physics.m_Shapes.size() == 0)
			continue;

		const LTMatrix& mNode = *pModel->GetTransform(pNode->GetNodeIndex());
		LTRigidTransform tNode;
		tNode.FromMatrixNoScale(mNode);

		for(std::vector<CModelPhysicsShape*>::const_iterator it = pNode->m_Physics.m_Shapes.begin(); it != pNode->m_Physics.m_Shapes.end(); it++)
		{
			CModelPhysicsShape *pShape = *it;
			if(!pShape)
				continue;

			LTRigidTransform tShape = tNode * pShape->m_tTransform;

			switch(pShape->GetType())
			{
			case CModelPhysicsShape::eShape_Capsule:
				{
					const CPhysicsCapsule *pCapsule = (const CPhysicsCapsule*)pShape;
					float fRadius = pCapsule->m_fRadius;
					float fLength = pCapsule->m_fLength;
					int nSegments = (int)(fLength / fRadius * 4.0f);
					nSegments = LTMAX(2, nSegments);
					nSegments = LTMIN(8, nSegments);
					DrawCapsule(pShape->m_bShapeFlag ? &vSelectedColor : &vColor, &tShape, fRadius, fLength, nSegments, 8);
				}
				break;

			case CModelPhysicsShape::eShape_Box:
				DrawOrientedBox(&tShape, &((const CPhysicsBox*)pShape)->m_vHalfDims, pShape->m_bShapeFlag ? &vSelectedColor : &vColor);
				break;

			case CModelPhysicsShape::eShape_Sphere:
				DrawSphere(pShape->m_bShapeFlag ? &vSelectedColor : &vColor, &tShape.m_vPos, ((const CPhysicsSphere*)pShape)->m_fRadius, 10, 10);
				break;
			}
		}
	}
}

// ------------------------------------------------------------------------
// DrawConstraints( model )
// Draw the physics constraints between the nodes.
// ------------------------------------------------------------------------
static void DrawConstraints(Model *pModel)
{
#line 1088
	LTASSERT(pModel, "DrawConstraints");
	if(!pModel)
		return;

	for(uint32 i=0; i < pModel->m_Physics.m_Constraints.size(); i++)
	{
		switch(pModel->m_Physics.m_Constraints[i]->GetType())
		{
		case CModelConstraint::eConstraint_Ragdoll:
			{
				ModelNode *pNode1 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode1.c_str());
				ModelNode *pNode2 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode2.c_str());
				DrawConstraintRagdoll((const CPhysicsRagdoll*)pModel->m_Physics.m_Constraints[i], pModel, pNode1, pNode2);
			}
			break;

		case CModelConstraint::eConstraint_LimitedHinge:
			{
				ModelNode *pNode1 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode1.c_str());
				ModelNode *pNode2 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode2.c_str());
				DrawConstraintLimitedHinge((const CPhysicsLimitedHinge*)pModel->m_Physics.m_Constraints[i], pModel, pNode1, pNode2);
			}
			break;

		case CModelConstraint::eConstraint_StiffSpring:
			{
				ModelNode *pNode1 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode1.c_str());
				ModelNode *pNode2 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode2.c_str());
				DrawConstraintStiffSpring((const CPhysicsStiffSpring*)pModel->m_Physics.m_Constraints[i], pModel, pNode1, pNode2);
			}
			break;

		case CModelConstraint::eConstraint_BallAndSocket:
			{
				ModelNode *pNode1 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode1.c_str());
				ModelNode *pNode2 = pModel->FindNode(pModel->m_Physics.m_Constraints[i]->m_sNode2.c_str());
				DrawConstraintBallAndSocket((const CPhysicsBallAndSocket*)pModel->m_Physics.m_Constraints[i], pModel, pNode1, pNode2);
			}
			break;
		}
	}
}

void DrawSocket(DrawStruct *pStruct, ModelSocket *pSocket)
{
	LTMatrix socketTransform;
	Model *pModel;

	LTBOOL bSelected = pStruct->m_SelectedNodes[pSocket->m_iNode];

	if(!bSelected)
	{
		glLineStipple(2, 0x1111); // Dotted lines.
		glEnable(GL_LINE_STIPPLE);
	}
	else 
		glLineWidth(2.0f);


	pModel = pStruct->GetModel();

	if(pModel->GetSocketTransform(pSocket, &socketTransform))
	{
		DrawCoordSys(&socketTransform, 10.0f);
	}

	if(!bSelected) {
		glDisable(GL_LINE_STIPPLE);
		glLineStipple(1, 0xFFFF);
	}
	glLineWidth(1.0f);
}

// ------------------------------------------------------------------------
// DrawAttachement( model, socket-transform, solid, draw-context )
// Draw the model attached to a socket.
// ------------------------------------------------------------------------
static void DrawAttachment(Model *pAttachment,
                           DMatrix *pTransform,
                           BOOL bSolid,
                           DrawStruct* pStruct)
{
	AnimTracker tracker, *pTracker;
	StateSet stateLighting(GL_LIGHTING, bSolid);
	StateSet stateCull(GL_CULL_FACE, bSolid);
	StateSet stateDepth(GL_DEPTH_TEST, bSolid);
	GLenum eOldPolyMode;
	glGetIntegerv(GL_POLYGON_MODE, (int *)&eOldPolyMode);
	glPolygonMode(GL_FRONT_AND_BACK, (bSolid) ? GL_FILL : GL_LINE);

	tracker.m_TimeRef.Init(pAttachment, 0, 0, 0, 0, 0.0f);
	pTracker = &tracker;

	DrawModelPolies(&pTracker,
                    1,
                    pTransform,
                    pStruct,
                    true);

	glPolygonMode(GL_FRONT_AND_BACK, eOldPolyMode);
}


static void DrawSocketsAndAttachments(DrawStruct *pStruct)
{
	uint32 i;
	ModelSocket *pSocket;
	Model *pModel;
	TransformMaker tMaker;
	LTMatrix mSocket;

	pModel = pStruct->GetModel();
	pModel->ResetNodeEvalState();

	// tag the nodes to eval.
	for(i=0; i < pModel->NumSockets(); i++)
	{
		pSocket = pModel->GetSocket(i);

		pModel->SetupNodeEvalStateFromNode( pSocket->m_iNode );
	}

	// Setup transforms.  
	pStruct->SetupTransformMaker(&tMaker);
	
	if(pStruct->m_bMovementEncoding && !tMaker.SetupMovementEncoding())
		return;
	if(!tMaker.SetupTransforms())
		return;

	
	for(i=0; i < pModel->NumSockets(); i++)
	{
		pSocket = pModel->GetSocket(i);
		
		if(pStruct->m_bDrawAttachments && pSocket->m_pAttachment)
		{
			if(pModel->GetSocketTransform(pSocket, &mSocket))
			{
				DrawAttachment(
					pSocket->m_pAttachment, 
					&mSocket, 
					pStruct->m_bSolidAttachments,
                    pStruct);
			}
		}

		if(pStruct->m_bDrawSockets)
		{
			DrawSocket(
				pStruct, 
				pSocket);
		}
	}
}



// ------------------------------------------------------------------------
// DrawModel
// Entry point for rendering the model.
// ------------------------------------------------------------------------
void DrawModel(GLM_CONTEXT hContext, DrawStruct *pStruct)
{
	StateSet stateMultisample(GL_MULTISAMPLE_ARB, TRUE);
	DMatrix baseTransform;
	Model *pModel;

	pModel = pStruct->GetModel();
	if(!pModel)
		return;

	// Draw the model.
	Mat_Identity(&baseTransform);
    
	DrawModelPolies(pStruct->m_Times,
                    pStruct->NumValidTimes(),
                    &baseTransform,
                    pStruct,
                    false);

	// The rest is drawn over the model.
	glClear(GL_DEPTH_BUFFER_BIT);

	if(pStruct->m_bDrawPhysicsConstraints)
	{
		DrawConstraints(pStruct->GetModel());
	}

	if(pStruct->m_bDrawSkeleton)
	{
		DrawSkeleton(pStruct);
	}

	// Draw sockets.
	if(pStruct->m_bDrawAttachments || pStruct->m_bDrawSockets)
	{
		DrawSocketsAndAttachments(pStruct);
	}

	if(pStruct->m_bDrawPhysicsShapes)
	{
		DrawPhysicsShapes(pStruct->GetModel());
	}

	// The dims move with the model.
	LTVector vCenter = LTVector::GetIdentity();
	if(pStruct->m_bMovementEncoding)
	{
		pModel->GetTransform(pModel->GetRootNode()->GetNodeIndex())->GetTranslation(vCenter);
	}

	if (pStruct->m_bDims)
	{
		LTVector vDims = pModel->GetAnimInfo(pStruct->m_Times[0]->m_TimeRef.m_Prev.m_iAnim)->m_pAnim->m_vDims;
		LTVector vMin = vCenter - vDims;
		LTVector vMax = vCenter + vDims;
		DrawBox (&pStruct->m_DimsColor, &vMin, &vMax);
	}

	if (pStruct->m_bAnimBox)
	{
		DrawSphere(&pStruct->m_DimsColor, &vCenter, pModel->GetAnimInfo(pStruct->m_Times[0]->m_TimeRef.m_Prev.m_iAnim)->m_pAnim->m_fVisRadius, 10, 10);
	}
}

// ----------------------------------------------------------
// SetGLMBackgroundColor( gl-context, COLORREF )
// ----------------------------------------------------------
void SetGLMBackgroundColor( GLM_CONTEXT hContext, COLORREF win_color )
{
	GLMContext *pContext ;
	unsigned char *pColDecomp = (unsigned char*)&win_color;

	if(!(pContext = (GLMContext*)hContext))
	{
#line 1355
		ASSERT( pContext != NULL ); // let windows deal with this error.
		return ;
	}

	// unitize
	pContext->m_bgColor[0] = pColDecomp[0]/255.0f;
	pContext->m_bgColor[1] = pColDecomp[1]/255.0f;
	pContext->m_bgColor[2] = pColDecomp[2]/255.0f;

}


// ----------------------------------------------------------
// SetGLMBackgroundColor( gl-context, COLORREF )
// ----------------------------------------------------------
void SetGLMBackgroundColor( GLM_CONTEXT hContext, float *color )
{
	GLMContext *pContext ;
	if(!(pContext = (GLMContext*)hContext))
	{
#line 1375
		ASSERT( pContext != NULL ); // let windows deal with this error.
		return ;
	}

	pContext->m_bgColor[0] = color[0];
	pContext->m_bgColor[1] = color[1];
	pContext->m_bgColor[2] = color[2];

}




BOOL DrawStruct::SetupTransformMaker(TransformMaker *pMaker)
{
	DWORD i;

	pMaker->m_nAnims = 0;
	for(i=0; i < NUM_ANIM_INFOS && pMaker->m_nAnims < MAX_GVP_ANIMS; i++)
	{
		if(m_Times[i]->m_TimeRef.m_pModel)
		{
			pMaker->m_Anims[pMaker->m_nAnims] = m_Times[i]->m_TimeRef;
			pMaker->m_nAnims++;
		}
	}

	return pMaker->m_nAnims > 0;
}


DWORD DrawStruct::NumValidTimes()
{
	DWORD i, nTimes;

	nTimes = 0;
	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		if(!m_Times[i]->m_TimeRef.m_pModel)
			break;

		++nTimes;
	}

	return nTimes;
}

// ------------------------------------------------------------------------
// DrawWorldCoordSys
// draws the axes of the world, the positive halves are brighter
// ------------------------------------------------------------------------
void DrawWorldCoordSys() 
{
	const float fGridSize = 120.0f;

	StateSet stateLighting(GL_LIGHTING, FALSE);

	glColor3f(.3f,.3f,.3f);
	glLineWidth( 3.0f );

	glBegin(GL_LINES);

		// draw axis 
		glColor3f( .3f, 0.0f,0.0f);
		glVertex3f(-fGridSize, 0.0f, 0.0f);
		glVertex3f(      0.0f, 0.0f, 0.0f);
		glColor3f( 1.0f, 0.0f,0.0f);
		glVertex3f( fGridSize, 0.0f, 0.0f);
		glVertex3f(      0.0f, 0.0f, 0.0f);

		glColor3f( 0.0f, 0.0f,.3f);
		glVertex3f(0.0f, 0.0f, -fGridSize);
		glVertex3f(0.0f, 0.0f, 0.0f);
		glColor3f( 0.0f, 0.0f,1.0f);
		glVertex3f(0.0f, 0.0f,  fGridSize);
		glVertex3f(0.0f, 0.0f, 0.0f);

		glColor3f( 0.0f, 0.2f,0.0f);
		glVertex3f(0.0f, -fGridSize,0.0f);
		glVertex3f(0.0f, 0.0f, 0.0f);
		glColor3f( 0.0f, 1.0f,0.0f);
		glVertex3f(0.0f, fGridSize,0.0f);
		glVertex3f(0.0f, 0.0f, 0.0f);

	glEnd();

	glLineWidth(1.0f);
}
