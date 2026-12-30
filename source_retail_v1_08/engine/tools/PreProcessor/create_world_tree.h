
#ifndef __CREATE_WORLD_TREE_H__
#define __CREATE_WORLD_TREE_H__


	#include "preworld.h"
	#include "world_tree.h"
	#include <vector>

	// Clips a polygon against a plane.
	bool ClipPoly(const LTPlane& Plane, const std::vector<LTVector>& InVerts, std::vector<LTVector>& OutVerts);

	// Creates the WorldTree based on the spatial layout of the polies.
	bool CreateWorldTree(WorldTree *pWorldTree, CPreWorld *pWorld, const char *pInfoString);


#endif
