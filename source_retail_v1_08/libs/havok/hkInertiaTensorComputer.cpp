// @flags /O2 /GL-
// Havok (third-party physics library): hkInertiaTensorComputer: volume,
// center of mass and inertia tensor of a convex vertex hull. The integrals are
// B. Mirtich's "Fast and Accurate Computation of Polyhedral Mass Properties"
// (volInt.c), done per hull triangle in single precision.
#include "hkshape_pc.h"
#include "hkgeomhull.h"
#include "hkinertiatensorcomputer.h"

static inline hkReal SQR(hkReal x) { return x * x; }
static inline hkReal CUBE(hkReal x) { return x * x * x; }

// the projection plane is spanned by axes A and B; C is the axis the face
// normal points along most
static int A;
static int B;
static int C;

// projection integrals
static hkReal P1, Pa, Pb, Paa, Pab, Pbb, Paaa, Paab, Pabb, Pbbb;

// face integrals
static hkReal Fa, Fb, Fc, Faa, Fbb, Fcc, Faaa, Fbbb, Fccc, Faab, Fbbc, Fcca;

// volume integrals
static hkReal T0, T1[3], T2[3], TP[3];


// @retail 0x100633f0: the integrals over the projection of the triangle
// onto the A-B plane
static void compProjectionIntegrals(const hkVector4 *verts)
{
	hkReal a0, a1, da;
	hkReal b0, b1, db;
	hkReal a0_2, a0_3, a0_4, b0_2, b0_3, b0_4;
	hkReal a1_2, a1_3, b1_2, b1_3;
	hkReal C1, Ca, Caa, Caaa, Cb, Cbb, Cbbb;
	hkReal Cab, Kab, Caab, Kaab, Cabb, Kabb;
	int i;

	P1 = Pa = Pb = Paa = Pab = Pbb = Paaa = Paab = Pabb = Pbbb = 0.0f;

	for (i = 0; i < 3; i++)
	{
		a0 = verts[i](A);
		b0 = verts[i](B);
		a1 = verts[(i + 1) % 3](A);
		b1 = verts[(i + 1) % 3](B);
		da = a1 - a0;
		db = b1 - b0;
		a0_2 = a0 * a0; a0_3 = a0_2 * a0; a0_4 = a0_3 * a0;
		b0_2 = b0 * b0; b0_3 = b0_2 * b0; b0_4 = b0_3 * b0;
		a1_2 = a1 * a1; a1_3 = a1_2 * a1;
		b1_2 = b1 * b1; b1_3 = b1_2 * b1;

		C1 = a1 + a0;
		Ca = a1 * C1 + a0_2; Caa = a1 * Ca + a0_3; Caaa = a1 * Caa + a0_4;
		Cb = b1 * (b1 + b0) + b0_2; Cbb = b1 * Cb + b0_3; Cbbb = b1 * Cbb + b0_4;
		Cab = 3 * a1_2 + 2 * a1 * a0 + a0_2; Kab = a1_2 + 2 * a1 * a0 + 3 * a0_2;
		Caab = a0 * Cab + 4 * a1_3; Kaab = a1 * Kab + 4 * a0_3;
		Cabb = 4 * b1_3 + 3 * b1_2 * b0 + 2 * b1 * b0_2 + b0_3;
		Kabb = b1_3 + 2 * b1_2 * b0 + 3 * b1 * b0_2 + 4 * b0_3;

		P1 += db * C1;
		Pa += db * Ca;
		Paa += db * Caa;
		Paaa += db * Caaa;
		Pb += da * Cb;
		Pbb += da * Cbb;
		Pbbb += da * Cbbb;
		Pab += db * (b1 * Cab + b0 * Kab);
		Paab += db * (b1 * Caab + b0 * Kaab);
		Pabb += da * (a1 * Cabb + a0 * Kabb);
	}

	P1 /= 2.0f;
	Pa /= 6.0f;
	Paa /= 12.0f;
	Paaa /= 20.0f;
	Pb /= -6.0f;
	Pbb /= -12.0f;
	Pbbb /= -20.0f;
	Pab /= 24.0f;
	Paab /= 60.0f;
	Pabb /= -60.0f;
}

// @retail 0x10063770: the integrals over the triangle with normal n
static void compFaceIntegrals(const hkVector4 *verts, const hkVector4 &n)
{
	hkReal w;
	hkReal k1, k2, k3, k4;

	compProjectionIntegrals(verts);

	w = -n(0) * verts[0](0) - n(1) * verts[0](1) - n(2) * verts[0](2);
	k1 = 1 / n(C); k2 = k1 * k1; k3 = k2 * k1; k4 = k3 * k1;

	Fa = k1 * Pa;
	Fb = k1 * Pb;
	Fc = -k2 * (n(A) * Pa + n(B) * Pb + w * P1);

	Faa = k1 * Paa;
	Fbb = k1 * Pbb;
	Fcc = k3 * (SQR(n(A)) * Paa + 2 * n(A) * n(B) * Pab + SQR(n(B)) * Pbb
		+ w * (2 * (n(A) * Pa + n(B) * Pb) + w * P1));

	Faaa = k1 * Paaa;
	Fbbb = k1 * Pbbb;
	Fccc = -k4 * (CUBE(n(A)) * Paaa + 3 * SQR(n(A)) * n(B) * Paab
		+ 3 * n(A) * SQR(n(B)) * Pabb + CUBE(n(B)) * Pbbb
		+ 3 * w * (SQR(n(A)) * Paa + 2 * n(A) * n(B) * Pab + SQR(n(B)) * Pbb)
		+ w * w * (3 * (n(A) * Pa + n(B) * Pb) + w * P1));

	Faab = k1 * Paab;
	Fbbc = -k2 * (n(A) * Pabb + n(B) * Pbbb + w * Pbb);
	Fcca = k3 * (SQR(n(A)) * Paaa + 2 * n(A) * n(B) * Paab + SQR(n(B)) * Pabb
		+ w * (2 * (n(A) * Paa + n(B) * Pab) + w * Pa));
}

// @retail 0x10063b20: the volume integrals over all triangles, with every
// vertex moved by shift
static void compVolumeIntegrals(const hkGeometry *geom, const hkVector4 &shift)
{
	const int numTriangles = geom->m_triangles.getSize();
	T0 = T1[0] = T1[1] = T1[2]
	   = T2[0] = T2[1] = T2[2]
	   = TP[0] = TP[1] = TP[2] = 0;

	for (int i = 0; i < numTriangles; i++)
	{
		hkGeometry::Triangle tri = geom->m_triangles[i];
		hkVector4 verts[3];
		verts[0].setAdd4(geom->m_vertices[tri.m_a], shift);
		verts[1].setAdd4(geom->m_vertices[tri.m_b], shift);
		verts[2].setAdd4(geom->m_vertices[tri.m_c], shift);

		hkVector4 e1; e1.setSub4(verts[1], verts[0]);
		hkVector4 e2; e2.setSub4(verts[2], verts[0]);
		hkVector4 n; n.setCross(e1, e2);
		const hkReal len = sqrtf(n.lengthSquared3());
		if (len > 0.0f)
		{
			const hkReal invLen = 1.0f / len;
			n.mul4(invLen);

			const hkReal nx = hkMath::fabs(n(0));
			const hkReal ny = hkMath::fabs(n(1));
			const hkReal nz = hkMath::fabs(n(2));
			if (nx > ny && nx > nz) C = 0;
			else C = (ny > nz) ? 1 : 2;
			A = (C + 1) % 3;
			B = (A + 1) % 3;

			compFaceIntegrals(verts, n);

			T0 += n(0) * ((A == 0) ? Fa : ((B == 0) ? Fb : Fc));

			T1[A] += n(A) * Faa;
			T1[B] += n(B) * Fbb;
			T1[C] += n(C) * Fcc;
			T2[A] += n(A) * Faaa;
			T2[B] += n(B) * Fbbb;
			T2[C] += n(C) * Fccc;
			TP[A] += n(A) * Faab;
			TP[B] += n(B) * Fbbc;
			TP[C] += n(C) * Fcca;
		}
	}

	T1[0] /= 2; T1[1] /= 2; T1[2] /= 2;
	T2[0] /= 3; T2[1] /= 3; T2[2] /= 3;
	TP[0] /= 2; TP[1] /= 2; TP[2] /= 2;
}

// @retail 0x100639f0: center of mass and the inertia tensor about it, from
// the volume integrals
static void compInertiaTensor(hkMatrix3 &J, hkVector4 &r, hkReal mass, hkReal density)
{
	r(0) = T1[0] / T0;
	r(1) = T1[1] / T0;
	r(2) = T1[2] / T0;

	// inertia tensor about the origin
	J(0, 0) = density * (T2[1] + T2[2]);
	J(1, 1) = density * (T2[2] + T2[0]);
	J(2, 2) = density * (T2[0] + T2[1]);
	J(0, 1) = J(1, 0) = -density * TP[0];
	J(1, 2) = J(2, 1) = -density * TP[1];
	J(2, 0) = J(0, 2) = -density * TP[2];

	// moved to the center of mass
	J(0, 0) -= mass * (r(1) * r(1) + r(2) * r(2));
	J(1, 1) -= mass * (r(2) * r(2) + r(0) * r(0));
	J(2, 2) -= mass * (r(0) * r(0) + r(1) * r(1));
	J(0, 1) = J(1, 0) += mass * r(0) * r(1);
	J(1, 2) = J(2, 1) += mass * r(1) * r(2);
	J(2, 0) = J(0, 2) += mass * r(2) * r(0);
}

// @retail 0x10063f80: minus the center of the bounding box of the vertices,
// to move the hull to the origin for precision
static hkVector4 compShift(const hkArray<hkVector4> &vertices)
{
	hkVector4 center; center.setZero4();
	hkVector4 minV; minV.setAll(HK_REAL_MAX);
	hkVector4 maxV; maxV.setAll(-HK_REAL_MAX);
	for (int i = 0; i < vertices.getSize(); i++)
	{
		hkVector4 v = vertices[i];
		minV.setMin4(v, minV);
		maxV.setMax4(v, maxV);
	}
	if (vertices.getSize() != 0)
	{
		center.setAdd4(maxV, minV);
		center.mul4(0.5f);
	}
	center.setNeg4(center);
	return center;
}

// @retail 0x10064160
int __cdecl hkInertiaTensorComputer::computeGeometryVolumeMassProperties(const hkGeometry *geom, hkReal mass, hkMassProperties &result)
{
	if (mass <= 0.0f)
	{
		return 1;
	}

	hkVector4 shift = compShift(geom->m_vertices);
	shift(3) = 0.0f;
	compVolumeIntegrals(geom, shift);
	hkMatrix3 inertia;
	hkVector4 centerOfMass;
	result.m_volume = T0;
	compInertiaTensor(inertia, centerOfMass, mass, mass / T0);
	centerOfMass.sub4(shift);
	result.m_centerOfMass = centerOfMass;
	result.m_inertiaTensor = inertia;
	result.m_mass = mass;
	return 0;
}

// @retail 0x10064270
int __cdecl hkInertiaTensorComputer::computeVertexHullVolumeMassProperties(const hkReal *vertexIn, int striding, int numVertices, hkReal mass, hkMassProperties &result)
{
	if (mass <= 0.0f)
	{
		return 1;
	}

	hkArray<hkVector4> verts;
	verts.setSize(numVertices);
	const hkReal *v = vertexIn;
	for (int i = 0; i < numVertices; i++)
	{
		verts[i](0) = v[0];
		verts[i](1) = v[1];
		verts[i](2) = v[2];
		v = (const hkReal *)((const char *)v + striding);
	}

	hkStridedVertices stridedVerts;
	stridedVerts.m_vertices = &verts[0](0);
	stridedVerts.m_striding = sizeof(hkVector4);
	stridedVerts.m_numVertices = numVertices;

	hkGeometry geom;
	hkArray<hkVector4> planes;
	hkGeometryUtility::createConvexGeometry(stridedVerts, geom, planes);

	computeGeometryVolumeMassProperties(&geom, mass, result);
	result.m_mass = mass;
	return 0;
}
