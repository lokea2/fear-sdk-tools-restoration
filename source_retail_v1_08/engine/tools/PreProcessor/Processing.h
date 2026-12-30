#ifndef __PROCESSING_H__
#define __PROCESSING_H__


	class CPreWorld;
	class CEditBrush;
	class CBspHullMaker;
	class CWorldNode;
	class IPackerOutput;


	// ------------------------------------------------------ //
	// Here's all the functions and variables the 
	// system-dependent stuff gets to handle.
	// ------------------------------------------------------ //

	#define MAX_THREADS					40

	class CProcessorGlobs
	{
	public:

		// Set to TRUE if it's making a world model (so the debug output can
		// be toned down a little).
		bool	m_bMakingWorldModel;

		// FEAR: the project directory directly follows m_bMakingWorldModel (offset 1).
		char	m_ProjectDir[MAX_PATH];
		bool	m_bSplitMeshes;				// FEAR: 0x105
		bool	m_bCenterWorldAroundOrigin;	// FEAR: 0x106
		bool	m_bObjectsOnly;				// FEAR: 0x107
		bool	m_bCreateObjectFile;		// FEAR: 0x108

		bool	m_bOptimizeVertices;			// FEAR: 0x109
		bool	m_bIgnoreHidden;			// FEAR: 0x10A
		bool	m_bIgnoreFrozen;			// FEAR: 0x10B
		bool	m_bSaveRawNavMesh;			// FEAR: 0x10C

		uint32	m_nInputPolies, m_nInputVertices, m_nInputObjects;
		uint32	m_nOutputPolies, m_nOutputVertices, m_TreeDepth;

	};

	extern CProcessorGlobs *g_pGlobs;


	// ------------------------------------------------------ //
	// Functions the Processing module implements.
	// ------------------------------------------------------ //

	//different types of messages that can be displayed
	enum EStatusTextType
	{
		eST_Error,		//used to signal errors that would indicate bugs in the level
		eST_Warning,	//used to indicate items that should be brought to the users attention but does not invalidate level
		eST_Normal		//used for displaying what the processor is doing
	};

	// Initializes the global structure
	void InitProcessOptions(CProcessorGlobs *pGlobs, const char* pszInputFile);

	// Do all the processing.
	bool DoProcessing(const char* pszInputFile, CProcessorGlobs *pGlobs);

	void DrawStatusText(EStatusTextType eType, const char *pMsg, ...);
	void ReportError(const char *pMsg, ...);
	void ReportWarning(const char *pMsg, ...);
	void ReportMessage(const char *pMsg, ...);
	void ReportVerbose(const char *pMsg, ...);
	void IndentStatus(int32 nDelta);
	// Draws text if not working on a world model.
	void DrawStatusTextIfMainWorld(EStatusTextType eType, const char *pMsg, ...); 

	// Makes a surface in pWorld for each brush poly.
	void GenerateSurfaces(GenList<CEditBrush*> &brushes, CPreWorld *pWorld);

	//given a node, it will look at the processor settings and determine if it should be ignored
	bool ShouldIgnoreNode(const CWorldNode* pNode);


	// ------------------------------------------------------ //
	// Functions the system-dependent stuff implements.
	// ------------------------------------------------------ //

	// Functions for the back end user interface see IPackerOutput for more details
	void	ActivateTask(const char* pszTaskName);
	void	ActivateSubTask(const char* pszSubTaskName);
	void	SetProgressBar(float fPercent);

	// Question types and return values.
	#define QUES_YES		1
	#define QUES_NO			2
	#define QUES_CANCEL		4

	// Type is a combination of the above flags.
	// Returns one of the above flags.
	uint32 AskQuestion(const char *pQuestion, uint32 type);

	// Does a union on all brush geometry and converts to world geometry.
	bool MergeBrushes(
		GenList<CEditBrush*> &brushes,
		CPreWorld *pWorld);

	// Make a BSP.
	bool MakeBsp(CPreWorld *pWorld);

#ifdef PROCESSING_BSP_LIFECYCLE
#include "bspgen.h"

class CProcessingBspGen : public CBspGen
{
public:
	CProcessingBspGen();
	~CProcessingBspGen();
};
#endif

#endif  // __PROCESSING_H__
