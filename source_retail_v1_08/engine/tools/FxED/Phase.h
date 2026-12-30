//------------------------------------------------------------------
//
//   MODULE  : PHASE.H
//
//   PURPOSE : Defines class CPhase
//
//   CREATED : On 11/9/98 At 4:57:50 PM
//
//------------------------------------------------------------------

#ifndef __PHASE__H_
	#define __PHASE__H_

	// Includes....

	#include "Track.h"

	class CPhase
	{
		public :

			// Constuctor

											CPhase();

			// Destructor

										   ~CPhase();

			// Member Functions

			void							Term();

			CTrack*							AddTrack();
			CTrack*							GetTrack(uint32 nIndex) { return (nIndex < m_collTracks.GetSize()) ? m_collTracks.Get(nIndex) : NULL; }	// (name ours)
			CKey*							GetKeyByID(uint32 dwID);

			void							SetupUniqueID();

			uint32							GetUniqueID() { return m_dwUniqueID ++; }


			// Accessors
			
			CLinkList<CTrack *>*			GetTracks() { return &m_collTracks; }
			uint32							GetPhaseLength() { return m_nPhaseLength; }

			void							SetPhaseLength(uint32 nPhaseLength) { m_nPhaseLength = nPhaseLength; }

		protected :

			// Member Variables

			CLinkList<CTrack *>				m_collTracks;
			uint32							m_nPhaseLength;
			uint32							m_dwUniqueID;
	};

#endif