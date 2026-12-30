#ifndef __LINKINGREGION_H__
#define __LINKINGREGION_H__

#include "bdefs.h"
#include "dynarray.h"
#include <string>

class CConvexRegion;
class CStreamingRegion;
class ILTOutConverter;

const uint32 INVALID_STREAMING_REGION_SAVE_ID = uint32(-1);

class CLinkingRegion
{
public:
	CLinkingRegion();
	~CLinkingRegion();

	void Save(ILTOutConverter& OutFile, const CStreamingRegion& Owner) const;
	static void SaveConvexRegion(ILTOutConverter& OutFile, const CConvexRegion& Region,
		const CStreamingRegion& Owner, const CStreamingRegion* pLink);

	std::string m_sName;
	uint32 m_nSourceID;
	CMoArray<CConvexRegion*> m_Regions;
	std::string m_sLinkTo;
	CStreamingRegion* m_pLink;
};

#endif
