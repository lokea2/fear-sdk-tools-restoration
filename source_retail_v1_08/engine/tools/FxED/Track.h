//------------------------------------------------------------------
//
//   MODULE  : TRACK.H
//
//   PURPOSE : Defines class CTrack
//
//   CREATED : On 11/9/98 At 4:52:30 PM
//
//------------------------------------------------------------------

#ifndef __TRACK__H_
	#define __TRACK__H_

	// Includes....

	#include "linklist.h"
	#include "Key.h"

	class CTrack
	{
		public :

			// Constuctor

											CTrack();

			// Destructor

										   ~CTrack();

			// Member Functions

			void							Term();

			void							ArrangeKeys(CKey *pSquishKey);

			// Accessors

			CLinkList<CKey *>*				GetKeys() { return &m_collKeys; }

		protected :

			// Member Variables
			
			CLinkList<CKey *>				m_collKeys;
	};

#endif