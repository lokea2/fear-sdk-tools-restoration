#ifndef __STREAMINGREGION_H__
#define __STREAMINGREGION_H__

#include "regionassetlist.h"
#include "linkingregion.h"
#include "ltrect.h"

class CSector;
class CStreamingTreeNode;
struct SStreamingHeader;

class CStreamingRegion
{
public:
	CStreamingRegion();
	~CStreamingRegion();

	bool Save(ILTOutConverter& OutFile, const CStreamingStringTable& Strings) const;
	void SaveRegions(ILTOutConverter& OutFile) const;
	void AddSurfaceType(uint32 nSurface);

	CMoArray<CLinkingRegion*> m_Links;
	CMoArray<CConvexRegion*> m_Regions;
	CMoArray<const CSector*> m_Sectors;
	CMoArray<uint32> m_SurfaceTypes;
	bool m_bSkyPortal;
	uint32 m_nMemoryLimit;
	uint32 m_nSaveID;
	uint32 m_nSourceID;
	std::string m_sName;
	CRegionAssetList m_Assets;
};

class CStreamingData
{
public:
	~CStreamingData();

	bool Save(ILTOutConverter& OutFile);
	void SetSaveIndices();

	//the assets of all the regions as text
	bool SaveAssetList(const char* pszFilename) const;

	//the sizes of the regions and of their links, for a spreadsheet program
	bool SaveSpreadsheet(const char* pszWorldName, const char* pszFilename) const;
	const CConvexRegion* FindStartRegion(const LTVector& vStart) const;

	CMoArray<CStreamingRegion*> m_Regions;
	CStreamingRegion m_GlobalRegion;
	uint32 m_nStreamingMemory;
	CStreamingTreeNode* m_pTree;
	LTVector m_vStart;

private:
	friend class CStreamingBuilder;
	void GetHeader(SStreamingHeader& Header, CStreamingStringTable& Strings) const;
	CStreamingData();
};

#endif
