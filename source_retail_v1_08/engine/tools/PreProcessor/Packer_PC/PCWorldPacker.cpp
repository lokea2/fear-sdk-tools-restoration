#include "bdefs.h"
#include "preworld.h"
#include "prepoly.h"
#include "preblockerpoly.h"
#include "processing.h"
#include "pcrenderworld.h"
#include "editobjects.h"
#include "iltoutconverter.h"
#include "iltoutstream.h"
#include "iltinstream.h"
#include "resourceextensions.h"
#include "world_tree.h"
#include "PCWorldPacker.h"
#include "SectorVisGeometry.h"
// FEAR packed world format version (0x71).
#define CURRENT_WORLD_VERSION		113
#include "streamingregion.h"
// External packer helpers
bool CheckFileWriteable(const char *pszFilename);
ILTOutStream *OpenOutFile(const char *pszFilename);
ILTInStream *OpenInFile(const char *pszFilename);
ILTOutConverter *CreateOutConverter(ILTOutStream *pStream);
bool IsPhysicsPoly(const CPrePoly *pPoly);
bool SavePhysicsShapes(const CPreMainWorld *pMainWorld, ILTOutConverter &OutFile);

class CPackerTask
{
public:
	CPackerTask(const char *pszName, bool bSetTask = true);
	~CPackerTask();
private:
	std::string m_sName;
	uint32 m_nStartTime;
};

#include "FindWorldModel.h"
#include "filemarker.h"

static bool SaveRenderData(CPreMainWorld *pMainWorld, ILTOutConverter &file, const char *pszFilename, const CProjectDirInfo &ProjectDir)
{
	CPCRenderWorld RenderWorld;
	if (!RenderWorld.Process(pMainWorld))
		return false;

	if (!RenderWorld.Write(file, g_pGlobs->m_bSplitMeshes ? pMainWorld->m_pStreamingTree : NULL, pszFilename, ProjectDir))
		return false;
	return true;
}

static void ReportFileSize(const char *pMsg, uint32 nSize)
{
	char pszBuffer[512];

	//convert to MB
	if (nSize > 1024 * 1024)
	{
		LTSNPrintF(pszBuffer, sizeof(pszBuffer), "%s : %.1f MB", pMsg, (float)nSize / (float)(1024 * 1024));
	}
	else if (nSize > 1024)
	{
		LTSNPrintF(pszBuffer, sizeof(pszBuffer), "%s : %.1f KB", pMsg, (float)nSize / (float)1024);
	}
	else
	{
		LTSNPrintF(pszBuffer, sizeof(pszBuffer), "%s : %d B", pMsg, nSize);
	}

	ReportMessage(pszBuffer);
}

static bool SaveWorldModelNames(CMoArray<CWMToPreWorld*> &aNames, ILTOutConverter &file)
{
	uint32 nNamesLen = 0;
	for (uint32 nCurrName = 0; nCurrName < aNames.GetSize(); ++nCurrName)
	{
		uint32 nLen = aNames[nCurrName]->m_sName.length() + 1;
		for (uint32 nCurrChar = 0; nCurrChar < nLen; ++nCurrChar)
			file << (int8)aNames[nCurrName]->m_sName[nCurrChar];
		nNamesLen += nLen;
	}

	//pad the names out to a dword boundary
	uint32 nRem = nNamesLen % 4;
	uint32 nPadding = nRem ? (4 - nRem) : 0;
	for (uint32 nCurrPad = 0; nCurrPad < nPadding; ++nCurrPad)
		file << (int8)0;

	uint32 nNameOffset = 0;
	for (uint32 nCurrName = 0; nCurrName < aNames.GetSize(); ++nCurrName)
	{
		file << nNameOffset;
		file << aNames[nCurrName]->m_nWorldModel;
		nNameOffset += aNames[nCurrName]->m_sName.length() + 1;
	}
	return true;
}

static bool WriteWorldBspHeader(CPreMainWorld *pMainWorld, ILTOutConverter &file)
{
	//build up the key that the header values are obscured with
	uint32 nKey = CURRENT_WORLD_VERSION;
	for (const char *pszKey = "FEAR"; *pszKey; pszKey++)
		nKey += *pszKey;

	file << (nKey ^ pMainWorld->m_WorldModelNames.GetSize());
	uint32 nNamesLen = 0;
	const CMoArray<CWMToPreWorld*> &aNames = pMainWorld->m_WorldModelNames;
	for (uint32 nCurrName = 0; nCurrName < aNames.GetSize(); nCurrName++)
		nNamesLen += aNames[nCurrName]->m_sName.length() + 1;
	file << (nKey ^ (nNamesLen + ((nNamesLen % 4) ? 4 - (nNamesLen % 4) : 0)));
	file << (nKey ^ (uint32)pMainWorld->m_PhysicalNormals.size());

	uint32 nNumNodes = 0;
	uint32 nNumPolies = 0;
	uint32 nNumVertRefs = 0;
	uint32 nNumVerts = 0;
	for (uint32 nCurrWorld = 0; nCurrWorld < pMainWorld->m_WorldModels.GetSize(); nCurrWorld++)
	{
		CPreWorld *pWorld = pMainWorld->m_WorldModels[nCurrWorld];
		nNumNodes += pWorld->m_Nodes.GetSize();
		nNumPolies += pWorld->NumPhysicsPolies();
		nNumVertRefs += pWorld->NumPolyVerts();
		nNumVerts += pWorld->NumPhysicsPoints();
	}

	file << (nKey ^ pMainWorld->m_WorldModels.GetSize());
	file << (nKey ^ nNumNodes);
	file << (nKey ^ nNumPolies);
	file << (nKey ^ nNumVertRefs);
	file << (nKey ^ nNumVerts);

	ReportMessage("World Bsp Information:");
	IndentStatus(1);
	ReportMessage("World Model Objects: %d", pMainWorld->m_WorldModelNames.GetSize());
	ReportMessage("World BSP Objects: %d", pMainWorld->m_WorldModels.GetSize());
	ReportMessage("World Planes: %d", pMainWorld->m_PhysicalNormals.size());
	ReportMessage("World BSP Nodes: %d", nNumNodes);
	ReportMessage("World Polys: %d", nNumPolies);
	ReportMessage("World Vert Refs: %d", nNumVertRefs);
	ReportMessage("World Verts: %d", nNumVerts);
	IndentStatus(-1);
	return true;
}

static bool SaveBlockers(CPreMainWorld *pMainWorld, ILTOutConverter &file)
{
	CPreMainWorld::TBlockerPolyList &aPolyList = pMainWorld->GetBlockerPolys();
	uint32 nTotalVerts = 0;
	uint32 nCurPoly;
	for (nCurPoly = 0; nCurPoly < aPolyList.GetSize(); ++nCurPoly)
		nTotalVerts += aPolyList[nCurPoly]->NumVerts();

	file << (uint32)aPolyList.GetSize();
	file << nTotalVerts;

	for (nCurPoly = 0; nCurPoly < aPolyList.GetSize(); ++nCurPoly)
	{
		CPreBlockerPoly *pCurPoly = aPolyList[nCurPoly];
		LTPlane &Plane = pCurPoly->GetPlane();
		file << Plane.m_Normal;
		file << Plane.m_Dist;
		file << (uint32)pCurPoly->NumVerts();
		for (uint32 nCurVert = 0; nCurVert < pCurPoly->NumVerts(); ++nCurVert)
		{
			LTVector vPos = pCurPoly->Vert(nCurVert).m_Vec;
			file << vPos.x << vPos.y << vPos.z;
		}
	}
	return true;
}

static bool SaveParticleBlockers(ILTOutConverter &file, CPreMainWorld *pMainWorld)
{
	CPreMainWorld::TBlockerPolyList &aPolyList = pMainWorld->GetParticleBlockerPolys();
	file << (uint32)aPolyList.GetSize();
	for (uint32 nCurPoly = 0; nCurPoly < aPolyList.GetSize(); nCurPoly++)
	{
		CPreBlockerPoly *pCurPoly = aPolyList[nCurPoly];
		file << pCurPoly->Normal().x;
		file << pCurPoly->Normal().y;
		file << pCurPoly->Normal().z;
		file << pCurPoly->Dist();
		file << (uint32)pCurPoly->NumVerts();
		for (uint32 nCurVert = 0; nCurVert < pCurPoly->NumVerts(); nCurVert++)
		{
			LTVector vPos = pCurPoly->Vert(nCurVert).m_Vec;
			file << vPos.x << vPos.y << vPos.z;
		}
	}

	// leave a trailer for future expansion
	file << (uint32)0;
	return true;
}

static bool SaveObjectFile(const char *pszFilename, CPreMainWorld *pMainWorld, HCLASSMODULE hClassModule)
{
	char pszObjectFile[MAX_PATH];
	LTStrCpy(pszObjectFile, pszFilename, sizeof(pszObjectFile));
	CResExtUtil::SetFileExtension(pszObjectFile, sizeof(pszObjectFile), RESEXT_OBJECTS_PACKED);

	if (!CheckFileWriteable(pszObjectFile))
	{
		ReportError("Unable to open object file %s for output", pszObjectFile);
		return false;
	}

	ILTOutStream *pOutStream = OpenOutFile(pszObjectFile);
	if (!pOutStream)
		return false;

	ILTOutConverter *pOutFile = CreateOutConverter(pOutStream);
	if (!pOutFile)
	{
		pOutStream->Release();
		return false;
	}

	*pOutFile << (uint32)0x544A424F;
	*pOutFile << (int32)1;
	SaveObjectList(*pOutFile, pMainWorld->m_Objects, hClassModule);
	pOutFile->Release();
	ReportMessage("Successfully created object file %s", pszObjectFile);
	return true;
}

//rounds a size up to the next dword boundary
static inline uint32 GetPaddedSize(uint32 nSize)
{
	uint32 nRem = nSize % 4;
	uint32 nPadding = nRem ? (4 - nRem) : 0;
	return nSize + nPadding;
}

static bool SaveBlindObjectData(ILTOutConverter &file, CPreMainWorld *pMainWorld)
{
	std::vector<CPreBlindData*>::iterator it;
	uint32 nTotalSize = 0;
	for (it = pMainWorld->m_BlindObjectData.begin(); it != pMainWorld->m_BlindObjectData.end(); it++)
	{
		nTotalSize += GetPaddedSize((*it)->size);
	}

	file << (uint32)pMainWorld->m_BlindObjectData.size();
	file << nTotalSize;

	for (it = pMainWorld->m_BlindObjectData.begin(); it != pMainWorld->m_BlindObjectData.end(); it++)
	{
		uint32 nSize = (*it)->size;
		uint32 nPaddedSize = GetPaddedSize(nSize);
		file.WriteDataRaw((*it)->data, nSize);
		for (uint32 nCurrPad = 0; nCurrPad < nPaddedSize - nSize; nCurrPad++)
			file << (uint8)0;
	}

	uint32 nOffset = 0;
	for (it = pMainWorld->m_BlindObjectData.begin(); it != pMainWorld->m_BlindObjectData.end(); it++)
	{
		uint32 nSize = (*it)->size;
		file << nSize;
		file << (*it)->id;
		file << nOffset;
		nOffset += GetPaddedSize(nSize);
	}
	return true;
}

static bool WriteWorldBspData(CPreWorld *pWorld, ILTOutConverter &file)
{
	SetNodeIndices(pWorld->m_Nodes);
	uint32 nPointsUsed = 0;
	CMoByteArray pointsUsed;
	CMoDWordArray indexMap;
	pWorld->SetupIndexMap(pointsUsed, indexMap, nPointsUsed);
	pWorld->m_nPointsSaved = nPointsUsed;

	uint32 nNumPolies = pWorld->SetPolyIndices();
	file << pWorld->m_WorldInfoFlags;
	file << nPointsUsed;
	file << nNumPolies;
	file << pWorld->NumPolyVerts();
	file << pWorld->m_Nodes.GetSize();

	PVector vMin, vMax;
	pWorld->GetBoundingBox(&vMin, &vMax);
	file << (vMax - vMin) * 0.5f;
	file << pWorld->m_WorldTranslation;
	file << (int32)NodeToIndex(pWorld->m_RootNode);

	GPOS pos;
	for (pos = pWorld->m_Polies; pos; )
	{
		CPrePoly *pPoly = pWorld->m_Polies.GetNext(pos);
		if (IsPhysicsPoly(pPoly))
			file << (uint8)pPoly->NumVerts();
	}

	uint32 nCurrSaveIndex = 0;
	for (pos = pWorld->m_Polies; pos; )
	{
		CPrePoly *pPoly = pWorld->m_Polies.GetNext(pos);
		if (!IsPhysicsPoly(pPoly))
			continue;

		LTASSERT(pPoly->m_nSaveIndex == nCurrSaveIndex, "");


		LTASSERT((pPoly->GetSurface()->m_nSurfaceFlags & 0xFFFF0000) == 0, "Error: Truncation of data in the surface flags");
		LTASSERT((pPoly->GetSurface()->m_nMaterialFlags & 0xFFFF0000) == 0, "Error: Truncation of data in the material flags");

		file << (uint16)((pPoly->GetSurface()->m_nSurfaceFlags & 0x7) | ((uint16)pPoly->m_nOcclusionGroup << 8));
		file << (uint16)pPoly->GetSurface()->m_nMaterialFlags;
		file << pPoly->GetSurface()->m_pPlane->m_Index;
		file << pPoly->GetSurface()->m_Dist;
		for (uint32 nCurrVert = 0; nCurrVert < pPoly->NumVerts(); nCurrVert++)
			file << indexMap[pPoly->Vert(nCurrVert).m_Index];

		++nCurrSaveIndex;
	}
























	for (pos = pWorld->m_Nodes; pos; )
	{
		CNode *pNode = pWorld->m_Nodes.GetNext(pos);
		uint32 nIndex = pNode->m_pPoly->m_nSaveIndex;
		ASSERT(nIndex != BAD_INDEX);
		file << nIndex;
		LTASSERT(nIndex < nNumPolies, "");
		file << (int32)NodeToIndex(pNode->m_Sides[0]);
		file << (int32)NodeToIndex(pNode->m_Sides[1]);
	}

	for (uint32 i = 0; i < pWorld->m_Points; i++)
	{
		if (pointsUsed[i])
		{
			file << pWorld->m_Points[i].x;
			file << pWorld->m_Points[i].y;
			file << pWorld->m_Points[i].z;
		}
	}

	return true;
}

static bool SaveWorldModels(ILTOutConverter &file, CPreMainWorld *pMainWorld)
{
	pMainWorld->SetPlaneIndices();

	if (!WriteWorldBspHeader(pMainWorld, file))
		return false;

	if (!SaveWorldModelNames(pMainWorld->m_WorldModelNames, file))
		return false;

	for (uint32 nCurrPlane = 0; nCurrPlane < pMainWorld->m_PhysicalNormals.size(); nCurrPlane++)
		file << pMainWorld->m_PhysicalNormals[nCurrPlane]->m_Normal;

	for (uint32 nCurrWorld = 0; nCurrWorld < pMainWorld->m_WorldModels.GetSize(); nCurrWorld++)
	{
		if (!WriteWorldBspData(pMainWorld->m_WorldModels[nCurrWorld], file))
			return false;
	}

	return true;
}

static bool SaveFile(ILTOutConverter &file, CPreMainWorld *pMainWorld, const char *pszFilename,
					 const CProjectDirInfo &ProjectDir, HCLASSMODULE hClassModule)
{
	file << (uint32)CURRENT_WORLD_VERSION;

	CFileMarker renderDataMarker(file, false);
	CFileMarker visDataMarker(file, false);
	CFileMarker objectListMarker(file, false);
	CFileMarker blindDataMarker(file, false);

	file << pMainWorld->m_PosMin;
	file << pMainWorld->m_PosMax;
	file << pMainWorld->m_vWorldOffset;

	uint32 nWorldTreeStart = (uint32)file.GetPos();
	if (!((const WorldTree&)pMainWorld->m_WorldTree).SaveLayout(file))
		return false;

	uint32 nWorldModelStart = (uint32)file.GetPos();
	if (!SaveWorldModels(file, pMainWorld))
		return false;

	uint32 nBlockerStart = (uint32)file.GetPos();
	if (!SaveBlockers(pMainWorld, file))
		return false;

	uint32 nPhysicsShapeStart = (uint32)file.GetPos();
	if (!SavePhysicsShapes(pMainWorld, file))
		return false;

	uint32 nStreamingStart = (uint32)file.GetPos();
	if (!pMainWorld->m_pStreamingTree)
		return false;
	if (!pMainWorld->m_pStreamingTree->Save(file))
		return false;

	uint32 nParticleStart = (uint32)file.GetPos();
	if (!SaveParticleBlockers(file, pMainWorld))
		return false;

	uint32 nRenderStart = (uint32)file.GetPos();
	renderDataMarker.Mark();
	if (!SaveRenderData(pMainWorld, file, pszFilename, ProjectDir))
		return false;

	uint32 nVisStart = (uint32)file.GetPos();
	visDataMarker.Mark();
	pMainWorld->m_pSectorTree->Save(file);

	uint32 nObjectStart = (uint32)file.GetPos();
	objectListMarker.Mark();
	SaveObjectList(file, pMainWorld->m_Objects, hClassModule);

	uint32 nBlindDataStart = (uint32)file.GetPos();
	blindDataMarker.Mark();
	if (!SaveBlindObjectData(file, pMainWorld))
		return false;

	uint32 nFileSize = (uint32)file.GetPos();
	ReportMessage("  ");
	ReportFileSize("FEAR World .World00p file Size", nFileSize);
	ReportFileSize("  World Tree", nWorldModelStart - nWorldTreeStart);
	ReportFileSize("  World Models", nBlockerStart - nWorldModelStart);
	ReportFileSize("  Blockers", nPhysicsShapeStart - nBlockerStart);
	ReportFileSize("  Physics Shapes", nStreamingStart - nPhysicsShapeStart);
	ReportFileSize("  Streaming", nParticleStart - nStreamingStart);
	ReportFileSize("  Particle Blockers", nRenderStart - nParticleStart);
	ReportFileSize("  Render Data", nVisStart - nRenderStart);
	ReportFileSize("  Visibility Data", nObjectStart - nVisStart);
	ReportFileSize("  Objects", nBlindDataStart - nObjectStart);
	ReportFileSize("  Blind Object Data", nFileSize - nBlindDataStart);

	return true;
}

static bool DoObjectsOnlySave(const char *pszOutFile, CPreMainWorld *pMainWorld, HCLASSMODULE hClassModule)
{
	//we first need to open up the output file and read it all in
	ILTInStream *pInFile = OpenInFile(pszOutFile);
	if (!pInFile)
	{
		ReportError("Unable to open up world file %s for reading, unable to perform object only processing", pszOutFile);
		return false;
	}

	uint32 nFileSize = (uint32)pInFile->GetLen();
	uint8 *pFileData = new uint8[nFileSize];
	if (!pFileData)
	{
		ReportError("Unable to allocate buffer for storing the file %s, unable to perform object only processing", pszOutFile);
		return false;
	}

	if (pInFile->Read(pFileData, nFileSize) != LT_OK)
	{
		ReportError("Unable to read in the buffer for storing the file %s, unable to perform object only processing", pszOutFile);
		delete [] pFileData;
		return false;
	}

	pInFile->Release();

	uint32 nObjectStart = ((uint32*)pFileData)[3];
	if (((uint32*)pFileData)[0] != CURRENT_WORLD_VERSION)
	{
		ReportError("Tried to perform an objects only pack on an out of date level %s: Current version: %d, found version %d",
					pszOutFile, CURRENT_WORLD_VERSION, ((uint32*)pFileData)[0]);
		delete [] pFileData;
		return false;
	}

	ILTOutStream *pOutStream = OpenOutFile(pszOutFile);
	if (!pOutStream)
	{
		ReportError("Unable to open up destination file %s for reading, unable to perform some object only processing", pszOutFile);
		delete [] pFileData;
		return false;
	}

	pOutStream->Write(pFileData, nObjectStart);

	ILTOutConverter *pOutFile = CreateOutConverter(pOutStream);
	if (!pOutFile)
	{
		ReportError("Unable create platform specific stream to pack the file %s", pszOutFile);
		LTSafeRelease(pOutStream);
		return false;
	}

	SaveObjectList(*pOutFile, pMainWorld->m_Objects, hClassModule);

	uint32 nBlindDataStart = (uint32)pOutFile->GetPos();
	pOutFile->SeekTo(16);
	*pOutFile << nBlindDataStart;
	pOutFile->SeekTo(nBlindDataStart);
	SaveBlindObjectData(*pOutFile, pMainWorld);

	LTSafeRelease(pOutFile);
	delete [] pFileData;
	return true;
}

//handles the saving of the file to disk in the appropriate format.
CPCWorldPacker::CPCWorldPacker()
{
}

bool CPCWorldPacker::PackWorld(const char *pszFilename, const CProjectDirInfo &ProjectDir, CPreMainWorld *pMainWorld,
							   bool bObjectsOnly, HCLASSMODULE hClassModule)
{
	if (g_pGlobs->m_bCreateObjectFile)
		return SaveObjectFile(pszFilename, pMainWorld, hClassModule);

	ReportMessage("  ");

	//first off, we need to make our own filename
	char pszOutput[MAX_PATH + 1];
	LTStrCpy(pszOutput, pszFilename, sizeof(pszOutput));
	CResExtUtil::SetFileExtension(pszOutput, sizeof(pszOutput), RESEXT_WORLD_PACKED);

	if (!CheckFileWriteable(pszOutput))
	{
		ReportError("Unable to open file %s for output", pszOutput);
		return false;
	}

	//see if this is an object only process. If it is, do an objects only save
	if (bObjectsOnly)
	{
		CPackerTask Task("Saving New Objects", true);
		if (!DoObjectsOnlySave(pszOutput, pMainWorld, hClassModule))
			return false;
		return true;
	}

	ILTOutStream *pOutStream = OpenOutFile(pszOutput);
	if (!pOutStream)
		return true;

	ILTOutConverter *pOutFile = CreateOutConverter(pOutStream);
	if (!pOutFile)
	{
		LTSafeRelease(pOutStream);
		return false;
	}

	bool bRet = SaveFile(*pOutFile, pMainWorld, pszFilename, ProjectDir, hClassModule);
	if (!bRet)
		ReportError("CPreWorld::SaveFile failed!");

	LTSafeRelease(pOutFile);
	return bRet;
}
