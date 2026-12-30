// FEAR WorldPacker convex regions and polygon contours.
#include "bdefs.h"
#include "convexutil.h"
#include "ltaabbutils.h"
#include <vector>

bool CConvexRegion::BoundsOverlap(const CConvexRegion& Other, float fTolerance) const
{
    if (Other.m_vMax.x + fTolerance < m_vMin.x
        || Other.m_vMax.y + fTolerance < m_vMin.y
        || Other.m_vMax.z + fTolerance < m_vMin.z
        || Other.m_vMin.x - fTolerance > m_vMax.x
        || Other.m_vMin.y - fTolerance > m_vMax.y
        || Other.m_vMin.z - fTolerance > m_vMax.z)
    {
        return false;
    }
    return true;
}

bool CConvexRegion::Intersects(const LTRect3f& Bounds) const
{
    if (!Bounds.Overlaps(LTRect3f(m_vMin, m_vMax)))
        return false;

    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const LTPlane& Plane = m_Polies.Get(nPoly)->m_Plane;
        if (GetAABBPlaneSideBack(GetAABBPlaneCorner(Plane.m_Normal), Plane, Bounds.m_vMin, Bounds.m_vMax))
            return false;
    }
    return true;
}

bool CConvexRegion::Contains(const LTVector& vPoint) const
{
    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        if (m_Polies.Get(nPoly)->m_Plane.DistTo(vPoint) < 0.0f)
            return false;
    }
    return true;
}

bool CConvexRegion::IsConvex(float fTolerance) const
{
    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const LTPlane& Plane = m_Polies.Get(nPoly)->m_Plane;
        for (uint32 nOther = nPoly + 1; nOther < m_Polies.GetSize(); ++nOther)
        {
            const CConvexRegionPoly& Other = *m_Polies.Get(nOther);
            for (uint32 nVert = 0; nVert < Other.m_Vertices.GetSize(); ++nVert)
            {
                const float fDist = Other.m_Vertices.Get(nVert).Dot(Plane.m_Normal) - Plane.m_Dist + fTolerance;


                if (fDist < 0.0f)
                    return false;
            }
        }
    }
    return true;
}

void CConvexRegion::Flip()
{
    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
        m_Polies.Get(nPoly)->Flip();
}

bool CConvexRegion::IsClosed(float fTolerance) const
{
    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const CMoArray<LTVector>& Vertices = m_Polies.Get(nPoly)->m_Vertices;
        for (uint32 nVert = 0; nVert < Vertices.GetSize(); ++nVert)
        {
            const LTVector& vStart = Vertices.Get(nVert);
            const LTVector& vEnd = Vertices.Get((nVert + 1) % Vertices.GetSize());
            uint32 nMatches = 0;

            for (uint32 nOther = 0; nOther < m_Polies.GetSize(); ++nOther)
            {
                if (nOther == nPoly)
                    continue;

                const CMoArray<LTVector>& Other = m_Polies.Get(nOther)->m_Vertices;
                for (uint32 nEdge = 0; nEdge < Other.GetSize(); ++nEdge)
                {
                    const LTVector& vOtherStart = Other.Get(nEdge);
                    const LTVector& vOtherEnd = Other.Get((nEdge + 1) % Other.GetSize());
                    if ((vOtherStart.NearlyEquals(vStart, fTolerance) && vOtherEnd.NearlyEquals(vEnd, fTolerance))
                        || (vOtherStart.NearlyEquals(vEnd, fTolerance) && vOtherEnd.NearlyEquals(vStart, fTolerance)))
                    {
                        ++nMatches;
                    }
                }
            }

            if (nMatches != 1)
                return false;
        }
    }
    return true;
}

void CConvexRegion::UpdateBounds()
{
    m_vMin.Init(10000000.0f, 10000000.0f, 10000000.0f);
    m_vMax = -m_vMin;
    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const CConvexRegionPoly* pPoly = m_Polies.Get(nPoly);
        if (pPoly)
        {
            for (uint32 nVert = 0; nVert < pPoly->m_Vertices.GetSize(); ++nVert)
            {
                m_vMin.Min(pPoly->m_Vertices.Get(nVert));
                m_vMax.Max(pPoly->m_Vertices.Get(nVert));
            }
        }
    }
}

CConvexRegion::CConvexRegion() : m_nSaveIndex(0), m_nSourceID(0)
{
}

CConvexRegion::~CConvexRegion()
{
    Term();
}

void CConvexRegion::Term()
{
    DeleteAndClearArray(m_Polies);
    m_sName.clear();
}

bool CConvexRegion::Intersects(const LTVector* pVertices, uint32 nVerts,
    const LTVector& vPolyNormal, float fTolerance) const
{
    static std::vector<LTVector> Vertices[2];
    if (nVerts < 3)
        return false;

    const float fEpsilon = (float)fabs(fTolerance);
    Vertices[0].resize(0);
    Vertices[1].resize(0);
    uint32 nSource = 0;
    uint32 nTarget = 1;
    for (uint32 nVert = 0; nVert < nVerts; ++nVert)
        Vertices[0].push_back(pVertices[nVert]);

    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const LTPlane& ClipPlane = m_Polies[nPoly]->m_Plane;
        uint32 nBack = 0;
        uint32 nFront = 0;
        uint32 nVert;
        for (nVert = 0; nVert < Vertices[nSource].size(); ++nVert)
        {
            const float fDist = ClipPlane.DistTo(Vertices[nSource][nVert]);
            if (fDist >= fEpsilon)
                ++nFront;
            else if (fDist <= -fEpsilon)
                ++nBack;
        }
        if (nFront + nBack == 0)
        {
            ++(ClipPlane.m_Normal.Dot(vPolyNormal) > 0.0f ? nFront : nBack);
        }
        if (nBack == 0)
            continue;
        if (nFront == 0)
            return false;

        for (nVert = 0; nVert < Vertices[nSource].size(); ++nVert)
        {
            const LTVector& vStart = Vertices[nSource][nVert];
            const LTVector& vEnd = Vertices[nSource][(nVert + 1) % Vertices[nSource].size()];

            const float fStart = (ClipPlane.m_Normal.Dot(vStart) - ClipPlane.m_Dist) + fTolerance;

            // The retail clipper adds X and Y before Z for the end vertex.
            const float fEnd = (ClipPlane.Normal().x * vEnd.x + ClipPlane.Normal().y * vEnd.y)
                + ClipPlane.Normal().z * vEnd.z - ClipPlane.m_Dist + fTolerance;
            const bool bStartInside = fStart >= 0.0f;
            const bool bEndInside = fEnd >= 0.0f;
            if (bStartInside)
            {
                if (bEndInside)
                {
                    Vertices[nTarget].push_back(vStart);
                }
                else
                {
                    Vertices[nTarget].push_back(vStart);
                    Vertices[nTarget].push_back(vStart + (vEnd - vStart) * fStart / (fStart - fEnd));
                }
            }
            else if (bEndInside)
            {
                Vertices[nTarget].push_back(vStart + (vEnd - vStart) * fStart / (fStart - fEnd));
            }
        }

        if (Vertices[nTarget].size() < 3)
            return false;

        nSource = nTarget;
        nTarget = (nTarget - 1) & 1;
        Vertices[nTarget].resize(0);
    }
    return true;
}

bool CConvexRegion::Intersects(const CConvexRegion& Other, float fTolerance) const
{
    if (!BoundsOverlap(Other, 1.0f))
        return false;

    for (uint32 nPoly = 0; nPoly < m_Polies.GetSize(); ++nPoly)
    {
        const CConvexRegionPoly& Poly = *m_Polies.Get(nPoly);
        if (Other.Intersects(Poly.m_Vertices.GetArray(), Poly.m_Vertices.GetSize(), Poly.m_Plane.m_Normal, fTolerance))
            return true;
    }

    for (uint32 nPoly = 0; nPoly < Other.m_Polies.GetSize(); ++nPoly)
    {
        const CConvexRegionPoly& Poly = *Other.m_Polies.Get(nPoly);
        if (Intersects(Poly.m_Vertices.GetArray(), Poly.m_Vertices.GetSize(), Poly.m_Plane.m_Normal, fTolerance))
            return true;
    }
    return false;
}

LTVector CConvexRegionPoly::GetCenter() const
{
    LTVector vCenter(0.0f, 0.0f, 0.0f);
    for (uint32 nVert = 0; nVert < m_Vertices.GetSize(); ++nVert)
        vCenter += m_Vertices.Get(nVert);
    vCenter /= (float)m_Vertices.GetSize();
    return vCenter;
}

void CConvexRegionPoly::Flip()
{
    m_Plane = -m_Plane;
    for (uint32 nVert = 0; nVert < m_Vertices.GetSize() / 2; ++nVert)
    {
        LTVector& vFirst = m_Vertices.Get(nVert);
        LTVector& vLast = m_Vertices.Get(m_Vertices.GetSize() - nVert - 1);
        const LTVector vSaved = vLast;
        vLast = vFirst;
        vFirst = vSaved;
    }
}

bool CConvexRegionPoly::IsCoplanar(const CConvexRegionPoly& Other, float fTolerance) const
{
    const LTPlane& Plane = m_Plane;
    for (uint32 nVert = 0; nVert < Other.m_Vertices.GetSize(); ++nVert)
    {
        if ((float)fabs(Plane.DistTo(Other.m_Vertices.Get(nVert))) > fTolerance)
            return false;
    }
    return true;
}

bool CConvexRegionPoly::SetNumVerts(uint32 nVerts)
{
    return m_Vertices.SetSize(nVerts);
}

bool CConvexRegionPoly::UpdatePlane()
{
    if (m_Vertices.GetSize() < 3)
        return false;
    for (uint32 nVert = 0; nVert < m_Vertices.GetSize(); )
    {
        const uint32 nCount = m_Vertices.GetSize();
        const LTVector& vCurrent = m_Vertices.Get(nVert);
        const LTVector& vNext = m_Vertices.Get((nVert + 1) % nCount);

        if ((vCurrent - vNext).MagSqr() <= 0.1f * 0.1f)
        {
            m_Vertices.Remove(nVert);
            if (m_Vertices.GetSize() < 3)
                return false;
        }
        else
        {
            ++nVert;
        }
    }
    const CMoArray<LTVector>& Vertices = m_Vertices;
    for (uint32 nVert = 0; nVert < m_Vertices.GetSize(); )
    {
        const uint32 nPrev = (Vertices.GetSize() + nVert - 1) % Vertices.GetSize();
        const uint32 nCount = Vertices.GetSize();
        const LTVector& vCurrent = Vertices.Get(nVert);
        LTVector vToCurrent = vCurrent - Vertices.Get(nPrev);
        const uint32 nNext = nVert + 1;
        const LTVector& vNext = Vertices.Get(nNext % nCount);
        LTVector vToNext = vNext - Vertices.Get(nPrev);
        vToCurrent.Normalize();
        vToNext.Normalize();

        if ((vToNext - vToCurrent).MagSqr() <= 0.0001f)
        {
            m_Vertices.Remove(nVert);
            if (m_Vertices.GetSize() < 3)
                return false;
        }
        else
        {
            ++nVert;
        }
    }

    // Use the least parallel direction to form the plane normal.
    const LTVector& vSecond = m_Vertices.Get(1);
    LTVector vFirstEdge = vSecond - m_Vertices.Get(0);
    vFirstEdge.Normalize();
    LTVector vBestEdge;
    float fBestDot = 100.0f;
    for (uint32 nVert = 2; nVert < m_Vertices.GetSize(); ++nVert)
    {
        const LTVector& vVertex = m_Vertices.Get(nVert);
        LTVector vEdge = vVertex - m_Vertices.Get(0);
        vEdge.Normalize();
        const float fDot = (float)fabs(vEdge.Dot(vFirstEdge));
        if (fDot < fBestDot)
        {
            vBestEdge = vEdge;
            fBestDot = fDot;
        }
    }

    LTVector vNormal = vFirstEdge.Cross(vBestEdge);
    vNormal.Normalize();
    const LTVector& vOrigin = m_Vertices.Get(0);
    m_Plane.Init(vNormal, vOrigin);
    for (uint32 nVert = 0; nVert < m_Vertices.GetSize(); ++nVert)
    {
        if ((float)fabs(m_Plane.DistTo(m_Vertices.Get(nVert))) > 1.0f)
            return false;
    }

    for (uint32 nEdge = 0; nEdge < m_Vertices.GetSize() - 2; ++nEdge)
    {
        const LTVector& vStart = m_Vertices.Get(nEdge);
        LTVector vEdge = m_Vertices.Get(nEdge + 1) - vStart;
        vEdge.Normalize();
        LTVector vEdgeNormal = vEdge.Cross(m_Plane.m_Normal);
        vEdgeNormal.Normalize();
        const LTPlane EdgePlane(vEdgeNormal, m_Vertices.Get(nEdge));
        for (uint32 nVert = nEdge + 2; nVert < m_Vertices.GetSize(); ++nVert)
        {
            if (EdgePlane.DistTo(m_Vertices.Get(nVert)) > 1.0f)
                return false;
        }
    }
    return true;
}

const LTPlane& CConvexRegion::GetPlane(uint32 nPoly) const
{
    return m_Polies[nPoly]->m_Plane;
}
