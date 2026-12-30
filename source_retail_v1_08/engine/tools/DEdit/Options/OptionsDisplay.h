//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// OptionsDisplay.h: interface for the COptionsDisplay class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_OPTIONSDISPLAY_H__5E3D9E56_D8AA_11D2_BE02_0060971BDC6D__INCLUDED_)
#define AFX_OPTIONSDISPLAY_H__5E3D9E56_D8AA_11D2_BE02_0060971BDC6D__INCLUDED_

#include "regmgr.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "optionsbase.h"

#include <d3d9types.h>

class CDisplayColorItem
{
public:
	// Constructors
	CDisplayColorItem() {}

	// The default color is used until the options are loaded. The names are the one in the registry
	// and the one that is displayed


	CDisplayColorItem(LPCSTR pszKey, LPCSTR pszName, COLORREF crDefault);

	// Load/Save
	BOOL		Load(COptionsBase &options);
	BOOL		Save(COptionsBase &options);

	// Access to member variables
	void		SetRegistryKey(CString sKey)		{ m_sRegistryKey=sKey; }
	void		SetDisplayName(CString sName)		{ m_sDisplayName=sName; }

	void SetColor(COLORREF cr)				
	{ 
		m_crColor = cr;
		m_D3DColor = D3DCOLOR_XRGB(GetRValue(cr), GetGValue(cr), GetBValue(cr));
	}

	CString&	GetRegistryKey()					{ return m_sRegistryKey; }
	CString&	GetDisplayName()					{ return m_sDisplayName; }
	COLORREF	GetColor() const					{ return m_crColor; }
	DWORD		GetD3DColor() const					{ return m_D3DColor; }

protected:
	CString		m_sRegistryKey;
	CString		m_sDisplayName;
	COLORREF	m_crColor;
	DWORD		m_D3DColor;
};

class COptionsDisplay : public COptionsBase
{
public:
	// These are the various color options
	enum
	{
		kColorBackground=0,
		kColorMajorGrid,
		kColorMinorGrid,				
		kColorBrushDrawLines,
		kColorBrushDrawLinesConcave,
		kColorBrushDrawLinesIntersect,
		kColorNormals,
		kColorSelectedBrush,
		kColorFrozenBrush,
		kColorSectorBrush,
		kColorStreamingRegionBrush,
		kColorObject,
		kColorSelectedObject,
		kColorObjectRadius,
		kColorObjectLink,
		kColorObjectFOV,
		kColorObjectOrthoFrustum,
		kColorObjectDims,
		kColorPath,
		kColorSelectedFace,
		kColorSelectedEdge,
		kColorBoundingBox,
		kColorOrigin,
		kColorMarker,
		kColorHandleOutline,
		kColorHandleFill,
		kColorVertexOutline,
		kColorVertexFill,
		kColorTaggedVerticeOutline,
		kColorTaggedVerticeFill,
		kColorImmediateVertice,
		kColorObjectOrientationX,
		kColorObjectOrientationY,
		kColorObjectOrientationZ,
		kNumColorOptions
	};

	// These are the vertex drawing rules
	enum
	{
		kVertexDrawAll=0,
		kVertexDrawSelectedOnly
	};

public:
	COptionsDisplay();
	virtual ~COptionsDisplay();

	// Loads/Saves the display options to the registry
	BOOL		Load();
	BOOL		Save();
	// Resets the colors to their defaults
	void				ResetToDefaultColors();
	//returns a D3D color based on a color type
	DWORD GetD3DColor(uint32 nColorType) const
	{
		ASSERT(nColorType < kNumColorOptions);
		return m_colorArray[nColorType].GetD3DColor();	
	}

	// Returns a color based on a color type. (See the enum above)
	COLORREF GetColor(uint32 nColorType) const
	{
		ASSERT(nColorType < kNumColorOptions);
		return m_colorArray[nColorType].GetColor();	
	}

	// Returns the color item based on type
	CDisplayColorItem* GetColorItem(uint32 nColorType)
	{
		ASSERT(nColorType < kNumColorOptions);
		return &m_colorArray[nColorType];
	}

	// Sets/Gets other rendering options
	BOOL				IsShadePolygons() const			{ return m_bShadePolygons; }
	void				SetShadePolygons(BOOL bShade)	{ m_bShadePolygons=bShade; }


	int					GetVertexSize()	const			{ return m_nVertexSize; }
	void				SetVertexSize(int nSize)		{ m_nVertexSize=nSize; }

	int					GetHandleSize()	const			{ return m_nHandleSize; }
	void				SetHandleSize(int nSize)		{ m_nHandleSize=nSize; }

	int					GetVertexDrawRule()	const		{ return m_nVertexDrawRule; }
	void				SetVertexDrawRule(int nRule)	{ m_nVertexDrawRule=nRule; }

	int					GetPerspectiveFarZ() const		{ return m_nPerspectiveFarZ; }
	void				SetPerspectiveFarZ(int nFarZ)	{ m_nPerspectiveFarZ = (nFarZ < 1) ? 1 : nFarZ; }

	int					GetTextureCacheMB() const		{ return m_nTextureCacheMB; }
	void				SetTextureCacheMB(int nMB)		{ m_nTextureCacheMB = LTCLAMP(nMB, 8, 1024); }

	int					GetTextureMipOffset() const		{ return m_nTextureMipOffset; }
	void				SetTextureMipOffset(int nOffset){ m_nTextureMipOffset = LTMAX(0, nOffset); }

	BOOL				IsShow3dObjectRadius() const	{ return m_bShow3dObjectRadius; }
	void				SetShow3dObjectRadius(BOOL bVal){ m_bShow3dObjectRadius = bVal; }

	bool				IsRenderBrushContexts() const	{ return m_bRenderBrushContexts; }
	void				SetRenderBrushContexts(bool bVal){ m_bRenderBrushContexts = bVal; }

	//determines which brushes should and should not be tinted
	BOOL				IsTintSelected() const			{ return m_bTintSelected; }
	void				SetTintSelected(BOOL bVal)		{ m_bTintSelected = bVal; }

	BOOL				IsTintFrozen() const			{ return m_bTintFrozen; }
	void				SetTintFrozen(BOOL bVal)		{ m_bTintFrozen = bVal; }


	BOOL				IsShowSelectedDecals() const	{ return m_bShowSelectedDecals; }
	void				SetShowSelectedDecals(BOOL bVal){ m_bShowSelectedDecals = bVal; }




	BOOL				IsHideFrozenNodes() const		{ return m_bHideFrozenNodes; }
	void				SetHideFrozenNodes(BOOL bVal)	{ m_bHideFrozenNodes = bVal; }



	// Gets/Sets D3D options
	BOOL				IsZBufferLines() const			{ return m_bZBufferLines; }
	void				SetZBufferLines(BOOL bZBuffer)	{ m_bZBufferLines=bZBuffer; }


	int					GetDefaultD3DMode() const		{ return m_nDefaultD3DMode; }
	void				SetDefaultD3DMode(int nMode)	{ m_nDefaultD3DMode=nMode; }



	int					GetDefaultD3DDevice() const			{ return m_nDefaultD3DDevice; }
	void				SetDefaultD3DDevice(int nDevice)	{ m_nDefaultD3DDevice=nDevice; }

	float				GetViewAngle() const				{ return m_fViewAngle; }
	void				SetViewAngle(float fAngle)			{ m_fViewAngle = fAngle; }

	BOOL				IsUseAspectRatio() const			{ return m_bUseAspectRatio; }
	void				SetUseAspectRatio(BOOL bVal)		{ m_bUseAspectRatio = bVal; }





protected:
	CDisplayColorItem	m_colorArray[kNumColorOptions];		// The colors
	BOOL				m_bShadePolygons;					// True if the polygons should be shaded
	BOOL				m_bUnused;							// not used by the tool in 1.08, the name is not known
	int					m_nVertexDrawRule;					// Sets the drawing rules for vertices (all, selected only, etc)

	int					m_nVertexSize;						// The size of a vertex
	int					m_nHandleSize;						// The size of a handle

	int					m_nPerspectiveFarZ;					//the distance for the Far Z clipping plane

	int					m_nTextureCacheMB;					//the size of the texture cache in megabytes
	int					m_nTextureMipOffset;				//the number of mipmaps to skip when loading textures

	BOOL				m_bHideFrozenNodes;					//determines if frozen nodes should be rendered or not

	BOOL				m_bShow3dObjectRadius;				//determines if the object radii should be rendered as spheres

	BOOL				m_bShowSelectedDecals;				//determines if selected decals should be rendered on the world

	float				m_fViewAngle;						//the view angle of the perspective viees in radians
	BOOL				m_bUseAspectRatio;					//whether or not to use the aspect ratio for the camera

	bool				m_bRenderBrushContexts;				//determines if the brush contexts should be rendered

	//tinting options
	BOOL				m_bTintSelected;
	BOOL				m_bTintFrozen;

	//////////////////
	// D3D options
	BOOL				m_bZBufferLines;					// True if the lines should be Z-Buffered in D3D mode
	int					m_nDefaultD3DDevice;				// The default D3D device
	int					m_nDefaultD3DMode;					// The default D3D mode
};

#endif // !defined(AFX_OPTIONSDISPLAY_H__5E3D9E56_D8AA_11D2_BE02_0060971BDC6D__INCLUDED_)
