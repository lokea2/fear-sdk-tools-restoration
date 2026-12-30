
#ifndef __GL_MODELRENDER_H__
#define __GL_MODELRENDER_H__

#include "model.h"
#include "dtxmgr.h"
#include "ltaModel.h"
#include <GL/gl.h>
#include <GL/glu.h>

typedef void* GLM_CONTEXT;

#define MAX_GLM_LIGHTS		8
#define NUM_ANIM_INFOS		2	// Max number of animations that can be tracked at once.


// ------------------------------------------------------------------------
// GLMContext
// current GL rendering context. 
// ------------------------------------------------------------------------
class GLMContext
{
public:
	HWND	m_hWnd;
	HDC		m_hDC;
	HGLRC	m_hglrc;
	float m_bgColor[3]; // gl background clear color

} ;

// ------------------------------------------------------------------------
// DrawStruct
// Model-Scene parameters.
// ------------------------------------------------------------------------
struct DrawStruct
{
	
public:
	
	BOOL		SetupTransformMaker(TransformMaker *pMaker);

	// Returns how many (consecutive) AnimTrackers in m_Times are valid.
	DWORD		NumValidTimes();


public:

	Model*		GetModel()	{return m_Times[0]->m_TimeRef.m_pModel;}

	// The exact place to draw from.
	AnimTracker	*m_Times[NUM_ANIM_INFOS];
	
	DWORD	m_iLOD;
	float	m_CurrentLODDist ;

	// VIEW PARAMS
	float	m_FOV;
	CVector	m_ViewerPos;
	CVector	m_LookAt;

	
	// LIGHT PARAMS
	CVector	m_LightPositions[MAX_GLM_LIGHTS];
	// RGB 0-255
	CVector	m_LightColors[MAX_GLM_LIGHTS];
	int		m_nLights;
	

	BOOL	m_bDims;
	CVector m_DimsColor;
	CVector m_ModelBoxColor;
	BOOL	m_bAnimBox;
	CVector m_AnimBoxColor;
	
	// --------------------------------------
	// DRAW FLAGS 
	// --------------------------------------
	BOOL	m_bWireframe;
	BOOL	m_bNormals;

	// Draw the polygons of the model.
	BOOL	m_bDrawModel;
	// Draw the physics shapes and constraints
	BOOL	m_bDrawPhysicsShapes;
	BOOL	m_bDrawPhysicsConstraints;

	BOOL	m_bDrawVertexWeights ;

	// Draw the skeleton.
	BOOL	m_bDrawSkeleton;
	// draw the original mesh
	BOOL	m_bDrawOriginalModel;

	// draw the model using movement encoding
	bool	m_bMovementEncoding;

	// Show sockets and/or attachments.
	BOOL	m_bDrawSockets;
	BOOL	m_bDrawAttachments;
	BOOL	m_bSolidAttachments;

	BYTE	*m_SelectedPieces; // Should be as big as Model::NumPieces().
	BYTE	*m_SelectedNodes; // Should be as big as Model::NumNodes().
};

						   

// ------------------------------------------------------------------------
// Free Floatting functions 
// ------------------------------------------------------------------------

// Init and term.
// Note: your window must have WS_CLIPCHILDREN and WS_CLIPSIBLINGS set.
// The attributes are those of wglChoosePixelFormatARB
GLM_CONTEXT CreateGLMContext(void *hWnd, const int* pIntAttributes, const float* pFloatAttributes);
void DeleteGLMContext(GLM_CONTEXT hContext);

// The drawing function.
// Draws the model centered at the origin.
// pEyePoint is the position of the viewer.
// pLookAt is where it looks at (it should probably be (0,0,0)).
void DrawModel(GLM_CONTEXT hContext, DrawStruct *pStruct);

// ------------------------------------------------------------------------
// DrawMetaModel test the raw lta file
void DrawMetaModel( GLM_CONTEXT, DrawStruct * );


void DrawWorldCoordSys();

// convert a lithtech mat to a gl mat
void ltmat_to_glmat( const LTMatrix &mat, float *gl_mat );

// Translucent shapes with their outlines, drawn in the current color.
bool DrawCone(float fRadius, float fHeight, uint32 nSides);
bool DrawOpenCylinder(float fRadius1, float fRadius2, float fHeight, uint32 nSides);
bool DrawFlatArc(float fStartAngle, float fEndAngle, float fRadius1, float fRadius2, uint32 nSides);
bool DrawPlaneYZ(float fWidth, float fHeight, uint32 nWidthSegments, uint32 nHeightSegments);

// ------------------------------------------------------------------------
// StateSet
// pushes and pops GL attribs ..
// examp: 
// StateSet zbuf( GL_DEPTH_TEST , FALSE );
// constructor either enables or disables option, destructor does the opposite
// ------------------------------------------------------------------------
class StateSet
{
	int			m_Option;
	int			m_OldVal;
	
	void glChooseEnable(int option, BOOL bEnable)
	{
		if(bEnable)
			glEnable(option);
		else
			glDisable(option);
	}

public:
	StateSet(int option, BOOL bEnable)
	{
		m_Option = option;
		m_OldVal = glIsEnabled(option);
		glChooseEnable(option, bEnable);
	}

	~StateSet()
	{
		glChooseEnable(m_Option, m_OldVal);
	}
};

// ------------------------------------------------------------------------
// setup viewing parameters, sets up lookat, lights, wireframe params etc
// for gl
void SetupViewingParameters( GLMContext *pContext, DrawStruct *);

// ------------------------------------------------------------------------
// Set the texture to draw with.
BOOL SetGLMTexture(GLM_CONTEXT hContext, TextureData *pTexture, DWORD nTextureNum = 0);
// get rid of animated textures.
void ReleaseAllTextures( GLM_CONTEXT hContext );

// set the background color for the gl-window.
void SetGLMBackgroundColor( GLM_CONTEXT , COLORREF );
void SetGLMBackgroundColor( GLM_CONTEXT hContext, float *color );

/* The coordinate system this uses...

				 +y
					  -z
				 ^	 /
				 |	/
				 | /
				 |/
	-x ----------|----------> +x
				/|
			   / |
			  +z |
*/

#endif  // __GL_MODELRENDER_H__
