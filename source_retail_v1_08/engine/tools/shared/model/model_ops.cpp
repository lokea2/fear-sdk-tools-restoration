
#include "bdefs.h"
#ifndef __PS2
#include <windows.h>
#endif
#include "iltmodel.h"
#include "model.h"
#include "model_ops.h"
#include "conparse.h"
#ifndef VEC_DISTSQR
#define VEC_DISTSQR(v1, v2) ((v1).DistSqr(v2))
#endif
#include "geomroutines.h"

#include <math.h>
#include <float.h>


static int g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;
static bool g_bRecurseFlipZ;
static Model *g_pRecurseModel;
static Model *g_pRecurseChildModel;
static LTMatrix *g_pRecurseTransforms;
static ModelAnim *g_pRecurseAnim;
static CMoArray<LTMatrix> *g_pNodeRelation;
static NodeControlFn g_pNC;
static void *g_pNCUserData;

extern void* dalloc(unsigned long size);
extern void* dalloc_z(unsigned long size);
extern void dfree(void *ptr);


#include <vector> // stl.
#include <set>

void model_SetAnimTrans(Model *pModel, uint32 iAnim, LTVector *pNewTrans)
{
	uint32 i;
	ModelAnim *pAnim = pModel->GetAnimCheck(iAnim);
	if(!pAnim)
		return;

	// Translate it.
	for(i=0; i < pAnim->m_KeyFrames; i++)
	{
		pAnim->GetRootNode()->m_KeyFrames[i].m_Translation = *pNewTrans;
	}
}


void model_OffsetAnimTrans(Model *pModel, uint32 iAnim, LTVector *pOffset)
{
	uint32 i;

	ModelAnim *pAnim = pModel->GetAnimCheck(iAnim);
	if(!pAnim)
		return;

	// Translate it.
	for(i=0; i < pAnim->m_KeyFrames; i++)
	{
		pAnim->GetRootNode()->m_KeyFrames[i].m_Translation += *pOffset;
	}
}


void model_SetAnimFramerate(Model *pModel, unsigned long iAnim, float framerate, std::vector<bool>* taggedKeys)
{
	unsigned long i, curMarkerTime, deltaTime, curTagNum;
	ModelAnim *pAnim;
	AnimKeyFrame *pKeyFrame;


	deltaTime = (unsigned long)(framerate * 1000.0f);
	if(deltaTime == 0)
		return;

	pAnim = pModel->GetAnimCheck(iAnim);
	if(!pAnim)
		return;

	if(pAnim->m_KeyFrames > 0)
	{
		curTagNum = 1;
		curMarkerTime = pAnim->m_KeyFrames[0].m_Time;

		// Remove all keyframes until we encounter one with delta time > deltaTime.
		for(i=1; i < (pAnim->m_KeyFrames-1); i++, curTagNum++)
		{
			pKeyFrame = &pAnim->m_KeyFrames[i];

			if(pKeyFrame->m_Time < (curMarkerTime + deltaTime))
			{
				bool hasKeyString = (pKeyFrame->GetString()[0] != '\0');
				bool isTagged = (taggedKeys && (*taggedKeys)[curTagNum]);

				// Get rid of this keyframe if it doesn't have a keystring and isn't tagged
				if( !(hasKeyString || isTagged) )
				{
					pAnim->RemoveKeyFrame(i);
					--i;
				}
			}
			else
			{
				curMarkerTime = pKeyFrame->m_Time;
			}
		}
	}
}


// {BP 1/20/98}
// Moved this code to this function because it was used in a couple places...
void model_GetDimsFromBounding( LTVector *pvBoundMax, LTVector *pvBoundMin, LTVector *pvDims )
{
	LTVector vDimsMax;

	// Set the model dims from the first frame of the first animation bounding box...
	// Not sure if BoundMin is always negative and BoundMax is always positive,
	// so got to do some absolute values...
	pvDims->x = ( pvBoundMin->x > 0.0f ) ? pvBoundMin->x : -pvBoundMin->x;
	pvDims->y = ( pvBoundMin->y > 0.0f ) ? pvBoundMin->y : -pvBoundMin->y;
	pvDims->z = ( pvBoundMin->z > 0.0f ) ? pvBoundMin->z : -pvBoundMin->z;
	vDimsMax.x = ( pvBoundMax->x > 0.0f ) ? pvBoundMax->x : -pvBoundMax->x;
	vDimsMax.y = ( pvBoundMax->y > 0.0f ) ? pvBoundMax->y : -pvBoundMax->y;
	vDimsMax.z = ( pvBoundMax->z > 0.0f ) ? pvBoundMax->z : -pvBoundMax->z;
	if( pvDims->x < vDimsMax.x )
		pvDims->x = vDimsMax.x;
	if( pvDims->y < vDimsMax.y )
		pvDims->y = vDimsMax.y;
	if( pvDims->z < vDimsMax.z )
		pvDims->z = vDimsMax.z;
}

LTVector model_AbsVector( LTVector vVec )
{
	LTVector vRet;
	vRet.x = (float)fabs( vVec.x );
	vRet.y = (float)fabs( vVec.y );
	vRet.z = (float)fabs( vVec.z );
	return vRet;
}

// finds the extents of a list of points
void model_GetExtents( LTVector& vMin, LTVector& vMax, const std::vector<LTVector>& Points )
{
	vMin.Init( FLT_MAX, FLT_MAX, FLT_MAX );
	vMax.Init( -FLT_MAX, -FLT_MAX, -FLT_MAX );

	for( uint32 i = 0; i < Points.size(); i++ )
	{
		if( vMin.x > Points[i].x )
			vMin.x = Points[i].x;
		if( vMin.y > Points[i].y )
			vMin.y = Points[i].y;
		if( vMin.z > Points[i].z )
			vMin.z = Points[i].z;
		if( vMax.x < Points[i].x )
			vMax.x = Points[i].x;
		if( vMax.y < Points[i].y )
			vMax.y = Points[i].y;
		if( vMax.z < Points[i].z )
			vMax.z = Points[i].z;
	}
}
