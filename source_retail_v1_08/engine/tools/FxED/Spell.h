//------------------------------------------------------------------
//
//   MODULE  : SPELL.H
//
//   PURPOSE : Defines class CSpell
//
//   CREATED : On 10/29/98 At 10:26:26 AM
//
//------------------------------------------------------------------

#ifndef __SPELL__H_
	#define __SPELL__H_

	// Includes....

	#include "LinkList.h"
	#include "Phase.h"

	class CSpell
	{
		public :

			// Constuctor

												CSpell();

			// Destructor

										       ~CSpell();

			// Accessors

			char*								GetName() { return m_sName; }
			CPhase*								GetPhase() { return &m_Phase; }

			void								SetName(const char *sName) { LTStrCpy(m_sName, sName, sizeof(m_sName)); }

		protected :

			// Member Variables

			char								m_sName[128];
			CPhase								m_Phase;
	};

#endif
