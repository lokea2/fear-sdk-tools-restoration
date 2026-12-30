
// This module defines some routines for cleaning up model geometry
// and precalculating data.

#ifndef __MODEL_CLEANUP_H__
#define __MODEL_CLEANUP_H__


	// Functions to setup the vertex and poly normals.
	bool gn_BuildModelVertexNormals(PieceLOD *pLOD);
	bool gn_BuildModelVertexNormals(Model *pModel);

#endif  // __MODEL_CLEANUP_H__



