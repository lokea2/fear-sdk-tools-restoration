#include "bdefs.h"
#include "EditRegion.h"
#include "EditPoly.h"
#include "node_ops.h"
#include "de_world.h"
#include "FindWorldModel.h"
#include "CenterWorldAroundOrigin.h"

//some really big number to use as a default extent
#define INFINITY		100000000.0f

//brush type bits (see GetBrushFlags_Type) of brushes that end up in the world bsp or the physics
#define BRUSHTYPE_WORLDBSP		0x08
#define BRUSHTYPE_PHYSICS		0x10

//the granularity that the world offset is snapped to
#define CENTER_GRANULARITY		256

//recurses through every node and finds the min and max extents of all the brushes in the level
static void RecurseAndBuildExtents(CWorldNode* pNode, LTVector& vMin, LTVector& vMax)
{
	//sanity check
	if(!pNode)
		return;

	//we only need to handle brushes
	if(pNode->GetType() == Node_Brush)
	{
		//we have our brush, so let us find the min/max points
		CEditBrush* pBrush = pNode->AsBrush();

		//ignore brushes that don't make it into the world
		uint32 nBrushType = GetBrushType(pBrush);
		if(((nBrushType & SURF_NONEXISTENT) == 0) && (nBrushType & (BRUSHTYPE_WORLDBSP | BRUSHTYPE_PHYSICS)))
		{
			for(uint32 nCurrVert = 0; nCurrVert < pBrush->m_Points.GetSize(); nCurrVert++)
			{
				const LTVector& vCurrPt = pBrush->m_Points[nCurrVert];
				vMin.Min(vCurrPt);
				vMax.Max(vCurrPt);
			}
		}
	}

	//recurse into each child
	for(GPOS pos = pNode->m_Children; pos; )
	{
		CWorldNode* pChild =  pNode->m_Children.GetNext(pos);
		RecurseAndBuildExtents(pChild, vMin, vMax);
	}
}

//recurses through all of the nodes in a tree and adds the specified offset to all objects
static void RecurseAndOffsetWorld(CWorldNode* pNode, const LTVector& vOffset)
{
	//sanity check
	if(!pNode)
		return;

	//ok, now we need to look at the type of object and move it accordingly
	switch(pNode->GetType())
	{
	case Node_Null:
		//do nothing for containers
		break;
	case Node_Brush:
		{
			CEditBrush* pBrush = pNode->AsBrush();
			pBrush->OffsetBrush(vOffset);
		}
		break;
	default:
		{
			//just grab the current position and offset
			LTVector vPos = pNode->GetPos();
			pNode->SetPos(vPos + vOffset);
		}
		break;
	}

	//now just repeat for all the children
	for(GPOS pos = pNode->m_Children; pos; )
	{
		CWorldNode* pChild =  pNode->m_Children.GetNext(pos);
		RecurseAndOffsetWorld(pChild, vOffset);
	}
}


bool CenterWorldAroundOrigin(CEditRegion& Region, LTVector& vWorldOffset)
{
	//we first off need to run through all brushes and build up a min/max box of their extents
	LTVector vMin(INFINITY, INFINITY, INFINITY);
	LTVector vMax(-INFINITY, -INFINITY, -INFINITY);

	RecurseAndBuildExtents(Region.GetRootNode(), vMin, vMax);

	//we now have the extent, find the center
	LTVector vCenter = (vMin + vMax) * 0.5f;

	//snap the center so that the offset doesn't disturb any grid alignment
	for(uint32 nCurrAxis = 0; nCurrAxis < 3; nCurrAxis++)
	{
		int32 nCoord = (int32)vCenter[nCurrAxis];
		vCenter[nCurrAxis] = (float)(((nCoord + CENTER_GRANULARITY / 2) / CENTER_GRANULARITY) * CENTER_GRANULARITY);
	}

	//we now need to offset the world by that amount
	RecurseAndOffsetWorld(Region.GetRootNode(), -vCenter);

	//let the user have the offset
	vWorldOffset = vCenter;

	//success
	return true;
}
