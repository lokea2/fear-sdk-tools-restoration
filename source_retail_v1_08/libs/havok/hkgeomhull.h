/* HKGEOMHULL.H (WorldPacker Havok, PC build): the convex hull builder's data:
   strided input vertices, the output geometry, and the hull as a list of
   half-edges (each with its vertex, its mirror and the next edge round its
   face), kept in a 128-edge inplace array. */

#ifndef HKGEOMHULL_H
#define HKGEOMHULL_H

#include "hkarray_pc.h"
#include "hkmath_fpu.h"
#include "hkshape_pc.h"

// the zero vector (hkVector4::getZero in the SDK)
extern const hkVector4 hkVector4Zero;

struct hkStridedVertices
{
	const float *m_vertices;
	int m_numVertices;
	int m_striding;
};

struct hkGeometry
{
	struct Triangle
	{
		int m_a;
		int m_b;
		int m_c;

		Triangle(unsigned short a, unsigned short b, unsigned short c) : m_a(a), m_b(b), m_c(c) {}
	};

	hkArray<hkVector4> m_vertices;
	hkArray<Triangle> m_triangles;
};

struct hkGeomEdge
{
	unsigned short m_vertex;
	unsigned short m_mirror;
	unsigned short m_next;
	unsigned short m_info;

	hkGeomEdge() {}
	HK_FORCE_INLINE hkGeomEdge *getNext(hkGeomEdge *base) { return base + m_next; }
	HK_FORCE_INLINE const hkGeomEdge *getNext(const hkGeomEdge *base) const { return base + m_next; }
	HK_FORCE_INLINE hkGeomEdge *getMirror(hkGeomEdge *base) { return base + m_mirror; }
	HK_FORCE_INLINE const hkGeomEdge *getMirror(const hkGeomEdge *base) const { return base + m_mirror; }
	hkGeomEdge(unsigned short vertex, unsigned short mirror, unsigned short next) : m_vertex(vertex), m_mirror(mirror), m_next(next) {}
};

class hkGeomHull
{
public:
	const hkVector4 *m_vertexBase;
	hkInplaceArray<hkGeomEdge, 128> m_edges;

	hkGeomHull();

	void initializeWithVertex(int vertex);
	void initializeWithEdge(int a, int b);
	void initializeWithTriangle(int a, int b, int c);
};

// the tolerances of the hull builder
struct hkGeomConvexHullTolerances
{
	hkBool m_postFilter;
	hkReal m_weld_tolerance;
	hkReal m_degenerate_tolerance;
	hkReal m_coplanar_vertices_tolerance;
	hkReal m_coplanar_plane_tolerance;
	hkReal m_coplanar_tolerance;
	hkReal m_oppositeNormal_tolerance;
	hkReal m__min_proj;
	hkReal m__maxAngle;
	hkReal m__planeEqnMinLength;
	hkReal m__tol;
	hkReal m__tol2;
	hkReal m__tol3;

	hkGeomConvexHullTolerances()
	{
		m_postFilter = true;
		m_weld_tolerance = 2e-5f;
		m_degenerate_tolerance = 4e-6f;
		m_coplanar_vertices_tolerance = 1e-6f;
		m_coplanar_plane_tolerance = 1e-5f;
		m_coplanar_tolerance = 0.05f;
		m_oppositeNormal_tolerance = 1e-6f;
		m__min_proj = 1e-6f;
		m__maxAngle = 1e-8f;
		m__planeEqnMinLength = 1e-6f;
		m__tol = 1e-4f;
		m__tol2 = 1e-5f;
		m__tol3 = 2e-5f;
	}
};

class hkGeometryUtility
{
public:
	static hkSphere __cdecl createMinBoundingSphere(const hkStridedVertices &stridedVertsIn, hkReal radiusEpsilon);
	static void __cdecl createConvexGeometry(const hkStridedVertices &stridedVertsIn, hkGeometry &geometryOut, hkArray<hkVector4> &planeEquationsOut);
	static void __cdecl buildHull(const hkStridedVertices &stridedVertsIn, hkGeomHull &hullOut, hkGeometry &geometryOut);
	static void __cdecl buildHull(const hkVector4 *vertices, int numVertices, hkGeomHull &hullOut, hkGeometry &geometryOut);
};

enum hkResult
{
	HK_SUCCESS = 0,
	HK_FAILURE = 1
};

struct hkGeomConvexHullConfig
{
	hkReal m_maxAngle;
	hkReal m_planeEqnMinLength;
	int m_maxIterations;
};

// the hull builder (hkGeomConvexHullBuilder in Havok): one attempt at the hull
// with the given tolerances, and its steps
class hkGeomConvexHullBuilder
{
public:
	// one step of the seam between two hulls: the edge reached on each hull
	struct WrappingLine
	{
		hkGeomEdge *m_leftEdge;
		hkGeomEdge *m_rightEdge;
		unsigned short m_leftVertex;
		unsigned short m_rightVertex;
		unsigned short m_leftNextEdgeVertex;
		unsigned short m_rightNextEdgeVertex;
	};

	// the two edges, one on each half, between which two hulls are joined
	struct WeightedLine
	{
		const hkGeomEdge *m_leftEdge;
		const hkGeomEdge *m_rightEdge;
		const WeightedLine *m_source;
		int m_lastVertex;
		hkReal m_weight;

		// the same pair of edges, reached from the same vertex
		inline hkBool edgesAndVertexEqual(const WeightedLine &other) const
		{
			return m_leftEdge == other.m_leftEdge && m_rightEdge == other.m_rightEdge && m_lastVertex == other.m_lastVertex;
		}

		// the same line between the same two vertices, reached from the same vertex
		inline hkBool vertsAndVertexEqual(const WeightedLine &other) const
		{
			return m_leftEdge->m_vertex == other.m_leftEdge->m_vertex && m_rightEdge->m_vertex == other.m_rightEdge->m_vertex && m_lastVertex == other.m_lastVertex;
		}
	};

	// a point the wrapping plane could turn to next: the edge that starts at it and
	// the pseudo-angle of the turn
	struct WeightedNeighbour
	{
		const hkGeomEdge *m_edge;
		hkReal m_weight;
	};

	// a triangle of the hull with its plane: the edges at its three corners (kept
	// in ascending order of their vertices by sort)
	struct PlaneAndPoints
	{
		hkVector4 m_planeEquation;
		const hkGeomEdge *m_v0;
		const hkGeomEdge *m_v1;
		const hkGeomEdge *m_v2;
		unsigned short m_info;

		void sort();
		static hkBool findPair(const hkGeomEdge *edges, const hkGeomEdge *a0, const hkGeomEdge *b0, const hkGeomEdge *a1, const hkGeomEdge *b1, const PlaneAndPoints &faceA, const PlaneAndPoints &faceB);
	};

	static void buildConvexHull(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, int numVertices, hkGeomHull &hullOut, hkGeometry &geometryOut);
	static void getAabb(const hkArray<hkVector4> &vertices, hkAabb &aabb);
	static void convertToUnitCube(hkArray<hkVector4> &vertices, hkVector4 &scale, hkVector4 &offset);
	static void convertFromUnitCube(hkArray<hkVector4> &vertices, const hkVector4 &scale, const hkVector4 &offset);
	static void weldXsortedVertices(hkReal toleranceSquared, hkArray<hkVector4> &vertices, int &numVerticesOut);
	static void buildConvexSubHull(const hkGeomConvexHullTolerances &tolerances, hkArray<hkVector4> &vertices, int first, int last, hkGeomHull &hull);
	static void removeUnusedVertices(hkGeomHull &hull, hkArray<hkVector4> &vertices);
	static void removeFlaggedVertices(hkArray<hkVector4> &vertices);
	static void postFilterVertices(hkGeomHull &hull, int first, int last, const hkGeomConvexHullTolerances &tolerances, hkBool &changed);
	static void buildGeometry(const hkGeomHull &hull, hkGeometry &geometry);
	static void getPlaneEquationZaxis(const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkVector4 &normalOut);
	static void getCommonTangent(const hkGeomHull &hullA, const hkGeomHull &hullB, WeightedLine &bridge, hkVector4 &normal);
	static hkReal getAngleBetweenVertexAndPlane(const hkGeomConvexHullTolerances &tolerances, const hkVector4 &point, const hkVector4 &normal, const hkVector4 &edgeStart, const hkVector4 &edgeEnd);
	static void calculateNewNeighbours(const hkVector4 *vertices, const hkGeomConvexHullTolerances &tolerances, hkReal angle, const hkVector4 &faceNormal, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates);
	static void removeCoPlanarNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkVector4 &faceNormal, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates);
	static void validateNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, const hkVector4 &faceNormal, unsigned short lastVertex, const WeightedLine &bridge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidatesA, hkArray<WeightedNeighbour> &candidatesB);
	static hkBool isValidEdgeCheck(hkGeomHull &hull, hkGeomEdge *startEdge, int mark);
	static hkBool isValidWrapping(hkGeomHull &hull, const hkGeomEdge *otherEdges, hkBool firstHull, hkArray<WrappingLine> &seam);
	static void findWeightedNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkVector4 &faceNormal, unsigned short excludedVertex, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates);
	static void findWrapping(hkGeomHull &hullA, hkGeomHull &hullB, hkArray<WeightedLine> &bridges, hkArray<WrappingLine> &seam);
	static void addWrappingLines(const hkGeomConvexHullConfig &config, const WeightedLine &bridge, const hkArray<WeightedNeighbour> &candidatesA, const hkArray<WeightedNeighbour> &candidatesB, hkArray<WeightedLine> &bridges);
	static hkBool isSingleLine(hkReal tolerance, const hkGeomHull &hullA, const hkGeomHull &hullB, hkGeomHull &hull);
	static void stitchHulls(const hkGeomHull &hullA, const hkGeomHull &hullB, hkArray<WrappingLine> &seam, hkGeomHull &hull);
	static hkResult mergeHulls(const hkGeomConvexHullTolerances &tolerances, hkGeomHull &hullA, hkGeomHull &hullB, hkGeomHull &hull);
	static void createBevelPlane(const hkVector4 &normal, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, const hkVector4 &opposite, hkArray<hkVector4> &planes);
	static hkBool buildPlaneEquations(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<PlaneAndPoints> &faces, hkBool &isPlanar);
	static hkBool buildPlaneEquations(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkGeometry &geometry, hkArray<hkVector4> &planeEquations);
	static void appendAndReindexEdges(const hkGeomHull &source, hkBool unused, hkGeomHull &hull, hkArray<unsigned short> &remap);
};

// the vertex order the hull sorts by
typedef hkBool(__cdecl *hkGeomVertexLess)(const hkVector4 &a, const hkVector4 &b);

// the checks of a hull attempt's result (hkGeomConvexHullTester in Havok): the
// whole result, the input points against the planes, the planar and non-planar
// hull against the input points, and which edges two sorted triangles share
class hkGeomConvexHullTester
{
public:
	static hkBool isValidHull(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, int numVertices, hkGeomHull &hull, hkGeometry &geometry);
	static hkBool checkPlaneEquations(const hkArray<hkVector4> &points, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkReal tolerance);
	static hkBool isValidPlanarHull(const hkArray<hkVector4> &points, hkGeomHull &hull, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<hkGeomConvexHullBuilder::PlaneAndPoints> &faces, hkReal tolerance);
	static hkBool isValidNonPlanarHull(const hkArray<hkVector4> &points, hkGeomHull &hull, hkGeometry &geometry, hkArray<hkVector4> &planeEquations, hkArray<hkGeomConvexHullBuilder::PlaneAndPoints> &faces, hkReal tolerance);
	static hkBool findSameEdges(const hkGeomConvexHullBuilder::PlaneAndPoints *a, const hkGeomConvexHullBuilder::PlaneAndPoints *b, hkBool *edge01, hkBool *edge02, hkBool *edge12);
};

#endif
