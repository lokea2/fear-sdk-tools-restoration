//------------------------------------------------------------------
//
//   FILE	  : EffectPropertyCtrls.h
//
//   PURPOSE  : The controls that show and edit one property of an effect
//
//   The file name is from the asserts of the exe, the names of the class and of its members are ours.
//
//------------------------------------------------------------------

#ifndef __EFFECTPROPERTYCTRLS_H__
#define __EFFECTPROPERTYCTRLS_H__

#include "EffectPropertySet.h"
#include "ChangeCallback.h"
#include "WindowToolTip.h"

class CEffectPropertyCtrls
{
	public :

		CEffectPropertyCtrls();
		~CEffectPropertyCtrls();

		// Destroys all the controls

		void						Term();

		// Creates a button that opens the function curve of the property

		bool						CreateFunctionCurve(CEffectPropertySet* pProps, uint32 nProp, const CRect& rcName, const CRect& rcValue,
														CWnd* pParent, uint32 nBaseID, CFont* pFont, uint32* pnNumCtrls, CWindowToolTip* pToolTip);

		// Creates the controls that edit a single value of the property

		bool						Create(const CEffectPropertyDesc* pDesc, const CRect& rcName, const CRect& rcValue, CWnd* pParent, uint32 nBaseID,
										   CFont* pFont, uint32* pnNumCtrls, TChangeCallbackFn pfnChanged, void* pUserData, CWindowToolTip* pToolTip);

		// Copies a key of the property to the controls and back

		bool						SetValue(CEffectProperty* pProp, uint32 nKey);
		bool						GetValue(CEffectProperty* pProp, uint32 nKey);

		void						Show(bool bShow);
		void						Enable(bool bEnable);

		void						GetRect(CRect& rcCtrls);
		void						Move(int nX, int nY);

	private :

		enum { MAX_CTRLS = 10 };

		CEffectPropertyDesc::EPropType	m_eType;
		CWnd*						m_pCtrls[MAX_CTRLS];
};

#endif // __EFFECTPROPERTYCTRLS_H__
