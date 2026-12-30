//------------------------------------------------------------------
//
//   MODULE  : FXMGR.H
//
//   PURPOSE : Defines class CFxMgr
//
//   CREATED : On 10/30/98 At 5:34:43 PM
//
//------------------------------------------------------------------

#ifndef __FXMGR__H_
	#define __FXMGR__H_

	// Includes....

	#include "ltbasedefs.h"
	#include "fxedinterface.h"

	// Classes....

	class CFxMgr
	{
		public :

			// Constuctor

											CFxMgr();

			// Destructor

											~CFxMgr();

			// Member Functions

			bool							Init(const char *sDll);
			void							Term();

			const CEffectTypeDesc*			FindFX(const char *sName) const;

			// Accessors (names ours)

			bool							IsLoaded() const { return m_hInst != NULL; }
			uint32							GetVersion() const;
			uint32							GetNumFX() const;
			const CEffectTypeDesc*			GetFX(uint32 nIndex) const;

		protected :

			// Not implemented

											CFxMgr(const CFxMgr &);
			CFxMgr&							operator=(const CFxMgr &);

			// Member Variables

			CEffectSystemDesc			   *m_pSystem;
			TFxEdRuntimeGetInfo				m_pfnGetInfo;
			TFxEdRuntimeReleaseInfo			m_pfnReleaseInfo;
			HINSTANCE						m_hInst;
	};

#endif
