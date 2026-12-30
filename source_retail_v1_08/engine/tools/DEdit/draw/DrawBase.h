//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

// This module defines the DrawBase class.  This derives from DrawMgr and defines
// most of the rendering functionality.  D3DRender and CEditRender derive from this.

#ifndef __DRAWBASE_H__
#define __DRAWBASE_H__



	#include "editgrid.h"
	#include "editpoly.h"
	#include "drawmgr.h"
	#include "viewdef.h"
	#include "shapes.h"

	class CRegionView;
	class CMeshShapeList;
	class CBaseEditObj;
	class CPreMainWorld;
	class CDecalInfo;


	#define ORIGIN_LINE_SIZE 10.0f
	#define D3DRGB_255(r,g,b) (0xFF000000 | ((long)r << 16) | ((long)g << 8) | (long)b)
	#define D3DRGB_GETR(color)	(((color) >> 16) & 0xFF)
	#define D3DRGB_GETG(color)	(((color) >> 8) & 0xFF)
	#define D3DRGB_GETB(color)	(((color) >> 0) & 0xFF)

	//used when rendering nodes so that information can be passed down heirarchicaly
	struct CNodeStackInfo
	{
		//the transformation matrix, relative to the camera
		LTMatrix		m_Transform;

		//whether or not this should be selected
		BOOL			m_bSelected;

		//whether or not this should be frozen
		BOOL			m_bFrozen;

	};


	//how the z-buffer is used
	enum EZMode
	{
		eZMode_None,
		eZMode_ReadOnly,
		eZMode_WriteOnly,
		eZMode_ReadWrite
	};

	//how the colors are combined with those of the screen
	enum EBlendMode
	{
		eBlendMode_None,
		eBlendMode_Add,
		eBlendMode_Alpha
	};



	class DrawBase : public DrawMgr
	{
	// The main interface used by the views.
	public:
		
						DrawBase(CRegionView *pView);
		virtual			~DrawBase() {}
		virtual void	SaveImage(const char* pszFilename) {}
					
		// This is overridden by the subclasses and they call it when they're ready to have 
		// drawing commands issued.
		virtual void	Draw();
		
		virtual void	Resize(int x, int y) {}
		virtual void	Term() {}

		// Subclasses call this first thing in Draw.
		BOOL			InitFrame();


	// The software/d3d abstraction functions.
	public:

		//draws a polygon without a texture
		virtual void	DrawFlatPoly2(const LTVector* pPoints, uint32 nPoints, const LTVector& vNormal, uint32 nColor) {}

		//draws a polygon with the first texture of its material
		virtual void	DrawTexturedPoly(CEditPoly *pPoly, uint8 nAlpha)=0;

		//draws a polygon with the specified texture. Returns false if it can't be used
		virtual bool	DrawTexturedPoly(TLVertex* pVerts, uint32 nNumVerts, DFileIdent_t *pTextureFile)=0;

		//controls the fog, it is used to tint what is drawn
		virtual void	EnableFog(uint32 nColor)=0;
		virtual void	DisableFog()=0;

		// Draws a projected vertex.  Z value should be intact.
		virtual void	DrawVert(const LTVector &pos, uint32 borderColor, uint32 fillColor, int nSize)=0;

		//draws a model for the specified object
		virtual void	DrawModel(CBaseEditObj* pObject, uint32 nMode, CMeshShapeList* pShapeList, const LTMatrix& mObjTrans, uint32 nColor)=0;

		//controls the reading and the writing of the z-buffer
		virtual void	SetZMode(EZMode eMode)=0;
		virtual EZMode	GetZMode()=0;
		virtual void	SetDepthBias(float fSlopeScale, float fBias)=0;

		//determines if the back faces are removed
		virtual void	SetCull(bool bCull)=0;

		virtual void	SetBlendMode(EBlendMode eMode)=0;

		// Draw the line
		virtual void	DrawLine(const LTVector& vStart, const LTVector& vEnd, uint32 nColor)=0;

		//draws a polygon with the colors of its vertices, or with their alpha
		virtual void	DrawVertexShadedPoly(CEditPoly* pPoly, bool bShowAlpha)=0;

		//access to the transformation of everything that is drawn
		virtual void	GetWorldTransform(LTMatrix& mTransform)=0;
		virtual void	SetWorldTransform(const LTMatrix& mTransform)=0;

	// Functions implemented by DrawMgr.
	public:

		// Transforms and draws the vertex.
		void			TransformAndDrawVert(CVector &pos, DWORD borderColor, DWORD fillColor, int nSize);

		// Draw the poly edges.
		void			DrawPolyLines(CEditPoly *pPoly, uint32 lineColor);

		// Draw the grid.
		BOOL			DrawEditGrid(CEditGrid *pGrid);

		// Sets up the point to point map and returns a cookie that you can 
		// fill each entry with when you use it.
		uint16			InitPointToPointMap(uint32 nPoints);

		// Just translates to CVectors and calls DrawFlatPoly2.
		void			DrawFlatPoly(CEditPoly *pPoly, uint32 color);

		//draws all decals in the world based upon the settings specified by the user
		void			DrawDecals();

		// Draws the handles
		void			DrawHandles();

		// Calls DrawVert for each vertex.
		void			DrawPolyVerts(CEditPoly *pPoly, uint32 lineColor, uint32 fillColor);

		// Draws the 'drawing' poly (the one they're laying out with spacebar).
		void			DrawDrawingPoly();

		void			InternalDrawBox(CVector *pPoints, BOOL bFilled, uint32 color);
		void			DrawRotatedBox(CVector *pPos, CVector *pDims, CVector &right, CVector &up, CVector &forward, BOOL bFilled, uint32 color);
		void			DrawBox(CNodeStackInfo *pInfo, CVector *pPos, CVector *pDims, BOOL bFilled, uint32 color);
		void			DrawCircle(const LTVector& vCenter, const LTVector& vRight, const LTVector& vUp, float fRadius, uint32 nLineSegs, uint32 color);
		void			DrawSphere(const LTVector& vCenter, const LTVector& vRight, const LTVector& vUp, const LTVector& vForward, float fRadius, uint32 nLineSegs);
		void			DrawFieldOfView(DVector *pPos, const LTMatrix& mOrientation,
										float fov, float length, uint32 color);
		void			DrawRectFieldOfView(DVector *pPos, const LTMatrix& mOrientation,
										float fFovX, float fFovY, float fNearZ, float fFarZ, uint32 color);

		void			DrawLineToObjects(CBaseEditObj *pSrcObject, const char *pDestName, uint32 color);
		void			DrawArrowLine(const LTVector *pSrc, const LTVector *pDest, uint32 color, float headSize);
		void			DrawOrientation(CBaseEditObj *pObj, const LTVector& vDims, const LTVector& vRight, const LTVector& vUp, const LTVector& vForward);

		// Draws a node and all of its children
		void			DrawNode		(CWorldNode *pNode, CNodeStackInfo *pInfo);
		void			DrawNodeChildren(CWorldNode *pNode, CNodeStackInfo *pInfo);
		void			DrawObject		(CWorldNode *pNode, CNodeStackInfo *pInfo);
		void			DrawPrefab		(CWorldNode *pNode, CNodeStackInfo *pInfo);
		void			DrawBrush		(CWorldNode *pNode, CNodeStackInfo *pInfo);
		void			DrawFilledBrush	(CEditBrush *pBrush);
		void			DrawVolumeBrush	(CEditBrush *pBrush);

		// Draws the objects of the physics (implemented in DrawBasePhysics.cpp)
		bool			RenderConstraintRagdoll		(CWorldNode *pNode);
		bool			RenderConstraintLimitedHinge(CWorldNode *pNode);
		bool			RenderConstraintWheel		(CWorldNode *pNode);
		bool			RenderConstraintPrismatic	(CWorldNode *pNode);
		bool			RenderShapeCapsule			(CWorldNode *pNode);


		// Draws the shapes of CShapes
		bool			RenderFlatArc		(TPointList& Points, uint32 nColor);
		bool			RenderPlane			(TPointList& Points, TPointList& Lines, uint32 nColor);
		bool			RenderOpenCylinder	(TPointList& Points, TPointList& Lines, uint32 nColor);
		bool			RenderCone			(TPointList& Points, uint32 nColor);
		bool			RenderWireframe		(TPointList& Lines, uint32 nColor);

		void			DrawPaths();
		void			DrawSelections();
		void			DrawSelectedBrushBox();
		void			DrawOrigin();
		void			DrawMarker();

		//determines the color for the drawing polygon. This will pick a color based
		//upon the status of the drawing polygon, wheter it is valid, concave, or
		//self intersecting
		DWORD			GetDrawingPolyColor(CEditBrush* pBrush);

	protected:

		//recursive function that will draw a decal node on a world tree and all the contained
		//prefabs
		void DrawDecalOnNode(CWorldNode* pNode, CDecalInfo& Info, LTMatrix& TransMat);

		//clips a polygon to the part that is in front of the plane
		bool			ClipPolyToPlane(LTPlane *pPlane, TLVertex *pPoints, WORD &pointStart, WORD &pointEnd);

		//draws a single decal object. Assumes that the passed in node is a decal
		void			DrawDecal(CWorldNode* pNode);

		void			SetPolyVerts(	LTVector *pVerts, const LTVector &v1, const LTVector &v2, 
										const LTVector &v3, const LTVector &v4, LTVector &normal);

		//determines the flags that depend on the settings of the view
		uint32			GetViewRenderFlags();


		bool			SetupBrush(CEditBrush* pObject, CNodeStackInfo *pInfo);

		// Returns a display color as a D3DCOLOR
		DWORD			GetDisplayColorD3D(uint32 nColor) const
		{
			return m_pDisplayOptions->GetD3DColor(nColor);
		}

		// Returns the vertex/handle size
		int				GetVertexSize();		
		int				GetHandleSize();
		
	public:

		// Fills in 8 points given box corners.
		static void		GetBoxPoints(const LTVector &min, const LTVector &max, LTVector *pPoints);

	// Vars.
	public:
		//cached display options pointer so we don't have to keep retreiving it
		COptionsDisplay	*m_pDisplayOptions;

		// The current view we're rendering.
		CRegionView		*m_pView;

		CViewDef		*m_pViewDef;

		// The point to point map to optimize drawing in wireframe so we don't
		// have to draw the same lines over and over

		//a connection from one point to another for the brush given by the cookie specified	
		class CLineConnection
		{
		public:
			uint16	m_nCookie;
			uint32	m_nConnectTo;
		};

		//all the connections from a point (within a certain threshold)
		class CPointConnections
		{
		public:
			enum {	MAX_VERT_CONNECTIONS	= 8	};
			CLineConnection		m_Connections[MAX_VERT_CONNECTIONS];
		};

		CMoArray<CPointConnections>	m_PointToPoint;
		uint16						m_nCookie;

	protected:

		//determines if a render flag is set
		bool			IsRenderFlag(uint32 nFlag) const	{return (m_nRenderFlags & nFlag) ? true : false;}

		//the rendering flags. This is used to control how rendering operates...
		uint32			m_nRenderFlags;

	};


	// Returns the vertex size
	inline int DrawBase::GetVertexSize()
	{
		return m_pDisplayOptions->GetVertexSize();
	}

	// Returns the handle size
	inline int DrawBase::GetHandleSize()
	{
		return m_pDisplayOptions->GetHandleSize();
	}


#endif




