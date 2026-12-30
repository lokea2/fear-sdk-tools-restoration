//------------------------------------------------------------------
//
//   MODULE  : KEY.H
//
//   PURPOSE : Defines class CKey
//
//   CREATED : On 11/9/98 At 4:54:01 PM
//
//------------------------------------------------------------------

#ifndef __KEY__H_
	#define __KEY__H_

	// Includes....

	#include "EffectPropertySet.h"

	class CKey : public CEffectPropertySet
	{
		public :

			// Constuctor

											CKey(const CEffectTypeDesc *pTypeDesc);
											CKey(const CKey &Other);

			// Destructor

										   ~CKey();

			// Member Functions

			CKey*							Clone() const;
			void							Select(bool bSelect = true) { m_bSelected = bSelect; }

			// The names of the next two are ours

			void							SetMotionLink(uint32 dwLinkedKeyID);
			void							ClearMotionLink();

			// Accessors

			uint32							GetID() { return m_dwUniqueID; }
			uint32							GetTrack() { return m_nTrack; }
			int								GetStartTime() { return m_tmStart; }
			int								GetEndTime() { return m_tmEnd; }
			int								GetTotalTime() { return m_tmEnd - m_tmStart; }
			bool							IsSelected() { return m_bSelected; }
			int								GetAnchorOffset() { return m_nAnchorOffset; }
			int								GetAnchorLength() { return m_nAnchorLength; }
			bool							IsLinked() { return m_bLinkedToKey; }
			uint32							GetLinkedID() { return m_dwLinkedKeyID; }

			void							SetID(uint32 dwUniqueID) { m_dwUniqueID = dwUniqueID; }
			void							SetTrack(uint32 nTrack) { m_nTrack = nTrack; }
			void							SetStartTime(int tmStart) { m_tmStart = tmStart; }
			void							SetEndTime(int tmEnd) { m_tmEnd = tmEnd; }
			void							SetAnchorOffset(int nAnchorOffset) { m_nAnchorOffset = nAnchorOffset; }
			void							SetAnchorLength(int nAnchorLength) { m_nAnchorLength = nAnchorLength; }

		public :

			// Member Variables

			uint32							m_dwUniqueID;
			uint32							m_nTrack;
			int								m_tmStart;
			uint32							m_tmEnd;
			bool							m_bSelected;
			int								m_nAnchorOffset;
			int								m_nAnchorLength;
			bool							m_bLinkedToKey;
			uint32							m_dwLinkedKeyID;
	};

#endif
