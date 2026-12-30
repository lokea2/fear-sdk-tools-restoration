
#ifndef __ANIMTRACKER_H__
#define __ANIMTRACKER_H__

    #ifndef __MODEL_H__
	#include "model.h"
    #endif

    #ifndef __LTANIMTRACKER_H__
	#include "ltanimtracker.h" // main structure defs in here.
    #endif


	#define NOT_INTERPOLATING	0xFFFF

	#define AT_PLAYING		(1<<0)	// Currently playing.
	#define AT_LOOPING		(1<<1)

	// ------------------------------------------------------------ //
	// Functions.
	// ------------------------------------------------------------ //

	void trk_Init(LTAnimTracker *pTracker, Model *pModel, uint32 iAnim);

	void trk_Update(LTAnimTracker *pTracker, uint32 msDelta);
	
	void trk_SetCurTime(LTAnimTracker *pTracker, uint32 msTime, bool bTransition);

	bool trk_SetCurAnim(LTAnimTracker *pTracker, char *sName, bool bTransition);
	bool trk_SetCurAnim(LTAnimTracker *pTracker, uint32 iAnim, bool bTransition);
	
	// Resets the current animation to its start position.
	void trk_Reset(LTAnimTracker *pTracker);

	void trk_ScanToKeyFrame(LTAnimTracker *pTracker, uint32 msDelta);


	// ------------------------------------------------------------ //
	// Inlines.
	// ------------------------------------------------------------ //
	
	inline uint32 trk_GetCurAnimIndex(LTAnimTracker *pTracker)
	{
		return pTracker->m_TimeRef.m_Cur.m_iAnim;
	}

	inline void trk_Stop(LTAnimTracker *pTracker)
	{
		pTracker->m_Flags &= ~AT_PLAYING;
	}

	inline void trk_Start(LTAnimTracker *pTracker)
	{
		pTracker->m_Flags |= AT_PLAYING;
	}
	
	inline void trk_Loop(LTAnimTracker *pTracker, bool bLoop)
	{
		if(bLoop)
			pTracker->m_Flags |= AT_LOOPING;
		else
			pTracker->m_Flags &= ~AT_LOOPING;
	}

	inline void trk_Play(LTAnimTracker *pTracker, bool bPlaying)
	{
		if(bPlaying)
			pTracker->m_Flags |= AT_PLAYING;
		else
			pTracker->m_Flags &= ~AT_PLAYING;
	}


#endif  // __ANIMTRACKER_H__


