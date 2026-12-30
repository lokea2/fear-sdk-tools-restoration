
#include "bdefs.h"
#include "animtracker.h"
#include "model_ops.h"


void trk_Init(LTAnimTracker *pTracker, Model *pModel, uint32 iAnim)
{
	pTracker->SetModel(pModel);
	pTracker->m_CurKey = 0;
	pTracker->m_Flags = 0;
	pTracker->m_InterpolationMS = 0;
	pTracker->m_TimeRef.m_Prev.Clear();
	pTracker->m_TimeRef.m_Cur.Clear();
	pTracker->m_TimeRef.m_Percent = 0.0f;
	
	if(pModel)
	{
		if(iAnim >= pModel->NumAnims())
			iAnim = 0;

		pTracker->m_TimeRef.m_Prev.m_iAnim = pTracker->m_TimeRef.m_Cur.m_iAnim = (uint16)iAnim;
		pTracker->m_TimeRef.m_Prev.m_iFrame = pTracker->m_TimeRef.m_Cur.m_iFrame = 0;

		pTracker->m_Flags |= AT_PLAYING;
		pTracker->m_InterpolationMS = NOT_INTERPOLATING;
	}

	pTracker->m_Flags |= AT_LOOPING;
}


void trk_Update(LTAnimTracker *pTracker, uint32 msDelta)
{
	if(pTracker->m_Flags & AT_PLAYING)
	{
		trk_ScanToKeyFrame(pTracker, msDelta);
	}
}


void trk_SetCurTime(LTAnimTracker *pTracker, uint32 msTime, bool bTransition)
{
	// If we're not transitioning, then prev should move to the same keyframe as cur.
	if(!pTracker->IsValid() || !bTransition)
	{
		pTracker->m_TimeRef.m_Prev.m_Time = pTracker->m_TimeRef.m_Cur.m_Time = 0;
		pTracker->m_TimeRef.m_Prev.m_iFrame = pTracker->m_TimeRef.m_Cur.m_iFrame = 0;
		pTracker->m_CurKey = 0;
	}

	pTracker->m_TimeRef.m_Cur.m_Time = 0;
	pTracker->m_TimeRef.m_Cur.m_iFrame = 0;
	pTracker->m_TimeRef.m_Cur.m_iFrame = 0;
	pTracker->m_CurKey = 0;

	trk_ScanToKeyFrame(pTracker, msTime);
}


bool trk_SetCurAnim(LTAnimTracker *pTracker, char *sName, bool bTransition)
{
	ModelAnim *pAnim;
	uint32 iAnim;
	
	pAnim = pTracker->GetModel()->FindAnim(sName, &iAnim);
	if(!pAnim)
		return FALSE;

	return trk_SetCurAnim(pTracker, iAnim, bTransition);
}


bool trk_SetCurAnim(LTAnimTracker *pTracker, uint32 iAnim, bool bTransition)
{
	if(iAnim >= pTracker->GetModel()->NumAnims())
		return FALSE;

	pTracker->m_TimeRef.m_Prev = pTracker->m_TimeRef.m_Cur;

	pTracker->m_TimeRef.m_Percent = 0.0f;
	pTracker->m_TimeRef.m_Cur.m_iAnim = (uint16)iAnim;
	pTracker->m_CurKey = 0;
	pTracker->m_TimeRef.m_Cur.m_iFrame = 0;
	pTracker->m_TimeRef.m_Cur.m_Time = 0;

	if(bTransition && pTracker->IsValid())
	{
		// Start the interpolation.
		pTracker->m_InterpolationMS = 0;
	}
	else
	{
		pTracker->m_InterpolationMS = NOT_INTERPOLATING;
		pTracker->m_TimeRef.m_Prev = pTracker->m_TimeRef.m_Cur;
	}

	return TRUE;
}


void trk_Reset(LTAnimTracker *pTracker)
{
	pTracker->m_TimeRef.m_Prev.m_iAnim = pTracker->m_TimeRef.m_Cur.m_iAnim;
	pTracker->m_CurKey = 0;
	pTracker->m_TimeRef.m_Prev.m_iFrame = pTracker->m_TimeRef.m_Cur.m_iFrame = 0;
	pTracker->m_TimeRef.m_Prev.m_Time = pTracker->m_TimeRef.m_Cur.m_Time = 0;
	pTracker->m_TimeRef.m_Percent = 0.0f;
}


static inline void trk_UpdatePositionInterpolant(LTAnimTracker *pTracker)
{
	AnimKeyFrame *pPrevFrame, *pCurFrame;

	if(pTracker->m_TimeRef.m_Prev.m_iFrame == pTracker->m_TimeRef.m_Cur.m_iFrame || !pTracker->IsValid())
	{
		pTracker->m_TimeRef.m_Percent = 0.0f;
	}
	else
	{
		pPrevFrame = pTracker->GetPrevFrame();
		pCurFrame = pTracker->GetCurFrame();
		
		pTracker->m_TimeRef.m_Percent = 
			(float)(pTracker->m_TimeRef.m_Cur.m_Time - pPrevFrame->m_Time) / 
			(pCurFrame->m_Time - pPrevFrame->m_Time);
	}
}

void trk_ScanToKeyFrame(LTAnimTracker *pTracker, uint32 msDelta)
{
	uint32 startTime;
	uint32 iEndKey;
	uint32 endTime, keyTime;
	ModelAnim *pCurAnim;


	// Handle if it's invalid.
	if(!pTracker->IsValid())
	{
		pTracker->m_TimeRef.m_Cur.m_Time += msDelta;
		return;
	}

	pCurAnim = pTracker->GetCurAnim();


	// Are we interpolating between two animations?
	if(pTracker->m_InterpolationMS != NOT_INTERPOLATING)
	{
		pTracker->m_InterpolationMS += (unsigned short)msDelta;
		if(pTracker->m_InterpolationMS > (uint32)pCurAnim->m_InterpolationMS)
		{
			trk_Reset(pTracker);
			msDelta = pTracker->m_InterpolationMS - pCurAnim->m_InterpolationMS;
			pTracker->m_InterpolationMS = NOT_INTERPOLATING; // Stop interpolating.
			// Fall thru to update the anim with the extra time.
		}
		else
		{
			if (pCurAnim->m_InterpolationMS)
				pTracker->m_TimeRef.m_Percent = (float)pTracker->m_InterpolationMS / pCurAnim->m_InterpolationMS;
			else
				pTracker->m_TimeRef.m_Percent = 0.0f;
#line 183
			LTASSERT((pTracker->m_TimeRef.m_Percent >= 0.0f) && (pTracker->m_TimeRef.m_Percent <= 1.0f), "");
			return;
		}
	}


	startTime = pTracker->m_TimeRef.m_Cur.m_Time;
	
	// Not really animated...
	if(pCurAnim->m_KeyFrames.GetSize() <= 1)
	{
		pTracker->m_CurKey = 0;
		pTracker->m_TimeRef.m_Percent = 0.0f;
		pTracker->m_TimeRef.m_Cur.m_Time = 0;
		return;
	}

	iEndKey = pCurAnim->m_KeyFrames.GetSize() - 1;


	// Find the final time where we end up.
	endTime = pCurAnim->m_KeyFrames[iEndKey].m_Time;

	pTracker->m_TimeRef.m_Prev.m_Time = pTracker->m_TimeRef.m_Cur.m_Time;	
	pTracker->m_TimeRef.m_Cur.m_Time += msDelta;
	
	if(!(pTracker->m_Flags & AT_LOOPING))
	{
		pTracker->m_TimeRef.m_Cur.m_Time = MIN(pTracker->m_TimeRef.m_Cur.m_Time, (endTime+1));
	}

   

	// Now scan thru the keyframes..
	while(pTracker->m_CurKey <= iEndKey)
	{
		keyTime = pCurAnim->m_KeyFrames[pTracker->m_CurKey].m_Time;
		if(pTracker->m_TimeRef.m_Cur.m_Time <= keyTime)
			break;

		++pTracker->m_CurKey;
	}

	if(pTracker->m_CurKey == (iEndKey+1) && (pTracker->m_Flags & AT_LOOPING))
	{
		if(endTime)
			pTracker->m_TimeRef.m_Cur.m_Time %= endTime;
		else
			pTracker->m_TimeRef.m_Cur.m_Time = 0;

		pTracker->m_CurKey = 0;
	}

	pTracker->m_TimeRef.m_Cur.m_iFrame = (uint16)pTracker->m_CurKey;
	if(pTracker->m_TimeRef.m_Cur.m_iFrame > 0)
		pTracker->m_TimeRef.m_Prev.m_iFrame = pTracker->m_TimeRef.m_Cur.m_iFrame - 1;
	else
		pTracker->m_TimeRef.m_Prev.m_iFrame = 0;

	// Update the position interpolant if necessary.
	trk_UpdatePositionInterpolant(pTracker);
}

#line 247
bool LTAnimTracker::IsValid()
{
	if(!GetModel())
		return FALSE;

	return (m_TimeRef.m_Cur.m_iAnim < GetModel()->m_Anims) && 
		(m_TimeRef.m_Prev.m_iAnim < GetModel()->m_Anims);
}

ModelAnim* LTAnimTracker::GetCurAnim()
{
	LTASSERT(IsValid(), "");
	return GetModel()->GetAnim(m_TimeRef.m_Cur.m_iAnim);
}

ModelAnim* LTAnimTracker::GetPrevAnim()
{
	LTASSERT(IsValid(), "");
	return GetModel()->GetAnim(m_TimeRef.m_Prev.m_iAnim);
}

AnimInfo* LTAnimTracker::GetCurAnimInfo()
{
	LTASSERT(IsValid(), "");
	return GetModel()->GetAnimInfo(m_TimeRef.m_Cur.m_iAnim);
}

AnimInfo* LTAnimTracker::GetPrevAnimInfo()
{
	LTASSERT(IsValid(), "");
	return GetModel()->GetAnimInfo(m_TimeRef.m_Prev.m_iAnim);
}

AnimKeyFrame* LTAnimTracker::GetCurFrame()
{
	LTASSERT(IsValid(), "");
	return &GetCurAnim()->m_KeyFrames[m_TimeRef.m_Cur.m_iFrame];
}

AnimKeyFrame* LTAnimTracker::GetPrevFrame()
{
	LTASSERT(IsValid(), "");
	return &GetPrevAnim()->m_KeyFrames[m_TimeRef.m_Prev.m_iFrame];
}
