#ifndef __DETECTORS_H__
#define __DETECTORS_H__

#ifndef __ERRORDETECTOR_H__
#	include "errordetector.h"
#endif

//----------------------------------CONCAVE POLY DETECTOR----------------------------------
class CConcavePolyDetector : public CErrorDetector
{
public:

	CConcavePolyDetector();
	const char* GetName() const				{return "Concave Poly";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------NONPLANAR POLY DETECTOR----------------------------------
class CNonplanarDetector : public CErrorDetector
{
public:

	CNonplanarDetector();
	const char* GetName() const				{return "Nonplanar Poly";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------POLY EDGE LENGTH----------------------------------
class CPolyEdgeLenDetector : public CErrorDetector
{
public:

	CPolyEdgeLenDetector();
	const char* GetName() const				{return "Poly Edge Length";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------POINTS OFF GRID DETECTOR--------------------------------
class CPointsOffGridDetector : public CErrorDetector
{
public:

	CPointsOffGridDetector();
	const char* GetName() const				{return "Points Off Grid";}
	void		OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode);
};

//----------------------------------REDUNDANT POINT DETECTOR----------------------------------
class CRedundantPointsDetector : public CErrorDetector
{
public:

	CRedundantPointsDetector();
	const char* GetName() const				{return "Redundant Points";}
	void		OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode);
};

//----------------------------------SMALL POLY SIZE DETECTOR----------------------------------
class CSmallPolySizeDetector : public CErrorDetector
{
public:

	CSmallPolySizeDetector();
	const char* GetName() const				{return "Small Poly Size";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------INVALID POLY COUNT DETECTOR--------------------------------
class CInvalidPolyCountDetector : public CErrorDetector
{
public:

	CInvalidPolyCountDetector();
	const char* GetName() const				{return "Invalid Poly Count";}
	void		OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode);
};

//---------------------------OBJECTS OUTSIDE LEVEL DETECTOR------------------------------
class CObjectsOutsideLevelDetector : public CErrorDetector
{
public:

	CObjectsOutsideLevelDetector();
	const char* GetName() const				{return "Objects Outside Level";}
	bool		InternalBuildErrorList(CRegionDoc* pDoc);
	void		OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode);
	void		OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode);

private:

	//level bounding box
	LTVector	m_vBoxMin;
	LTVector	m_vBoxMax;
};

//----------------------------------MULTIPLE SKY CAMERAS DETECTOR--------------------------------
class CMultipleSkyCamerasDetector : public CErrorDetector
{
public:

	CMultipleSkyCamerasDetector();
	const char* GetName() const				{return "Multiple Sky Cameras";}
	bool		InternalBuildErrorList(CRegionDoc* pDoc);
	void		OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode);

private:
	bool		m_bHitSkyCamera;
};

//----------------------------------DUPLICATE OBJECT NAME DETECTOR---------------------------
class CDuplicateObjectNameDetector : public CErrorDetector
{
public:

	CDuplicateObjectNameDetector();
	const char* GetName() const				{return "Duplicate Object Names";}
	bool		InternalBuildErrorList(CRegionDoc* pDoc);

private:
};

//----------------------------------POLIES MISSING MATERIAL DETECTOR--------------------------------
class CPoliesMissingMaterialDetector : public CErrorDetector
{
public:

	CPoliesMissingMaterialDetector();
	const char* GetName() const				{return "Polies Missing Material";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------MISSING MATERIALS DETECTOR--------------------------------
class CMissingMaterialsDetector : public CErrorDetector
{
public:

	CMissingMaterialsDetector();
	const char* GetName() const				{return "Missing Materials";}
	bool		OnPoly(CEditBrush* pBrush, CEditPoly* pPoly, CWorldNode* pReportNode);
};

//----------------------------------INVALID STRING VALUE DETECTOR--------------------------------
class CInvalidStringValueDetector : public CErrorDetector
{
public:

	CInvalidStringValueDetector();
	const char* GetName() const				{return "Invalid String Value";}
	void		OnBrush(CEditBrush* pBrush, CWorldNode* pReportNode);
	void		OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode);

private:

	//checks all the string properties of the node
	void		CheckProperties(CWorldNode* pNode, CWorldNode* pReportNode);
};

//----------------------------------INVALID OBJECT CLASS DETECTOR--------------------------------
class CInvalidObjectClassDetector : public CErrorDetector
{
public:

	CInvalidObjectClassDetector();
	const char* GetName() const				{return "Invalid Object Class";}
	void		OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode);
};

//----------------------------------CONFLICTING RENDER TARGET DETECTOR--------------------------------
class CConflictingRenderTargetDetector : public CErrorDetector
{
public:

	CConflictingRenderTargetDetector();
	const char* GetName() const				{return "Conflicting Render Target";}
	bool		InternalBuildErrorList(CRegionDoc* pDoc);
	void		OnObject(CBaseEditObj* pObj, CWorldNode* pReportNode);

private:

	//the material parameter that a render target is used for
	struct SRenderTarget
	{
		char	m_szMaterial[MAX_PATH + 1];
		char	m_szParameter[64];
	};
	typedef std::vector<SRenderTarget>	TRenderTargetList;

	//the render targets that were already found in the level
	TRenderTargetList	m_RenderTargets;
};

#endif
