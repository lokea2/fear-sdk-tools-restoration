#ifndef WORLDPACKER_CONVEXUTIL_H
#define WORLDPACKER_CONVEXUTIL_H

#include "dynarray.h"
#include "ltplane.h"
#include "ltrect.h"
#include <string>

class CConvexRegionPoly
{
public:
    CConvexRegionPoly();
    ~CConvexRegionPoly();
    bool UpdatePlane();
    void Flip();
    LTVector GetCenter() const;
    bool IsCoplanar(const CConvexRegionPoly& Other, float fTolerance) const;
    bool SetNumVerts(uint32 nVerts);

    CMoArray<LTVector> m_Vertices;
    LTPlane m_Plane;
};

class CConvexRegion
{
public:
    CConvexRegion();
    ~CConvexRegion();
    void Term();
    bool IsConvex(float fTolerance) const;
    bool IsClosed(float fTolerance) const;
    bool Contains(const LTVector& vPoint) const;
    bool Intersects(const LTRect3f& Bounds) const;
    bool Intersects(const CConvexRegion& Other, float fTolerance) const;
    bool Intersects(const LTVector* pVertices, uint32 nVerts, const LTVector& vPolyNormal, float fTolerance) const;
    bool BoundsOverlap(const CConvexRegion& Other, float fTolerance) const;
    void Flip();
    void UpdateBounds();

    //gets the plane of a polygon
    const LTPlane& GetPlane(uint32 nPoly) const;

    //gets the ID of the node that the region was created from
    uint32 GetSourceID() const { return m_nSourceID; }

    CMoArray<CConvexRegionPoly*> m_Polies;
    uint32 m_nSaveIndex;
    LTVector m_vMin;
    LTVector m_vMax;
    uint32 m_nSourceID;
    std::string m_sName;
};

#endif
