#ifndef __LTANIMTRACKER_H__
#define __LTANIMTRACKER_H__

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif


class LTAnimTracker;
class AnimTimeRef;
class AnimKeyFrame;
class Model;
class ModelAnim;
class AnimInfo;


/*!
All the info on where we are in the animation.
*/
class FrameLocator
{
public:
                    
    FrameLocator()
    {
        Clear();
    }

    FrameLocator(uint16 iAnim, uint16 iFrame, uint32 nTime) :
        m_iAnim(iAnim), m_iFrame(iFrame), m_Time(nTime)
    {
    }

    FrameLocator(const FrameLocator& Other)
    {
        Clear();
        m_iAnim = Other.m_iAnim;
        m_iFrame = Other.m_iFrame;
        m_Time = Other.m_Time;
    }

    void            Clear()
    {
        m_iAnim = 0;
        m_iFrame = 0;
        m_Time = 0;
    }

    uint16          m_iAnim;
    uint16          m_iFrame;
    uint32          m_Time; //! Milliseconds
};




/*!
References a specific time in an animation.
*/
class AnimTimeRef
{
public:

    AnimTimeRef() {
        m_iWeightSet = INVALID_MODEL_WEIGHTSET;
        Clear();
    }

    AnimTimeRef(Model* pModel, const FrameLocator& Frame);

    void Init(Model *pModel, 
        uint32 iAnim1=0, uint32 iFrame1=0,
        uint32 iAnim2=0, uint32 iFrame2=0,
        float percent=0.0f)
    {
        m_pModel = pModel;
        
        m_Prev.m_iAnim = (uint16)iAnim1;
        m_Prev.m_iFrame = (uint16)iFrame1;
        m_Prev.m_Time = 0;

        m_Cur.m_iAnim = (uint16)iAnim2;
        m_Cur.m_iFrame = (uint16)iFrame2;
        m_Cur.m_Time = 0;

        m_Percent = percent;
    }

    void Clear() {
        Init(LTNULL, 0, 0, 0, 0, 0.0f);
    }

    bool IsValid();
    ModelAnim *GetAnim1();
    ModelAnim *GetAnim2();

public:

/*!
Set it between the specified keyframes on the specified animation.
*/
    bool SetKeyframePosition(uint32 iAnim, uint32 iFrame1, 
        uint32 iFrame2, float fPercent);
     

    Model *m_pModel;

/*!
This tells exactly where we want the vertices set up.
*/
    FrameLocator m_Prev;
    FrameLocator m_Cur;

/*!
Percentage between the two frames.  Must be between 0 and 1.
*/
    float m_Percent;



/*!  If multiple \b LTAnimTracker objects are being used together,
this tells how to blend each one. This is ignored for the first weight
set.  */
    uint32 m_iWeightSet;
};



/*!
Animation tracker: where a model is in its animation.
*/
class LTAnimTracker {
public:

/*!
Tells if the frame locators are on valid frames.
*/
    bool			IsValid();
    
    ModelAnim*      GetCurAnim();
    ModelAnim*      GetPrevAnim();

    AnimInfo*       GetCurAnimInfo();
    AnimInfo*       GetPrevAnimInfo();

    AnimKeyFrame*   GetCurFrame();
    AnimKeyFrame*   GetPrevFrame();
    
    Model*			GetModel()						{return m_TimeRef.m_pModel;}
    void			SetModel(Model *pModel)			{m_TimeRef.m_pModel = pModel;}


public:

/*!
Stuff used to track where it is in the keyframes.
*/
    uint32 m_CurKey;

/*!
Combination of \b AT_ flags.
*/
    uint16 m_Flags;

/*!
How far we have ve interpolated between \b prev and \b cur
(when switching animations).  Set to \b NOT_INTERPOLATING
if not interpolating.
*/
    uint16 m_InterpolationMS;

    AnimTimeRef m_TimeRef;

/*!
Reference / identifier for engine-managed tracker
*/
    ANIMTRACKERID m_ID;
};

#endif  //! __LTANIMTRACKER_H__
