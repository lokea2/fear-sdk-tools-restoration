// @flags /O2 /GL-
// Havok (third-party physics library): the gift-wrapping steps of the convex
// hull builder.
#include "hkgeomhull.h"
#include "hksort.h"
#include "hklocalarray.h"
#include <new>

// @retail 0x100652f0
static void subtractVectors(const hkVector4 &a, const hkVector4 &b, hkVector4 &result)
{
	result.setSub4(a, b);
}

// @retail 0x10065320
static hkBool __cdecl lessHullAngle(const hkGeomConvexHullBuilder::WeightedNeighbour &a, const hkGeomConvexHullBuilder::WeightedNeighbour &b)
{
	return a.m_weight < b.m_weight;
}

// @retail 0x10065350 (folded by the linker with an identical comparator):
// bridges by increasing cost
static hkBool __cdecl lessHullBridge(const hkGeomConvexHullBuilder::WeightedLine &a, const hkGeomConvexHullBuilder::WeightedLine &b)
{
	return a.m_weight < b.m_weight;
}

template <typename T>
inline T *hkAllocateStack(int n)
{
	hkMemory *memory = hkMemory::getInstance();
	return static_cast<T *>(memory->allocateStack((n * sizeof(T) + 15) & ~15));
}

template <typename T>
inline void hkDeallocateStack(T *p, int n)
{
	hkMemory::getInstance()->deallocateStack(p, (n * sizeof(T) + 15) & ~15);
}

// @retail 0x10069520: wraps the two hulls together. Starting at the lowest
// bridge, every step turns each open bridge around its edge to the next
// vertices; the bridges of one step live on the stack allocator until the
// walk closes into a seam, which is then stitched into the merged hull.
// Returns HK_FAILURE when no seam was found.
hkResult hkGeomConvexHullBuilder::mergeHulls(const hkGeomConvexHullTolerances &tolerances, hkGeomHull &hullA, hkGeomHull &hullB, hkGeomHull &hull)
{
	hull.m_vertexBase = hullA.m_vertexBase;
	if (isSingleLine(tolerances.m_degenerate_tolerance, hullA, hullB, hull))
	{
		return HK_SUCCESS;
	}
	const hkVector4 *vertices = hullA.m_vertexBase;

	hkInplaceArray<WeightedLine, 1> bridges;
	WeightedLine &startLine = *bridges.expandByUnchecked(1);
	hkVector4 normal;
	getCommonTangent(hullA, hullB, startLine, normal);
	hkVector4 lastNormal = normal;
	hkInplaceArray<hkInplaceArray<WeightedLine, 16> *, 64> steps;
	int maxSteps = hullA.m_edges.getSize() + hullB.m_edges.getSize() + 2;
	hkGeomConvexHullConfig config;
	config.m_maxAngle = tolerances.m__maxAngle;
	config.m_maxIterations = 3 * maxSteps;
	hkInplaceArray<WrappingLine, 128> seam;
	hkArray<WeightedLine> *current = &bridges;

	// The original tests the limit on entry and walks until a seam is found.
	for (int iteration = 0; config.m_maxIterations > 0; iteration++)
	{
		if (iteration > maxSteps)
		{
			config.m_maxAngle *= 1.1f;
			if (config.m_maxAngle > 1.0f)
			{
				maxSteps++;
			}
		}
		hkInplaceArray<WeightedLine, 16> *next = hkAllocateStack<hkInplaceArray<WeightedLine, 16> >(1);
		new (next) hkInplaceArray<WeightedLine, 16>;
		steps.pushBack(next);

		for (int i = 0; i < current->getSize(); i++)
		{
			const WeightedLine *sourceLine = &(*current)[i];
			hkInplaceArray<WeightedNeighbour, 64> candidatesA;
			hkInplaceArray<WeightedNeighbour, 64> candidatesB;
			const hkVector4 *tangentStart = &vertices[sourceLine->m_leftEdge->m_vertex];
			const hkVector4 *tangentEnd = &vertices[sourceLine->m_rightEdge->m_vertex];
			hkVector4 faceNormal;
			if (sourceLine->m_source)
			{
				const hkVector4 *a = &vertices[sourceLine->m_source->m_leftEdge->m_vertex];
				const hkVector4 *b = &vertices[sourceLine->m_source->m_rightEdge->m_vertex];
				const hkVector4 *c = (a == tangentStart) ? tangentEnd : tangentStart;
				hkVector4 prevDir;
				prevDir.setSub4(*b, *a);
				prevDir.normalize3();
				hkVector4 dir;
				subtractVectors(*c, *a, dir);
				dir.normalize3();
				faceNormal.setCross(prevDir, dir);
				const hkReal planeEqnMinLength = 1e-6f;
				if (faceNormal.dot3fpu(faceNormal) < planeEqnMinLength)
				{
					dir.setSub4(*c, *b);
					dir.normalize3();
					faceNormal.setCross(prevDir, dir);
					if (faceNormal.dot3fpu(faceNormal) < planeEqnMinLength)
					{
						hkVector4 sum;
						sum.setAdd4(prevDir, dir);
						hkVector4 difference;
						difference.setSub4(prevDir, dir);
						if (difference.dot3fpu(difference) < planeEqnMinLength || sum.dot3fpu(sum) < planeEqnMinLength)
						{
							faceNormal = lastNormal;
						}
						else
						{
							sum.normalize3();
							difference.normalize3();
							faceNormal.setCross(difference, sum);
						}
					}
				}
				faceNormal.normalize3();
			}
			else
			{
				faceNormal = normal;
			}
			lastNormal = faceNormal;
			findWeightedNeighbours(tolerances, hullA, faceNormal, (unsigned short)sourceLine->m_lastVertex, sourceLine->m_leftEdge, *tangentStart, *tangentEnd, candidatesA);
			findWeightedNeighbours(tolerances, hullB, faceNormal, (unsigned short)sourceLine->m_lastVertex, sourceLine->m_rightEdge, *tangentStart, *tangentEnd, candidatesB);
			validateNeighbours(tolerances, hullB.m_vertexBase, faceNormal, (unsigned short)sourceLine->m_lastVertex, *sourceLine, *tangentStart, *tangentEnd, candidatesA, candidatesB);
			addWrappingLines(config, *sourceLine, candidatesA, candidatesB, *next);
		}

		current = next;
		hkAlgorithm::quickSort(current->begin(), current->getSize(), lessHullBridge);
		findWrapping(hullA, hullB, *current, seam);
		if (seam.getSize())
		{
			break;
		}
	}

	for (int s = steps.getSize() - 1; s >= 0; s--)
	{
		steps[s]->~hkInplaceArray<WeightedLine, 16>();
		hkDeallocateStack(steps[s], 1);
	}
	steps.clear();

	if (seam.getSize())
	{
		stitchHulls(hullA, hullB, seam, hull);
		return HK_SUCCESS;
	}
	return HK_FAILURE;
}

static inline hkReal inverseLength(hkReal lengthSquared)
{
	return lengthSquared ? 1.0f / sqrtf(lengthSquared) : 0.0f;
}

// @retail 0x10065c60: two hulls of one or two vertices each are merged directly
// into the longest edge, provided all their points lie on one line
hkBool hkGeomConvexHullBuilder::isSingleLine(hkReal degenerateTolerance, const hkGeomHull &lhull, const hkGeomHull &rhull, hkGeomHull &hullOut)
{
	const hkVector4 *vertexBase = lhull.m_vertexBase;
	if (lhull.m_edges.getSize() < 3 && rhull.m_edges.getSize() < 3)
	{
		int v1 = 0;
		int v2 = 0;
		int v3 = 0;
		int v4 = 0;
		int numVerts = 3;
		if (lhull.m_edges.getSize() == 2)
		{
			v1 = lhull.m_edges[0].m_vertex;
			v2 = lhull.m_edges[0].getMirror(lhull.m_edges.begin())->m_vertex;
			if (v2 < v1)
			{
				hkAlgorithm::swap(v1, v2);
			}
			v3 = rhull.m_edges[0].m_vertex;
			if (rhull.m_edges.getSize() == 2)
			{
				v4 = rhull.m_edges[0].getMirror(rhull.m_edges.begin())->m_vertex;
				if (v4 < v3)
				{
					hkAlgorithm::swap(v4, v3);
				}
				numVerts = 4;
			}
		}
		else if (rhull.m_edges.getSize() == 2)
		{
			v1 = lhull.m_edges[0].m_vertex;
			v2 = rhull.m_edges[0].getMirror(rhull.m_edges.begin())->m_vertex;
			v3 = rhull.m_edges[0].m_vertex;
			if (v2 < v1)
			{
				hkAlgorithm::swap(v1, v2);
			}
		}
		else
		{
			hullOut.initializeWithEdge(lhull.m_edges[0].m_vertex, rhull.m_edges[0].m_vertex);
			return true;
		}

		hkVector4 t1;
		t1.setSub4(vertexBase[v2], vertexBase[v1]);
		hkReal lenT1 = t1(1) * t1(1) + (t1(0) * t1(0) + t1(2) * t1(2));
		hkVector4 t2;
		t2.setSub4(vertexBase[v3], vertexBase[v2]);
		hkReal lenT2 = t2(1) * t2(1) + (t2(0) * t2(0) + t2(2) * t2(2));
		hkVector4 t3;
		t3.setSub4(vertexBase[v1], vertexBase[v3]);
		hkReal lenT3 = t3(1) * t3(1) + (t3(0) * t3(0) + t3(2) * t3(2));
		{
			const hkReal l2 = t1(1) * t1(1) + (t1(0) * t1(0) + t1(2) * t1(2));
			t1.mul4(inverseLength(l2));
		}
		{ const hkReal l2 = t2(1) * t2(1) + (t2(0) * t2(0) + t2(2) * t2(2)); t2.setMul4(l2 ? 1.0f / sqrtf(l2) : 0.0f, t2); }
		{ const hkReal l2 = t3(1) * t3(1) + (t3(0) * t3(0) + t3(2) * t3(2)); t3.setMul4(l2 ? 1.0f / sqrtf(l2) : 0.0f, t3); }
		hkVector4 difft2t1;
		difft2t1.setSub4(t2, t1);
		if (difft2t1(1) * difft2t1(1) + (difft2t1(0) * difft2t1(0) + difft2t1(2) * difft2t1(2)) < degenerateTolerance)
		{
			if (numVerts == 4)
			{
				hkVector4 t4;
				t4.setSub4(vertexBase[v4], vertexBase[v2]);
				hkReal lenT4 = t4(1) * t4(1) + (t4(0) * t4(0) + t4(2) * t4(2));
				{ const hkReal l2 = t4(1) * t4(1) + (t4(0) * t4(0) + t4(2) * t4(2)); t4.setMul4(l2 ? 1.0f / sqrtf(l2) : 0.0f, t4); }
				hkVector4 difft2t4;
				difft2t4.setSub4(t2, t4);
				if (difft2t4.lengthSquared3() < degenerateTolerance)
				{
					if (lenT4 > lenT2)
					{
						v3 = v4;
						t2 = t4;
						subtractVectors(vertexBase[v1], vertexBase[v4], t3);
						lenT3 = t3(1) * t3(1) + (t3(0) * t3(0) + t3(2) * t3(2));
					}
				}
				else
				{
					return false;
				}
			}
			const hkReal maxLen = hkMath::max2(lenT1, hkMath::max2(lenT2, lenT3));
			if (lenT1 == maxLen)
			{
				hullOut.initializeWithEdge(v1, v2);
			}
			else if (lenT2 == maxLen)
			{
				hullOut.initializeWithEdge(v2, v3);
			}
			else if (lenT3 == maxLen)
			{
				hullOut.initializeWithEdge(v3, v1);
			}
			return true;
		}
		return false;
	}
	return false;
}

// @retail 0x100660d0: a unit normal of some plane containing the edge, used to
// start the wrapping
void hkGeomConvexHullBuilder::getPlaneEquationZaxis(const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkVector4 &normalOut)
{
	hkVector4 dir;
	dir.setSub4(edgeStart, edgeEnd);
	if (hkMath::fabs(edgeStart(0) - edgeEnd(0)) < 1e-6f && hkMath::fabs(edgeStart(1) - edgeEnd(1)) < 1e-6f)
	{
		const hkVector4 xAxis(1.0f, 0.0f, 0.0f);
		normalOut.setCross(dir, xAxis);
		normalOut.normalize3();
	}
	else
	{
		dir.normalize3();
		const hkVector4 yAxis(0.0f, 1.0f, 0.0f);
		normalOut.setCross(dir, yAxis);
		if (normalOut.lengthSquared3() < HK_REAL_EPSILON)
		{
			const hkVector4 zAxis(0.0f, 0.0f, 1.0f);
			normalOut.setCross(dir, zAxis);
		}
		normalOut.normalize3();
	}
}

// @retail 0x10066330: walks both hulls until a plane through one vertex of
// each has every vertex of both on or below it; that edge joins the hulls
void hkGeomConvexHullBuilder::getCommonTangent(const hkGeomHull &hullA, const hkGeomHull &hullB, WeightedLine &bridge, hkVector4 &normal)
{
	const hkVector4 *vertices = hullA.m_vertexBase;
	bridge.m_leftEdge = hullA.m_edges.m_data;
	bridge.m_rightEdge = hullB.m_edges.m_data;
	bridge.m_source = 0;
	bridge.m_lastVertex = -1;
	bridge.m_weight = 0.0f;
	const hkVector4 *a = &vertices[bridge.m_leftEdge->m_vertex];
	const hkVector4 *b = &vertices[bridge.m_rightEdge->m_vertex];
	getPlaneEquationZaxis(*a, *b, normal);

	const int maxIterations = 2 * (hullA.m_edges.getSize() + hullB.m_edges.getSize());
	for (int iteration = 0; iteration < maxIterations; iteration++)
	{
		hkBool changed = false;
		int i;
		for (i = hullA.m_edges.getSize() - 1; i >= 0; i--)
		{
			const hkGeomEdge &edge = hullA.m_edges[i];
			const hkVector4 &v = vertices[edge.m_vertex];
			hkVector4 delta;
			delta.setSub4(v, *a);
			const hkReal dist = normal.y * delta.y + (normal.x * delta.x + normal.z * delta.z);
			if (dist > 1e-7f)
			{
				bridge.m_leftEdge = &edge;
				a = &v;
				getPlaneEquationZaxis(*a, *b, normal);
				changed = true;
			}
		}
		for (i = hullB.m_edges.getSize() - 1; i >= 0; i--)
		{
			const hkGeomEdge &edge = hullB.m_edges[i];
			const hkVector4 &v = vertices[edge.m_vertex];
			hkVector4 delta;
			delta.setSub4(v, *b);
			const hkReal dist = normal.y * delta.y + (normal.x * delta.x + normal.z * delta.z);
			if (dist > 1e-7f)
			{
				bridge.m_rightEdge = &edge;
				b = &v;
				getPlaneEquationZaxis(*a, *b, normal);
				changed = true;
			}
		}
		if (!changed)
		{
			break;
		}
		getPlaneEquationZaxis(*a, *b, normal);
	}
}

// @retail 0x100664d0: the angle, as a pseudo-angle in [0, 8), by which the
// plane through the edge would have to turn from normal to reach point
hkReal hkGeomConvexHullBuilder::getAngleBetweenVertexAndPlane(const hkGeomConvexHullTolerances &tolerances, const hkVector4 &point, const hkVector4 &normal, const hkVector4 &edgeStart, const hkVector4 &edgeEnd)
{
	hkVector4 relP;
	relP.setSub4(point, edgeStart);
	if (relP.lengthSquared3() < tolerances.m_degenerate_tolerance)
	{
		return 0.0f;
	}
	const hkReal lenSq = relP.lengthSquared3();
	relP.mul4(lenSq ? 1.0f / sqrtf(lenSq) : 0.0f);
	const hkReal xy = normal.x * relP.x + normal.y * relP.y;
	const hkReal sinTheta = -(xy + normal.z * relP.z);

	hkVector4 edge;
	edge.setSub4(edgeStart, edgeEnd);
	hkVector4 vInPlane;
	vInPlane.setCross(edge, normal);
	vInPlane.normalize3();
	const hkReal cosTheta = vInPlane.dot3(relP);
	const hkReal DEGENERATE_TRIANGLE_EPS = tolerances.m_degenerate_tolerance;
	if (sinTheta * sinTheta + cosTheta * cosTheta < DEGENERATE_TRIANGLE_EPS)
	{
		return 1.7014117e38f;
	}

	const hkReal tol = 1e-6f;
	const hkReal tol2 = 1e-7f;
	const hkReal tol3 = tolerances.m__tol3;
	hkReal angle;
	if (hkMath::fabs(sinTheta) < tol && hkMath::fabs(cosTheta) < tol2)
	{
		angle = (cosTheta < 0.0f) ? 4.0f : 0.0f;
	}
	else if (hkMath::fabs(cosTheta) < hkMath::fabs(sinTheta))
	{
		angle = 2.0f - cosTheta / sinTheta;
		angle += (sinTheta < -tol) ? 4.0f : 0.0f;
	}
	else
	{
		angle = sinTheta / cosTheta;
		if (cosTheta < tol - 1.0f && hkMath::fabs(sinTheta) < tol)
		{
			angle = 4.0f;
		}
		else
		{
			angle += (cosTheta < -tol) ? 4.0f : 0.0f;
		}
		if (hkMath::fabs(angle) < tol3)
		{
			angle = 0.0f;
		}
		else
		{
			angle += (cosTheta > tol && hkMath::fabs(sinTheta) < tol2) ? 8.0f : 0.0f;
		}
	}
	if (angle < -tol3)
	{
		angle += 8.0f;
	}
	if (angle > 8.0f)
	{
		angle = 0.0f;
	}
	return angle;
}

// @retail 0x10066d60: when several candidates turn the plane by about the same
// angle, measures them again against a plane tilted about the edge, and sorts
// them by the new angles
void hkGeomConvexHullBuilder::calculateNewNeighbours(const hkVector4 *vertices, const hkGeomConvexHullTolerances &tolerances, hkReal angle, const hkVector4 &faceNormal, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates)
{
	const hkReal tolerance = tolerances.m_coplanar_vertices_tolerance;
	const hkVector4 *pivot = &vertices[pivotEdge->m_vertex];
	hkVector4 normal = faceNormal;
	hkVector4 edge;
	for (int i = 0; i < 4; ++i)
	{
		edge(i) = edgeStart(i) - edgeEnd(i);
	}
	if (angle < tolerance || angle > 8.0f - tolerance)
	{
		normal.setCross(normal, edge);
		normal.normalize3();
	}
	else if (hkMath::fabs(angle - 4.0f) < tolerance)
	{
		normal.setCross(edge, normal);
		normal.normalize3();
	}

	edge.setCross(normal, edge);
	edge.add4(*pivot);
	const hkVector4 &above = edge;
	hkVector4 start;
	if (pivot == &edgeStart)
	{
		start = above;
	}
	else
	{
		start = *pivot;
	}
	hkVector4 end;
	if (pivot == &edgeStart)
	{
		end = *pivot;
	}
	else
	{
		end = above;
	}

	for (int i = 0; i < candidates.getSize(); i++)
	{
		WeightedNeighbour &candidate = candidates[i];
		candidate.m_weight = getAngleBetweenVertexAndPlane(tolerances, vertices[candidate.m_edge->m_vertex], normal, start, end);
	}
	hkAlgorithm::quickSort(candidates.m_data, candidates.getSize(), lessHullAngle);
}

// @retail 0x10067050: every candidate within the angle window of the best one
// becomes a new bridge from this one, unless a cheaper equal bridge is known
void hkGeomConvexHullBuilder::addWrappingLines(const hkGeomConvexHullConfig &config, const WeightedLine &bridge, const hkArray<WeightedNeighbour> &candidatesA, const hkArray<WeightedNeighbour> &candidatesB, hkArray<WeightedLine> &bridges)
{
	hkReal minAngle;
	if (candidatesA.getSize() == 0)
	{
		minAngle = candidatesB[0].m_weight;
	}
	else if (candidatesB.getSize() == 0)
	{
		minAngle = candidatesA[0].m_weight;
	}
	else
	{
		const hkReal angleB = candidatesB[0].m_weight;
		const hkReal angleA = candidatesA[0].m_weight;
		minAngle = (angleA < angleB) ? angleA : angleB;
	}

	const hkGeomEdge *edgeB = bridge.m_rightEdge;
	for (int i = 0; i < candidatesA.getSize(); i++)
	{
		const hkReal delta = candidatesA[i].m_weight - minAngle;
		if (delta > config.m_maxAngle)
		{
			break;
		}
		WeightedLine next;
		next.m_leftEdge = candidatesA[i].m_edge;
		next.m_rightEdge = edgeB;
		next.m_source = &bridge;
		next.m_lastVertex = bridge.m_leftEdge->m_vertex;
		next.m_weight = delta + bridge.m_weight;
		bool found = false;
		int j;
		for (j = 0; j < bridges.getSize(); j++)
		{
			if (bridges[j].vertsAndVertexEqual(next))
			{
				found = true;
				if (bridges[j].m_weight < next.m_weight)
				{
					bridges[j] = next;
				}
				break;
			}
		}
		if (!found)
		{
			bridges.pushBack(next);
		}
	}

	const hkGeomEdge *edgeA = bridge.m_leftEdge;
	for (int i = 0; i < candidatesB.getSize(); i++)
	{
		const hkReal delta = candidatesB[i].m_weight - minAngle;
		if (delta > config.m_maxAngle)
		{
			break;
		}
		WeightedLine next;
		next.m_leftEdge = edgeA;
		next.m_rightEdge = candidatesB[i].m_edge;
		next.m_source = &bridge;
		next.m_lastVertex = bridge.m_rightEdge->m_vertex;
		next.m_weight = delta + bridge.m_weight;
		bool found = false;
		int j;
		for (j = 0; j < bridges.getSize(); j++)
		{
			if (bridges[j].vertsAndVertexEqual(next))
			{
				found = true;
				if (bridges[j].m_weight < next.m_weight)
				{
					bridges[j] = next;
				}
				break;
			}
		}
		if (!found)
		{
			bridges.pushBack(next);
		}
	}
}

// @retail 0x10067310: flags (w = 1) the vertices that lie on a hull edge
// between its end points, and those whose surrounding faces are all coplanar
void hkGeomConvexHullBuilder::postFilterVertices(hkGeomHull &hull, int firstVertex, int lastVertex, const hkGeomConvexHullTolerances &tolerances, hkBool &changed)
{
	changed = false;
	if (tolerances.m_postFilter)
	{
		hkGeomEdge *edges = hull.m_edges.begin();
		hkVector4 *vertices = const_cast<hkVector4 *>(hull.m_vertexBase);
		int i;
		for (i = 0; i < hull.m_edges.getSize(); i++)
		{
			hull.m_edges[i].m_info = 0;
		}

		for (i = 0; i < hull.m_edges.getSize(); i++)
		{
			if (hull.m_edges[i].m_info != 1)
			{
				hkGeomEdge *edge = &hull.m_edges[i];
				hkGeomEdge *mirror = edge->getMirror(edges);
				edge->m_info = 1;
				mirror->m_info = 1;
				const int start = edge->m_vertex;
				const int end = mirror->m_vertex;
				const hkVector4 &p0 = vertices[start];
				const hkVector4 &p1 = vertices[end];
				hkVector4 dir;
				dir.setSub4(p1, p0);
				hkArray<int> onEdge;
				onEdge.clear();
				int low = start;
				int high = end;
				hkReal lowDist = 1e-6f;
				hkReal highDist = dir.dot3fpu(dir);
				if (end != start && p0(3) == 0.0f && p1(3) == 0.0f)
				{
					for (int v = firstVertex; v < lastVertex + 1; v++)
					{
						const hkVector4 &p2 = vertices[v];
						if (start != v && end != v && p2(3) == 0.0f)
						{
							hkVector4 d;
							d.setSub4(p2, p0);
							const hkReal xz = dir.x * d.x + dir.z * d.z;
							const hkReal t = xz + dir.y * d.y;
							hkVector4 c;
							c.setCross(dir, d);
							if (c.dot3fpu(c) < tolerances.m_degenerate_tolerance)
							{
								if (t < lowDist)
								{
									onEdge.pushBack(low);
									low = v;
									lowDist = t;
								}
								else if (t > highDist)
								{
									onEdge.pushBack(high);
									high = v;
									highDist = t;
								}
								else
								{
									onEdge.pushBack(v);
								}
							}
						}
					}
				}
				for (int j = 0; j < onEdge.getSize(); j++)
				{
					if (onEdge[j] != low && onEdge[j] != high)
					{
						vertices[onEdge[j]](3) = 1.0f;
						changed = true;
					}
				}
			}
		}

		for (i = 0; i < hull.m_edges.getSize(); i++)
		{
			hull.m_edges[i].m_info = 0;
		}

		if (lastVertex - firstVertex > 2 && hull.m_edges.getSize() > 2)
		{
			for (int v = firstVertex; v < lastVertex + 1; v++)
			{
				if (vertices[v](3) == 0.0f)
				{
					hkArray<hkVector4> normals;
					for (int e = 0; e < hull.m_edges.getSize(); e++)
					{
						if (hull.m_edges[e].m_info != 1 && hull.m_edges[e].m_vertex == v)
						{
							hull.m_edges[e].m_info = 1;
							hkGeomEdge *first = hull.m_edges[e].getMirror(edges);
							hkGeomEdge *face = first;
							do
							{
								face->getNext(edges)->m_info = 1;
								const hkVector4 &a = vertices[face->m_vertex];
								const hkVector4 &b = vertices[face->getNext(edges)->m_vertex];
								const hkVector4 &c = vertices[face->getNext(edges)->getNext(edges)->m_vertex];
								hkVector4 ab;
								ab.setSub4(a, b);
								hkVector4 cb;
								for (int axis = 0; axis < 4; axis++)
								{
									cb(axis) = c(axis) - b(axis);
								}
								hkVector4 *normal = normals.expandBy(1);
								normal->setCross(ab, cb);
								normal->normalize3();
								face = face->getNext(edges)->getMirror(edges);
							}
							while (face != first);
						}
					}
					if (normals.getSize() > 0)
					{
						hkVector4 sum;
						sum.set(0.0f, 0.0f, 0.0f);
						int k;
						for (k = 0; k < normals.getSize(); k++)
						{
							sum.add4(normals[k]);
						}
						if (sum.dot3fpu(sum) > tolerances.m_coplanar_vertices_tolerance)
						{
							sum.normalize3();
							hkBool valid = false;
							for (k = 0; k < normals.getSize(); k++)
							{
								const hkReal dot = normals[k].dot3fpu(sum);
								if (dot < 1.0f - tolerances.m_coplanar_vertices_tolerance)
								{
									valid = true;
									break;
								}
							}
							if (!valid)
							{
								vertices[v](3) = 1.0f;
								changed = true;
							}
						}
					}
				}
			}
		}
	}
}

// @retail 0x10068700: copies the kept edges of both hulls and joins them with
// a strip of new triangles along the seam
void hkGeomConvexHullBuilder::stitchHulls(const hkGeomHull &hullA, const hkGeomHull &hullB, hkArray<WrappingLine> &seam, hkGeomHull &hull)
{
	hull.m_edges.clear();
	hkLocalArray<unsigned short> remapA(hullA.m_edges.getSize());
	appendAndReindexEdges(hullA, true, hull, remapA);
	hkLocalArray<unsigned short> remapB(hullB.m_edges.getSize());
	appendAndReindexEdges(hullB, false, hull, remapB);
	hull.m_edges.reserve(hull.m_edges.getSize() + seam.getSize() * 3);

	{
		for (int i = 0; i < seam.getSize(); i++)
		{
			WrappingLine &step = seam[i];
			step.m_leftVertex = step.m_leftEdge->m_vertex;
			step.m_leftNextEdgeVertex = step.m_leftEdge->getNext(hullA.m_edges.begin())->m_vertex;
			step.m_rightNextEdgeVertex = step.m_rightEdge->m_vertex;
			const int leftIndex = step.m_leftEdge - hullA.m_edges.begin();
			const hkGeomEdge *rightBase = hullB.m_edges.begin();
			const int rightIndex = step.m_rightEdge->getMirror(rightBase) - rightBase;
			const int newLeftIndex = remapA[leftIndex];
			step.m_leftEdge = (newLeftIndex == 0xffff) ? 0 : &hull.m_edges[newLeftIndex];
			const int newRightIndex = remapB[rightIndex];
			step.m_rightEdge = (newRightIndex == 0xffff) ? 0 : &hull.m_edges[newRightIndex];
		}
	}

	hkGeomEdge *edges = hull.m_edges.begin();
	const WrappingLine *previous = &seam[0];
	hkGeomEdge *lastEdge = 0;
	int lastIndex = 0xffff;
	const int firstEdge = hull.m_edges.getSize();
	for (int i = seam.getSize() - 1; i >= 0; i--)
	{
		WrappingLine &step = seam[i];
		const int index0 = hull.m_edges.getSize();
		hkGeomEdge *edge0 = hull.m_edges.expandByUnchecked(1);
		const int index1 = hull.m_edges.getSize();
		hkGeomEdge *edge1 = hull.m_edges.expandByUnchecked(1);
		if (step.m_leftEdge == previous->m_leftEdge)
		{
			const hkBool isLine = (step.m_rightEdge->m_info == 2);
			const int twinIndex = isLine ? step.m_rightEdge->m_mirror : hull.m_edges.getSize();
			hkGeomEdge *twin = isLine ? step.m_rightEdge->getMirror(edges) : hull.m_edges.expandByUnchecked(1);
			edge0->m_vertex = step.m_rightEdge->m_vertex;
			edge0->m_next = (unsigned short)index1;
			edge0->m_mirror = (unsigned short)lastIndex;
			if (lastEdge)
			{
				lastEdge->m_mirror = (unsigned short)index0;
			}
			twin->m_vertex = step.m_rightNextEdgeVertex;
			twin->m_next = (unsigned short)index0;
			twin->m_mirror = (unsigned short)(step.m_rightEdge - edges);
			step.m_rightEdge->m_mirror = (unsigned short)twinIndex;
			edge1->m_vertex = step.m_leftVertex;
			edge1->m_next = (unsigned short)twinIndex;
		}
		else
		{
			const hkBool isLine = (step.m_leftEdge->m_info == 2);
			const int twinIndex = isLine ? step.m_leftEdge->m_mirror : hull.m_edges.getSize();
			hkGeomEdge *twin = isLine ? step.m_leftEdge->getMirror(edges) : hull.m_edges.expandByUnchecked(1);
			edge0->m_vertex = step.m_rightNextEdgeVertex;
			edge0->m_next = (unsigned short)twinIndex;
			edge0->m_mirror = (unsigned short)lastIndex;
			if (lastEdge)
			{
				lastEdge->m_mirror = (unsigned short)index0;
			}
			twin->m_vertex = step.m_leftNextEdgeVertex;
			twin->m_next = (unsigned short)index1;
			twin->m_mirror = (unsigned short)(step.m_leftEdge - edges);
			step.m_leftEdge->m_mirror = (unsigned short)twinIndex;
			edge1->m_vertex = step.m_leftEdge->m_vertex;
			edge1->m_next = (unsigned short)index0;
		}
		lastIndex = index1;
		lastEdge = edge1;
		previous = &step;
	}
	lastEdge->m_mirror = (unsigned short)firstEdge;
	edges[firstEdge].m_mirror = (unsigned short)lastIndex;
}

// @retail 0x10068b10: when the best candidates (sorted by angle) are tied, keeps
// only the one the tilted plane reaches first, with the original angle
void hkGeomConvexHullBuilder::removeCoPlanarNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkVector4 &faceNormal, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates)
{
	const hkVector4 *vertexBase = hull.m_vertexBase;
	const hkReal tolerance = tolerances.m_coplanar_vertices_tolerance;
	if (candidates.getSize() > 1 && candidates[1].m_weight - candidates[0].m_weight < tolerance)
	{
		hkInplaceArray<WeightedNeighbour, 64> ties;
		const hkReal angle = candidates[0].m_weight;
		for (int i = 0; i < candidates.getSize(); i++)
		{
			if (candidates[i].m_weight - angle > tolerance)
			{
				break;
			}
			ties.pushBack(candidates[i]);
		}
		calculateNewNeighbours(vertexBase, tolerances, angle, faceNormal, pivotEdge, edgeStart, edgeEnd, ties);
		candidates[0] = ties[0];
		candidates[0].m_weight = angle;
		candidates.setSize(1);
	}
}

// @retail 0x10068ca0: when the best candidates of the two hulls are tied,
// measures both again and halves the angle of the one reached first
void hkGeomConvexHullBuilder::validateNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkVector4 *vertices, const hkVector4 &faceNormal, unsigned short lastVertex, const WeightedLine &bridge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidatesA, hkArray<WeightedNeighbour> &candidatesB)
{
	if (candidatesA.getSize() == 1 && candidatesB.getSize() == 1)
	{
		const hkGeomEdge *pivotEdge = bridge.m_leftEdge;
		if (bridge.m_source && lastVertex != -1 && bridge.m_source->m_rightEdge->m_vertex == lastVertex)
		{
			pivotEdge = bridge.m_rightEdge;
		}
		if (hkMath::fabs(candidatesA[0].m_weight - candidatesB[0].m_weight) < tolerances.m_coplanar_vertices_tolerance)
		{
			hkInplaceArray<WeightedNeighbour, 2> ties;
			const hkReal angle = candidatesB[0].m_weight;
			ties.pushBack(candidatesA[0]);
			ties.pushBack(candidatesB[0]);
			calculateNewNeighbours(vertices, tolerances, angle, faceNormal, pivotEdge, edgeStart, edgeEnd, ties);
			WeightedNeighbour *first = (ties[0].m_edge == candidatesA[0].m_edge) ? &candidatesA[0] : &candidatesB[0];
			first->m_weight *= 0.5f;
		}
	}
}

// @retail 0x10068dd0: flood-fills mark over the faces reachable from startEdge
// across unmarked twins; fails when it meets a face of the other mark (2 is
// left alone by mark 3)
hkBool hkGeomConvexHullBuilder::isValidEdgeCheck(hkGeomHull &hull, hkGeomEdge *startEdge, int mark)
{
	hkGeomEdge *edges = hull.m_edges.m_data;
	hkInplaceArray<hkGeomEdge *, 128> stack;
	stack.pushBack(startEdge);
	do
	{
		hkGeomEdge *faceStart = stack.back();
		stack.popBack();
		hkGeomEdge *edge = faceStart;
		do
		{
			edge = &edges[edge->m_next];
			switch (edge->m_info)
			{
			case 1:
			case 3:
				if (edge->m_info != mark)
				{
					return false;
				}
				break;
			case 2:
				if (mark == 3)
				{
					continue;
				}
				break;
			}
			edge->m_info = (unsigned short)mark;
		}
		while (edge != faceStart);

		hkGeomEdge *side = faceStart;
		do
		{
			side = &edges[side->m_next];
			hkGeomEdge *twin = &edges[side->m_mirror];
			if (twin->m_info == 0)
			{
				stack.pushBack(twin);
			}
		}
		while (side != faceStart);
	}
	while (stack.getSize() != 0);
	return true;
}

// @retail 0x10068f30: marks the seam edges on one hull and flood-fills the
// faces on both sides of it; fails if the seam crosses itself or leaves a
// face unreached
hkBool hkGeomConvexHullBuilder::isValidWrapping(hkGeomHull &hull, const hkGeomEdge *otherEdges, hkBool firstHull, hkArray<WrappingLine> &seam)
{
	hkGeomEdge *edges = hull.m_edges.m_data;
	int numSeamEdges = 0;
	int i;
	for (i = 0; i < hull.m_edges.getSize(); i++)
	{
		hull.m_edges[i].m_info = 0;
	}

	hkGeomEdge *last = firstHull ? seam[0].m_leftEdge : seam[0].m_rightEdge;
	for (i = seam.getSize() - 1; i >= 0; i--)
	{
		hkGeomEdge *edge = firstHull ? seam[i].m_leftEdge : seam[i].m_rightEdge;
		if (edge == last)
		{
			continue;
		}
		last = edge;
		numSeamEdges++;
		hkGeomEdge *edgeToDelete = firstHull ? &edges[edge->m_mirror] : edge;
		if (edgeToDelete->m_info == 3)
		{
			return false;
		}
		edgeToDelete->m_info = 3;
	}
	if (numSeamEdges == 0)
	{
		return true;
	}

	last = firstHull ? seam[0].m_leftEdge : seam[0].m_rightEdge;
	for (i = seam.getSize() - 1; i >= 0; i--)
	{
		hkGeomEdge *edge = firstHull ? seam[i].m_leftEdge : seam[i].m_rightEdge;
		if (edge == last)
		{
			continue;
		}
		last = edge;
		hkGeomEdge *edgeToKeep = firstHull ? edge : &edges[edge->m_mirror];
		switch (edgeToKeep->m_info)
		{
		case 0:
			edgeToKeep->m_info = 1;
			break;
		case 1:
			return false;
		case 3:
			edgeToKeep->m_info = 2;
			break;
		}
	}

	hkBool valid = true;
	last = firstHull ? seam[0].m_leftEdge : seam[0].m_rightEdge;
	for (i = seam.getSize() - 1; i >= 0; i--)
	{
		hkGeomEdge *edge = firstHull ? seam[i].m_leftEdge : seam[i].m_rightEdge;
		if (edge == last)
		{
			continue;
		}
		last = edge;
		hkGeomEdge *inner = firstHull ? edge : &edges[edge->m_mirror];
		if (inner->m_info == 1)
		{
			valid = valid && isValidEdgeCheck(hull, inner, 1);
		}
		hkGeomEdge *outer = &edges[inner->m_mirror];
		if (outer->m_info == 3)
		{
			valid = valid && isValidEdgeCheck(hull, outer, 3);
		}
	}

	last = firstHull ? seam[0].m_leftEdge : seam[0].m_rightEdge;
	for (i = seam.getSize() - 1; i >= 0; i--)
	{
		hkGeomEdge *edge = firstHull ? seam[i].m_leftEdge : seam[i].m_rightEdge;
		if (edge == last)
		{
			continue;
		}
		last = edge;
		hkGeomEdge *inner = firstHull ? edge : &edges[edge->m_mirror];
		if (inner->m_info == 2)
		{
			hkBool closed = true;
			hkGeomEdge *previous = firstHull ? seam[0].m_leftEdge : seam[0].m_rightEdge;
			for (int j = seam.getSize() - 1; j >= 0; j--)
			{
				hkGeomEdge *other = firstHull ? seam[j].m_leftEdge : seam[j].m_rightEdge;
				if (other != previous)
				{
					previous = other;
					if (other->m_info != 2)
					{
						closed = false;
						break;
					}
				}
			}
			hkBool unreached = false;
			for (int k = 0; k < hull.m_edges.getSize(); k++)
			{
				if (hull.m_edges[k].m_info == 0)
				{
					unreached = true;
					break;
				}
			}
			if (closed && unreached)
			{
				valid = valid && isValidEdgeCheck(hull, inner, 3);
			}
		}
	}

	for (i = 0; i < hull.m_edges.getSize(); i++)
	{
		valid = valid && hull.m_edges[i].m_info != 0;
	}
	return valid;
}

// @retail 0x100692a0: every edge leaving the pivot's far vertex is a candidate
// for the next face; sorted by angle, ties measured again
void hkGeomConvexHullBuilder::findWeightedNeighbours(const hkGeomConvexHullTolerances &tolerances, const hkGeomHull &hull, const hkVector4 &faceNormal, unsigned short excludedVertex, const hkGeomEdge *pivotEdge, const hkVector4 &edgeStart, const hkVector4 &edgeEnd, hkArray<WeightedNeighbour> &candidates)
{
	if (hull.m_edges.getSize() != 1)
	{
		const hkGeomEdge *edges = hull.m_edges.m_data;
		const hkVector4 *vertices = hull.m_vertexBase;
		const hkGeomEdge *start = &edges[pivotEdge->m_mirror];
		const hkGeomEdge *edge = start;
		do
		{
			hkReal angle;
			if (edge->m_vertex == excludedVertex)
			{
				angle = 4.0f;
			}
			else
			{
				angle = getAngleBetweenVertexAndPlane(tolerances, vertices[edge->m_vertex], faceNormal, edgeStart, edgeEnd);
			}
			WeightedNeighbour *candidate = candidates.expandBy(1);
			candidate->m_edge = edge;
			candidate->m_weight = angle;
			edge = &edges[edges[edge->m_next].m_mirror];
		}
		while (edge != start);
		hkAlgorithm::quickSort(candidates.m_data, candidates.getSize(), lessHullAngle);
		removeCoPlanarNeighbours(tolerances, hull, faceNormal, pivotEdge, edgeStart, edgeEnd, candidates);
	}
}

// @retail 0x100693c0: follows each bridge back through its predecessors until
// the edges walked so far form a valid seam on both hulls
void hkGeomConvexHullBuilder::findWrapping(hkGeomHull &hullA, hkGeomHull &hullB, hkArray<WeightedLine> &bridges, hkArray<WrappingLine> &seam)
{
	for (int i = 0; i < bridges.getSize(); i++)
	{
		seam.clear();
		const WeightedLine &bridge = bridges[i];
		WrappingLine *first = seam.expandBy(1);
		first->m_leftEdge = const_cast<hkGeomEdge *>(bridge.m_leftEdge);
		first->m_rightEdge = const_cast<hkGeomEdge *>(bridge.m_rightEdge);
		for (const WeightedLine *previous = bridge.m_source; previous; previous = previous->m_source)
		{
			if (previous->edgesAndVertexEqual(bridge))
			{
				hkBool validA = isValidWrapping(hullA, hullB.m_edges.begin(), true, seam);
				hkBool validB = isValidWrapping(hullB, hullA.m_edges.begin(), false, seam);
				if (validA && validB)
				{
					return;
				}
			}
			WrappingLine *edge = seam.expandBy(1);
			edge->m_leftEdge = const_cast<hkGeomEdge *>(previous->m_leftEdge);
			edge->m_rightEdge = const_cast<hkGeomEdge *>(previous->m_rightEdge);
		}
	}
	seam.clear();
}

// @retail 0x10069ff0: the hull of the vertices first..last that are still in
// use (w == 0); up to three are a hull of their own, more are split in two
// halves whose hulls are built and cleaned until stable, then merged
void hkGeomConvexHullBuilder::buildConvexSubHull(const hkGeomConvexHullTolerances &tolerances, hkArray<hkVector4> &vertices, int first, int last, hkGeomHull &hull)
{
	int numUsed = 0;
	int i;
	for (i = first; i < last + 1; i++)
	{
		numUsed += (vertices[i](3) == 0.0f);
	}

	if (numUsed > 3)
	{
		const int mid = (first + last) / 2;
		hkGeomHull hullA;
		hullA.m_vertexBase = vertices.m_data;
		hkGeomHull hullB;
		hullB.m_vertexBase = vertices.m_data;
		hkBool changed = true;
		while (changed)
		{
			while (changed)
			{
				hullA.m_edges.m_size = 0;
				buildConvexSubHull(tolerances, vertices, first, mid, hullA);
				postFilterVertices(hullA, first, mid, tolerances, changed);
			}
			changed = true;
			while (changed)
			{
				hullB.m_edges.m_size = 0;
				buildConvexSubHull(tolerances, vertices, mid + 1, last, hullB);
				postFilterVertices(hullB, mid + 1, last, tolerances, changed);
			}
			hkBool changedA = true;
			postFilterVertices(hullA, first, last, tolerances, changedA);
			hkBool changedB = true;
			postFilterVertices(hullB, first, last, tolerances, changedB);
			changed = changedA || changedB;
		}

		if (hullA.m_edges.getSize() == 0)
		{
			for (int e = 0; e < hullB.m_edges.getSize(); e++)
			{
				hull.m_edges.pushBack(hullB.m_edges[e]);
			}
		}
		else if (hullB.m_edges.getSize() == 0)
		{
			for (int e = 0; e < hullA.m_edges.getSize(); e++)
			{
				hull.m_edges.pushBack(hullA.m_edges[e]);
			}
		}
		else
		{
			mergeHulls(tolerances, hullA, hullB, hull);
		}
		if (!hull.m_edges.getSize())
		{
			hull.m_edges = hullA.m_edges;
		}
	}
	else
	{
		hull.m_vertexBase = vertices.m_data;
		hkInplaceArray<int, 3> used;
		for (i = first; i < last + 1; i++)
		{
			if (vertices[i](3) == 0.0f)
			{
				used.pushBack(i);
			}
		}
		switch (numUsed)
		{
		case 0:
			break;
		case 1:
			hull.initializeWithVertex(used[0]);
			break;
		case 2:
			hull.initializeWithEdge(used[0], used[1]);
			break;
		default:
			hull.initializeWithTriangle(used[0], used[1], used[2]);
			break;
		}
	}
}
