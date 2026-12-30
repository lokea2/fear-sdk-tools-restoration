// ModelEditDlg.cpp : implementation file
//
// Changes:
//
// {BP 1/4/98} Switched to using DStream instead of MoFileIO

#include "precompile.h"
#include "modeledit.h"
#include "modeleditdlg.h"
#include "renamedlg.h"
#include "continuousdlg.h"
#include "renderwnd.h"
#include "keyframewnd.h"
#include "modelinfodlg.h"
#include "model_ops.h"
#include "model_cleanup.h"
#include "mmsystem.h"
#include "streamsim.h"
#include "dimensionsdlg.h"
#include "animframeratedlg.h"
#include "keyframetimedlg.h"
#include "translationdlg.h"
#include "animnumberdlg.h"
#include "rotationdlg.h"
#include "stringdlg.h"
#include "ltbasedefs.h"
#include "addsocketdlg.h"
#include "geomroutines.h"
#include "transformmaker.h"
#include "regmgr.h"
#include "lteulerangles.h"
#include "socketedit.h"
#include "weightsetselectdlg.h"
#include "loadltadlg.h"
#include <process.h>
#include <afxpriv.h>
#include "importstringkeysdlg.h"
#include "piecematerialdlg.h"
#include "piecemerge.h"
#include "importloddlg.h"
#include "DirDialog.h"
#include "ltwintreeitem.h"
#include "ltwintreeitemiter.h"
#include <set>
#include "invalidanimdimsdlg.h"
#include "importanimation.h"
#include "SettingsBaseDlg.h"
#include "SettingsGeneralDlg.h"
#include "ModelPropertiesDlg.h"
#include "aboutshareddlg.h"
#include "filefilter.h"
#include "resourceextensions.h"
#include <algorithm>
#include "sharedsourcecontrolmgr.h"


extern char g_szStartPath[_MAX_PATH];	// working directory at launch
extern char g_szExePath[_MAX_PATH];		// path to executable


// ------------------------------------------------------------------------
/// std c++
#include <fstream>

using namespace std;
   
/// lta parse...
#include "ltaModel.h"

// ------------------------------------------------------------------------

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// Externs
extern TCHAR szRegKeyCompany[];
extern TCHAR szRegKeyApp[];
extern TCHAR szRegKeyVer[];

// ------------------------------------------------------------------------
// TempVarSetter
// change value of variable for the life time of the class instance.
//
// TempVarSetter<int> tmpVal( m_IntVal, 100 );
// m_IntVal is equal to 100 until tmpVal gets deconstructed. 
// ------------------------------------------------------------------------
template<class T>
class TempVarSetter
{
public:
			
			TempVarSetter(T *pVar, T newVal)
			{
				m_PrevVal = *pVar;
				m_pValue = pVar;
				*pVar = newVal;
			}

			~TempVarSetter()
			{
				*m_pValue = m_PrevVal;
			}
			 
private:
	T		*m_pValue;
	T		m_PrevVal;
};


// Model transition time (this is a console variable in the engine)..
int g_CV_ModelTransitionMS = 200;


#define MENUCHECK(test) ((test) ? MF_CHECKED : MF_UNCHECKED)

static bool g_bUpdateNodeFlags = false;

// the same for the check boxes of the child model list
bool g_bUpdateChildFlags = true;

// ------------------------------------------------------------------------
// IsLtaFile
// does this filename have an lta extention, (case insensitive)
// ------------------------------------------------------------------------
static bool IsFilenameLTAExt( const char *filename )
{
	if( CResExtUtil::IsFileOfType(filename, RESEXT_MODEL_UNCOMPRESSED) || CResExtUtil::IsFileOfType(filename, RESEXT_MODEL_COMPRESSED) )
		return true;

	return false;
}
 
// Used for socket rotation and positioning.
inline float GetRotAngle(int delta)
{
	return ((delta * MATH_CIRCLE) / 360.0f) * 0.25f;
}

inline float GetPosAmount(int delta)
{
	return (float)delta * (1.0f / 64.0f);
}

// ------------------------------------------------------------------------
// GetModelMaxLODDist
// get the largest largest dist specified in any piece of a model.
// ------------------------------------------------------------------------
static float GetModelMaxLODDist( Model *pModel )
{
	float max_dist = 0.0f ;

	if( !pModel )
		return 0.0f ;

	for( uint32 i = 0 ;i < pModel->NumPieces() ; i++ )
	{
		float max = pModel->GetPiece(i)->GetMaxDist();
		if( max > max_dist )
			max_dist = max ;
	}
	return max_dist ;
}
// ------------------------------------------------------------------------
// AddTracker
// ui thing.
// ------------------------------------------------------------------------
void AddTracker(CModelEditDlg *pDlg, COLORREF color, UINT ctlID, RTType type, DWORD iAxis)
{
	RectTracker *pTracker;
	CWnd *pWnd;

	if(pTracker = new RectTracker)
	{
		pTracker->m_Color = color;
		pTracker->m_CtlID = ctlID;

		if(pWnd = pDlg->GetDlgItem(ctlID))
		{
			pWnd->GetClientRect(&pTracker->m_Rect);
			pWnd->ClientToScreen(&pTracker->m_Rect);
			pDlg->ScreenToClient(&pTracker->m_Rect);
		}

		if(pTracker->m_Wnd.Create(
			NULL, 
			"RectTracker", 
			WS_CHILD | WS_VISIBLE, 
			pTracker->m_Rect, 
			pDlg, 
			-1, 
			NULL))
		{
			pTracker->m_Wnd.SetColor(color);
			pTracker->m_Wnd.SetForward(TRUE);
		}

		pTracker->m_Type = type;
		pTracker->m_Axis = iAxis;
		pDlg->m_Trackers.Append(pTracker);
	}
}

///////////////////////////////////////////////////////////////////////////
// ------------------------------------------------------------------------
// MEAnimInfo 
// ------------------------------------------------------------------------

MEAnimInfo::MEAnimInfo()
{
	m_bAnimPlayingForward = FALSE;
	m_dwNumTagged = 0;
}


void MEAnimInfo::Reset(Model *pModel)
{
	m_Wnd.SetActive(FALSE);
	m_Wnd.SetAnim(NULL);
	m_Tracker.m_TimeRef.Init(pModel);
}


void MEAnimInfo::StartPlayback()
{
	StopPlayback();
	m_bAnimPlayingForward = TRUE;
}


void MEAnimInfo::StopPlayback()
{
	m_bAnimPlayingForward = FALSE;
	m_Wnd.ForceNearestKeyframe();
}


BOOL MEAnimInfo::IsValid()
{
	return m_Tracker.m_TimeRef.IsValid();	
}


void MEAnimInfo::SetKeyframeWindowTime()
{
	m_Wnd.SetTime(m_Tracker.m_TimeRef.m_Cur.m_Time);
}


ModelAnim* MEAnimInfo::PrevAnim()
{
	if(IsValid())
		return m_Tracker.m_TimeRef.m_pModel->GetAnim(PrevAnimIndex());
	else
		return NULL;
}


ModelAnim* MEAnimInfo::CurAnim()
{
	if(IsValid())
		return m_Tracker.m_TimeRef.m_pModel->GetAnim(CurAnimIndex());
	else
		return NULL;
}


/////////////////////////////////////////////////////////////////////////////
// CModelEditDlg dialog

CModelEditDlg::CModelEditDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CModelEditDlg::IDD, pParent),
	m_pDimensionDlg(NULL),
	m_fPlaybackRate(1.0f)
{
	m_nIDTracking = 0;
	m_nIDLastMessage = 0;

	DWORD i;
	MEAnimInfo *pInfo;
	LTAnimTracker *animTrackerPointers[NUM_ANIM_INFOS];
	UINT animButtonIDs[NUM_ANIM_INFOS] =
	{
		IDC_ANIMATION1,
		IDC_ANIMATION2
	};

	//{{AFX_DATA_INIT(CModelEditDlg)
	m_bDrawSkeleton = FALSE;
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_pModel = NULL;
	m_bEndDialog = FALSE;
	m_bTracking = FALSE;
	m_bInStringChange = FALSE;

	m_LastIdleTime = timeGetTime();

	m_nCurrentLOD = PIECELOD_BASE;
	m_CurrentLODDist = 0.0f ;

	m_bChangesMade = FALSE;
	m_hAccel = NULL;

	m_RenderWnd.m_pModelEditDlg = this;
	m_bFillingNodeList = FALSE;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		pInfo = GetAnimInfo(i);

		animTrackerPointers[i] = &pInfo->m_Tracker;
		pInfo->m_Tracker.m_Flags = AT_PLAYING | AT_LOOPING;
		pInfo->m_AnimButtonID = animButtonIDs[i];
		pInfo->m_Wnd.m_iWnd = i;
	}

	m_RenderWnd.InitAnims(animTrackerPointers);

	m_RenderWnd.ResetLocator();	
	
	m_pImportStringKeyDlg = NULL;	

	theApp.AddSettingsCallback(SettingsCallback, this);

	LoadSettings();
}


CModelEditDlg::~CModelEditDlg()
{
	theApp.RemoveSettingsCallback(SettingsCallback, this);

	if (m_pImportStringKeyDlg)
	{
		m_pImportStringKeyDlg->DestroyWindow();
		delete m_pImportStringKeyDlg;
		m_pImportStringKeyDlg = NULL;
	}
	
	for( int i = 0; i < m_Trackers; i++ )
	{
		delete m_Trackers[i];
	}

	DeleteModel();
}

void CModelEditDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CModelEditDlg)
	DDX_Control(pDX, IDC_ANIMLIST, m_AnimList);
//	DDX_Control(pDX, IDC_PIECES, m_PieceList);
	DDX_Control(pDX, IDC_NODELIST, m_NodeList);
	DDX_Control(pDX, IDC_GLOBAL_SPACE, m_GlobalSpace);
	DDX_Control(pDX, IDC_SOCKETLIST, m_SocketList);
	DDX_Control(pDX, IDC_FRAMETIME, m_EditFrameTime);
	DDX_Control(pDX, IDC_FRAMESTRING, m_EditFrameString);
	DDX_Control(pDX, IDC_CHILDMODELS, m_ChildModelList);
	DDX_Control(pDX, IDC_MOVEMENT_ENCODING, m_btnMovementEncoding);
	DDX_Control(pDX, IDC_PLAYBACKRATE, m_PlaybackRateEdit);
	DDX_Text(pDX, IDC_PLAYBACKRATE, m_fPlaybackRate);
	DDV_MinMaxFloat(pDX, m_fPlaybackRate, 0.0f, 32.0f);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CModelEditDlg, CDialog)
	//{{AFX_MSG_MAP(CModelEditDlg)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_TIMER()
	ON_WM_LBUTTONDOWN()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_WM_DESTROY()
	ON_WM_HSCROLL()
	ON_WM_INITMENUPOPUP()
	ON_WM_CONTEXTMENU()
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_ENTERIDLE()
	ON_WM_MENUSELECT()
	ON_WM_ERASEBKGND()
	ON_COMMAND(IDC_LOADMODEL, OnLoadModel)
	ON_COMMAND(ID_VIEW_STATUS_BAR, OnViewStatusBar)
	ON_UPDATE_COMMAND_UI(ID_VIEW_STATUS_BAR, OnUpdateViewStatusBar)
	ON_COMMAND(ID_HELP_ABOUT, OnHelpAbout)
	ON_COMMAND(IDC_IMPORT, OnImport)
	ON_UPDATE_COMMAND_UI(IDC_IMPORT, OnUpdateNeedsModel)
	ON_COMMAND(IDC_IMPORT_LODS, OnImportLODs)
	ON_UPDATE_COMMAND_UI(IDC_IMPORT_LODS, OnUpdateNeedsModel)
	ON_COMMAND(IDC_SAVE, OnSave)
	ON_UPDATE_COMMAND_UI(IDC_SAVE, OnUpdateNeedsModel)
	ON_COMMAND(IDC_SAVEAS, OnSaveAs)
	ON_UPDATE_COMMAND_UI(IDC_SAVEAS, OnUpdateNeedsModel)
	ON_COMMAND(IDC_WIREFRAME, OnWireframe)
	ON_UPDATE_COMMAND_UI(IDC_WIREFRAME, OnUpdateWireframe)
	ON_COMMAND(IDC_CAMERA_FOLLOW, OnCameraFollow)
	ON_UPDATE_COMMAND_UI(IDC_CAMERA_FOLLOW, OnUpdateCameraFollow)
	ON_COMMAND(IDC_DIMS, OnDims)
	ON_UPDATE_COMMAND_UI(IDC_DIMS, OnUpdateDims)
	ON_COMMAND(IDC_ANIM_BOX, OnAnimBox)
	ON_UPDATE_COMMAND_UI(IDC_ANIM_BOX, OnUpdateAnimBox)
	ON_COMMAND(IDC_MODELINFO, OnModelInfo)
	ON_UPDATE_COMMAND_UI(IDC_MODELINFO, OnUpdateNeedsModel)
	ON_COMMAND(ID_MODEL_PROPERTIES, OnModelProperties)
	ON_UPDATE_COMMAND_UI(ID_MODEL_PROPERTIES, OnUpdateNeedsModel)
	ON_COMMAND(ID_GENERATE_VERTEX_NORMALS, OnGenerateVertexNormals)
	ON_UPDATE_COMMAND_UI(ID_GENERATE_VERTEX_NORMALS, OnUpdateNeedsModel)
	ON_COMMAND(IDC_DRAWSKELETON, OnDrawSkeleton)
	ON_UPDATE_COMMAND_UI(IDC_DRAWSKELETON, OnUpdateDrawSkeleton)
	ON_COMMAND(ID_SHOW_SOCKETS, OnShowSockets)
	ON_UPDATE_COMMAND_UI(ID_SHOW_SOCKETS, OnUpdateShowSockets)
	ON_COMMAND(ID_SHOW_ATTACHMENTS, OnShowAttachments)
	ON_UPDATE_COMMAND_UI(ID_SHOW_ATTACHMENTS, OnUpdateShowAttachments)
	ON_COMMAND(ID_SOLID_ATTACHMENTS, OnSolidAttachments)
	ON_UPDATE_COMMAND_UI(ID_SOLID_ATTACHMENTS, OnUpdateSolidAttachments)
	ON_COMMAND(ID_SHOW_MODEL, OnShowModel)
	ON_UPDATE_COMMAND_UI(ID_SHOW_MODEL, OnUpdateShowModel)
	ON_COMMAND(ID_SHOW_PHYSICS_SHAPES, OnShowPhysicsShapes)
	ON_UPDATE_COMMAND_UI(ID_SHOW_PHYSICS_SHAPES, OnUpdateShowPhysicsShapes)
	ON_COMMAND(ID_SHOW_PHYSICS_CONSTRAINTS, OnShowPhysicsConstraints)
	ON_UPDATE_COMMAND_UI(ID_SHOW_PHYSICS_CONSTRAINTS, OnUpdateShowPhysicsConstraints)
	ON_COMMAND(ID_CALC_INTERNAL_RADIUS, OnCalcInternalRadius)
	ON_UPDATE_COMMAND_UI(ID_CALC_INTERNAL_RADIUS, OnUpdateNeedsModel)
	ON_COMMAND(ID_EDIT_WEIGHTS, OnEditWeights)
	ON_UPDATE_COMMAND_UI(ID_EDIT_WEIGHTS, OnUpdateNeedsModel)
	ON_COMMAND(ID_EDIT_PHYSICS, OnEditPhysics)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PHYSICS, OnUpdateNeedsModel)
	ON_COMMAND(ID_PIECE_INFO, OnPieceInfo)
	ON_UPDATE_COMMAND_UI(ID_PIECE_INFO, OnUpdateNeedsModel)
	ON_COMMAND(ID_CREATE_NULL_LOD, OnCreateNullLOD)
	ON_UPDATE_COMMAND_UI(ID_CREATE_NULL_LOD, OnUpdateNeedsModel)
	ON_COMMAND(ID_PIECEEDIT_EXPANDALL, OnPieceExpandAll)
	ON_COMMAND(ID_PIECEEDIT_COLLAPSEALL, OnPieceCollapseAll)
	ON_COMMAND(IDC_SORTANIM_NAME, OnSortAnimName)
	ON_COMMAND(IDC_SORTANIM_RELATION, OnSortAnimRelation)
	ON_COMMAND(ID_OPTIONS_SHOWORIGINALMODEL, OnOptionsShoworiginalmodel)
	ON_UPDATE_COMMAND_UI(ID_OPTIONS_SHOWORIGINALMODEL, OnUpdateOptionsShoworiginalmodel)
	ON_COMMAND(IDC_SAVE_AND_COMPILE, OnSaveAndCompile)
	ON_UPDATE_COMMAND_UI(IDC_SAVE_AND_COMPILE, OnUpdateNeedsModel)
	ON_COMMAND(ID_OPTIONS_SHOWVERTEXWEIGHTING, OnOptionsShowVertexWeighting)
	ON_UPDATE_COMMAND_UI(ID_OPTIONS_SHOWVERTEXWEIGHTING, OnUpdateOptionsShowVertexWeighting)
	ON_COMMAND(ID_NODEEDIT_LOOKAT, OnNodeEditLookAt)
	ON_COMMAND(ID_SOCKETEDIT_LOOKAT, OnSocketEditLookAt)
	ON_COMMAND(ID_ANIM_RENAME, OnRenameAnim)
	ON_COMMAND(IDC_DELETEANIM, OnAnimDelete)
	ON_COMMAND(ID_SHOW_NORMALS, OnShowNormals)
	ON_UPDATE_COMMAND_UI(ID_SHOW_NORMALS, OnUpdateShowNormals)
	ON_COMMAND(ID_OPTIONS_SETTINGS, OnOptionsSettings)
	ON_COMMAND(ID_OPTIONS_SAVESHOWOPTIONS, OnSaveShowOptions)
	ON_COMMAND(ID_HELP_REGISTERFILETYPES, OnRegisterFileTypes)
	ON_COMMAND(IDC_FPLAY, OnPlayForward)
	ON_COMMAND(IDC_STOP, OnStop)
	ON_COMMAND(IDC_NEXTKEY, OnNextKeyframe)
	ON_COMMAND(IDC_PREVKEY, OnPrevKeyframe)
	ON_COMMAND(IDC_TRANSLATION_BUTTON, OnTranslationButton)
	ON_COMMAND(IDC_ROTATION_BUTTON, OnRotationButton)
	ON_COMMAND(IDC_DUPLICATEANIM, OnDuplicateAnim)
	ON_COMMAND(ID_ANIMATION_CREATEANIMFROMBINDPOSE, OnCreateAnimFromBindPose)
	ON_COMMAND(IDC_MOVEMENT_ENCODING, OnMovementEncoding)
	ON_MESSAGE(WM_LTTREE_SELCHANGED, OnTreeSelChanged)
	ON_MESSAGE(WM_LTTREE_EDITTEXT, OnTreeEditText)
	ON_NOTIFY(LVN_BEGINLABELEDIT, IDC_ANIMLIST, OnBeginLabelEditAnimList)
	ON_NOTIFY(LVN_ENDLABELEDIT, IDC_ANIMLIST, OnEndLabelEditAnimList)
	ON_NOTIFY(LVN_ITEMCHANGING, IDC_ANIMLIST, OnItemChangingAnimList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_ANIMLIST, OnItemChangedAnimList)
	ON_NOTIFY(LVN_BEGINDRAG, IDC_ANIMLIST, OnBeginDragAnimList)
	ON_NOTIFY(LVN_ENDLABELEDIT, IDC_NODELIST, OnEndlabeleditNodeList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_NODELIST, OnItemChangedNodeList)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_CHILDMODELS, OnItemChangedChildModelList)
	ON_NOTIFY(LVN_KEYDOWN, IDC_ANIMLIST, OnKeyDownAnimList)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_CHILDMODELS, OnItemActivateChildModelList)
	ON_LBN_DBLCLK(IDC_SOCKETLIST, OnDblClkSocketList)
	ON_EN_CHANGE(IDC_FRAMESTRING, OnFrameStringChange)
	ON_MESSAGE(WM_SETMESSAGESTRING, OnSetMessageString)
	ON_MESSAGE(WM_POPMESSAGESTRING, OnPopMessageString)
	ON_MESSAGE(WM_STARTIDLE, OnStartIdle)
	ON_COMMAND(IDC_CREATE_SINGLE_FRAME, OnCreateSingleFrame)
	ON_COMMAND(IDC_RENAME, OnRenameAnim)
	ON_COMMAND(IDC_CONTINUOUS, OnContinuous)
	ON_COMMAND(IDC_DIMENSIONS_BUTTON, OnDimensions)
	ON_COMMAND(ID_REVERSE_ANIMATION, OnReverseAnimation)
	ON_COMMAND(IDC_ANIMATION_FRAMERATE, OnAnimationFramerate)
	ON_COMMAND(IDC_ANIMATIONLENGTH, OnAnimationLength)
	ON_COMMAND(IDC_ANIMATIONINTERPOLAION, OnAnimationInterpolation)
	ON_COMMAND(ID_ADDCHILDMODEL, OnAddChildModel)
	ON_COMMAND(ID_REMOVECHILDMODEL, OnRemoveChildModel)
	ON_COMMAND(ID_ADD_SOCKET, OnAddSocket)
	ON_COMMAND(ID_REMOVE_SOCKET, OnRemoveSocket)
	ON_COMMAND(ID_RENAME_SOCKET, OnRenameSocket)
	ON_COMMAND(ID_PIECE_REMOVE_LODS, OnPieceRemoveLODs)
	ON_COMMAND(ID_PIECE_MERGE, OnPieceMerge)
	ON_EN_CHANGE(IDC_PLAYBACKRATE, OnChangePlaybackRate)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// CModelEditDlg public member functions


ModelSocket* CModelEditDlg::GetSelectedSocket()
{
	int curSel;

	if (!m_pModel)
		return NULL;

	curSel = m_SocketList.GetCurSel();
	if (curSel >= 0 && curSel < (int)m_pModel->NumSockets())
	{
		return m_pModel->GetSocket((DWORD)curSel);
	}
	else
	{
		return NULL;
	}
}


CButton* CModelEditDlg::GetTransformEdit(UINT id)
{
	CWnd *pWnd;

	pWnd = (CWnd*)GetDlgItem(id);
	if (pWnd /*&& pWnd->IsKindOf(RUNTIME_CLASS(CButton))*/)
		return (CButton*)pWnd;
	
	return NULL;
}


BOOL CModelEditDlg::IsButtonSelected(UINT id)
{
	CButton *pButton;

	if (pButton = GetTransformEdit(id))
	{
		return !!(pButton->GetState() & 0x3);
	}
	else
	{
		return FALSE;
	}
}


// The about dialog
void CModelEditDlg::OnHelpAbout() 
{
	CAboutSharedDlg dlg;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	dlg.DoModal(NULL);
}

void CModelEditDlg::InitTaggedArrays()
{
	uint32 i;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		InitTaggedArray(i);
	}
}

void CModelEditDlg::InitTaggedArray(uint32 iAnimInfo)
{
	GetAnimInfo(iAnimInfo)->m_Wnd.InitTaggedArray();
}

void CModelEditDlg::DeleteModel()
{
	if (m_pModel)
	{
		DeleteSocketAttachments();
		
		m_pModel->Term(TRUE); // We want it to delete the child models.
		delete m_pModel;
		m_pModel = NULL;
	
		ResetAnimInfos();
	}
}


void CModelEditDlg::DeleteSocketAttachments()
{
	DWORD i;
	ModelSocket *pSocket;

	
	if (m_pModel)
	{
		// Delete models attached to sockets.
		for (i=0; i < m_pModel->NumSockets(); i++)
		{
			pSocket = m_pModel->GetSocket(i);

			if (pSocket->m_pAttachment)
			{
				delete pSocket->m_pAttachment;
				pSocket->m_pAttachment = NULL;
			}
		}
	}
}


// Sets it between the specified keyframes on the specified animation
static bool SetKeyframePosition(
	AnimTimeRef& TimeRef,
	uint32 iAnim,
	uint32 iFrame1, 
	uint32 iFrame2, 
	float fPercent)
{
	if(!TimeRef.m_pModel)
		return false;

	if(iAnim >= TimeRef.m_pModel->NumAnims())
		return false;

	ModelAnim *pAnim = TimeRef.m_pModel->GetAnim(iAnim);
	if(iFrame1 >= pAnim->NumKeyframes() || iFrame2 >= pAnim->NumKeyframes())
		return false;

	uint32 dwTime1 = pAnim->m_KeyFrames[iFrame1].m_Time;
	uint32 dwTime2 = pAnim->m_KeyFrames[iFrame1].m_Time;
	uint32 dwTime = (uint32)(dwTime1 + (float)(dwTime2 - dwTime1) * fPercent);

	TimeRef.m_Prev.m_iAnim = (uint16)iAnim;
	TimeRef.m_Prev.m_iFrame = (uint16)iFrame1;
	TimeRef.m_Prev.m_Time = dwTime;

	TimeRef.m_Cur.m_iAnim = (uint16)iAnim;
	TimeRef.m_Cur.m_iFrame = (uint16)iFrame2;
	TimeRef.m_Cur.m_Time = dwTime;

	TimeRef.m_Percent = fPercent;
#line 203
	LTASSERT((TimeRef.m_Percent >= 0.0f) && (TimeRef.m_Percent <= 1.0f), "");
	return true;
}

void CModelEditDlg::SetCurrentPosition(
	DWORD iAnimInfo,
	DWORD nKeyframe1, 
	DWORD nKeyframe2, 
	float nPercentBetween)
{
	MEAnimInfo *pInfo;

	
#line 685
	ASSERT(iAnimInfo < NUM_ANIM_INFOS);
	pInfo = &m_AnimInfos[iAnimInfo];
	
	SetKeyframePosition(
		pInfo->m_Tracker.m_TimeRef,
		pInfo->m_Tracker.m_TimeRef.m_Prev.m_iAnim,
		nKeyframe1, 
		nKeyframe2, 
		nPercentBetween);

	if(iAnimInfo == ANIMINFO_MAIN)
	{
		UpdateEditFrameString( );
		UpdateEditFrameTime( );
	}
}
					

void CModelEditDlg::SetCurrentPosition(
	CKeyframeWnd *pWnd,
	DWORD nKeyframe1, 
	DWORD nKeyframe2, 
	float nPercentBetween)
{
	DWORD i;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		if(&m_AnimInfos[i].m_Wnd == pWnd)
		{
			SetCurrentPosition(i, nKeyframe1, nKeyframe2, nPercentBetween);
			break;
		}
	}
}
					

/////////////////////////////////////////////////////////////////////////////
// CModelEditDlg protected member functions

void CModelEditDlg::OnIdle()
{
	// There is nothing to draw while the window is minimized
	if(IsIconic())
		return;

	DWORD dwTime = timeGetTime();

	DWORD msDelta = LTMIN(dwTime - m_LastIdleTime, (DWORD)1000);
	if(msDelta < 16)
		return;

	m_LastIdleTime = dwTime;

	for(uint32 i=0; i < NUM_ANIM_INFOS; i++)
	{
		if(GetAnimInfo(i)->IsAnimPlaying())
		{
			InterpForward(i, (DWORD)((float)msDelta * m_fPlaybackRate));
		}
	}

	m_RenderWnd.Draw();
}

void CModelEditDlg::InterpForward(uint32 iAnimInfo, DWORD msDelta)
{
	AnimTimeRef *pTimeRef;
	MEAnimInfo *pInfo;

	
	pInfo = GetAnimInfo(iAnimInfo);
	pTimeRef = &pInfo->m_Tracker.m_TimeRef;

	// get the current time in the animation
	trk_Update(&pInfo->m_Tracker, msDelta);

	// tell the keyframe window where are are
	pInfo->SetKeyframeWindowTime();
	
	UpdateEditFrameString();
	UpdateEditFrameTime();
}

// {BP 1/20/97}
// Verifies that two model files are similar...
BOOL CModelEditDlg::VerifyModels( Model *pModel1, Model *pModel2 )
{
	if ( !RecurseAndVerifyModels( pModel1->GetRootNode(), pModel2->GetRootNode() ))
		return FALSE;

	return TRUE;
}

BOOL CModelEditDlg::RecurseAndVerifyModels( ModelNode* pNode1, ModelNode* pNode2 )
{
	if ( pNode1->m_Children.GetSize() != pNode2->m_Children.GetSize())
	{
		// models don't match
		return FALSE;
	}

	if ( !LTStrIEquals( pNode1->GetName(), pNode2->GetName() ))
	{
		return FALSE;
	}

	for (DWORD i = 0; i < pNode1->m_Children; i++)
	{
		if (!RecurseAndVerifyModels(pNode1->m_Children[i], pNode2->m_Children[i]))
		{
			return FALSE;
		}
	}

	return TRUE;
}


// ------------------------------------------------------------------------
// load_LTA_Using_FeedBackDialog( filename, memory-allocation-counter )
// helper function to load lta files and showing the load feed-back dialog.
// returns NULL if failed, the alloc'd model file if successful.
// ------------------------------------------------------------------------
Model* CModelEditDlg::load_LTA_Using_FeedBackDialog( const char *pFilename, bool isChildModel  )
{
	void LoadLTAThreadMain( void* pUser );

	//creat the dialog that will exist on this thread to display
	//the status
	CLoadLTADlg LoadDlg( !m_bConfirmLoadDlg );

	//tell it that the thread will now be running
	CLoadLTADlg::SetLoadThreadDone(FALSE);
	CLoadLTADlg::ClearLoadLog();


	//create the parameters for the thread
	CLoadLTAThreadParams Params;
	Params.m_pModel			= NULL;
	Params.m_bChildLoad     = isChildModel;
	Params.m_Filename       = pFilename ;

	// tell the lta translation status thingy what to call when updateing 
	CLTATranslStatus::SetLoadLogCB( CLoadLTADlg::AppendLoadLog );

	//spawn the new thread to handle the loading of the LTA
	unsigned long hThread = _beginthread( LoadLTAThreadMain, 0, &Params );

	if( hThread == -1 )
	{
		MessageBox("Failed to create thread to load LTA", "Error!");
		return FALSE;
	}

	//set the filename
	//LoadDlg.m_sFilename = pathName;
	LoadDlg.m_sFilename = pFilename ;

	//tell the dialog to take control. It will not return until
	//the LTA loading thread has finished and the user has closed
	//it
	LoadDlg.DoModal();

	//unload the parameters that have been modified by the thread
	return  Params.m_pModel;	
}


//this is the thread main function that handles the loading of an LTA file. The parameter
//is a stucture containing a handle to an ifstream, and a pointer to where the model
//will be stored.
void LoadLTAThreadMain( void* pUser )
{
	//get the parameters
	CLoadLTAThreadParams* pParams = (CLoadLTAThreadParams*)pUser;

	//verify the parameters are valid
#line 858
	LTASSERT(pParams, "");

	//load up the model
	if( pParams->m_bChildLoad)
	{
		pParams->m_pModel = ltaLoadChildModel(pParams->m_Filename.c_str());
	}
	else
	{
		pParams->m_pModel = ltaModelLoad(pParams->m_Filename.c_str());
	}

	//tell the dialog we are done, and that it can exit
	CLoadLTADlg::SetLoadThreadDone(TRUE);

	return;
}

// ------------------------------------------------------------------------
BOOL CModelEditDlg::DoLoadModel(const char *pFilename, BOOL bMessage)
{
	CString titleText;
	Model *pModel;
	DWORD i;

	// Files are looked for next to the model
	{
		char szDrive[_MAX_DRIVE];
		char szDir[1024];
		char szPath[1024];
		_splitpath(pFilename, szDrive, szDir, NULL, NULL);
		_makepath(szPath, szDrive, szDir, NULL, NULL);
		SetCurrentDirectory(szPath);
	}

	// Stop any animations...
	StopAllPlayback();

	BeginWaitCursor();

	// check for lta file. if so call ltaModelLoad 
	// else bomb out.
	if( IsFilenameLTAExt(pFilename )  )
	{
		pModel = load_LTA_Using_FeedBackDialog( pFilename  );

		if( pModel == NULL )
		{
			MessageBox("Failed to load lta file","load error");
			return FALSE;
		}
	}
	else 
	{
		// huh? don't know that extention ...
		CString sMsg("The following file has an unknown extension\n\n");
		sMsg += pFilename;
		MessageBox( sMsg, "Load Model Error", MB_OK | MB_ICONERROR );
		EndWaitCursor();
		return FALSE;
	}
	
	// Get rid of the old one.
	DeleteModel();
	m_pModel = pModel;
	m_strFilename = pFilename;

	//check and make sure animation dimensions are valid now
	CheckValidAnimationDims();

	// init dialog controls
	FillAnimList();
	FillNodeList();
	FillSocketList();
	FillChildModelList();
	FillPieceList( &m_PieceList, m_pModel );

	m_AnimList.SetItemState(0, LVIS_SELECTED, LVIS_SELECTED);
	for (i = 1; i < (DWORD)m_AnimList.GetItemCount(); i++)
		m_AnimList.SetItemState((int)i, 0, LVIS_SELECTED);

	// Init animations..
	OnSelChangeAnimList();

	m_RenderWnd.AllocSelections( m_pModel->NumPieces(), m_pModel->NumNodes());

	// enable appropriate windows
	EnableModelControls(true);

	m_bChangesMade = FALSE;

	titleText.FormatMessage(IDS_TITLE_TEXT, pFilename);
	SetWindowText((LPCTSTR)titleText);

	m_pModel->SetFilename( pFilename );

	if (m_pModel->NumAnims() > 0)
	{
		static const float kfMaxFOV = 89.99f;

		//make sure that we never go beyond a valid FOV
		if( m_RenderWnd.m_DrawStruct.m_FOV > kfMaxFOV )
		{
			m_RenderWnd.m_DrawStruct.m_FOV = kfMaxFOV;
		}

		AnimInfo* pAnimInfo = NULL;
		if (m_pModel->CalcNumChildModelAnims(true) > 0)
			pAnimInfo = m_pModel->GetAnimInfo(0);

		m_RenderWnd.m_Camera.Reset();

		// move the camera back until the model can be seen
		float fHalfFOV = m_RenderWnd.m_DrawStruct.m_FOV * 0.5f;
		float mag = 1.0f;

		if (m_pModel && m_pModel->GetAnimInfo(0) && m_pModel->GetAnimInfo(0)->m_pAnim)
		{
			mag = m_pModel->GetAnimInfo(0)->m_pAnim->m_vDims.Mag();
		}
		mag = LTMAX(mag, 50.0f);

		float fTan = LTTan( MATH_DEGREES_TO_RADIANS(fHalfFOV) );
		float fDist = (fTan != 0.0f) ? (mag / fTan) : mag;
		m_RenderWnd.m_Camera.m_Position.z = -fDist;
		m_RenderWnd.m_Scale = m_RenderWnd.m_Camera.m_Position.z / -200.0f;

		m_RenderWnd.m_Camera.LookAtPoint(LTVector(0.0f, 0.0f, 0.0f));
	}
	else
	{
		m_RenderWnd.m_Scale = 1.0f;
	}

	UpdateEditFrameString( );
	UpdateEditFrameTime( );

	SetCurrentLOD(0.0f);
	InitTheScrollBar(GetModelMaxLODDist(m_pModel));

	CheckChildModels();

	// Load the sockets that are defined in the registry
	CRegMgr regMgr;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Attachments", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = 256;
		CString csAttachment;
		for (i = 0; i < m_pModel->NumSockets(); i++)
		{
			ModelSocket *pSocket = m_pModel->GetSocket(i);
			if (!pSocket)
				continue;
			dwSize = 256;
			if (regMgr.Get(pSocket->GetName(), csAttachment.GetBufferSetLength(dwSize), dwSize) != NULL)
			{
				csAttachment.ReleaseBuffer(-1);

				if (pSocket->m_pAttachment)
					delete pSocket->m_pAttachment;
				pSocket->m_pAttachment = NULL;

				if (!csAttachment.IsEmpty())
				{
					const TCHAR* filename = csAttachment ;
					if( IsFilenameLTAExt( filename ) )
					{
						Model *pModel = load_LTA_Using_FeedBackDialog( filename, false  );
						if( pModel != NULL )
						{
							pSocket->m_pAttachment = pModel ;
						}
				}
				}
			}
		}
	}
	
	// [TMG] Update the dimensions dialog	
	if (m_pDimensionDlg)
	{
		m_pDimensionDlg->m_pModel = m_pModel;
	}

	m_PhysicsDlg.SetModel(m_pModel);

	EndWaitCursor();

	theApp.GetRecentMenuMgr().AddFile(pFilename);
	
	return TRUE;// Success !!
}


void CModelEditDlg::CheckChildModels()
{
	Model *pModel = m_pModel;
	if(!pModel)
		return;

	for(uint32 i=0; i < pModel->NumChildModels(); i++)
	{
		ChildInfo *pChild = pModel->GetChildModel(i);

		if(!pChild->m_pModel)
		{
			CString str;
			str.FormatMessage(IDS_CANT_LOAD_CHILD_MODEL, pChild->m_sFilename.c_str());
			DoMessageBox(str, MB_OK);
		}
	}
}

// fill a piece list with a given models pieces
void CModelEditDlg::FillPieceList( CLTWinTreeMgr* tree, Model* model )
{
	DWORD i;
	char buf[256];

	tree->ClearSelection();
	tree->DeleteTree();

	if( !model )
		return;

	for( i = 0; i < model->NumPieces(); i++ )
	{
		// get the current piece
		ModelPiece* curPiece = model->GetPiece( i );
		if( !curPiece )
		{
#line 1124
			LTASSERT(0, "");
			continue;
		}

		// add the parent to the tree control
		PieceListItem* item = new PieceListItem( curPiece->GetName() );
		item->m_LOD = -1;
		item->m_PieceNum = i;
		item->SetTextEditable( TRUE );
		CLTWinTreeKey parent = tree->AddItem( item, NULLITEM, FALSE );

		for( uint32 j = 0; j < curPiece->NumLODs(); j++ )
		{
			LTSNPrintF( buf, LTARRAYSIZE(buf), "%.2f", curPiece->m_LODDists[j] );
			item = new PieceListItem( buf );
			item->m_LOD = j;
			item->m_PieceNum = i;
			item->SetTextEditable( FALSE );
			tree->AddItem( item, parent, FALSE );
		}
	}
}


void CModelEditDlg::FillNodeList()
{
	DWORD i;
	ModelNode *pNode;


	m_NodeList.DeleteAllItems();
	
	if (m_pModel)
	{
	m_bFillingNodeList = TRUE;
	g_bUpdateNodeFlags = false;

		for (i = 0; i < m_pModel->NumNodes(); i++)
		{
			pNode = m_pModel->GetNode(i);
			
			m_NodeList.InsertItem(i, pNode->GetName());
			m_NodeList.SetCheck((int)i, !!(pNode->m_Flags & MNODE_ROTATIONONLY));
		}

	m_bFillingNodeList = FALSE;
	g_bUpdateNodeFlags = true;
	}
}


void CModelEditDlg::FillSocketList(BOOL bPreserveSel)
{
	DWORD i;
	ModelSocket *pSocket;
	int iLastSel;

	
	iLastSel = m_SocketList.GetCurSel();

	m_SocketList.ResetContent();

	if (!m_pModel)
		return;

	for (i=0; i < m_pModel->NumSockets(); i++)
	{
		pSocket = m_pModel->GetSocket(i);

		m_SocketList.AddString(pSocket->GetName());
	}

	if (bPreserveSel)
	{
		m_SocketList.SetCurSel(iLastSel);
	}
	else
	{
		m_SocketList.SetCurSel(0);
	}
}


void CModelEditDlg::FillAnimList()
{
	DWORD i;

	m_AnimList.DeleteAllItems();

	if (m_pModel)
	{
		for (i = 0; i < m_pModel->m_Anims; i++)
		{
			m_AnimList.InsertItem(i, m_pModel->GetAnim(i)->GetName());
			m_AnimList.SetCheck(i, (m_pModel->GetAnimInfo(i))->GetAnimOwner() == m_pModel);
		}
	}
}


void CModelEditDlg::FillChildModelList()
{
	g_bUpdateChildFlags = false;

	m_ChildModelList.DeleteAllItems();

	if (m_pModel)
	{
		for (uint32 i=0; i < m_pModel->NumChildModels(); i++)
		{
			ChildInfo *pChild = m_pModel->GetChildModel(i);

			if(pChild != m_pModel->GetSelfChildModel())
			{
				int iItem = m_ChildModelList.InsertItem(i, pChild->m_sFilename.c_str());
				m_ChildModelList.SetCheck(iItem, pChild->m_bEmbedded);
			}
		}
	}

	g_bUpdateChildFlags = true;
}


void CModelEditDlg::InitTheScrollBar(float max_dist )
{
	
	m_LODSlider.m_ScrollBar       = (CScrollBar*)GetDlgItem(IDC_LOD_SCROLL);

	m_LODSlider.m_CurrentValue = (CMyEdit*)GetDlgItem(IDC_CURRENT_DIST);
	m_LODSlider.m_MaxDist          = GetDlgItem(IDC_MAX_DIST);
	m_LODSlider.m_MinDist          = GetDlgItem(IDC_MIN_DIST);

	SCROLLINFO info;

	if (m_LODSlider.m_ScrollBar)
	{
		info.cbSize = sizeof(info);
		info.fMask = SIF_ALL;
		info.nMin = 0;
		info.nMax = (int)max_dist ;
		info.nPage = 1;
		info.nPos = info.nTrackPos = 0;
		
		m_LODSlider.m_ScrollBar->SetScrollInfo(&info);
	}

	m_LODSlider.SetMinDist(0);
	m_LODSlider.SetMaxDist(max_dist);
	m_LODSlider.SetCurrentValue(0);

}



/////////////////////////////////////////////////////////////////////////////
// CModelEditDlg message handlers

LONG CModelEditDlg::OnStartIdle (UINT, LONG)
{
	static BOOL bFirst=TRUE;

	// Handle startup options (we do it in the idle handler so we can do MessageBox).
	if (bFirst)
	{
		bFirst = FALSE;

		CModelEditApp* pApp = (CModelEditApp*)AfxGetApp();
		if (pApp && !pApp->GetCommandLineInfo().m_strFileName.IsEmpty())
		{
			DoLoadModel(pApp->GetCommandLineInfo().m_strFileName, FALSE);
		}
	}

	MSG msg;
	if (!PeekMessage(&msg, GetSafeHwnd(), 0,0, PM_NOREMOVE))
		OnIdle();
	m_cWinIdle.NextIdle();

	return 0;
}


BOOL CModelEditDlg::OnInitDialog()
{
	UINT keyframeWndIDs[NUM_ANIM_INFOS] =
	{
		IDC_KEYFRAME1,
		IDC_KEYFRAME2
	};
	uint32 i;
	MEAnimInfo *pInfo;


	// Run in a low-priority thread so we're friendly in the background..
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);


	CDialog::OnInitDialog();

	HICON hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_MOVEMENTENCODING), IMAGE_ICON, 14, 14, 0);
	m_btnMovementEncoding.SetIcon(hIcon);

	m_ToolTip.Create(this);
	m_ToolTip.Activate(TRUE);
	m_ToolTip.AddTool(&m_btnMovementEncoding, "Movement Encoding");
	m_ToolTip.AddTool(&m_PlaybackRateEdit, "Playback Rate (multiplier)");

	CRect rect;

	// Set up the node view
	m_NodeList.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);
	m_NodeList.GetWindowRect(&rect);
	m_NodeList.InsertColumn(0, "Nodes", LVCFMT_LEFT, rect.Width() - 21);

	// Set up the child model view
	m_ChildModelList.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);
	m_ChildModelList.GetWindowRect(&rect);
	m_ChildModelList.InsertColumn(0, "ChildModel", LVCFMT_LEFT, rect.Width() - 21);

	// Set up the piece view
	m_PieceList.SubclassDlgItem( IDC_PIECES, this );
	m_PieceList.EnableMultiSelect( TRUE );
	m_PieceList.EnableEditText( TRUE );

	// Set up the animation list
	m_AnimList.SetDropNotify(this, (FDragListCallback)OnDropAnimList);
	m_AnimList.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_INFOTIP);
	m_AnimList.GetWindowRect(&rect);
	m_AnimList.InsertColumn(0, "Name", LVCFMT_LEFT, rect.Width() - 21);

	// Setup the trackers.
	AddTracker(this, RGB(255,0,0), IDC_SOCKETROTRIGHT, RT_ROTATION, 0);
	AddTracker(this, RGB(0,255,0), IDC_SOCKETROTUP, RT_ROTATION, 1);
	AddTracker(this, RGB(0,0,255), IDC_SOCKETROTFORWARD, RT_ROTATION, 2);
	AddTracker(this, RGB(255,0,0), IDC_SOCKETPOSRIGHT, RT_POSITION, 0);
	AddTracker(this, RGB(0,255,0), IDC_SOCKETPOSUP, RT_POSITION, 1);
	AddTracker(this, RGB(0,0,255), IDC_SOCKETPOSFORWARD, RT_POSITION, 2);

	m_hAccel = LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_ACCELERATOR1));
	SetFocus();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	
	// Initialize the Bitmap Buttons

	m_btnPrevKey.AutoLoad (IDC_PREVKEY, this);
	m_btnStop.AutoLoad (IDC_STOP, this);
	m_btnFPlay.AutoLoad (IDC_FPLAY, this);
	m_btnNextKey.AutoLoad (IDC_NEXTKEY, this);

	CheckDlgButton (IDC_CAMERA_FOLLOW, TRUE);

	// create the render window

	CWnd* pStaticWnd = GetDlgItem (IDC_RENDER);
	CRect rcStatic;
	pStaticWnd->GetWindowRect (rcStatic);
	ScreenToClient (rcStatic);
	if (!m_RenderWnd.CreateEx (WS_EX_STATICEDGE, NULL, "Render Window", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE, rcStatic, this, -1, NULL))
	{
		MessageBox ("Could not create render window", NULL, MB_OK);
		EndDialog (-1);
	}

	/*
	m_RenderWnd.SetWireframe (IsDlgButtonChecked (IDC_WIREFRAME));
	m_RenderWnd.SetCameraFollow (IsDlgButtonChecked (IDC_CAMERA_FOLLOW));
	m_RenderWnd.DrawDims (IsDlgButtonChecked (IDC_DIMS));
	m_RenderWnd.DrawModelBox (IsDlgButtonChecked (IDC_MODEL_BOX));
	m_RenderWnd.DrawAnimBox (IsDlgButtonChecked (IDC_ANIM_BOX));
	*/

	// t.f important
	m_RenderWnd.m_bCameraFollow = TRUE;
	m_RenderWnd.m_DrawStruct.m_bWireframe = FALSE;
	m_RenderWnd.m_DrawStruct.m_bNormals = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDrawModel = TRUE;
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDims = FALSE;
	m_RenderWnd.m_DrawStruct.m_bAnimBox = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights = FALSE;
	m_RenderWnd.m_DrawStruct.m_bMovementEncoding = false;
	m_RenderWnd.m_DrawStruct.m_bDrawSkeleton = FALSE;

	m_RenderWnd.m_DrawStruct.m_bDrawSockets = FALSE;
	m_RenderWnd.m_DrawStruct.m_bDrawAttachments = FALSE;
	m_RenderWnd.m_DrawStruct.m_bSolidAttachments = TRUE;

	m_RenderWnd.m_DrawStruct.m_FOV = CalcFOV();
	// Update the registry with the FOV, just in case it's not there..
	SetFOV(m_RenderWnd.m_DrawStruct.m_FOV);
	
	InitTheScrollBar(0);

	
	
	// create the keyframe windows.
	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		pInfo = GetAnimInfo(i);

		// Create the keyframe window.
		if(pStaticWnd = GetDlgItem (keyframeWndIDs[i]))
		{
			pStaticWnd->GetWindowRect (rcStatic);
			ScreenToClient (rcStatic);
			if (!pInfo->m_Wnd.Create (NULL, "Keyframe Window", WS_CHILD | WS_VISIBLE, rcStatic, this, -1, NULL))
			{
				MessageBox ("Could not create keyframe window", NULL, MB_OK);
				EndDialog (-1);
			}
		}

	}

	// disable appropriate windows 
	EnableModelControls(false);

	// Start the idle loop (Note : It is currently set to not idle more quickly than every 20ms)
	m_cWinIdle.StartIdle(GetSafeHwnd(), WM_STARTIDLE, 0,0, 20);
	m_cWinIdle.NextIdle();

	UpdateEditFrameString( );
	UpdateEditFrameTime( );

	// Create the import string keys dialog

	m_pImportStringKeyDlg = new CImportStringKeysDlg;
	m_pImportStringKeyDlg->Create(IDD_IMPSTRINGKEYS, this);	

	CreateStatusBar();
	RecalcLayout();
	LoadWindowSettings();

	m_PhysicsDlg.Create(IDD_PHYSICS, this);

	m_bFirstPaint = true;

	CModelEditApp* pApp = (CModelEditApp*)AfxGetApp();
	if(pApp && !pApp->ProcessCommandLine())
		EndDialog(0);

	return TRUE;
}


// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CModelEditDlg::OnPaint() 
{
	CRect rect;
	CBrush brush;
	CPaintDC dc(this); // device context for painting


	if (IsIconic())
	{
		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}

	if(m_bFirstPaint == true)
	{
		LoadLastModel();
		m_bFirstPaint = false;
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CModelEditDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}


void CModelEditDlg::OnLoadModel() 
{
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	// Look up the open directory in the registry
	CRegMgr regMgr;
	CString csOpenDir;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "OpenDir", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = MAX_PATH + 1;
		regMgr.Get("Model", csOpenDir.GetBufferSetLength(dwSize), dwSize);
		csOpenDir.ReleaseBuffer(-1);
	}

	CString sExt;
	sExt.Format("*.%s;*.%s", RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED);
	csOpenDir += sExt;

	// get the filename
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Model, eFileFilter_All);

	CFileDialog dlg (TRUE, RESEXT_MODEL_COMPRESSED, (csOpenDir.GetLength()) ? (LPCTSTR)csOpenDir : NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);

	if (dlg.DoModal() != IDOK)
	{ 
		return;
	}

	// Store the open directory in the registry
	csOpenDir = dlg.GetPathName();
	csOpenDir = csOpenDir.Left(csOpenDir.GetLength() - dlg.GetFileName().GetLength());
	regMgr.Set("Model", (LPCTSTR)csOpenDir);
	
	CString pathName = dlg.GetPathName() ;

	m_sModelPath = pathName;
	DoLoadModel(pathName);

	// The directories and the source control of the project of the model
	LPCTSTR pszModelPath = m_sModelPath;
	LocateProject(pszModelPath, m_ProjectDirInfo, true);
	CSharedSourceControlMgr::GetSingleton().SetProject(m_ProjectDirInfo);
}


// import custom lods from another model file
void CModelEditDlg::OnImportLODs()
{
	if( !VerifyModelOpen( "Import LODs" ) )
		return;

	IdleChanger idle( &m_cWinIdle, IDLE_DIALOG_DELAY );

	// Look up the open directory in the registry
	CRegMgr regMgr;
	CString openDir;
	if( regMgr.Init( szRegKeyCompany, szRegKeyApp, szRegKeyVer, "OpenDir", HKEY_CURRENT_USER ) )
	{
		UINT32 dwSize = MAX_PATH + 1;
		regMgr.Get( "Model", openDir.GetBufferSetLength( dwSize ), dwSize );
		openDir.ReleaseBuffer( -1 );
	}
	CString sExt;
	sExt.Format("*.%s;*.%s", RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED);
	openDir += sExt;

	// get the filename
	std::string filter;
	BuildFileFilter(filter, 2, eFileFilter_Model, eFileFilter_All);

	CFileDialog fileDlg( TRUE, RESEXT_MODEL_COMPRESSED, (openDir.GetLength()) ? (LPCTSTR)openDir : NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, filter.c_str(), this );
	if( fileDlg.DoModal() != IDOK )
		return;
	CString pathName = fileDlg.GetPathName() ;

	// load the model
	Model* model;
	CLTAReader inFile;

	BeginWaitCursor();

	inFile.Open( pathName, CLTAUtil::IsFileCompressed( pathName ) );
	
	if( inFile.IsValid() )
	{
		model = ltaModelLoad( inFile, false );

		if( !model )
		{
			DoMessageBox( "Error loading model.", MB_OK|MB_ICONERROR );
			return;
		}
	}

	EndWaitCursor();

	// launch the import lods dialog
	CImportLODDlg dlg;

	dlg.m_ImportModel = model;
	dlg.m_CurrentModel = m_pModel;
	dlg.m_ModelEditDlg = this;

	if( dlg.DoModal() != IDOK )
	{
		delete model;
		return;
	}

	// process the selected import LODs
	const vector<PieceLODInfo>& selection = dlg.m_Selection;
	int numSelected = selection.size();

	int numGoodAdds = 0;		// number of imported LODs that were added successfully
	int numBadMatches = 0;		// number of imported LODs that don't match an existing piece by name
	int numBadNodes = 0;		// number of imported LODs that failed to find matching nodes
	int numBadAdds = 0;			// number of imported LODs that failed to import for some other reason

	for( int i = 0; i < numSelected; i++ )
	{
#line 1681
		LTASSERT( selection[i].m_ModelPiece && selection[i].m_PieceLOD, "" );

		// find the matching piece by name
		const char* pieceName = selection[i].m_ModelPiece->GetName();
		ModelPiece* curPiece = m_pModel->FindPiece( pieceName );

		// didn't find a matching piece by name
		if( !curPiece )
		{
			numBadMatches++;
			continue;
		}

		// create a new LOD and isolate its vertex weights
		PieceLOD newLOD;
		newLOD = *(selection[i].m_PieceLOD);

		for( uint32 curVert = 0; curVert < newLOD.m_Verts.GetSize(); curVert++ )
		{
			int numWeights = newLOD.m_Verts[curVert].m_nWeights;

			if( numWeights > 0 )
			{
				newLOD.m_Verts[curVert].m_Weights = new NewVertexWeight[numWeights];
				for( int curWeight = 0; curWeight < numWeights; curWeight++ )
				{
					newLOD.m_Verts[curVert].m_Weights[curWeight] = selection[i].m_PieceLOD->m_Verts[curVert].m_Weights[curWeight];
				}
			}
		}

		// attemp to remap the node indices on the imported LOD
		if( !newLOD.RemapNodeIndices( m_pModel ) )
		{
			numBadNodes++;
			continue;
		}

		newLOD.m_pModel = m_pModel;

		// attempt to add the LOD
		float dist = selection[i].m_ModelPiece->GetLODDist( selection[i].m_LODNum );

		uint32 addSuccess = curPiece->AddLOD( newLOD, dist );

		if( addSuccess == 0 )
		{
			numBadAdds++;
			continue;
		}

		numGoodAdds++;
	}

	delete model;

	if( numSelected == 0 )
		return;

	// report on the import operation
	CString importReport;
	CString tmpReport;

	tmpReport.Format( "Successfully added %d Piece LOD%s to the model.", numGoodAdds, (numGoodAdds == 1) ? "" : "s" );
	importReport += tmpReport;

	if( numBadMatches > 0 )
	{
		tmpReport.Format( "\nFailed to add %d Piece LOD%s because no pieces matched by name.", numBadMatches, (numBadMatches == 1) ? "" : "s" );
		importReport += tmpReport;
	}

	if( numBadNodes > 0 )
	{
		tmpReport.Format( "\nFailed to add %d Piece LOD%s because matching nodes couldn't be found.", numBadNodes, (numBadNodes == 1) ? "" : "s" );
		importReport += tmpReport;
	}

	if( numBadAdds > 0 )
	{
#line 1761
		LTASSERT(0, "");
		tmpReport.Format( "\nFailed to add %d Piece LOD%s for an unknown reason.", numBadAdds, (numBadAdds == 1) ? "" : "s" );
		importReport += tmpReport;
	}

	// update the piece list if any LODs were added
	if( numGoodAdds > 0 )
	{
		// reload the piece tree
		FillPieceList( &m_PieceList, m_pModel);

		// adjust the LOD slider
		float maxLODDist = GetModelMaxLODDist( m_pModel );
		InitTheScrollBar( maxLODDist );
		SetCurrentLOD( 0.0f );

		SetChangesMade();
	}

	DoMessageBox( importReport, MB_OK );
}


// ------------------------------------------------------------------------
// OnImport stuff from other data files.
// The lta part could be vastly improved by accessing the parts of the
// lta that are needed instead of loading up the whole model and tossing 
// unwanted stuff out. For now this will stand
// ------------------------------------------------------------------------
void CModelEditDlg::OnImport() 
{
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	char msg[256];
	DWORD i, nFound;
    uint32 j;
	ModelAnim *pNewAnim;
	ModelSocket *pSocket, *pOtherSocket;
	WeightSet *pWeightSet, *pOtherWeightSet;
	uint32 iWeightSetIndex;

	// Make sure we have a model loaded
	if (!VerifyModelOpen("Import"))
		return;

	// Look up the open directory in the registry
	CRegMgr regMgr;
	CString csOpenDir;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "OpenDir", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = MAX_PATH + 1;
		regMgr.Get("Model", csOpenDir.GetBufferSetLength(dwSize), dwSize);
		csOpenDir.ReleaseBuffer(-1);
	}

	CString sExt;
	sExt.Format("*.%s;*.%s", RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED);

	// Strip the extension...
	const char* pExt = strrchr(csOpenDir,'.'); 
	if (pExt) 
	{ 
		csOpenDir.TrimRight(pExt); 
	}
	csOpenDir += sExt;

	// get the filename
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Model, eFileFilter_All);

	CImportAnimation dlg(TRUE, RESEXT_MODEL_COMPRESSED, (csOpenDir.GetLength()) ? (LPCTSTR)csOpenDir : NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_ALLOWMULTISELECT, sFilter.c_str(), this);
	if (dlg.DoModal() != IDOK)
	{
		return;
	}

	POSITION startPos = dlg.GetStartPosition();

	if (m_pImportStringKeyDlg)
	{
		m_pImportStringKeyDlg->Clear();
		m_pImportStringKeyDlg->ShowWindow(SW_SHOW);
	}

	// Store the open directory in the registry
	csOpenDir = dlg.GetPathName();
	csOpenDir = csOpenDir.Left( csOpenDir.GetLength() - dlg.GetFileName().GetLength() );
	regMgr.Set("Model", (LPCTSTR)csOpenDir);

	while (startPos)
	{
		CString sFileName = dlg.GetNextPathName(startPos);

		m_pImportStringKeyDlg->AddMsg("----------------------------------------\r\n", 128, 0, 0);

		CString sMsg;
		sMsg.Format("Loading %s\r\n", sFileName);
		m_pImportStringKeyDlg->AddMsg(sMsg, 0, 0, 0);

		CLTAReader InFile;
		InFile.Open(sFileName, CLTAUtil::IsFileCompressed(sFileName));

		if (InFile.IsValid())
		{
			Model *pModel = ltaModelLoad(InFile, false);
			if (pModel)
			{
				// these import options require matching models
				if( !VerifyModels( m_pModel, pModel ) )
				{
					if (m_pImportStringKeyDlg)
					{
						CString sMsg;
						sMsg.Format("%s model geometry does not match, cannot import.\r\n", sFileName);
						m_pImportStringKeyDlg->AddMsg(sMsg, 0, 0, 0);
					}
				}
				else
				{
					// Import the weight sets
					if (dlg.m_bImportWeightSets)
					{
						BeginWaitCursor();
						nFound = 0;
						for (i=0; i < pModel->NumWeightSets(); i++)
						{
							pWeightSet = pModel->GetWeightSet(i);

							pOtherWeightSet = m_pModel->FindWeightSet(pWeightSet->GetName(), &iWeightSetIndex);
							if (pOtherWeightSet)
								m_pModel->RemoveWeightSet(iWeightSetIndex);

							pOtherWeightSet = new WeightSet(m_pModel);
							if (!pOtherWeightSet)
								continue;

							pOtherWeightSet->SetName(pWeightSet->GetName());
							if (!pOtherWeightSet->m_Weights.CopyArray(pWeightSet->m_Weights))
							{
								delete pOtherWeightSet;
								continue;
							}

							if (!m_pModel->AddWeightSet(pOtherWeightSet))
							{
								delete pOtherWeightSet;
								continue;
							}

							++nFound;
						}

						LTSNPrintF(msg, LTARRAYSIZE(msg), "Imported %d weight sets.\r\n", nFound);

						if (m_pImportStringKeyDlg)
						{
							m_pImportStringKeyDlg->AddMsg(msg, 0, 0, 0);
						}

						EndWaitCursor();
					}
				}

				// now allocate new array for anims
				if ( dlg.m_bImportAnimations )
				{
					CNodeMap NodeMap;
					NodeMap.Init(m_pModel, pModel);

					for (i=0; i < pModel->NumAnims(); i++)
					{
						if (!pModel->GetAnimInfo(i)->IsParentModel())
							continue;

						pNewAnim = new ModelAnim(m_pModel);
						if (pNewAnim->CopyAnim(pModel->GetAnim(i), NodeMap))
						{
							m_pModel->AddAnim(pNewAnim, m_pModel->GetSelfChildModel());
						}
						else
						{
							delete pNewAnim;
						}
					}

					// add the animations to the listbox
					FillAnimList();

					// re-allocate the tagged array
					InitTaggedArrays();

					// let the user know
					if (m_pImportStringKeyDlg)
					{
						CString sMsg;
						sMsg.Format("Anims from %s imported\r\n", sFileName);
						m_pImportStringKeyDlg->AddMsg(sMsg, 0, 0, 0);
					}
					m_bChangesMade = TRUE;
				}

				// Import sockets (doesn't matter if models don't match)
				if (dlg.m_bImportSockets)
				{
					BeginWaitCursor();

					nFound = 0;
					for (i=0; i < pModel->NumSockets(); i++)
					{
						pSocket = pModel->GetSocket(i);
						pOtherSocket = m_pModel->FindSocket(pSocket->GetName());
				
						if (pOtherSocket)
						{
							++nFound;
							pOtherSocket->m_Transform.m_vPos = pSocket->m_Transform.m_vPos;
							pOtherSocket->m_Transform.m_rRot = pSocket->m_Transform.m_rRot;
							pOtherSocket->m_Transform.m_fScale = pSocket->m_Transform.m_fScale;
						}
						else if (m_pModel->FindNode(pModel->GetNode(pSocket->m_iNode)->GetName(), &j))
						{
							pOtherSocket = new ModelSocket;
							pOtherSocket->m_iNode = j;
							pOtherSocket->SetName(pSocket->GetName());
							pOtherSocket->m_Transform.m_vPos = pSocket->m_Transform.m_vPos;
							pOtherSocket->m_Transform.m_rRot = pSocket->m_Transform.m_rRot;
							pOtherSocket->m_Transform.m_fScale = pSocket->m_Transform.m_fScale;
							if (m_pModel->AddSocket(pOtherSocket))
								++nFound;
							else
								delete pOtherSocket;											
						}
					}

					if (nFound)
						FillSocketList(TRUE);

					LTSNPrintF(msg, LTARRAYSIZE(msg), "Imported %d sockets.\r\n", nFound);

					if (m_pImportStringKeyDlg)
					{
						m_pImportStringKeyDlg->AddMsg(msg, 0, 0, 0);
					}

					EndWaitCursor();
				}

				delete pModel;
			}
		}
	}
}



// ------------------------------------------------------------------------
// Save, then call external packer with d3d bound args
// ------------------------------------------------------------------------
void CModelEditDlg::OnSaveAndCompile()
{
	CompileD3D( true );
}

void CModelEditDlg::CompileD3D( bool saveBeforeCompile )
{
	if( !VerifyModelOpen("Compile for D3D") )
		return;

	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if( saveBeforeCompile )
		OnSave();

	// WinPacker is going to write the packed model
	std::string sPackedFile = m_strFilename;
	CResExtUtil::SetFileExtension( sPackedFile, RESEXT_MODEL_PACKED );
	const char* pszPackedFile = sPackedFile.c_str();
	CSharedSourceControlMgr::GetSingleton().EditFile( pszPackedFile );

	// check for WinPacker in the launch directory
	CString szRunPath = g_szStartPath;
	CString szRun = szRunPath + "\\WinPacker.exe";
	CFileStatus fileStatus;
	if( !CFile::GetStatus( szRun, fileStatus ) )
	{
		// couldn't find it there, check the directory that modeledit is in
		szRunPath = g_szExePath;
		szRun = szRunPath + "\\WinPacker.exe";
		if( !CFile::GetStatus( szRun, fileStatus ) )
		{
			MessageBox( "Error: Could not locate WinPacker.exe\nCheck that Model_Packer.exe is located in\nthe ModelEdit launch dir,\nor in the same directory as ModelEdit.exe", "File Error", MB_OK | MB_ICONEXCLAMATION );
			return;
		}
	}

	CString szParams;
	szParams.Format( "-File %s -SkipPropDlg -PauseOnWarnings -hWnd %d", m_strFilename, GetSafeHwnd() );

	if( (int)ShellExecute( m_hWnd, "open", szRun, szParams, szRunPath, SW_SHOWNORMAL ) <= 32 )
	{
		MessageBox( "Error: Could not launch WinPacker.exe", "File Error", MB_OK | MB_ICONEXCLAMATION );
		return;
	}
}


int CModelEditDlg::DoMessageBox(UINT idString, int style)
{
	CString str, caption;

	str.LoadString(idString);
	caption.LoadString(IDS_MODELEDIT_CAPTION);
	return MessageBox(str, caption, style);
}


int CModelEditDlg::DoMessageBox(LPCTSTR pStr, int style)
{
	CString caption;

	caption.LoadString(IDS_MODELEDIT_CAPTION);
	return MessageBox(pStr, caption, style);
}


BOOL CModelEditDlg::GetEditAnimInfo(DWORD *pAnimIndex, DWORD *pKeyframeIndex, bool bAllowChildAnims)
{
	DWORD iAnim, iKeyframe;

	if(!m_pModel)
		return FALSE;

	iAnim = m_AnimInfos[0].CurAnimIndex();
	if(iAnim >= m_pModel->NumAnims())
		return FALSE;

	if(!bAllowChildAnims && !m_pModel->GetAnimInfo(iAnim)->IsParentModel())
		return FALSE;

	iKeyframe = m_AnimInfos[0].CurKeyframe();
	if(iKeyframe >= m_pModel->GetAnim(iAnim)->NumKeyframes())
		return FALSE;

	if(pAnimIndex)
		*pAnimIndex = iAnim;

	if(pKeyframeIndex)
		*pKeyframeIndex = iKeyframe;

	return TRUE;
}

// ------------------------------------------------------------------------
bool CModelEditDlg::DoSave(const char *pFilename)
{
	DWORD i, j, nParentAnims;
	ModelAnim *pAnim, *pTest;
	CString str;
	int ret;

	if (!m_pModel)
		return false;

	// The project can be a different one than the one of the model that was opened
	LocateProject(pFilename, m_ProjectDirInfo, true);
	CSharedSourceControlMgr::GetSingleton().SetProject(m_ProjectDirInfo);

	//make sure that the artists have valid dimensions
	CheckValidAnimationDims();

	// Look for duplicate animation names. These can cause problems.
	m_pModel->ForceAnimOrder();
	
	nParentAnims = m_pModel->CalcNumParentAnims();
	for(i=0; i < nParentAnims; i++)
	{
		pAnim = m_pModel->GetAnimInfo(i)->m_pAnim;

		for(j=0; j < nParentAnims; j++)
		{
			if(i == j)
				continue;

			pTest = m_pModel->GetAnimInfo(j)->m_pAnim;

			if(strcmp(pAnim->GetName(), pTest->GetName()) == 0)
			{
				str.FormatMessage(IDS_DUPLICATE_ANIM_NAME, pAnim->GetName());
				ret = DoMessageBox(str, MB_YESNOCANCEL);
				if(ret == IDCANCEL)
				{
					return false;
				}
				else if(ret == IDYES)
				{
					DoRenameAnim(i);
				}
			}
		}
	}
 
	extern bool ltaSave( const char *, Model *, CLTATranslStatus &, const CProjectDirInfo &);

	// check if we are trying to save an lta type file...
	if( pFilename )
	{
		if( IsFilenameLTAExt( pFilename ) )
		{
			BeginWaitCursor();

			CSharedSourceControlMgr::GetSingleton().EditFile(pFilename);

			CLTATranslStatus status ;
			bool retVal = ltaSave( pFilename, m_pModel, status, m_ProjectDirInfo );

			//make sure that the file saved correctly. If not, odds are it was
			//a read only file, and we should inform the user of it -JohnO
			if(status != CLTATranslStatus::OK)
			{
				char pszError[128];
				LTSNPrintF(pszError, LTARRAYSIZE(pszError), "Error opening %s, The file may be read only", pFilename);
				status.OnError(pszError);
			}

			EndWaitCursor();

			return retVal;
		}
		else
		{
			DoMessageBox( "Unrecognized file extension.  Save failed.", MB_OK );
			return false;
		}
	}

	return false;
}


// Many operations need a model. Offers to open one if there is none.
bool CModelEditDlg::VerifyModelOpen(const char* pszOperation)
{
	if(m_pModel)
		return true;

	if(MessageBox("This operation requires that a model be opened. Currently there is no model open, would you like to open one now?", "Model Not Open", MB_YESNO) == IDNO)
		return false;

	OnLoadModel();

	if(!m_pModel)
		return false;

	CString sMsg;
	sMsg.Format("Would you like to continue on to perform the selected operation of: %s?", pszOperation);

	if(MessageBox(sMsg, "Continue on to Operation", MB_YESNO) == IDNO)
		return false;

	return true;
}

void CModelEditDlg::OnSave() 
{
	if( !VerifyModelOpen("Save Model") )
		return;

	if( DoSave(m_strFilename) )
		m_bChangesMade = false;
}

// ------------------------------------------------------------------------
// Event Handler: OnSaveAs
// ------------------------------------------------------------------------
void CModelEditDlg::OnSaveAs() 
{
	if(!VerifyModelOpen("Save Model As"))
		return;

	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	// Look up the model directory in the registry
	CRegMgr regMgr;
	CString csOpenDir;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "OpenDir", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = MAX_PATH + 1;
		regMgr.Get("Model", csOpenDir.GetBufferSetLength(dwSize), dwSize);
		csOpenDir.ReleaseBuffer(-1);
	}
	// Strip the extension...
	char* pExt = strrchr(csOpenDir,'.'); 
	if (pExt) { csOpenDir.TrimRight(pExt); }
	CString sExt;
	sExt.Format("*.%s;*.%s", RESEXT_MODEL_UNCOMPRESSED, RESEXT_MODEL_COMPRESSED);
	csOpenDir += sExt;

	// get a filename from the user
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Model, eFileFilter_All);

	CFileDialog dlg (FALSE, RESEXT_MODEL_COMPRESSED, (csOpenDir.GetLength()) ? (LPCTSTR)csOpenDir : NULL, OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY, sFilter.c_str(), this);
	if (dlg.DoModal() != IDOK)
	{
		return;
	}
	
	// Store the model directory in the registry
	csOpenDir = dlg.GetPathName();
	csOpenDir = csOpenDir.Left(csOpenDir.GetLength() - dlg.GetFileName().GetLength());
	regMgr.Set("Model", (LPCTSTR)csOpenDir);
	
	if( DoSave( dlg.GetPathName() ) )
	{
		m_strFilename = dlg.GetPathName();
		CString titleText;
		titleText.FormatMessage( IDS_TITLE_TEXT, m_strFilename );
		SetWindowText( (LPCTSTR)titleText );
		m_pModel->SetFilename( m_strFilename );
		m_bChangesMade = false;
	}
}

// ------------------------------------------------------------------------
// Event Handler: OnCancel 
// ------------------------------------------------------------------------
void CModelEditDlg::OnCancel() 
{
	if (m_bChangesMade)
	{
		int nAnswer = MessageBox ("Save changes before exiting?", "Model Editor", MB_YESNOCANCEL | MB_ICONQUESTION);
		
		//determine if the user wanted to not exit
		if(nAnswer == IDCANCEL)
		{
			return;
		}

		//see if they wanted to save
		if (nAnswer == IDYES)
		{
			OnSave();
		}
	}

	SaveWindowSettings();

	m_bEndDialog = TRUE;
	CDialog::OnCancel();
}


void CModelEditDlg::OnStop() 
{
	for(uint32 i=0; i < NUM_ANIM_INFOS; i++)
	{
		GetAnimInfo(i)->StopPlayback();
	}
}

void CModelEditDlg::OnPlayForward() 
{
	for(uint32 i=0; i < NUM_ANIM_INFOS; i++)
	{
		GetAnimInfo(i)->StartPlayback();
	}

	UpdateEditFrameString( );
	UpdateEditFrameTime( );
}

void CModelEditDlg::OnNextKeyframe() 
{
	IncKeyframe(TRUE);
}


void CModelEditDlg::OnPrevKeyframe() 
{
	IncKeyframe(FALSE);
}

int CModelEditDlg::GetSelectedParentAnims(int *pItems, int maxItems)
{
	int i, nRetItems;

	if (!m_pModel)
		return -1;

	nRetItems = 0;
	for (i=0; i < m_AnimList.GetItemCount(); i++)
	{
		if ((i > (int)m_pModel->m_Anims.GetSize()) || (nRetItems >= maxItems))
			break;
		if ((!m_pModel->GetAnimIfOwner(i)) || (m_AnimList.GetItemState(i, LVIS_SELECTED) == 0))
			continue;

		pItems[nRetItems] = i;
		nRetItems++;
	}
	
	return nRetItems;			
}


BOOL CModelEditDlg::HandleButtonUp(int iButton)
{
	if (m_bTracking)
	{
		SetWindowText(m_OldWindowText);
		ShowCursor(TRUE);
		ReleaseCapture();
		m_bTracking = FALSE;
		SetChangesMade();
		return TRUE;
	}

	return FALSE;
}


void CModelEditDlg::StartTracker(uint32 iTracker, CPoint centerPt)
{
	if (iTracker >= m_Trackers.GetSize())
		return;

	m_TotalDelta = 0;
	GetWindowText(m_OldWindowText);
	ShowCursor(FALSE);
	m_bTracking = TRUE;
	m_iCurTracker = iTracker;
	m_LastCursorPos = centerPt;
	m_TrackerCenterPt = centerPt;
	SetCapture();
}


// Moves selected animations up or down, depending on dir.
void CModelEditDlg::MoveAnims(int dir)
{
	int i, j, iTemp, nItems, items[100], nSelection, nDest;
	CString strSelection;
	AnimInfo temp;
	BOOL bChecked;
	
	if ((!m_pModel) || (!dir))
		return;
		
	nItems = GetSelectedParentAnims(items, 100);
	if (nItems == -1)
		return;

	// So we don't have animations pointing at bad data.
	ResetAnimInfos();

	// Process in reverse order for positive directions
	if (dir > 0)
	{
		for (i=0; i < (nItems / 2); i++)
		{
			iTemp = items[i];
			items[i] = items[nItems - (i + 1)];
			items[nItems - (i + 1)] = iTemp;
		}
	}

	for (i=0; i < nItems; i++)
	{
		nSelection = items[i];
		nDest = max(min(nSelection + dir, (int)m_pModel->m_Anims.GetSize() - 1), 0);

		if (nSelection == nDest)
			continue;

		// move the actual anim in the model
		temp = m_pModel->m_Anims[nSelection];
		if (nDest < nSelection)
		{
			for (j=nSelection; j > nDest; j--)
				m_pModel->m_Anims[j] = m_pModel->m_Anims[j - 1];
		}
		else
		{
			for (j=nSelection; j < nDest; j++)
				m_pModel->m_Anims[j] = m_pModel->m_Anims[j + 1];
		}
		m_pModel->m_Anims[nDest] = temp;

		// Move the item in the list
		strSelection = m_AnimList.GetItemText(nSelection, 0);
		bChecked = m_AnimList.GetCheck(nSelection);
		m_AnimList.DeleteItem(nSelection);
		m_AnimList.InsertItem(nDest, strSelection);
		m_AnimList.SetItemState(nDest, LVIS_SELECTED, LVIS_SELECTED);
		m_AnimList.SetCheck(nDest, bChecked);

		m_bChangesMade = TRUE;
	}
}

// (our name)
static bool SortDescending(const int &a, const int &b)
{
	return a > b;
}

void CModelEditDlg::OnAnimDelete() 
{
	if (!m_pModel) 
		return;

	std::vector<int> Anims;
	if (!GetAnimList(Anims))
		return;

	// Sort in descending order.
	std::sort(Anims.begin(), Anims.end(), SortDescending);

	// Make sure we're not deleting them all.
	if (Anims.size() >= m_pModel->NumAnims())
	{
		MessageBox ("Cannot remove all animations from a model file.", "Delete Animation", MB_OK | MB_ICONINFORMATION);
		return;
	}

	// make sure they really want to delete it

	int nAnswer = MessageBox ("Are you sure you want to remove these animations from the model file?", "Delete Animation", MB_YESNO | MB_ICONQUESTION);
	if (nAnswer == IDNO)
	{
		return;
	}

	for (std::vector<int>::iterator it = Anims.begin(); it != Anims.end(); it++)
	{
		m_AnimList.DeleteItem(*it);
		// Delete the animation
		ModelAnim *pAnim = m_pModel->GetAnim(*it);
		if (pAnim)
			delete pAnim;
		// Remove it from the list
		m_pModel->m_Anims.Remove(*it);

		// Update the child models
		for (DWORD j=0; j < m_pModel->NumChildModels(); j++)
		{
			ChildInfo *pChild = m_pModel->GetChildModel(j);
			if ((DWORD)*it < pChild->m_AnimOffset)
				pChild->m_AnimOffset--;
		}
	}

	// Select the first item.
	m_AnimList.SetItemState(0, LVIS_SELECTED, LVIS_SELECTED);
	for (int i = 1; i < m_AnimList.GetItemCount(); i++)
		m_AnimList.SetItemState(i, 0, LVIS_SELECTED);

	ResetAnimInfos();
	
	SetChangesMade();
}



void CModelEditDlg::OnCreateSingleFrame() 
{
	DWORD nAnimation = m_AnimInfos[0].CurAnimIndex();
	DWORD nKeyframe = m_AnimInfos[0].CurKeyframe();
	DWORD i;
	char testName[100];
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	


	if (!m_pModel)
		return;


	StopAllPlayback();


	// get a name for the new model

	CRenameDlg dlg (this);

	// Get a default name.
	for (i=0; i < 1000; i++)
	{
		if (i == 0)
			LTSNPrintF(testName, LTARRAYSIZE(testName), "static_model");
		else
			LTSNPrintF(testName, LTARRAYSIZE(testName), "static_model%d", i);
		
		if (!m_pModel->FindAnim(testName))
		{
			dlg.m_strName = testName;
			break;
		}
	}

	if (dlg.DoModal() == IDCANCEL)
	{
		return;
	}


	// Make a copy of the current anim and strip out all keyframes but the one we want.
	ModelAnim *pAnim;
	ModelAnim *pCopyFrom = m_pModel->GetAnim(nAnimation);
	ChildInfo *pChildInfo = m_pModel->GetAnimInfo(nAnimation)->m_pChildInfo;

	pAnim = new ModelAnim(m_pModel);
	if (!pAnim)
		return;

	if(!pAnim->CopyAnim(pCopyFrom, pChildInfo->m_NodeMap))
		return;
	
	AnimInfo* pNewInfo = m_pModel->AddAnim(pAnim, pChildInfo);

	if (!pNewInfo)
		return;
	
	// Set its name.
	pAnim->SetName(dlg.m_strName);

	//copy over the dimensions
	pNewInfo->m_pAnim->m_vDims = m_pModel->GetAnimInfo(nAnimation)->m_pAnim->m_vDims;
	pNewInfo->m_pAnim->m_fVisRadius = m_pModel->GetAnimInfo(nAnimation)->m_pAnim->m_fVisRadius;
	pNewInfo->m_pAnim->m_vTranslation = m_pModel->GetAnimInfo(nAnimation)->m_pAnim->m_vTranslation;
	pNewInfo->m_pAnim->m_vRotation = m_pModel->GetAnimInfo(nAnimation)->m_pAnim->m_vRotation;

	// Remove the keyframes leading up.
	for (i=0; i < nKeyframe; i++)
	{
		pAnim->RemoveKeyFrame(0);
	}

	// Copy the first keyframe....

	ModelAnim *pFrame = pAnim->CopyKeyFrame(0);
	pAnim->PasteKeyFrame(pFrame, 1);

	// Remove the ones after.
	while(pAnim->NumKeyFrames() > 2)
	{
		pAnim->RemoveKeyFrame(pAnim->NumKeyFrames() - 1);
	}
	pAnim->m_KeyFrames[0].m_Time = 0;
	pAnim->m_KeyFrames[1].m_Time = 200;

	// add the new anim to the list box and select it
	InitTaggedArrays();

	FillAnimList();
	for (i = 0; i < (DWORD)m_AnimList.GetItemCount(); i++)
		m_AnimList.SetItemState((int)i, 0, LVIS_SELECTED);
	m_AnimList.SetItemState(m_pModel->NumAnims() - 1, LVIS_SELECTED, LVIS_SELECTED);

	OnSelChangeAnimList();

	SetChangesMade();
}


void CModelEditDlg::DoRenameAnim(DWORD iAnim)
{
	ModelAnim *pAnim;
	char *pNewName;
	CString str;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	
	if (!m_pModel || 
		iAnim >= m_pModel->NumAnims() ||
		!m_pModel->GetAnimInfo(iAnim)->IsParentModel())
		return;										 

	pAnim = m_pModel->GetAnim(iAnim);

	// make sure the animation is stopped

	OnStop();

	// get the new name

	CRenameDlg dlg (this);
	
	while(1)
	{
		dlg.m_strName = pAnim->GetName();
		if (dlg.DoModal() == IDCANCEL)
		{
			return;
		}

		pNewName = (char*)(LPCTSTR)dlg.m_strName;
		if (m_pModel->FindAnim(pNewName))
		{
			str.FormatMessage(IDS_ENTER_UNIQUE_ANIM_NAME, pNewName);
			if (DoMessageBox(str, MB_YESNO) == IDNO)
			{
				return;
			}
		}
		else
		{
			break;
		}
	}

	// set the new name in the animation
	pAnim->SetName((char*)(LPCTSTR)dlg.m_strName);

	// set the new name in the listbox

	m_AnimList.SetItemText(iAnim, 0, pAnim->GetName());

	SetChangesMade();
}


void CModelEditDlg::OnRenameAnim() 
{
	DoRenameAnim(m_AnimInfos[0].CurAnimIndex());
}

void CModelEditDlg::OnContinuous() 
{
	CContinuousDlg dlg;
	ModelAnim *pCurAnim, *pFrame;
	DWORD nKeyframes, oldLastTime;
	DWORD iAnim;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	iAnim = m_AnimInfos[0].CurAnimIndex();
	if (!m_pModel || 
		iAnim >= m_pModel->NumAnims() ||
		!m_pModel->GetAnimInfo(iAnim)->IsParentModel())
		return;

	// make sure the animation is stopped
	StopAllPlayback();

	// get the delay
	if (dlg.DoModal() == IDCANCEL) 
		return;

	pCurAnim = m_pModel->GetAnim(iAnim);
	if (pCurAnim->m_KeyFrames == 0)
		return;

	nKeyframes = pCurAnim->NumKeyFrames();
	oldLastTime = pCurAnim->m_KeyFrames.Last().m_Time;

	// Copy and paste it..
	pFrame = pCurAnim->CopyKeyFrame(0);
	if (!pFrame)
		return;

	if (!pCurAnim->PasteKeyFrame(pFrame, pCurAnim->NumKeyFrames()))
	{
		delete pFrame;
		return;
	}

	delete pFrame;

	// Adjust its time.
	pCurAnim->m_KeyFrames.Last().m_Time = oldLastTime + dlg.m_nDelay;

	// now add an extra tagged array member
	InitTaggedArrays();

	// update the ui
	ResetAnimInfos();
	OnSelChangeAnimList();
	UpdateEditFrameTime();

	m_bChangesMade = TRUE;
}

void CModelEditDlg::OnDrawSkeleton() 
{
	m_RenderWnd.m_DrawStruct.m_bDrawSkeleton = !m_RenderWnd.m_DrawStruct.m_bDrawSkeleton;	
}

void CModelEditDlg::OnWireframe() 
{
	 m_RenderWnd.m_DrawStruct.m_bWireframe = !m_RenderWnd.m_DrawStruct.m_bWireframe;
}

void CModelEditDlg::OnCameraFollow() 
{
	  m_RenderWnd.m_bCameraFollow = !m_RenderWnd.m_bCameraFollow;
}

void CModelEditDlg::OnDims() 
{
	 m_RenderWnd.m_DrawStruct.m_bDims = !m_RenderWnd.m_DrawStruct.m_bDims;
}

void CModelEditDlg::OnAnimBox() 
{
	 m_RenderWnd.m_DrawStruct.m_bAnimBox = !m_RenderWnd.m_DrawStruct.m_bAnimBox;
}


void CModelEditDlg::OnShowSockets() 
{
	 m_RenderWnd.m_DrawStruct.m_bDrawSockets = !m_RenderWnd.m_DrawStruct.m_bDrawSockets;
}


void CModelEditDlg::OnShowAttachments() 
{
	 m_RenderWnd.m_DrawStruct.m_bDrawAttachments = !m_RenderWnd.m_DrawStruct.m_bDrawAttachments;
}


void CModelEditDlg::OnSolidAttachments() 
{
	 m_RenderWnd.m_DrawStruct.m_bSolidAttachments = !m_RenderWnd.m_DrawStruct.m_bSolidAttachments;
}


void CModelEditDlg::OnMovementEncoding()
{
	CButton* checkBox = (CButton*)GetDlgItem( IDC_MOVEMENT_ENCODING );
	 m_RenderWnd.m_DrawStruct.m_bMovementEncoding = checkBox->GetCheck() != 0;
}


void CModelEditDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
	CScrollBar *pItem;
	int pos;
	DWORD newLOD;

	uint32 max_dist = 1000 ;

	if (!m_pModel)
		return;

	if (nSBCode != SB_ENDSCROLL)
	{
		pos = pScrollBar->GetScrollPos();
		
		pItem = (CScrollBar*)GetDlgItem(IDC_LOD_SCROLL);
		if (pItem && (pScrollBar==pItem) && m_pModel)
		{
			if (nSBCode == SB_PAGELEFT || nSBCode == SB_LINELEFT)
			{
				pos = CLAMP(pScrollBar->GetScrollPos() - 1, 0, (int)(max_dist - 1));
			}
			else if (nSBCode == SB_PAGERIGHT || nSBCode == SB_LINERIGHT)
			{
				pos = CLAMP(pScrollBar->GetScrollPos() + 1, 0, (int)(max_dist - 1));
			}
			else
			{
				pos = nPos;
			}

			pScrollBar->SetScrollPos(pos);

			newLOD = pos;
			//if (newLOD != m_nCurrentLOD)
			{
				m_LODSlider.SetCurrentValue((float)newLOD);
				SetCurrentLOD((float)newLOD);
				m_RenderWnd.Draw();
			}
		}
	}
	
	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}


void CModelEditDlg::OnPieceRemoveLODs()
{
	unsigned numNotRemoved = 0;

	vector<PieceLODInfo> selection;
	int numSelected = GetSelectedPieceLODs( &m_PieceList, m_pModel, selection );

	if( !numSelected || (DoMessageBox( "Are you sure you wish to delete the selected LODs?", MB_OKCANCEL ) != IDOK) )
		return;

	// go over list back to front to make sure we never remove the highest lod
	for( int i = selection.size() - 1; i >= 0; i-- )
	{
		// don't remove any LODs from a piece that has only one LOD left
		if( selection[i].m_ModelPiece->NumLODs() <= 1 )
		{
			numNotRemoved++;
			continue;
		}

		bool removeSuccess = selection[i].m_ModelPiece->RemoveLOD( selection[i].m_LODNum );
#line 2969
		LTASSERT( removeSuccess, "" );
	}

	if( numNotRemoved > 0 )
	{
		CString notRemovedStr;
		notRemovedStr.Format( "%d LODs not removed as they are the only LODs in a piece.", numNotRemoved );
		DoMessageBox( notRemovedStr, MB_OK );
	}

	// reload the piece tree
	FillPieceList( &m_PieceList, m_pModel);

	// adjust the LOD slider
	float maxLODDist = GetModelMaxLODDist( m_pModel );
	InitTheScrollBar( maxLODDist );
	SetCurrentLOD( 0.0f );

	SetChangesMade();
}


void CModelEditDlg::OnPieceMerge( void )
{
	// get the selected pieces
	vector<ModelPiece*> selection;
	int numSelected = GetSelectedPieces( &m_PieceList, m_pModel, selection );
	int numNewPieces = 0;

	BeginWaitCursor();

	// merge the pieces if possible
	CPieceMerge mergePieces( m_pModel, selection );
	numNewPieces = mergePieces.Merge();

	EndWaitCursor();

	// set the dirty bit if anything actually happened
#line 3006
	LTASSERT( numNewPieces <= numSelected, "" );
	if( numNewPieces != numSelected )
		SetChangesMade();

	// reload the piece tree
	FillPieceList( &m_PieceList, m_pModel );
	m_RenderWnd.AllocSelections( m_pModel->NumPieces(), m_pModel->NumNodes());

	// tell the user what happened
	CString completedMessage;
	completedMessage.Format( "Merged %d pieces into %d pieces.", numSelected, numNewPieces );
	DoMessageBox( completedMessage, MB_OK );
}


void CModelEditDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	CDialog::OnKeyDown(nChar, nRepCnt, nFlags);
}


void CModelEditDlg::OnModelInfo()
{
	CModelInfoDlg dlg;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if (m_pModel)
	{
		dlg.m_pModel = m_pModel;
		dlg.DoModal();
	}
}



void CModelEditDlg::OnDimensions() 
{
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	
	
	if (!m_pModel)
		return;

	if(m_pDimensionDlg == NULL)
	{
		m_pDimensionDlg = new CDimensionsDlg( this );
		
		//make sure the memory was allocated properly
		if(m_pDimensionDlg == NULL)
		{
			return;
		}

		m_pDimensionDlg->m_pModel = m_pModel;

		//create the dialog
		m_pDimensionDlg->Create(CDimensionsDlg::IDD,this);
	}

	UpdateDimensionsDlg();
	m_pDimensionDlg->ShowWindow(SW_SHOW);
}

// Gives the selected animations to the dimensions dialog
void CModelEditDlg::UpdateDimensionsDlg()
{
	if(m_pDimensionDlg && GetAnimList(m_pDimensionDlg->m_Anims, FALSE))
	{
		m_pDimensionDlg->UpdateControls();
	}
}

//this will run through each animation in the model, looking for animations that have the X and Z
//dimensions of the animation not equal. It will then prompt them for how to fix.
void CModelEditDlg::CheckValidAnimationDims()
{
	//we need a model
	if(!m_pModel)
		return;

	//now run through all animations and for each, make sure that they match
	for(uint32 nCurrAnim = 0; nCurrAnim < m_pModel->m_Anims.GetSize(); nCurrAnim++)
	{
		AnimInfo* pCurrAnim = m_pModel->GetAnimInfo(nCurrAnim);
		ModelAnim* pAnim = pCurrAnim->m_pAnim;

		if(pCurrAnim->IsParentModel() && fabs(pAnim->m_vDims.x - pAnim->m_vDims.z) > 0.1f)
		{
			//we have a descrepincy here, have the user resolve it
			CInvalidAnimDimsDlg Dlg(this);
			Dlg.m_pAnimInfo = pCurrAnim;
			if(Dlg.DoModal() == IDOK)
			{
				//this should set a modified flag some how
			}

		}
	}
}


void CModelEditDlg::OnAnimationFramerate() 
{
	CAnimFramerateDlg dlg;
	char str[20];
	DWORD i, iAnim;
	float theRate;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	
	
	if (m_pModel)
	{
		LTSNPrintF(str, LTARRAYSIZE(str), "%d", 10);
		dlg.m_FramerateString = str;
		dlg.m_bAllAnimations = FALSE;
		
		if (dlg.DoModal() == IDOK)
		{
			// Grab the currently playing animation index
			iAnim = m_AnimInfos[0].CurAnimIndex();

			// grab the tagged keyframes
			CMoArray<BOOL>& taggedKeysOrig = m_AnimInfos[0].m_Wnd.m_Tagged;
			vector<bool> taggedKeys( taggedKeysOrig.GetSize() );
			for( i = 0; i < taggedKeysOrig.GetSize(); i++ )
			{
				taggedKeys[i] = !!(taggedKeysOrig[i]);
			}

			// Stop playing
			ResetAnimInfos();

			theRate = (float)atof(dlg.m_FramerateString);
			
			if (dlg.m_bAllAnimations)
			{
				for (i=0; i < m_pModel->NumAnims(); i++)
				{
					model_SetAnimFramerate(m_pModel, i, (float)(1.0f / theRate), NULL);
				}
			}
			else
			{
				if (iAnim < m_pModel->NumAnims() && 
					m_pModel->GetAnimInfo(iAnim)->IsParentModel())
				{
					model_SetAnimFramerate(m_pModel, iAnim, (float)(1.0f / theRate), &taggedKeys);
				}
			}
		
			SetChangesMade();

			// Update the animation list
			OnSelChangeAnimList();
		}
	}
}

void CModelEditDlg::OnAnimationLength() 
{
	CKeyframeTimeDlg dlg;
	DWORD i, nKeyframes, dwNewKeyframeTime, iAnim;
	float fPosition;
	ModelAnim *pAnim;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	
	
	
	iAnim = m_AnimInfos[0].CurAnimIndex();	
	if(!m_pModel ||
		iAnim >= m_pModel->NumAnims() ||
		!m_pModel->GetAnimInfo(iAnim)->IsParentModel())
	{
		return;
	}

	pAnim = m_pModel->GetAnim(iAnim);
	nKeyframes = pAnim->m_KeyFrames.GetSize();
	dlg.m_nCurrentTime = pAnim->GetAnimTime();
	dlg.m_nNewTime = dlg.m_nCurrentTime;
	dlg.m_sCaption = "Animation Length";
	
	if (dlg.DoModal() == IDCANCEL || dlg.m_nNewTime == dlg.m_nCurrentTime)
	{
		return;
	}

	// Do all the frames except first and last...
	for ( i = 1; i < nKeyframes - 1; i++ )
	{
		fPosition = ( float )pAnim->m_KeyFrames[i].m_Time / ( float )pAnim->GetAnimTime();
		dwNewKeyframeTime = ( DWORD )((( float )dlg.m_nNewTime * fPosition ) + 0.5f );
		pAnim->m_KeyFrames[i].m_Time = dwNewKeyframeTime;
	}

	// Make sure the last frame is exactly the full time...
	pAnim->m_KeyFrames[nKeyframes - 1].m_Time = dlg.m_nNewTime;
	
	SetChangesMade();
}

void CModelEditDlg::OnAnimationInterpolation() 
{
	CKeyframeTimeDlg dlg;
	DWORD iAnim;
	ModelAnim *pAnim;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	
	
	
	iAnim = m_AnimInfos[0].CurAnimIndex();	
	if(!m_pModel ||
		iAnim >= m_pModel->NumAnims() ||
		!m_pModel->GetAnimInfo(iAnim)->IsParentModel())
	{
		return;
	}

	pAnim = m_pModel->GetAnim(iAnim);

	dlg.m_nCurrentTime = pAnim->m_InterpolationMS;
	dlg.m_nNewTime = pAnim->m_InterpolationMS;
	dlg.m_sCaption = "Animation Interpolation";
	
	if (dlg.DoModal() == IDCANCEL || dlg.m_nNewTime == dlg.m_nCurrentTime)
	{
		return;
	}

	pAnim->m_InterpolationMS = dlg.m_nNewTime;

	SetChangesMade();
}

void CModelEditDlg::UpdateEditFrameTime( )
{
	MEAnimInfo *pInfo;
	
	UpdateEditFrameTimeEnabled();

	if(!m_pModel)
	{
		return;
	}

	// The edit frame string can only be changed from anim 0.
	pInfo = GetAnimInfo(ANIMINFO_MAIN);
	
	TempVarSetter<BOOL> setter(&m_bInStringChange, TRUE);
	SetDlgItemInt( IDC_FRAMETIME, pInfo->CurAnimTime(), FALSE );
}

void CModelEditDlg::UpdateEditFrameTimeEnabled()
{
	bool bEnabled = true;

	if( !m_pModel ||
		m_AnimInfos[ANIMINFO_MAIN].IsAnimPlaying() ||
		(m_SelectedAnims.GetSize() != 1) ||
		(m_pModel->GetAnim(m_SelectedAnims[0])->GetModel() != m_pModel))
	{
		bEnabled = false;
	}

	m_EditFrameTime.EnableWindow( bEnabled );
}

void CModelEditDlg::UpdateEditFrameStringEnabled()
{
	bool bEnabled = true;

	if( !m_pModel ||
		m_AnimInfos[ANIMINFO_MAIN].IsAnimPlaying() ||
		(m_SelectedAnims.GetSize() != 1) ||
		(m_pModel->GetAnim(m_SelectedAnims[0])->GetModel() != m_pModel))
	{
		bEnabled = false;
	}

	m_EditFrameString.EnableWindow( bEnabled );
}

void CModelEditDlg::UpdateEditFrameString( )
{
	DWORD iAnim, iKeyframe;

	UpdateEditFrameStringEnabled();

	if(!GetEditAnimInfo(&iAnim, &iKeyframe, true))
		return;
	
	TempVarSetter<BOOL> setter(&m_bInStringChange, TRUE);
	SetDlgItemText( IDC_FRAMESTRING, m_pModel->GetAnim(iAnim)->m_KeyFrames[iKeyframe].GetString() );
}

void CModelEditDlg::SetEditFrameTime() 
{
	DWORD dwNewKeyframeTime = GetDlgItemInt( IDC_FRAMETIME, NULL, FALSE );
	DWORD nKeyframe = m_AnimInfos[ANIMINFO_MAIN].m_Wnd.ForceNearestKeyframe();
	m_AnimInfos[ANIMINFO_MAIN].m_Wnd.DoEditKeyframeTime( nKeyframe, dwNewKeyframeTime );
	UpdateEditFrameTime( );
}


void CModelEditDlg::SetEditFrameString()
{
	CString sFrameString;
	DWORD nKeyframe;

	GetDlgItemText( IDC_FRAMESTRING, sFrameString );
	nKeyframe = m_AnimInfos[ANIMINFO_MAIN].m_Wnd.ForceNearestKeyframe();
	m_AnimInfos[ANIMINFO_MAIN].m_Wnd.DoEditKeyframeString( nKeyframe, sFrameString );
}


void CModelEditDlg::SetCurrentAnimTime( uint32 iAnimInfo, DWORD dwAnimTime )
{
	Model *pModel;
	MEAnimInfo *pInfo;

	if(iAnimInfo >= NUM_ANIM_INFOS)
		return;

	pInfo = &m_AnimInfos[iAnimInfo];
	pModel = pInfo->GetModel();
	if(!pModel)
		return;

	trk_SetCurTime(&m_AnimInfos[iAnimInfo].m_Tracker, dwAnimTime, FALSE);
	UpdateEditFrameTime( );
}


bool CModelEditDlg::CheckModifyAnims(const std::vector<int>& Anims, BOOL bParentOnly, BOOL bMessage)
{
	if (!m_pModel)
		return false;

	for (std::vector<int>::const_iterator it = Anims.begin(); it != Anims.end(); it++)
	{
		int iAnim = *it;

		if (iAnim < 0 || iAnim >= (int)m_pModel->NumAnims())
		{
			if (bMessage)
			{
				CString str;
				str.FormatMessage(IDS_INVALIDANIMINDEX);
				DoMessageBox(str, MB_OK);
			}

			return false;
		}

		if (bParentOnly)
		{
			AnimInfo *pAnimInfo = m_pModel->GetAnimInfo(iAnim);
			if (pAnimInfo->GetAnimOwner() != m_pModel)
			{
				if (bMessage)
				{
					CString str;
					str.FormatMessage(IDS_CANTEDITBASEMODEL, pAnimInfo->m_pAnim->GetName());
					DoMessageBox(str, MB_OK);
				}

				return false;
			}
		}
	}

	return true;
}


bool CModelEditDlg::GetAnimList(std::vector<int>& Anims, BOOL bParentOnly, BOOL bMessage)
{
	int nAnims = 0;

	if (!m_pModel)
		return false;

	Anims.clear();

	for (int i = 0; i < m_AnimList.GetItemCount(); i++)
	{
		if (m_AnimList.GetItemState(i, LVIS_SELECTED) != 0)
		{
			Anims.push_back(i);
			nAnims++;
		}
	}
	if (nAnims == 0)
		return false;

	return CheckModifyAnims(Anims, bParentOnly, bMessage);
}


void CModelEditDlg::OnTranslationButton() 
{
	DWORD iEditAnim;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if(!GetEditAnimInfo(&iEditAnim, NULL, false))
		return;

	std::vector<int> Anims;
	if (!GetAnimList(Anims, FALSE))
		return;
		
	AnimInfo *pAnimInfo = m_pModel->GetAnimInfo(iEditAnim);

	TranslationDlg dlg;

	dlg.m_xTrans.Format("%.3f", pAnimInfo->m_pAnim->m_vTranslation.x);
	dlg.m_yTrans.Format("%.3f", pAnimInfo->m_pAnim->m_vTranslation.y);
	dlg.m_zTrans.Format("%.3f", pAnimInfo->m_pAnim->m_vTranslation.z);

	if (dlg.DoModal() == IDOK)
	{
		LTVector vNew((float)atof(dlg.m_xTrans), (float)atof(dlg.m_yTrans), (float)atof(dlg.m_zTrans));

		for (std::vector<int>::iterator it = Anims.begin(); it != Anims.end(); it++)
		{
			m_pModel->GetAnimInfo(*it)->m_pAnim->m_vTranslation = vNew;
		}

		SetChangesMade();
	}
}


void CModelEditDlg::OnRotationButton() 
{
	DWORD iEditAnim;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if(!GetEditAnimInfo(&iEditAnim, NULL, false))
		return;

	std::vector<int> Anims;
	if (!GetAnimList(Anims, TRUE))
		return;
		
	AnimInfo *pAnimInfo = m_pModel->GetAnimInfo(iEditAnim);

	RotationDlg dlg;

	dlg.m_sRotX.Format("%.2f", pAnimInfo->m_pAnim->m_vRotation.x);
	dlg.m_sRotY.Format("%.2f", pAnimInfo->m_pAnim->m_vRotation.y);
	dlg.m_sRotZ.Format("%.2f", pAnimInfo->m_pAnim->m_vRotation.z);

	if (dlg.DoModal() == IDOK)
	{
		LTVector vNew((float)atof(dlg.m_sRotX), (float)atof(dlg.m_sRotY), (float)atof(dlg.m_sRotZ));

		for (std::vector<int>::iterator it = Anims.begin(); it != Anims.end(); it++)
		{
			m_pModel->GetAnimInfo(*it)->m_pAnim->m_vRotation = vNew;
		}

		SetChangesMade();
	}
}


void CModelEditDlg::OnDuplicateAnim() 
{
	int nItems;
	DWORD i;
	ModelAnim *pNewAnim;

	nItems = m_AnimList.GetItemCount();
	if (!nItems)
		return;

	// the number of animations that originally existed
	int numOriginalAnimations = m_pModel->CalcNumParentAnims();

	// the animations that are to be duplicated
	std::vector<AnimInfo> srcAnims;
	for (i=0; i < (DWORD)nItems; i++)
	{
		if (m_AnimList.GetItemState(i, LVIS_SELECTED) == 0)
			continue;

		srcAnims.push_back(*m_pModel->GetAnimInfo(i));
	}

	// Add the duplicated ones, each one below its original
	for (std::vector<AnimInfo>::iterator it = srcAnims.begin(); it != srcAnims.end(); it++)
	{
		ModelAnim *pSrcAnim = it->m_pAnim;

		CString newName;
		newName.Format("%s_copy", pSrcAnim->GetName());

		pNewAnim = new ModelAnim(m_pModel);
		if (!pNewAnim)
			return;

		if (!pNewAnim->CopyAnim(pSrcAnim, it->m_pChildInfo->m_NodeMap))
		{
			delete pNewAnim;
			return;
		}

		pNewAnim->m_vDims = pSrcAnim->m_vDims;
		pNewAnim->m_vTranslation = pSrcAnim->m_vTranslation;
		pNewAnim->m_vRotation = pSrcAnim->m_vRotation;
		pNewAnim->SetName(newName);

		if (!m_pModel->AddAnimAfter(pNewAnim, it->m_pAnim, m_pModel->GetSelfChildModel()))
		{
			delete pNewAnim;
			return;
		}
	}

	InitTaggedArrays();
	FillAnimList();
	SetChangesMade();
}

// ------------------------------------------------------------------------
static void FillAnimDataFromTransformNodeData( AnimNode *pAnimNode )
{
	LTVector vPos = pAnimNode->m_pNode->GetLocalTranslation();
	LTRotation rRot = pAnimNode->m_pNode->GetLocalRotation();

	// pass it to anim data.
	for( uint32 kfcnt = 0 ; kfcnt < pAnimNode->m_KeyFrames.GetSize() ;kfcnt++) 
	{
		pAnimNode->m_KeyFrames[kfcnt].m_Translation = vPos ;
		pAnimNode->m_KeyFrames[kfcnt].m_Quaternion  = rRot ;	
	}

	// recurse through the heirarchy.
	for( uint32 childcnt = 0 ; childcnt < pAnimNode->m_Children.GetSize() ; childcnt++)
	{
		FillAnimDataFromTransformNodeData( pAnimNode->m_Children[childcnt]);
	}
}


// ------------------------------------------------------------------------
// create an animation from the bind pose 
// ------------------------------------------------------------------------
void CModelEditDlg::OnCreateAnimFromBindPose()
{
	char *szAnimName = "bind_pose";

	m_pModel->AddDummyAnimation( szAnimName );

	AnimInfo* pInfo;
	uint32 nAnimIndex;
	ModelAnim *pAnim = m_pModel->FindAnim( szAnimName, &nAnimIndex, &pInfo );

	if( pAnim )
	{
		for( uint32 kfcnt = 0 ; kfcnt < pAnim->m_KeyFrames.GetSize() ;kfcnt++) 
			pAnim->m_KeyFrames[kfcnt].SetString("");
		
		// fill anim. got down model hierarchy & anim 
		FillAnimDataFromTransformNodeData( pAnim->GetRootNode());

		// setup the dims for the binding pose
		if(pInfo)
		{
			LTVector vDims;
			if(CDimensionsDlg::FindAnimDims(m_pModel, nAnimIndex, 0, vDims))
				pInfo->m_pAnim->m_vDims = vDims;
		}

		// tell model edit about it.
		FillAnimList();
	}
}

void UnrotateNodes(Model *pModel, DWORD transformIndex, const std::vector<int>& Anims, int nLevels)
{
	ModelNode *pNode = pModel->m_FlatNodeList[transformIndex];

	for (std::vector<int>::const_iterator it = Anims.begin(); it != Anims.end(); it++)
	{
		ModelAnim *pAnim = pModel->GetAnim(*it);

		pModel->UnrotateAnimNode(pAnim, pAnim->m_AnimNodes[transformIndex]);
	}

	// Do the child nodes too?
	--nLevels;
	if (nLevels > 0)
	{
		for (DWORD j=0; j < pNode->m_Children; j++)
		{
			UnrotateNodes(pModel, pNode->m_Children[j]->GetNodeIndex(), Anims, nLevels);
		}
	}
}


BOOL CModelEditDlg::PreTranslateMessage(MSG* pMsg) 
{
	// check if the user is editing something in a tree control
	// see knowledge base Q167960 for an explanation (basically, tree controls and dialogs don't mix)
	if( pMsg->message == WM_KEYDOWN && (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE) )
	{
		// check the piece list
		CEdit* edit = m_PieceList.GetEditControl();
		if( edit )
		{
			edit->SendMessage( WM_KEYDOWN, pMsg->wParam, pMsg->lParam );
			return TRUE;
		}
	}

	// don't let escape close the dialog
	if( pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE )
	{
		char szClass[128];
		GetClassName( pMsg->hwnd, szClass, LTARRAYSIZE(szClass) );
		if( !LTStrIEquals( szClass, "Edit" ) )
			return TRUE;
	}

	TranslateAccelerator(m_hWnd, m_hAccel, pMsg);

	if( ::IsWindow( m_ToolTip.GetSafeHwnd() ) )
		m_ToolTip.RelayEvent( pMsg );
	
	return CDialog::PreTranslateMessage(pMsg);
}


void CModelEditDlg::OnGenerateVertexNormals()
{
	if (!VerifyModelOpen("Generate Vertex Normals"))
		return;

	gn_BuildModelVertexNormals(m_pModel);
	SetChangesMade();
}


void CModelEditDlg::OnReverseAnimation()
{
	int j;
	std::vector<int> Anims;
	ModelAnim *pAnim, *pFrame1, *pFrame2;
	DWORD nKeyFrames, iKeyframe1, iKeyframe2, oldAnimTime;


	if (!m_pModel || !GetAnimList(Anims))
		return;

	for (std::vector<int>::iterator it = Anims.begin(); it != Anims.end(); it++)
	{
		if (*it >= (int)m_pModel->m_Anims.GetSize())
			continue;

		pAnim = m_pModel->GetAnim(*it);
		oldAnimTime = pAnim->GetAnimTime();

		nKeyFrames = pAnim->m_KeyFrames.GetSize();
		for (j=0; j < (int)(nKeyFrames/2); j++)
		{
			iKeyframe1 = j;
			iKeyframe2 = nKeyFrames - j - 1;

			pFrame1 = pAnim->CopyKeyFrame(iKeyframe1);
			pFrame2 = pAnim->CopyKeyFrame(iKeyframe2);

			if (!pFrame1 || !pFrame2)
			{
				if (pFrame1)
					delete pFrame1;

				if (pFrame2)
					delete pFrame2;

				MessageBox("Error copying frames.", "ModelEdit", MB_OK);
				return;
			}
			
			if (!pAnim->PasteKeyFrame(pFrame2, iKeyframe1))
			{
				MessageBox("Error pasting keyframe.");
				return;
			}
			pAnim->RemoveKeyFrame(iKeyframe1+1);

			if (!pAnim->PasteKeyFrame(pFrame1, iKeyframe2))
			{
				MessageBox("Error pasting keyframe.");
				return;
			}
			pAnim->RemoveKeyFrame(iKeyframe2+1);

			delete pFrame1;
			delete pFrame2;
		}

		// Reverse the keyframe times.
		for (int i=0; i < (int)pAnim->m_KeyFrames; i++)
		{
			pAnim->m_KeyFrames[i].m_Time = oldAnimTime - pAnim->m_KeyFrames[i].m_Time;
		}
	}
}


void CModelEditDlg::OnAddChildModel()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Model, eFileFilter_All);

	CFileDialog dlg(TRUE, RESEXT_MODEL_COMPRESSED, NULL, OFN_FILEMUSTEXIST, sFilter.c_str());
	CString curFilename, str;
	Model *pChild = NULL;
	char errStr[2048];
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if (!m_pModel)
		return;

	if (dlg.DoModal() == IDOK)
	{
		if (m_pModel->FindChildModelByFilename((char*)(LPCTSTR)dlg.GetFileName()))
		{
			DoMessageBox(IDS_NODUPLICATECHILDMODELNAMES, MB_OK);
		}
		else
		{
			bool base_is_lta = IsFilenameLTAExt( m_strFilename ) ;
			bool child_is_lta= IsFilenameLTAExt( dlg.GetFileName() );

			if( base_is_lta && child_is_lta )
			{
				// Load up the shared anims.
				pChild = load_LTA_Using_FeedBackDialog( dlg.GetFileName(), true );
			}

			if (!pChild)
			{
 				str.FormatMessage(IDS_CANTLOADCHILDMODEL, (LPCTSTR)dlg.GetFileName());
				DoMessageBox(str, MB_OK);
				return;
			}

			// Build the correct filename right here people....

			char sSrc1[1024];
			char sSrc2[1024];

			char *sSrc, *sDst;

			LTSNPrintF(sSrc1, LTARRAYSIZE(sSrc1), "%s", m_strFilename);
			LTSNPrintF(sSrc2, LTARRAYSIZE(sSrc2), "%s", (LPCTSTR)dlg.GetPathName());

			// Compare strings until they differ....

			int szSrc1 = strlen(sSrc1);
			int szSrc2 = strlen(sSrc2);
			char sDstFilename[1024];
			memset(sDstFilename, 0, 1024);

			bool bUseNewFilename = false;
			
			if (szSrc1 && szSrc2)
			{			
				int nCount = 0;
				int nSize = szSrc1 > szSrc2 ? szSrc1 : szSrc2;

				while (nCount < nSize)
				{
					if ((sSrc1[nCount] != sSrc2[nCount]) && (nCount))
					{
						// This is where the change occurs, last character should be a 
						// backslash

						if (sSrc1[nCount - 1] == '\\')
						{
							sSrc = sSrc1 + nCount;
							sDst = sSrc2 + nCount;

							// Now, count how many backslashes there are....

							int nSave = nCount;
							int nBackSlashes = 0;
							
							while (nCount < szSrc1)
							{
								if (sSrc1[nCount] == '\\')
								{
									nBackSlashes ++;
								}

								nCount ++;
							}

							nCount = nSave;

							for (int i = 0; i < nBackSlashes; i ++)
							{
								LTStrCat(sDstFilename, "..\\", LTARRAYSIZE(sDstFilename));
							}

							char *sOut = sSrc2 + nCount;

							LTStrCat(sDstFilename, sOut, LTARRAYSIZE(sDstFilename));

							nCount = nSize;
							bUseNewFilename = true;
						}
					}

					nCount ++;
				}
			}

			CString sFileName = bUseNewFilename ? sDstFilename : (LPCTSTR)dlg.GetFileName();
			if (m_pModel->AddChildModel(pChild, sFileName, false))
			{
				FillChildModelList();
				FillAnimList();
				InitTaggedArrays();

				SetChangesMade();
			}
			else
			{
				delete pChild;
				str.FormatMessage(IDS_CANTADDCHILDMODEL, errStr);
				DoMessageBox(str, MB_OK);
			}
		}
	}
}


void CModelEditDlg::OnRemoveChildModel()
{
	int iCurSel;
	uint32 itemIndex;
							 
	if (!m_pModel)
		return;

	iCurSel = m_ChildModelList.GetSelectionMark();
	if (iCurSel != LB_ERR)
	{
		CString itemText = m_ChildModelList.GetItemText(iCurSel, 0);
		if (m_pModel->FindChildModelByFilename((char*)(LPCTSTR)itemText, &itemIndex))
		{
			StopAllPlayback();

			if (m_pModel->RemoveChildModel(itemIndex))
			{
				m_AnimInfos[ANIMINFO_MAIN].m_Tracker.m_TimeRef.Init(m_pModel);

				FillChildModelList();
				FillAnimList();
				InitTaggedArrays();

				SetChangesMade();
			}
		}
	}
}


void CModelEditDlg::OnTimer(UINT nIDEvent) 
{
	static BOOL bFirst=TRUE;

	// Handle startup options (we do it in the timer so we can do MessageBox).
	if (bFirst)
	{
		bFirst = FALSE;

		if (__argc > 1)
		{
			char szFilename[MAX_PATH];
			GetLongPathName(__argv[1], szFilename, LTARRAYSIZE(szFilename));
			DoLoadModel(szFilename, FALSE);
		}
	}

	CDialog::OnTimer(nIDEvent);
}


void CModelEditDlg::OnAddSocket()
{
	DWORD i;
    uint32 nodeIndex;
	int curSel;
	AddSocketDlg dlg;
	char testName[256];
	ModelSocket *pSocket;
	LTVector nodePos, parentPos, forwardVec;
	LTVector vecs[3];
	ModelNode *pNode, *pParent;
	LTMatrix mat, *pNodeTransform, *pParentTransform;
	TransformMaker tMaker;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	


	if (!m_pModel)
		return;

	curSel = m_NodeList.GetSelectionMark();
	if ((DWORD)curSel < m_pModel->NumNodes())
	{
		dlg.m_NodeName = m_pModel->GetNode((DWORD)curSel)->GetName();
	}

	// Fill in a unique name.
	for (i=0; i < m_pModel->NumSockets()+1; i++)
	{
		LTSNPrintF(testName, LTARRAYSIZE(testName), "Socket%d", i);
		if (!m_pModel->FindSocket(testName))
		{
			dlg.m_SocketName = testName;
			break;
		}
	}

	dlg.m_pDlg = this;
	if (dlg.DoModal() == IDOK)
	{
		// No duplicate names..
		if (m_pModel->FindSocket((LPCTSTR)dlg.m_SocketName))
			return;

		// Node must exist.
		if (!m_pModel->FindNode((LPCTSTR)dlg.m_NodeName, &nodeIndex))
			return;

		if (pSocket = new ModelSocket)
		{
			pSocket->SetName((LPCTSTR)dlg.m_SocketName);
			pSocket->m_iNode = nodeIndex;
			
			// Set it up facing down the bone.
			pNode = m_pModel->GetNode(nodeIndex);
			if (pParent = m_pModel->FindParent(m_pModel->GetNode(nodeIndex), m_pModel->GetRootNode()))
			{
				if (m_pModel->NumAnims() > 0)
				{
					tMaker.m_Anims[0].Init(m_pModel, 0, 0, 0, 0, 0.0f);
					tMaker.m_nAnims = 1;
					if (tMaker.SetupTransforms())
					{
						pNodeTransform = m_pModel->GetTransform(pNode->GetNodeIndex());
						pParentTransform = m_pModel->GetTransform(pParent->GetNodeIndex());

						Mat_GetTranslation(*pNodeTransform, nodePos);
						Mat_GetTranslation(*pParentTransform, parentPos);
					
						forwardVec = nodePos - parentPos;
						forwardVec.Normalize();

						gr_BuildFrameOfReference(&forwardVec, NULL, &vecs[0], &vecs[1], &vecs[2]);
						Mat_Identity(&mat);
						
						Mat_SetBasisVectors(mat, vecs[0], vecs[1], vecs[2]);

						mat = pNodeTransform->MakeInverseTransform() * mat;
						pSocket->m_Transform.m_rRot.ConvertFromMatrix(mat);
					}
				}
			}
			
			if (m_pModel->AddSocket(pSocket))
			{
				SetChangesMade();
				FillSocketList();
				m_SocketList.SetCurSel((int)(m_pModel->NumSockets() - 1));
			}
			else
			{
				delete pSocket;
			}
		}
	}
}


void CModelEditDlg::OnRemoveSocket()
{
	int curSel;

	if (!m_pModel)
		return;

	curSel = m_SocketList.GetCurSel();
	if (curSel != LB_ERR && curSel < (int)m_pModel->NumSockets())
	{
		m_pModel->RemoveSocket((DWORD)curSel);
		FillSocketList();
	}
}


void CModelEditDlg::OnRenameSocket()
{
	int curSel;
	CStringDlg dlg;
	LPCTSTR pName;
	ModelSocket *pSocket;
	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	if (!m_pModel)
		return;

	curSel = m_SocketList.GetCurSel();
	if (curSel != LB_ERR && curSel < (int)m_pModel->NumSockets())
	{
		pSocket = m_pModel->GetSocket((DWORD)curSel);

		dlg.m_bAllowLetters = TRUE;
		dlg.m_bAllowNumbers = TRUE;
		dlg.m_bAllowOthers = TRUE;
		dlg.m_EnteredText = pSocket->GetName();

		if (dlg.DoModal(IDS_MODELEDIT_CAPTION, IDS_ENTER_SOCKETNAME) == IDOK)
		{
			pName = (LPCTSTR)dlg.m_EnteredText;
			if (strlen(pName) == 0 || m_pModel->FindSocket(pName))
			{
				DoMessageBox(IDS_DUPLICATESOCKETNAME, MB_OK);
			}
			else
			{
				pSocket->SetName(pName);
				FillSocketList(TRUE);
			}
		}
	}
}


void CModelEditDlg::OnLButtonDown(UINT nFlags, CPoint point) 
{
	DWORD i;

	CDialog::OnLButtonDown(nFlags, point);

	// See if it's in a tracker.
	for (i=0; i < m_Trackers; i++)
	{
		if (m_Trackers[i]->m_Rect.PtInRect(point))
		{
			StartTracker(i, point);
		}
	}
}


void CModelEditDlg::OnMouseMove(UINT nFlags, CPoint point) 
{
	RectTracker *pTracker;
	CPoint delta, center;
	float rotAngle;
	ModelSocket *pSocket;
	LTMatrix mNewTransform, mOldTransform,mOffset, mBasis;
	LTVector vOffset, vTrans;
	char buf[512];
	TransformMaker tMaker;
	BOOL bGlobal;
	
	if (!m_pModel || !m_bTracking || m_iCurTracker >= m_Trackers.GetSize())
		return;

	pTracker = m_Trackers[m_iCurTracker];

	bGlobal = !!m_GlobalSpace.GetCheck();

	LTVector vecs[3] = 
	{
		LTVector(1.0f, 0.0f, 0.0f),
		LTVector(0.0f, 1.0f, 0.0f),
		LTVector(0.0f, 0.0f, 1.0f)
	};

	delta = point - m_LastCursorPos;
	if (delta.x == 0)
		return;

	m_TotalDelta += delta.x;

	// Generate some feedback to window's text field
	switch( pTracker->m_Type )
	{
	case RT_ROTATION:
		// rotate x degrees for every pixel
		rotAngle = GetRotAngle( delta.x );
		LTSNPrintF( buf, LTARRAYSIZE(buf), "Rotation: %.1f", (GetRotAngle(m_TotalDelta) * 360.0f) / MATH_CIRCLE );
		break;
	case RT_POSITION:
		LTSNPrintF( buf, LTARRAYSIZE(buf), "Translation: %.1f", GetPosAmount(m_TotalDelta) );
		break;
	}

	// Do socket specific stuff.
	if (pSocket = GetSelectedSocket())
	{
		pSocket->m_Transform.m_rRot.ConvertToMatrix(mNewTransform);
		mNewTransform.SetTranslation(pSocket->m_Transform.m_vPos);

		// Setup the transforms..
		if(!m_RenderWnd.SetupTransformMaker(&tMaker))
			return;

		if (!tMaker.SetupTransforms())
			return;

		mOldTransform = m_pModel->m_Transforms[pSocket->m_iNode];
		mNewTransform = mOldTransform * mNewTransform;
			
		mOffset.Identity();
		switch( pTracker->m_Type )
		{
		case RT_ROTATION:
			Mat_SetupRot( &mOffset, &vecs[pTracker->m_Axis], rotAngle );
			break;
		case RT_POSITION:
			vOffset.Init();
			vOffset[pTracker->m_Axis] = GetPosAmount( delta.x );
			mOffset.SetTranslation( vOffset );
			break;
		}

		// Put the offset in local space.
		if (bGlobal)
		{
			mBasis.Identity();
			mNewTransform.GetTranslation(vTrans);
			mBasis.SetTranslation(vTrans);
		}
		else
		{
			mBasis = mNewTransform;
		}

		// Put the offset into the right basis.
		mOffset = mBasis * mOffset * ~mBasis;
		mNewTransform = ~mOldTransform * (mOffset * mNewTransform);

		mNewTransform.Normalize();
		pSocket->m_Transform.m_rRot.ConvertFromMatrix(mNewTransform);
		mNewTransform.GetTranslation(pSocket->m_Transform.m_vPos);
	}

	SetWindowText(buf);

	// Center the cursor.
	center = m_TrackerCenterPt;
	m_LastCursorPos = center;
	ClientToScreen(&center);
	SetCursorPos(center.x, center.y);

	m_RenderWnd.Draw();
	
	CDialog::OnMouseMove(nFlags, point);
}


void CModelEditDlg::OnLButtonUp(UINT nFlags, CPoint point) 
{
	HandleButtonUp(0);
	CDialog::OnLButtonUp(nFlags, point);
}



LRESULT CModelEditDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam) 
{
	if (message == WM_MBUTTONUP)
	{
		HandleButtonUp(1);
	}
	else if (message == WM_RBUTTONUP)
	{
		HandleButtonUp(2);
	}
	
	return CDialog::WindowProc(message, wParam, lParam);
}


void CModelEditDlg::OnCalcInternalRadius()
{
	if( !VerifyModelOpen( "Calculate Visible Radius" ) )
		return;

	if( MessageBox( "This operation may take up to several minutes. Do you wish to proceed?", "Calculate Visible Radius", MB_OKCANCEL ) != IDOK )
		return;

	// let the user add something to the radius that is calculated
	CStringDlg Dlg;
	Dlg.m_bAllowLetters	= FALSE;
	Dlg.m_bAllowOthers	= FALSE;
	Dlg.m_bAllowNumbers	= TRUE;
	Dlg.m_EnteredText	= "0";
	if( Dlg.DoModal( IDS_ADDITIONAL_RADIUS_CAPTION, IDS_ADDITIONAL_RADIUS ) != IDOK )
		return;

	float fAdditional = (float)atof( Dlg.m_EnteredText );

	// initialize the maximums
	float fMaxRadius = 0.0f;
	uint32 nNumUpdated = 0;
	const char* pAnimName = NULL;

	{
	CWaitCursor waitCursor;

	// get our main anim info
	MEAnimInfo* pAnimInfo = &m_AnimInfos[ANIMINFO_MAIN];

	// save our current animation state
	AnimTimeRef oldTracker = pAnimInfo->m_Tracker.m_TimeRef;
	ModelAnim* pOldAnim = pAnimInfo->CurAnim();

	// for each animation
	for( uint32 nAnimLoop = 0; nAnimLoop < m_pModel->NumAnims(); ++nAnimLoop )
	{
		// get the animation
		AnimInfo* pInfo = m_pModel->GetAnimInfo( nAnimLoop );
		if( !pInfo )
			continue;

		ModelAnim* pAnim = pInfo->m_pAnim;
		if( !pAnim )
			continue;

		if( pInfo->m_pChildInfo->m_pModel != m_pModel )
			continue;

		// switch to that animation
		pAnimInfo->m_Wnd.SetAnim( pAnim );
		trk_Init( &pAnimInfo->m_Tracker, m_pModel, nAnimLoop );

		float fVisRadius = pAnim->CalculateVisibleRadius( false );
		fVisRadius += fAdditional;
		nNumUpdated++;

		pAnim->m_fVisRadius = fVisRadius;

		// new maximum distance
		if( pAnim->m_fVisRadius > fMaxRadius )
		{
			// save distance and animation name
			fMaxRadius = pAnim->m_fVisRadius;
			pAnimName = m_pModel->GetAnim( nAnimLoop )->GetName();
		}
	}

	// restore the old animation state
	pAnimInfo->m_Wnd.SetAnim( pOldAnim );
	pAnimInfo->m_Tracker.m_TimeRef = oldTracker;
	}

	// display the largest animation
	char results[512];
	LTSNPrintF( results, LTARRAYSIZE(results), "Results:\n"
					  "\tAnimations Updated: %d\n"
					  "\tLargest Radius: %.2f\n"
					  "\tBiggest Animation: %s\n", nNumUpdated, fMaxRadius, pAnimName );
	MessageBox( results, "Visible Radius Results", MB_OK );

	SetChangesMade();
}

void CModelEditDlg::OnEditWeights()
{
	if (!VerifyModelOpen("Edit Animation Weight Sets"))
		return;

	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	WeightEditDlg dlg;

	dlg.m_pDlg = this;
	dlg.m_pModel = m_pModel;
	dlg.DoModal();

	if (dlg.m_bChangesMade)
		SetChangesMade();
}


void CModelEditDlg::SetCurrentLOD(float fLOD)
{
	m_CurrentLODDist = fLOD;
	m_RenderWnd.SetLOD(fLOD);
}

//this will create a NULL piece LOD at the specified distance from the camera
void CModelEditDlg::OnCreateNullLOD()
{
	if( !VerifyModelOpen( "Create NULL LOD" ) )
		return;

	// grab the selected piece LODs
	vector<ModelPiece*> selection;
	int numSelected = GetSelectedPieces( &m_PieceList, m_pModel, selection );

	if( !numSelected )
		return;

	CStringDlg Dlg;
	Dlg.m_bAllowNumbers = TRUE;

	if(Dlg.DoModal(IDS_ENTER_NULL_LOD_DISTANCE_CAPTION, IDS_ENTER_NULL_LOD_DISTANCE) != IDOK)
	{
		return;
	}

	float fDist = (float)atof(Dlg.m_EnteredText);

	//alright, time to create the NULL lod at the specified distance
	for(uint32 nCurrSel = 0; nCurrSel < selection.size(); nCurrSel++)
	{
	
		//add it to the piece
		ModelPiece* pPiece = selection[nCurrSel];

		//sanity check
#line 4423
		LTASSERT(pPiece, "");

		//add this LOD to the list
		pPiece->AddNullLOD(fDist);
	}
	
	// reload the piece tree
	FillPieceList( &m_PieceList, m_pModel );

	// adjust the LOD slider
	float maxLODDist = GetModelMaxLODDist( m_pModel );
	InitTheScrollBar( maxLODDist );
	SetCurrentLOD( 0.0f );

	//flag changes for save
	SetChangesMade();
}


void CModelEditDlg::OnPieceInfo()
{
	if( !VerifyModelOpen( "Edit Piece Info" ) )
		return;

	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);  	

	// grab the selected piece LODs
	vector<PieceLODInfo> selection;

	int numSelected = GetSelectedPieceLODs( &m_PieceList, m_pModel, selection );

	if( !numSelected )
		return;

	// launch the piece info dialog
	CPieceMaterialDlg dlg( selection );
	if( dlg.DoModal() == IDOK )
	{
		// check if any lod dists changed
		if( dlg.m_LODDistChanged )
		{
			// sort the piece lods
			for( uint32 i = 0; i < m_pModel->NumPieces(); i++ )
			{
				// get the current piece
				ModelPiece* curPiece = m_pModel->GetPiece( i );
				if( !curPiece )
				{
#line 4472
					LTASSERT(0, "");
					continue;
				}
				curPiece->SortLODs();
			}

			// reload the piece tree
			FillPieceList( &m_PieceList, m_pModel );

			// adjust the LOD slider
			float maxLODDist = GetModelMaxLODDist( m_pModel );
			InitTheScrollBar( maxLODDist );
			SetCurrentLOD( 0.0f );
		}

		SetChangesMade();
	}
}


void CModelEditDlg::OnPieceExpandAll( void )
{
	m_PieceList.ExpandAll();
}


void CModelEditDlg::OnPieceCollapseAll( void )
{
	m_PieceList.CollapseAll();
	m_PieceList.ClearSelection();
}


void CModelEditDlg::OnEndlabeleditNodeList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

	// Update the node's name
	if ((pDispInfo->item.mask & LVIF_TEXT) != 0)
	{
		m_pModel->GetNode(pDispInfo->item.iItem)->SetName(pDispInfo->item.pszText);
		m_pModel->BuildChildNodeMaps();
	}
	
	SetChangesMade();

	*pResult = TRUE;
}

void CModelEditDlg::OnItemChangedNodeList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	ModelNode *pNode;
	unsigned char newFlags;

	// Refresh the selection state array entry
	// t.f important	
	
	if (m_pModel && m_RenderWnd.GetSelectedNodesSize() ) //m_SelectedNodes)
	{
		DWORD iIndex = (DWORD)pNMListView->iItem;

		if (m_NodeList.GetItemState((int)iIndex, LVIS_SELECTED))
		{
			int bSelect = m_NodeList.GetCheck((int)iIndex) ? true : false;

			m_RenderWnd.m_SelectedNodes[iIndex] |= 1;

			for (int nCount = 0; nCount < m_NodeList.GetItemCount(); nCount ++)
			{
				if (m_NodeList.GetItemState((int)nCount, LVIS_SELECTED))
				{
					m_NodeList.SetCheck(nCount, bSelect);

					pNode = m_pModel->GetNode(iIndex);

					if (g_bUpdateNodeFlags)
					{
						newFlags = pNode->m_Flags;

						if (m_NodeList.GetCheck(nCount))
							newFlags |= MNODE_ROTATIONONLY;
						else
							newFlags &= ~MNODE_ROTATIONONLY;

						if (newFlags != pNode->m_Flags)
						{
							pNode->m_Flags = newFlags;
						}			
					}

					SetChangesMade();
				}
			}
		}
		else
		{

			DWORD iIndex = (DWORD)pNMListView->iItem;
			if ((iIndex < (DWORD)m_NodeList.GetItemCount()) && (iIndex < m_RenderWnd.GetSelectedNodesSize()))
			{
				if (!m_NodeList.GetItemState((int)iIndex, LVIS_SELECTED))
					m_RenderWnd.m_SelectedNodes[iIndex] &= ~1;
				else
					m_RenderWnd.m_SelectedNodes[iIndex] |= 1;
			}

			pNode = m_pModel->GetNode(iIndex);

			if (g_bUpdateNodeFlags)
			{
				newFlags = pNode->m_Flags;

				if (m_NodeList.GetCheck(pNMListView->iItem))
					newFlags |= MNODE_ROTATIONONLY;
				else
					newFlags &= ~MNODE_ROTATIONONLY;

				if (newFlags != pNode->m_Flags)
				{
					pNode->m_Flags = newFlags;
				
				}
			}
			 SetChangesMade();
		}
	}
	
	*pResult = 0;
}

void CModelEditDlg::OnDestroy() 
{
	// Stop the idling thread
	m_cWinIdle.EndIdle();

	CDialog::OnDestroy();
}

// one of the tree controls has had its selection changed
LRESULT CModelEditDlg::OnTreeSelChanged( WPARAM wParam, LPARAM lParam )
{
	CLTWinTreeMgr* tree = (CLTWinTreeMgr*)wParam;

	switch( tree->GetDlgCtrlID() )
	{
	case IDC_PIECES:		// handle the piece tree control
		PieceSelChanged( tree );
		break;
	default:
#line 4651
		ASSERT(0);			// unhandled tree control
		break;
	}

	return 0;
}

// a new piece has been selected
void CModelEditDlg::PieceSelChanged( CLTWinTreeMgr* tree )
{
	// t.f important	
	
	if( !m_pModel || !m_RenderWnd.GetSelectedPiecesSize() )
		return;

	PieceListItem* item;

	// get the root iterator
	CLTWinTreeItemIter* iter = tree->CreateIter();
	if( !iter )
		return;

	// visit each piece
	for( ; iter->IsMore(); iter->Next() )
	{
		item = (PieceListItem*)iter->Current();
		int curPiece = item->m_PieceNum;

		bool selected = item->IsSelected() != 0;

		// check the children if the parent isn't selected
		if( !selected )
		{
			CLTWinTreeItemIter* childIter = item->CreateChildIter();

			for( ; !selected && childIter->IsMore(); childIter->Next() )
			{
				item = (PieceListItem*)childIter->Current();
				selected = item->IsSelected() != 0;
			}

			delete childIter;
		}

		if( curPiece < m_RenderWnd.GetSelectedPiecesSize() )
		{
			m_RenderWnd.m_SelectedPieces[curPiece] = selected;
		}
		else
#line 4700
			ASSERT(0);
	}

	delete iter;
	
}

// one of the tree controls has had its selection edited
LRESULT CModelEditDlg::OnTreeEditText( WPARAM wParam, LPARAM lParam )
{
	CLTWinTreeMgr* tree = (CLTWinTreeMgr*)wParam;
	PieceListItem* item = (PieceListItem*)lParam;

	switch( tree->GetDlgCtrlID() )
	{
	case IDC_PIECES:		// handle the piece tree control
		PieceEditText( tree, item );
		break;
	default:
#line 4719
		ASSERT(0);			// unhandled tree control
		break;
	}

	return 0;
}

// a piece has had its name changed
void CModelEditDlg::PieceEditText( CLTWinTreeMgr* tree, PieceListItem* item )
{
	m_pModel->GetPiece( item->m_PieceNum )->SetName( item->GetText() );

	SetChangesMade();
}


// retrieve a list of the selected pieces (returns number of selected pieces)
// this does not iterate through children, the piece itself must be explicitly selected in order to be returned
int CModelEditDlg::GetSelectedPieces( CLTWinTreeMgr* tree, Model* model, vector<ModelPiece*>& selection )
{
	int numSelected = 0;
	selection.clear();

	if( !model )
		return numSelected;

	// get the root iterator
	CLTWinTreeItemIter* iter = tree->CreateIter();
	if( !iter )
		return numSelected;

	// visit each piece
	for( ; iter->IsMore(); iter->Next() )
	{
		PieceListItem* item = (PieceListItem*)iter->Current();

		if( item->IsSelected() )
		{
			ModelPiece* curPiece = model->GetPiece( item->m_PieceNum );
#line 4758
			LTASSERT( curPiece, "" );
			selection.push_back( curPiece );
			numSelected++;
		}
	}

	delete iter;

	return numSelected;
}


// retrieve a list of the selected piece LODs (returns number of selected LODs)
// if firstIfParentOnly is true, then only the 0th lod will be returned if only the parent piece is selected
// otherwise all lods will be returned for the selected piece
int CModelEditDlg::GetSelectedPieceLODs( CLTWinTreeMgr* tree, Model* model, vector<PieceLODInfo>& selection, bool firstIfParentOnly )
{
	PieceLODInfo pieceLOD;
	int numSelected = 0;
	selection.clear();

	if( !model )
		return numSelected;

	// get the root iterator
	CLTWinTreeItemIter* iter = tree->CreateIter();
	if( !iter )
		return numSelected;

	// visit each piece
	for( ; iter->IsMore(); iter->Next() )
	{
		PieceListItem* item = (PieceListItem*)iter->Current();
		int curPiece = item->m_PieceNum;

		// check if any children are selected first
		bool childSelected = false;

		CLTWinTreeItemIter* childIter = item->CreateChildIter();

		for( ; childIter->IsMore(); childIter->Next() )
		{
			PieceListItem* childItem = (PieceListItem*)childIter->Current();
			if( childItem->IsSelected() )
			{
				// found a selected pieceLOD, add it to the selection list
				childSelected = true;
				pieceLOD.m_ModelPiece = model->GetPiece( curPiece );
				pieceLOD.m_LODNum = childItem->m_LOD;
				pieceLOD.m_PieceLOD = pieceLOD.m_ModelPiece->GetLOD( (uint32)pieceLOD.m_LODNum );
#line 4808
				LTASSERT( pieceLOD.m_PieceLOD, "" );
				selection.push_back( pieceLOD );
				numSelected++;
			}
		}

		// no children are selected, check if the parent is selected
		if( !childSelected )
		{
			if( item->IsSelected() )
			{
				ModelPiece* mainPiece = model->GetPiece( curPiece );

				// parent is selected
				if( firstIfParentOnly )
				{
					// add only the first child LOD to selection
					pieceLOD.m_ModelPiece = mainPiece;
					pieceLOD.m_LODNum = 0;
					pieceLOD.m_PieceLOD = mainPiece->GetLOD( (unsigned)0 );
#line 4828
					LTASSERT( pieceLOD.m_PieceLOD, "" );
					selection.push_back( pieceLOD );
					numSelected++;
				}
				else
				{
					// add all child LODs to selection
					for( uint32 i = 0; i < mainPiece->NumLODs(); i++ )
					{
						pieceLOD.m_ModelPiece = mainPiece;
						pieceLOD.m_LODNum = i;
						pieceLOD.m_PieceLOD = mainPiece->GetLOD( i );
#line 4840
						LTASSERT( pieceLOD.m_PieceLOD, "" );
						selection.push_back( pieceLOD );
						numSelected++;
					}
				}
			}
		}

		delete childIter;
	}

	delete iter;

	return numSelected;
}

BOOL CModelEditDlg::UpdateSelectedAnimList()
{
	DWORD i, index;

	
	// Get rid of them all if the model isn't there.
	if(!m_pModel)
	{
		m_SelectedAnims.Term();
		return TRUE;
	}

	// Get rid of invalid ones.
	for(i=0; i < m_SelectedAnims; i++)
	{
		if(m_SelectedAnims[i] >= m_pModel->NumAnims())
		{
			m_SelectedAnims.Remove(i);
			--i;
		}
	}

	// Add new selections and remove old ones.
	for(i=0; i < (DWORD)m_AnimList.GetItemCount(); i++)
	{
		if(m_AnimList.GetItemState((DWORD)i, LVIS_SELECTED) == 0)
		{
			index = m_SelectedAnims.FindElement(i);
			if(index != BAD_INDEX)
			{
				m_SelectedAnims.Remove(index);
			}
		}
		else
		{
			if(m_SelectedAnims.FindElement(i) == BAD_INDEX)
			{
				m_SelectedAnims.Append(i);
			}
		}
	}

	return TRUE;
}

void CModelEditDlg::OnSelChangeAnimList()
{
	DWORD i;
	MEAnimInfo *pInfo;
	
	if(!m_pModel)
		return;


	UpdateSelectedAnimList();

	
	// Activate/deactivate the animations.
	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		pInfo = &m_AnimInfos[i];

		if(i >= m_SelectedAnims.GetSize())
		{
			pInfo->Reset(NULL);
		}
	}

	
	// Activate any new ones and change the animation for any existing ones.
	for(i=0; i < m_SelectedAnims.GetSize(); i++)
	{
		if(i >= NUM_ANIM_INFOS)
			break;
	
		pInfo = &m_AnimInfos[i];
		if(!pInfo->m_Wnd.IsActive())
		{
			pInfo->m_Wnd.SetActive(TRUE);
			pInfo->m_Wnd.SetAnim(m_pModel->GetAnim(m_SelectedAnims[i]));
			trk_Init(&pInfo->m_Tracker, m_pModel, m_SelectedAnims[i]);
		}
		else if(m_SelectedAnims[i] != pInfo->m_Tracker.m_TimeRef.m_Cur.m_iAnim)
		{
			pInfo->m_Wnd.SetAnim(m_pModel->GetAnim(m_SelectedAnims[i]));
			trk_SetCurAnim(&pInfo->m_Tracker, m_SelectedAnims[i], pInfo->IsAnimPlaying() ? true : false);

			// Update the frame string and time....

			UpdateEditFrameString();
			UpdateEditFrameTime();
		}

		ModelAnim *pAnim = pInfo->CurAnim();

		pInfo->m_Tracker.m_TimeRef.m_iWeightSet = pAnim ? (pAnim->m_ModelEditWeightSet) : 0;
	}

	if(m_SelectedAnims.GetSize() == 0)
	{
		UpdateEditFrameString();
		UpdateEditFrameTime();
	}



	// Set button labels.
	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		pInfo = &m_AnimInfos[i];
		
		ModelAnim *pAnim = pInfo->CurAnim();

		if (pAnim)
		{
			if(pInfo->m_Wnd.IsActive())
			{
				::EnableWindow(::GetDlgItem(m_hWnd, pInfo->m_AnimButtonID), TRUE);
				SetDlgItemText(pInfo->m_AnimButtonID, pAnim->GetName());
			}
			else
			{
				::EnableWindow(::GetDlgItem(m_hWnd, pInfo->m_AnimButtonID), FALSE);
				SetDlgItemText(pInfo->m_AnimButtonID, "NONE");
			}
		}
	}

	UpdateEditFrameStringEnabled();
	UpdateEditFrameTimeEnabled();
}


void CModelEditDlg::OnBeginLabelEditAnimList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

	*pResult = ((m_pModel->GetAnimInfo(pDispInfo->item.iItem))->GetAnimOwner() != m_pModel);
}

void CModelEditDlg::OnEndLabelEditAnimList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

	if ((pDispInfo->item.mask & LVIF_TEXT) != 0)
		(m_pModel->GetAnim(pDispInfo->item.iItem))->SetName(pDispInfo->item.pszText);
	
	SetChangesMade();

	*pResult = TRUE;
}


void CModelEditDlg::OnItemChangingAnimList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;

	if ((pNMListView->uOldState & 0x3000) == 0)
		*pResult = 0;
	// Make sure the checkbox state is correct.  (Note : I have no idea what constant value this mask associates with..)
	else if ((m_pModel->GetAnimInfo(pNMListView->iItem))->GetAnimOwner() == m_pModel)
		*pResult = (pNMListView->uNewState & 0x2000) == 0;
	else
		*pResult = (pNMListView->uNewState & 0x1000) == 0;
}

void CModelEditDlg::OnBeginDragAnimList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
	
	*pResult = 0;
}

void CModelEditDlg::OnDropAnimList(int iItem)
{
	// Handle rearrangement of the animation list
	if (iItem != m_AnimList.GetDragIndex())
	{
		// Adjust for post-insertion instead of pre-insertion
		iItem = min(iItem, m_AnimList.GetItemCount() - 1);
		MoveAnims(iItem - m_AnimList.GetDragIndex());
	}
}

// ------------------------------------------------------------------------
// when the right button is clicked on one of our controls, see 
// get the menu for it.
// ------------------------------------------------------------------------
void CModelEditDlg::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	CMenu menu;
	
	if (pWnd->m_hWnd == m_AnimList.m_hWnd)
	{
#line 5058
		VERIFY(menu.LoadMenu(IDR_MENU_ANIMLIST));
	}
	else if( pWnd->m_hWnd == m_NodeList.m_hWnd )
	{
#line 5062
		VERIFY(menu.LoadMenu(IDR_NODE_EDIT));
	}
	else if( pWnd->m_hWnd == m_PieceList.m_hWnd )
	{
#line 5066
		VERIFY(menu.LoadMenu(IDR_PIECE_EDIT));
	}
	else if( pWnd->m_hWnd == m_SocketList.m_hWnd )
	{
#line 5070
		VERIFY(menu.LoadMenu(IDR_SOCKET_EDIT));
	}
	else if( pWnd->m_hWnd == m_ChildModelList.m_hWnd )
	{
#line 5074
		VERIFY(menu.LoadMenu(IDR_CHILDMODEL_EDIT));
	}
	else return;

	CMenu* pPopup = menu.GetSubMenu(0);
#line 5080
	ASSERT(pPopup != NULL);

	pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);	
}


void CModelEditDlg::OnSortAnimName() 
{
	// Make sure this is valid...
	if ((!m_pModel) || (m_pModel->NumAnims() < 2))
		return;

	// Sort the animation list
	AnimInfo temp;
	DWORD i,j;

	for (i = 0; i < m_pModel->NumAnims() - 1; i++)
		for (j = i + 1; j < m_pModel->NumAnims(); j++)
		{
			if (stricmp(m_pModel->GetAnim(i)->GetName(), m_pModel->GetAnim(j)->GetName()) > 0)
			{
				temp = m_pModel->m_Anims[i];
				m_pModel->m_Anims[i] = m_pModel->m_Anims[j];
				m_pModel->m_Anims[j] = temp;
			}
		}

	SetChangesMade();

	// Re-display the animation list
	FillAnimList();
}

void CModelEditDlg::OnSortAnimRelation() 
{
	// Make sure this is valid...
	if ((!m_pModel) || (m_pModel->NumAnims() < 2))
		return;

	// Sort the animation list
	AnimInfo temp;
	DWORD i,j;

	for (i = 0; i < m_pModel->NumAnims() - 1; i++)
		for (j = i + 1; j < m_pModel->NumAnims(); j++)
		{
			int iDiffi = (int)(m_pModel->GetAnimInfo(i)->GetAnimOwner() - m_pModel);
			int iDiffj = (int)(m_pModel->GetAnimInfo(j)->GetAnimOwner() - m_pModel);
			if (iDiffi > iDiffj)
			{
				temp = m_pModel->m_Anims[i];
				m_pModel->m_Anims[i] = m_pModel->m_Anims[j];
				m_pModel->m_Anims[j] = temp;
			}
		}

	SetChangesMade();

	// Re-display the animation list
	FillAnimList();
}

void CModelEditDlg::OnDblClkSocketList() 
{
	ModelSocket *pSocket;
	int iSocket;
	EulerAngles angles;

	if (!m_pModel)
		return;

	// Get the selected socket
	iSocket = m_SocketList.GetCurSel();

	// This should never happen
	if ((iSocket < 0) || (iSocket >= (int)m_pModel->NumSockets()))
		return;

	pSocket = m_pModel->GetSocket(iSocket);
	
	// Get the attachment from the registry
	CString csAttachment("");

	CRegMgr regMgr;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Attachments", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = 256;
		regMgr.Get(pSocket->GetName(), csAttachment.GetBufferSetLength(dwSize), dwSize);
		csAttachment.ReleaseBuffer(-1);
	}

	CSocketEdit dlg;

	int dlgResult = IDOK;
	do
	{
		// Convert the rotation to euler angles
		angles = Eul_FromQuat(pSocket->m_Transform.m_rRot, EulOrdXYZs);

		// Set up the dialog
		dlg.m_Name = pSocket->GetName();
		dlg.m_NodeName= m_pModel->GetNode( pSocket->m_iNode )->GetName();
		dlg.m_PosX = pSocket->m_Transform.m_vPos.x;
		dlg.m_PosY = pSocket->m_Transform.m_vPos.y;
		dlg.m_PosZ = pSocket->m_Transform.m_vPos.z;
		dlg.m_RotX = angles.x * (180.0f / MATH_PI);
		dlg.m_RotY = angles.y * (180.0f / MATH_PI);
		dlg.m_RotZ = angles.z * (180.0f / MATH_PI);
		dlg.m_Scale = pSocket->m_Transform.m_fScale;

		dlg.m_Attachment = csAttachment;

		// Edit the socket
		dlgResult = dlg.DoModal();
		if (dlgResult == IDCANCEL)
			return;

		// Change the position
		pSocket->m_Transform.m_vPos.x = dlg.m_PosX;
		pSocket->m_Transform.m_vPos.y = dlg.m_PosY;
		pSocket->m_Transform.m_vPos.z = dlg.m_PosZ;

		// Change the rotation
		angles.x = MATH_DEGREES_TO_RADIANS(dlg.m_RotX);
		angles.y = MATH_DEGREES_TO_RADIANS(dlg.m_RotY);
		angles.z = MATH_DEGREES_TO_RADIANS(dlg.m_RotZ);
		pSocket->m_Transform.m_rRot = Eul_ToQuat(angles);

		// Change the scale 
		pSocket->m_Transform.m_fScale = dlg.m_Scale;

		// Change the name
		if (dlg.m_Name.CompareNoCase(pSocket->GetName()) != 0)
		{
			pSocket->SetName(dlg.m_Name);
			FillSocketList(TRUE);
			// Make sure the attachment tries to change to the new value
			csAttachment = _T("");
		}

		// Change the attachment
		if (dlg.m_Attachment.CompareNoCase(csAttachment) != 0)
		{
			// Clear out the old attachment
			if (pSocket->m_pAttachment)
				delete pSocket->m_pAttachment;
			pSocket->m_pAttachment = NULL;

			if (dlg.m_Attachment.GetLength())
			{
				if( IsFilenameLTAExt( dlg.m_Attachment ) )
				{
					
					LPCTSTR str = dlg.m_Attachment.LockBuffer();
					dlg.m_Attachment.UnlockBuffer();
					Model *pModel = load_LTA_Using_FeedBackDialog( str, false  );

					if( pModel == NULL )
					{
						MessageBox("Failed to load lta file","load error");
						dlg.m_Attachment = csAttachment ;
					
					}else // success !!
					{
						pSocket->m_pAttachment = pModel ;
					}
				}
			
			}

			// Store the attachment in the registry if it didn't fail loading
			if (dlg.m_Attachment.CompareNoCase(csAttachment) != 0)
				regMgr.Set(pSocket->GetName(), (LPCTSTR)dlg.m_Attachment);

			// Save the string for the next go-round
			csAttachment = dlg.m_Attachment;
		}

		SetChangesMade();

	} while (dlgResult != IDOK);
}

float CModelEditDlg::CalcFOV()
{
	CRegMgr regMgr;
	CString csFOV;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Render", HKEY_CURRENT_USER))
	{
		UINT32 dwSize = 256;
		csFOV = "90";
		regMgr.Get("FOV", csFOV.GetBufferSetLength(dwSize), dwSize);
		csFOV.ReleaseBuffer(-1);
		return max((float)atof(csFOV), 10.0f);
	}
	else
		return 90.0f;
}

void CModelEditDlg::SetFOV(float FOV)
{
	CRegMgr regMgr;
	CString csFOV;
	if (regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Render", HKEY_CURRENT_USER))
	{
		csFOV.Format("%f", FOV);
		regMgr.Set("FOV", csFOV);
	}
}


MEAnimInfo* CModelEditDlg::GetAnimInfo(uint32 iAnimInfo)
{
#line 5293
	ASSERT(iAnimInfo < NUM_ANIM_INFOS);
	return &m_AnimInfos[iAnimInfo];
}


void CModelEditDlg::StopAllPlayback()
{
	uint32 i;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		m_AnimInfos[i].StopPlayback();
	}
}


void CModelEditDlg::ResetAnimInfos()
{
	uint32 i;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		GetAnimInfo(i)->Reset();
	}
}


// ------------------------------------------------------------------------
void CModelEditDlg::IncKeyframe(BOOL bForward)
{
	DWORD i, iKeyframe;
	MEAnimInfo *pInfo;

	for(i=0; i < NUM_ANIM_INFOS; i++)
	{
		pInfo = GetAnimInfo(i);

		// if the animation slot is valid 
		if( pInfo && pInfo->GetModel() && pInfo->CurAnim() )
		{
			if(bForward)
			{
				iKeyframe = (pInfo->m_Tracker.m_TimeRef.m_Cur.m_iFrame + 1) % pInfo->CurAnim()->NumKeyframes();
			}
			else
			{
				if(pInfo->m_Tracker.m_TimeRef.m_Cur.m_iFrame == 0)
				{
					if( pInfo->CurAnim()->NumKeyFrames() == 0 )
						iKeyframe = 0 ;
					else {
						iKeyframe = (int)(pInfo->CurAnim()->NumKeyframes() - 1);
					}
				}else
					iKeyframe = (int)(pInfo->m_Tracker.m_TimeRef.m_Cur.m_iFrame - 1);
			}

			SetCurrentPosition(i, (DWORD)iKeyframe, (DWORD)iKeyframe, 0.0f);
			pInfo->SetKeyframeWindowTime();
		}
	}
}


void CModelEditDlg::OnOK()
{
	// Forward the enter key to the two edit controls on the dialog 
	//	(Note: Gross hack because MFC uses the enter key for "OK" in dialog-based apps)
	if (GetFocus() == &m_EditFrameTime)
		SetEditFrameTime( );
	if (GetFocus() == &m_EditFrameString)
		SetEditFrameString( );
}


BOOL CModelEditDlg::OnCommand(WPARAM wParam, LPARAM lParam) 
{
	DWORD i;
	MEAnimInfo *pInfo;
	ModelAnim *pAnim;


	if(m_pModel)
	{
		for(i=0; i < NUM_ANIM_INFOS; i++)
		{
			pInfo = GetAnimInfo(i);

			if(LOWORD(wParam) == pInfo->m_AnimButtonID)
			{
				if(pInfo->m_Wnd.IsActive())
				{
					WeightSetSelectDlg dlg(m_pModel, pInfo->CurAnim()->m_ModelEditWeightSet);

					if(dlg.DoModal() == IDOK)
					{
						// Set it up..
						if(pAnim = pInfo->CurAnim())
						{
							if(pAnim->m_ModelEditWeightSet != dlg.m_SelectedSet)
							{
								pAnim->m_ModelEditWeightSet = dlg.m_SelectedSet;
								SetChangesMade();
							}
						}

						// Make it update the trackers..
						OnSelChangeAnimList();
					}
				}
				
				break;
			}
		}
	}

	return CDialog::OnCommand(wParam, lParam);
}


void CModelEditDlg::OnFrameStringChange()
{
	if(m_bInStringChange)
		return;

	TempVarSetter<BOOL> setter(&m_bInStringChange, TRUE);

	SetEditFrameString();
}


void CModelEditDlg::OnFrameTimeChange()
{
	if(m_bInStringChange)
		return;

	TempVarSetter<BOOL> setter(&m_bInStringChange, TRUE);

	SetEditFrameTime();
}


void CModelEditDlg::OnOptionsShoworiginalmodel() 
{
		m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel = !m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel ;
}


//------------------------------------------------------------------
//
//   FUNCTION : OnExportModelStringKeys()
//
//   PURPOSE  : Exports string keys from a given model
//
//------------------------------------------------------------------

void CModelEditDlg::OnOptionsShowVertexWeighting() 
{
		m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights = !m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights;
}

void CModelEditDlg::OnNodeEditLookAt()
{
	if( !m_pModel )
		return;

	int selection = m_NodeList.GetSelectionMark();

	if( selection <= -1 )
		return;

	LTMatrix* mat = m_pModel->GetTransform( selection );
#line 5485
	ASSERT( mat );

	LTVector pos;
	mat->GetTranslation( pos );
	pos.z *= -1.0f;

	m_RenderWnd.m_Camera.LookAtPoint( pos );
}

void CModelEditDlg::OnSocketEditLookAt()
{
	if( !m_pModel )
		return;

	int selection = m_SocketList.GetCurSel();

	if( (selection < 0) || (selection >= (int)m_pModel->NumSockets()) )
		return;

	LTMatrix xform;
	ModelSocket* socket = m_pModel->GetSocket( selection );	
	if( !m_pModel->GetSocketTransform( socket, &xform ) )
	{
#line 5508
		ASSERT( 0 );
		return;
	}

	LTVector pos;
	xform.GetTranslation( pos );
	pos.z *= -1.0f;

	m_RenderWnd.m_Camera.LookAtPoint( pos );
}


//------------------------------------------------------------------
//
//   FUNCTION : OnExportWeightSets()
//
//   PURPOSE  : Exports weight sets for this model
//
//------------------------------------------------------------------

//------------------------------------------------------------------
//
//   FUNCTION : OnImportWeightSets()
//
//   PURPOSE  : Imports weight sets for this model
//
//------------------------------------------------------------------

void CModelEditDlg::OnUpdateNeedsModel(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_pModel != NULL);
}

void CModelEditDlg::OnUpdateWireframe(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bWireframe != FALSE);
}

void CModelEditDlg::OnUpdateCameraFollow(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_bCameraFollow != FALSE);
}

void CModelEditDlg::OnUpdateDims(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDims != FALSE);
}

void CModelEditDlg::OnUpdateAnimBox(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bAnimBox != FALSE);
}

void CModelEditDlg::OnUpdateDrawSkeleton(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawSkeleton != FALSE);
}

void CModelEditDlg::OnUpdateShowSockets(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawSockets != FALSE);
}

void CModelEditDlg::OnUpdateShowAttachments(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawAttachments != FALSE);
}

void CModelEditDlg::OnUpdateSolidAttachments(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bSolidAttachments != FALSE);
}

void CModelEditDlg::OnUpdateOptionsShoworiginalmodel(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel != FALSE);
}

void CModelEditDlg::OnUpdateOptionsShowVertexWeighting(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights != FALSE);
}

void CModelEditDlg::OnShowNormals()
{
	m_RenderWnd.m_DrawStruct.m_bNormals = !m_RenderWnd.m_DrawStruct.m_bNormals;
}

void CModelEditDlg::OnUpdateShowNormals(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bNormals != FALSE);
}

void CModelEditDlg::OnShowModel()
{
	m_RenderWnd.m_DrawStruct.m_bDrawModel = !m_RenderWnd.m_DrawStruct.m_bDrawModel;
}

void CModelEditDlg::OnUpdateShowModel(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawModel != FALSE);
}

void CModelEditDlg::OnShowPhysicsShapes()
{
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes = !m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes;
}

void CModelEditDlg::OnUpdateShowPhysicsShapes(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes != FALSE);
}

void CModelEditDlg::OnShowPhysicsConstraints()
{
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints = !m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints;
}

void CModelEditDlg::OnUpdateShowPhysicsConstraints(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints != FALSE);
}

void CModelEditDlg::OnEditPhysics()
{
	m_PhysicsDlg.ShowWindow(SW_SHOW);
}

void CModelEditDlg::OnSaveShowOptions()
{
	SaveShowSettings();
}

void CModelEditDlg::OnOptionsSettings()
{
	CSettingsBaseDlg dlg("Settings", this);
	CSettingsGeneralDlg General;

	dlg.AddPage(&General);
	dlg.DoModal();
}

void CModelEditDlg::OnModelProperties()
{
	CModelPropertiesDlg dlg;

	IdleChanger idle(&m_cWinIdle, IDLE_DIALOG_DELAY);

	if (m_pModel)
	{
		dlg.m_bExcludeGeom				= m_pModel->m_bExcludeGeom;
		dlg.m_nCompressionType			= m_pModel->m_CompressionType;
		dlg.m_fMinBoneWeight			= m_pModel->m_fMinBoneWeight;
		dlg.m_fAdditiveVisibleRadius	= m_pModel->m_fAdditiveVisibleRadius;

		if (dlg.DoModal() == IDOK)
		{
			m_pModel->m_bExcludeGeom			= dlg.m_bExcludeGeom;
			m_pModel->m_CompressionType			= dlg.m_nCompressionType;
			m_pModel->m_fMinBoneWeight			= dlg.m_fMinBoneWeight;
			m_pModel->m_fAdditiveVisibleRadius	= dlg.m_fAdditiveVisibleRadius;
		}
	}
}

void CModelEditDlg::OnRegisterFileTypes()
{
	theApp.RegisterFileTypes(true);
}

void CModelEditDlg::OnChangePlaybackRate()
{
	if(m_PlaybackRateEdit.GetWindowTextLength())
		UpdateData(TRUE);
}

void CModelEditDlg::OnItemChangedAnimList(NMHDR* pNMHDR, LRESULT* pResult)
{
	OnSelChangeAnimList();
	UpdateDimensionsDlg();
}

void CModelEditDlg::OnItemChangedChildModelList(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
	*pResult = 0;

	if(!m_pModel || !g_bUpdateChildFlags)
		return;

	int iItem = pNMListView->iItem;
	bool bCheck = m_ChildModelList.GetCheck(iItem) != 0;

	CString sFilename = m_ChildModelList.GetItemText(iItem, 0);

	ChildInfo* pChild = m_pModel->FindChildModelByFilename((char*)(LPCTSTR)sFilename);
	if(pChild && (pChild->m_bEmbedded != bCheck))
	{
		pChild->m_bEmbedded = bCheck;
		SetChangesMade();
	}
}

void CModelEditDlg::OnKeyDownAnimList(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVKEYDOWN* pKeyDown = (NMLVKEYDOWN*)pNMHDR;
	*pResult = 0;

	if(pKeyDown->wVKey == VK_F2)
	{
		if(m_AnimList.GetSelectedCount() == 1)
		{
			POSITION pos = m_AnimList.GetFirstSelectedItemPosition();
			if(pos)
				m_AnimList.EditLabel(m_AnimList.GetNextSelectedItem(pos));
		}
	}
}

// Opens the child model in another ModelEdit
void CModelEditDlg::OnItemActivateChildModelList(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMITEMACTIVATE* pActivate = (NMITEMACTIVATE*)pNMHDR;
	*pResult = 0;

	if(!m_pModel)
		return;

	CString sChild = m_ChildModelList.GetItemText(pActivate->iItem, 0);

	CString sFilename = m_pModel->GetFilename();
	sFilename.Replace('/', '\\');

	int nSlash = sFilename.ReverseFind('\\');
	if(nSlash != -1)
		sFilename.Delete(nSlash + 1, sFilename.GetLength());

	sFilename += sChild;

	if((int)ShellExecute(GetSafeHwnd(), NULL, sFilename, NULL, NULL, SW_SHOWNORMAL) < 32)
	{
		CString sFormat;
		sFormat.LoadString(IDS_LAUNCHFAILED);

		CString sCaption;
		sCaption.LoadString(IDS_LAUNCHFAILED_CAPTION);

		CString sMessage;
		sMessage.FormatMessage(sFormat, sFilename);
		MessageBox(sMessage, sCaption, MB_ICONERROR);
	}
}

/////////////////////////////////////////////////////////////////////////////
// Settings

LRESULT CModelEditDlg::SettingsCallback(UINT nMsg, DWORD dwParam, void* pUser)
{
	CModelEditDlg* pDlg = (CModelEditDlg*)pUser;

	switch(nMsg)
	{
	case CModelEditApp::eSettingsMsg_Changed:
		pDlg->LoadSettings();
		break;
	}

	return 0;
}

void CModelEditDlg::LoadSettings()
{
	m_bConfirmLoadDlg = theApp.GetProfileInt("Options", "confirm_load", 1) != 0;
}

void CModelEditDlg::LoadLastModel()
{
	if(theApp.GetProfileInt("Options", "load_last_model", 0))
		theApp.GetRecentMenuMgr().OnOpenRecentFile(ID_FILE_RECENT_MODEL);
}

void CModelEditDlg::SaveWindowSettings()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	if(!IsZoomed())
	{
		theApp.WriteProfileInt("General", "Window.Left", rcWindow.left);
		theApp.WriteProfileInt("General", "Window.Right", rcWindow.right);
		theApp.WriteProfileInt("General", "Window.Top", rcWindow.top);
		theApp.WriteProfileInt("General", "Window.Bottom", rcWindow.bottom);
	}

	theApp.WriteProfileInt("General", "Zoomed", IsZoomed() == TRUE);
}

void CModelEditDlg::LoadWindowSettings()
{
	CRect rcWindow;
	GetWindowRect(&rcWindow);

	rcWindow.left	= theApp.GetProfileInt("General", "Window.Left", rcWindow.left);
	rcWindow.right	= theApp.GetProfileInt("General", "Window.Right", rcWindow.right);
	rcWindow.top	= theApp.GetProfileInt("General", "Window.Top", rcWindow.top);
	rcWindow.bottom	= theApp.GetProfileInt("General", "Window.Bottom", rcWindow.bottom);

	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(theApp.GetProfileInt("General", "Zoomed", 0))
		ShowWindow(SW_SHOWMAXIMIZED);

	m_RenderWnd.m_bCameraFollow = theApp.GetProfileInt("Show", "CameraFollow", TRUE) != 0;
	m_RenderWnd.m_DrawStruct.m_bWireframe = theApp.GetProfileInt("Show", "Wireframe", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bNormals = theApp.GetProfileInt("Show", "Normals", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawModel = theApp.GetProfileInt("Show", "Model", TRUE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes = theApp.GetProfileInt("Show", "PhysicsShapes", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints = theApp.GetProfileInt("Show", "PhysicsConstraints", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDims = theApp.GetProfileInt("Show", "Dims", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bAnimBox = theApp.GetProfileInt("Show", "AnimBox", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel = theApp.GetProfileInt("Show", "OriginalModel", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights = theApp.GetProfileInt("Show", "VertexWeights", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawSkeleton = theApp.GetProfileInt("Show", "Skeleton", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawSockets = theApp.GetProfileInt("Show", "Sockets", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bDrawAttachments = theApp.GetProfileInt("Show", "Attachments", FALSE) != 0;
	m_RenderWnd.m_DrawStruct.m_bSolidAttachments = theApp.GetProfileInt("Show", "SolidAttachments", TRUE) != 0;
}

void CModelEditDlg::SaveShowSettings()
{
	theApp.WriteProfileInt("Show", "CameraFollow", m_RenderWnd.m_bCameraFollow);
	theApp.WriteProfileInt("Show", "Wireframe", m_RenderWnd.m_DrawStruct.m_bWireframe);
	theApp.WriteProfileInt("Show", "Normals", m_RenderWnd.m_DrawStruct.m_bNormals);
	theApp.WriteProfileInt("Show", "Model", m_RenderWnd.m_DrawStruct.m_bDrawModel);
	theApp.WriteProfileInt("Show", "PhysicsShapes", m_RenderWnd.m_DrawStruct.m_bDrawPhysicsShapes);
	theApp.WriteProfileInt("Show", "PhysicsConstraints", m_RenderWnd.m_DrawStruct.m_bDrawPhysicsConstraints);
	theApp.WriteProfileInt("Show", "Dims", m_RenderWnd.m_DrawStruct.m_bDims);
	theApp.WriteProfileInt("Show", "AnimBox", m_RenderWnd.m_DrawStruct.m_bAnimBox);
	theApp.WriteProfileInt("Show", "OriginalModel", m_RenderWnd.m_DrawStruct.m_bDrawOriginalModel);
	theApp.WriteProfileInt("Show", "VertexWeights", m_RenderWnd.m_DrawStruct.m_bDrawVertexWeights);
	theApp.WriteProfileInt("Show", "Skeleton", m_RenderWnd.m_DrawStruct.m_bDrawSkeleton);
	theApp.WriteProfileInt("Show", "Sockets", m_RenderWnd.m_DrawStruct.m_bDrawSockets);
	theApp.WriteProfileInt("Show", "Attachments", m_RenderWnd.m_DrawStruct.m_bDrawAttachments);
	theApp.WriteProfileInt("Show", "SolidAttachments", m_RenderWnd.m_DrawStruct.m_bSolidAttachments);
}

void CModelEditDlg::EnableModelControls(bool bEnable)
{
	m_btnPrevKey.EnableWindow(bEnable);
	m_btnStop.EnableWindow(bEnable);
	m_btnFPlay.EnableWindow(bEnable);
	m_btnNextKey.EnableWindow(bEnable);
	m_AnimList.EnableWindow(bEnable);
	m_NodeList.EnableWindow(bEnable);
	m_ChildModelList.EnableWindow(bEnable);
	m_SocketList.EnableWindow(bEnable);
	m_PieceList.EnableWindow(bEnable);
}

/////////////////////////////////////////////////////////////////////////////
// Menu and status bar, after CFrameWnd

#line 5550
void CModelEditDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
#line 5555
	ASSERT(pPopupMenu != NULL);
	// check the enabled state of various menu items

	CCmdUI state;
	state.m_pMenu = pPopupMenu;
	ASSERT(state.m_pOther == NULL);
	ASSERT(state.m_pParentMenu == NULL);

	// determine if menu is popup in top-level menu and set m_pOther to
	//  it if so (m_pParentMenu == NULL indicates that it is secondary popup)
	if (AfxGetThreadState()->m_hTrackingMenu == pPopupMenu->m_hMenu)
		state.m_pParentMenu = pPopupMenu;    // parent == child for tracking popup
	else if (::GetMenu(m_hWnd) != NULL)
	{
		HMENU hParentMenu = ::GetMenu(m_hWnd);
		if (hParentMenu != NULL)
		{
			int nIndexMax = ::GetMenuItemCount(hParentMenu);
			for (int nItem = 0; nItem < nIndexMax; nItem++)
			{
				if (::GetSubMenu(hParentMenu, nItem) == pPopupMenu->m_hMenu)
				{
					// when popup is found, m_pParentMenu is containing menu
					state.m_pParentMenu = CMenu::FromHandle(hParentMenu);
					break;
				}
			}
		}
	}

	state.m_nIndexMax = pPopupMenu->GetMenuItemCount();
	for (state.m_nIndex = 0; state.m_nIndex < state.m_nIndexMax; state.m_nIndex++)
	{
		state.m_nID = pPopupMenu->GetMenuItemID(state.m_nIndex);
		if (state.m_nID == 0)
			continue; // menu separator or invalid cmd - ignore it

#line 5596
		ASSERT(state.m_pOther == NULL);
		ASSERT(state.m_pMenu != NULL);
		if (state.m_nID == (UINT)-1)
		{
			// possibly a popup menu, route to first item of that popup
			state.m_pSubMenu = pPopupMenu->GetSubMenu(state.m_nIndex);
			if (state.m_pSubMenu == NULL ||
				(state.m_nID = state.m_pSubMenu->GetMenuItemID(0)) == 0 ||
				state.m_nID == (UINT)-1)
			{
				continue;       // first item of popup can't be routed to
			}
			state.DoUpdate(this, TRUE);    // popups are never auto disabled
		}
		else
		{
			// normal menu item
			state.m_pSubMenu = NULL;
			state.DoUpdate(this, FALSE);
		}

		// adjust for menu deletions and additions
		UINT nCount = pPopupMenu->GetMenuItemCount();
		if (nCount < state.m_nIndexMax)
		{
			state.m_nIndex -= (state.m_nIndexMax - nCount);
			while (state.m_nIndex < nCount &&
				pPopupMenu->GetMenuItemID(state.m_nIndex) == state.m_nID)
			{
				state.m_nIndex++;
			}
		}
		state.m_nIndexMax = nCount;
	}
}

void CModelEditDlg::OnEnterIdle(UINT nWhy, CWnd* pWho)
{
	CDialog::OnEnterIdle(nWhy, pWho);

	if (nWhy != MSGF_MENU || m_nIDTracking == m_nIDLastMessage)
		return;

	SetMessageText(m_nIDTracking);
#line 5783
	ASSERT(m_nIDTracking == m_nIDLastMessage);
}

void CModelEditDlg::OnMenuSelect(UINT nItemID, UINT nFlags, HMENU hSysMenu)
{
	// set the tracking state (even if on MDI child)
	if (nFlags == 0xFFFF)
	{
		// cancel menu operation (go back to idle now)
		m_nIDTracking = AFX_IDS_IDLEMESSAGE;
		OnSetMessageString(m_nIDTracking, 0);
#line 5796
		ASSERT(m_nIDTracking == m_nIDLastMessage);
	}
	else
	{
		if (nItemID == 0 || nFlags & (MF_SEPARATOR|MF_POPUP|MF_MENUBREAK|MF_MENUBARBREAK))
		{
			// nothing should be displayed
			m_nIDTracking = 0;
		}
		else if (nItemID >= 0xF000 && nItemID < 0xF1F0) // max of 31 SC_s
		{
			// special strings table entries for system commands
			m_nIDTracking = ID_COMMAND_FROM_SC(nItemID);
#line 5809
			ASSERT(m_nIDTracking >= AFX_IDS_SCFIRST && m_nIDTracking < AFX_IDS_SCFIRST + 31);
		}
		else
		{
			// track on idle
			m_nIDTracking = nItemID;
		}
	}
}

LRESULT CModelEditDlg::OnPopMessageString(WPARAM wParam, LPARAM lParam)
{
	if (m_nFlags & WF_NOPOPMSG)
		return 0;

	return SendMessage(WM_SETMESSAGESTRING, wParam, lParam);
}

LRESULT CModelEditDlg::OnSetMessageString(WPARAM wParam, LPARAM lParam)
{
	UINT nIDLast = m_nIDLastMessage;
	m_nFlags &= ~WF_NOPOPMSG;

	CWnd* pMessageBar = &m_StatusBar;
	if (pMessageBar != NULL)
	{
		LPCTSTR lpsz = NULL;
		CString strMessage;

		// set the message bar text
		if (lParam != 0)
		{
#line 5853
			ASSERT(wParam == 0);    // can't have both an ID and a string
			lpsz = (LPCTSTR)lParam; // set an explicit string
		}
		else if (wParam != 0)
		{
			// get message associated with the ID indicated by wParam
			GetMessageString((UINT)wParam, strMessage);
			lpsz = strMessage;
		}
		pMessageBar->SetWindowText(lpsz);

		// update owner of the bar in terms of last message set
		m_nIDLastMessage = (UINT)wParam;
		m_nIDTracking = (UINT)wParam;
	}

	m_nIDLastMessage = (UINT)wParam;    // new ID (or 0)
	m_nIDTracking = (UINT)wParam;       // so F1 on toolbar buttons work
	return nIDLast;
}

void CModelEditDlg::GetMessageString(UINT nID, CString& rMessage) const
{
	// load appropriate string
	LPTSTR lpsz = rMessage.GetBuffer(255);
	if (AfxLoadString(nID, lpsz) != 0)
	{
		// first newline terminates actual string
		lpsz = strchr(lpsz, '\n');
		if (lpsz != NULL)
			*lpsz = '\0';
	}
	rMessage.ReleaseBuffer();
}

void CModelEditDlg::SetMessageText(LPCTSTR lpszText)
{
	SendMessage(WM_SETMESSAGESTRING, 0, (LPARAM)lpszText);
}

void CModelEditDlg::SetMessageText(UINT nID)
{
	SendMessage(WM_SETMESSAGESTRING, (WPARAM)nID, 0);
}

bool CModelEditDlg::CreateStatusBar()
{
	UINT nIndicators[] = { ID_SEPARATOR };

	if(!m_StatusBar.CreateEx(this) || !m_StatusBar.SetIndicators(nIndicators, LTARRAYSIZE(nIndicators)))
		return false;

	CRegMgr regMgr;
	if(regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Options", HKEY_CURRENT_USER))
	{
		if(regMgr.Get("StatusBar", 1) > 0)
			m_StatusBar.ShowWindow(SW_SHOWNA);
		else
			m_StatusBar.ShowWindow(SW_HIDE);
	}
	else
		m_StatusBar.ShowWindow(SW_SHOWNA);

	return true;
}

void CModelEditDlg::OnViewStatusBar()
{
	if(!::IsWindow(m_StatusBar.GetSafeHwnd()))
		return;

	bool bShow = !m_StatusBar.IsVisible();
	m_StatusBar.ShowWindow(bShow ? SW_SHOWNA : SW_HIDE);

	CRegMgr regMgr;
	if(regMgr.Init(szRegKeyCompany, szRegKeyApp, szRegKeyVer, "Options", HKEY_CURRENT_USER))
		regMgr.Set("StatusBar", bShow ? 1 : 0);

	RecalcLayout();
}

void CModelEditDlg::OnUpdateViewStatusBar(CCmdUI* pCmdUI)
{
	if(::IsWindow(m_StatusBar.GetSafeHwnd()))
	{
		pCmdUI->Enable(TRUE);
		pCmdUI->SetCheck(m_StatusBar.IsVisible() != FALSE);
	}
	else
	{
		pCmdUI->Enable(FALSE);
		pCmdUI->SetCheck(0);
	}
}

/////////////////////////////////////////////////////////////////////////////
// Layout of the controls

BOOL CModelEditDlg::OnEraseBkgnd(CDC* pDC)
{
	if(::IsWindow(m_RenderWnd.GetSafeHwnd()))
	{
		CRect rcRender;
		m_RenderWnd.GetWindowRect(&rcRender);
		ScreenToClient(&rcRender);
		pDC->ExcludeClipRect(&rcRender);
	}

	return CDialog::OnEraseBkgnd(pDC);
}

void CModelEditDlg::OnSizing(UINT fwSide, LPRECT pRect)
{
	CDialog::OnSizing(fwSide, pRect);

	pRect->right	= max(pRect->right, pRect->left + 753);
	pRect->bottom	= max(pRect->bottom, pRect->top + 480);
}

void CModelEditDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);

	if(nType != SIZE_MINIMIZED)
		RecalcLayout();
}

void CModelEditDlg::RecalcLayout()
{
	CRect rcBorder;
	rcBorder.SetRectEmpty();

	// reposition all the child windows (regardless of ID)
	if(GetStyle() & FWS_SNAPTOBARS)
	{
		CRect rect(0, 0, 32767, 32767);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &rcBorder, &rect, TRUE);
		CalcWindowRect(&rect);
		SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height(), SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER);
	}
	else
	{
		RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &rcBorder);
	}

	CRect rcClient;
	GetClientRect(&rcClient);

	CRect rcStatusBar;
	if(::IsWindow(m_StatusBar.GetSafeHwnd()) && m_StatusBar.IsVisible())
	{
		m_StatusBar.GetWindowRect(&rcStatusBar);
		ScreenToClient(&rcStatusBar);
		rcClient.bottom = rcStatusBar.top;
	}

	// the animation controls are at the bottom, the lists at the right and the render window gets what is left
	CRect rcAnimation;
	CWnd* pWnd = GetDlgItem(IDC_ANIMATION_FRAME);
	if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
	{
		pWnd->GetWindowRect(&rcAnimation);
		ScreenToClient(&rcAnimation);
	}
	int nHeight = rcAnimation.Height();
	rcAnimation.bottom = rcClient.bottom - 4;
	rcAnimation.top = rcAnimation.bottom - nHeight;
	rcAnimation.right = rcClient.right - 6;

	CRect rcNodes;
	if(::IsWindow(m_NodeList.GetSafeHwnd()))
	{
		m_NodeList.GetWindowRect(&rcNodes);
		ScreenToClient(&rcNodes);
	}

	CRect rcChildModels;
	if(::IsWindow(m_ChildModelList.GetSafeHwnd()))
	{
		m_ChildModelList.GetWindowRect(&rcChildModels);
		ScreenToClient(&rcChildModels);
	}

	CRect rcLists = rcClient;
	rcLists.right -= 6;
	rcLists.left = rcLists.right - rcChildModels.right + rcNodes.left;
	rcLists.bottom = rcAnimation.top;

	CRect rcRender = rcClient;
	rcRender.right = rcLists.left;
	rcRender.bottom = rcAnimation.top;

	LockWindowUpdate();

	LayoutAnimation(rcAnimation);
	LayoutLists(rcLists);
	LayoutRenderWnd(rcRender);

	UnlockWindowUpdate();
}

bool CModelEditDlg::LayoutAnimation(CRect rcArea)
{
	CRect rcFrame;
	CWnd* pWnd = GetDlgItem(IDC_ANIMATION_FRAME);
	if(pWnd && ::IsWindow(pWnd->m_hWnd))
	{
		pWnd->GetWindowRect(&rcFrame);
		ScreenToClient(&rcFrame);
		pWnd->SetWindowPos(NULL, rcArea.left, rcArea.top, rcArea.Width(), rcArea.Height(), SWP_NOZORDER);
	}

	pWnd = GetDlgItem(IDC_ANIMATION1);
	if(pWnd && ::IsWindow(pWnd->m_hWnd))
	{
		CRect rcWnd;
		pWnd->GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		pWnd->SetWindowPos(NULL, rcWnd.left, rcArea.top + 20, rcWnd.Width(), rcWnd.Height(), SWP_NOZORDER);
	}

	pWnd = GetDlgItem(IDC_ANIMATION2);
	if(pWnd && ::IsWindow(pWnd->m_hWnd))
	{
		CRect rcWnd;
		pWnd->GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		pWnd->SetWindowPos(NULL, rcWnd.left, rcArea.top + rcWnd.Height() + 24, rcWnd.Width(), rcWnd.Height(), SWP_NOZORDER);
	}

	for(uint32 nAnim = 0; nAnim < NUM_ANIM_INFOS; nAnim++)
	{
		if(::IsWindow(GetAnimInfo(nAnim)->m_Wnd.GetSafeHwnd()))
		{
			CRect rcWnd;
			GetAnimInfo(nAnim)->m_Wnd.GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			GetAnimInfo(nAnim)->m_Wnd.SetWindowPos(NULL, rcWnd.left, rcArea.top + (rcWnd.top - rcFrame.top), rcArea.right - rcWnd.left - 6, rcWnd.Height(), SWP_NOZORDER);
			GetAnimInfo(nAnim)->m_Wnd.Redraw();
		}
	}

	UINT nBottomIDs[] = { IDC_FRAMESTRING_LABEL, IDC_FRAMETIME, IDC_FRAMETIME_LABEL };
	for(uint32 nCurr = 0; nCurr < LTARRAYSIZE(nBottomIDs); nCurr++)
	{
		pWnd = GetDlgItem(nBottomIDs[nCurr]);
		if(pWnd && ::IsWindow(pWnd->m_hWnd))
		{
			CRect rcWnd;
			pWnd->GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			pWnd->SetWindowPos(NULL, rcWnd.left, rcArea.bottom - 8 - rcWnd.Height(), rcWnd.Width(), rcWnd.Height(), SWP_NOZORDER);
		}
	}

	pWnd = GetDlgItem(IDC_FRAMESTRING);
	if(pWnd && ::IsWindow(pWnd->m_hWnd))
	{
		CRect rcWnd;
		pWnd->GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		pWnd->SetWindowPos(NULL, rcWnd.left, rcArea.bottom - 8 - rcWnd.Height(), rcArea.right - rcWnd.left - 8, rcWnd.Height(), SWP_NOZORDER);
	}

	return true;
}

bool CModelEditDlg::LayoutLODSlider(CRect rcArea)
{
	CWnd* pFrame = GetDlgItem(IDC_LOD_FRAME);
	if(!pFrame || !::IsWindow(pFrame->m_hWnd))
		return false;

	CRect rcFrame;
	pFrame->GetWindowRect(&rcFrame);
	ScreenToClient(&rcFrame);

	CPoint ptOffset(rcArea.left - rcFrame.left, rcArea.top - rcFrame.top);

	UINT nIDs[] = { IDC_MIN_DIST, IDC_CURRENT_DIST, IDC_MAX_DIST, IDC_LOD_SCROLL };
	for(uint32 nCurr = 0; nCurr < LTARRAYSIZE(nIDs); nCurr++)
	{
		CWnd* pWnd = GetDlgItem(nIDs[nCurr]);
		if(pWnd && ::IsWindow(pWnd->m_hWnd))
		{
			CRect rcWnd;
			pWnd->GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			rcWnd.OffsetRect(ptOffset);
			pWnd->SetWindowPos(NULL, rcWnd.left, rcWnd.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		}
	}

	pFrame->SetWindowPos(NULL, rcArea.left, rcArea.top, rcArea.Width(), rcArea.Height(), SWP_NOZORDER);
	return true;
}

bool CModelEditDlg::LayoutAnimList(CRect rcArea)
{
	CWnd* pLabel = GetDlgItem(IDC_ANIMS_LABEL);
	CRect rcLabel = rcArea;
	if(pLabel && ::IsWindow(pLabel->m_hWnd))
	{
		pLabel->GetWindowRect(&rcLabel);
		pLabel->SetWindowPos(NULL, rcArea.left, rcArea.top + 3, rcArea.Width(), rcLabel.Height(), SWP_NOZORDER);
		rcLabel.SetRect(rcArea.left, rcArea.top + 3, rcArea.right, rcArea.top + 3 + rcLabel.Height());
	}

	if(::IsWindow(m_AnimList.GetSafeHwnd()))
	{
		m_AnimList.SetWindowPos(NULL, rcArea.left, rcLabel.bottom + 2, rcArea.Width(), rcArea.Height() - rcLabel.Height() - 4, SWP_NOZORDER);
	}

	return true;
}

bool CModelEditDlg::LayoutPieces(CRect rcArea)
{
	CWnd* pLabel = GetDlgItem(IDC_NODES_LABEL);
	CRect rcNodesLabel = rcArea;
	if(pLabel && ::IsWindow(pLabel->m_hWnd))
	{
		pLabel->GetWindowRect(&rcNodesLabel);
		pLabel->SetWindowPos(NULL, rcArea.left, rcArea.top + 3, rcArea.Width(), rcNodesLabel.Height(), SWP_NOZORDER);
		rcNodesLabel.SetRect(rcArea.left, rcArea.top + 3, rcArea.right, rcArea.top + 3 + rcNodesLabel.Height());
	}

	CRect rcNodes = rcArea;
	if(::IsWindow(m_NodeList.GetSafeHwnd()))
	{
		m_NodeList.GetWindowRect(&rcNodes);
		ScreenToClient(&rcNodes);
		m_NodeList.SetWindowPos(NULL, rcArea.left, rcNodesLabel.bottom + 2, rcArea.Width(), rcNodes.Height(), SWP_NOZORDER);
		rcNodes.SetRect(rcArea.left, rcNodesLabel.bottom + 2, rcArea.right, rcNodesLabel.bottom + 2 + rcNodes.Height());
	}

	pLabel = GetDlgItem(IDC_PIECES_LABEL);
	CRect rcPiecesLabel = rcArea;
	if(pLabel && ::IsWindow(pLabel->m_hWnd))
	{
		pLabel->GetWindowRect(&rcPiecesLabel);
		pLabel->SetWindowPos(NULL, rcArea.left, rcNodes.bottom + 5, rcArea.Width(), rcPiecesLabel.Height(), SWP_NOZORDER);
		rcPiecesLabel.SetRect(rcArea.left, rcNodes.bottom + 5, rcArea.right, rcNodes.bottom + 5 + rcPiecesLabel.Height());
	}

	if(::IsWindow(m_PieceList.GetSafeHwnd()))
	{
		int nUsed = rcPiecesLabel.bottom - rcArea.top + 1;

		CRect rcPieces;
		m_PieceList.GetWindowRect(&rcPieces);
		ScreenToClient(&rcPieces);
		m_PieceList.SetWindowPos(NULL, rcArea.left, rcPiecesLabel.bottom + 2, rcArea.Width(), rcArea.Height() - nUsed, SWP_NOZORDER);
		rcPieces.SetRect(rcArea.left, rcPiecesLabel.bottom + 2, rcArea.right, rcPiecesLabel.bottom + 2 + rcArea.Height() - nUsed);
	}

	return true;
}

bool CModelEditDlg::LayoutPlayback(CRect rcArea)
{
	if(::IsWindow(m_btnMovementEncoding.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_btnMovementEncoding.GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		m_btnMovementEncoding.SetWindowPos(NULL, rcWnd.left, rcArea.top + (rcArea.Height() - rcWnd.Height()) / 2, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
	}

	CWnd* pButtons[] = { &m_btnPrevKey, &m_btnFPlay, &m_btnNextKey, &m_btnStop };
	for(uint32 nCurr = 0; nCurr < LTARRAYSIZE(pButtons); nCurr++)
	{
		if(::IsWindow(pButtons[nCurr]->GetSafeHwnd()))
		{
			CRect rcWnd;
			pButtons[nCurr]->GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			pButtons[nCurr]->SetWindowPos(NULL, rcWnd.left, rcArea.top + (rcArea.Height() - rcWnd.Height()) / 2, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		}
	}

	if(::IsWindow(m_PlaybackRateEdit.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_PlaybackRateEdit.GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		m_PlaybackRateEdit.SetWindowPos(NULL, rcArea.right - rcWnd.Width() - 4, rcArea.top + (rcArea.Height() - rcWnd.Height()) / 2, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
	}

	return true;
}

bool CModelEditDlg::LayoutSocketEdit(CRect rcArea)
{
	CWnd* pFrame = GetDlgItem(IDC_SOCKETEDIT_FRAME);
	if(!pFrame || !::IsWindow(pFrame->m_hWnd))
		return false;

	CRect rcFrame;
	pFrame->GetWindowRect(&rcFrame);
	ScreenToClient(&rcFrame);

	CPoint ptOffset(rcArea.left - rcFrame.left, rcArea.top - rcFrame.top);

	UINT nIDs[] = { IDC_GLOBAL_SPACE, IDC_SOCKETPOS_LABEL, IDC_SOCKETROT_LABEL };
	for(uint32 nCurr = 0; nCurr < LTARRAYSIZE(nIDs); nCurr++)
	{
		CWnd* pWnd = GetDlgItem(nIDs[nCurr]);
		if(pWnd && ::IsWindow(pWnd->m_hWnd))
		{
			CRect rcWnd;
			pWnd->GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			rcWnd.OffsetRect(ptOffset);
			pWnd->SetWindowPos(NULL, rcWnd.left, rcWnd.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		}
	}

	for(uint32 nTracker = 0; nTracker < m_Trackers.GetSize(); nTracker++)
	{
		if(::IsWindow(m_Trackers[nTracker]->m_Wnd.GetSafeHwnd()))
		{
			CRect rcWnd;
			m_Trackers[nTracker]->m_Wnd.GetWindowRect(&rcWnd);
			ScreenToClient(&rcWnd);
			rcWnd.OffsetRect(ptOffset);
			m_Trackers[nTracker]->m_Wnd.SetWindowPos(NULL, rcWnd.left, rcWnd.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
			m_Trackers[nTracker]->m_Rect = rcWnd;
		}
	}

	pFrame->SetWindowPos(NULL, rcArea.left, rcArea.top, rcArea.Width(), rcArea.Height(), SWP_NOZORDER);
	return true;
}

bool CModelEditDlg::LayoutRenderWnd(CRect rcArea)
{
	CRect rcRender = rcArea;
	rcRender.bottom -= 26;

	CRect rcPlayback = rcArea;
	rcPlayback.top = rcPlayback.bottom - 26;
	LayoutPlayback(rcPlayback);

	if(::IsWindow(m_RenderWnd.GetSafeHwnd()))
	{
		rcRender.InflateRect(-4, -2);
		m_RenderWnd.SetWindowPos(NULL, rcRender.left, rcRender.top, rcRender.Width(), rcRender.Height(), SWP_NOZORDER);
	}

	return true;
}

bool CModelEditDlg::LayoutChildModels(CRect rcArea)
{
	if(::IsWindow(m_ChildModelList.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_ChildModelList.GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		m_ChildModelList.SetWindowPos(NULL, rcArea.right - rcWnd.right + rcWnd.left, rcWnd.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
	}

	UINT nIDs[] = { IDC_CHILDMODELS_LABEL, IDC_SOCKETS_LABEL };
	for(uint32 nCurr = 0; nCurr < LTARRAYSIZE(nIDs); nCurr++)
	{
		CWnd* pWnd = GetDlgItem(nIDs[nCurr]);
		if(pWnd && ::IsWindow(pWnd->m_hWnd))
		{
			CRect rcLabel;
			pWnd->GetWindowRect(&rcLabel);
			ScreenToClient(&rcLabel);
			pWnd->SetWindowPos(NULL, rcLabel.left - rcLabel.right + rcArea.right, rcLabel.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		}
	}

	CRect rcLOD;

	CWnd* pWnd = GetDlgItem(IDC_LOD_FRAME);
	if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
	{
		rcLOD = rcArea;

		CRect rcFrame;
		pWnd->GetWindowRect(&rcFrame);
		rcLOD.left = rcLOD.right - rcFrame.Width();
		rcLOD.top = rcLOD.bottom - rcFrame.Height();
		LayoutLODSlider(rcLOD);
	}

	CRect rcSocket;

	pWnd = GetDlgItem(IDC_SOCKETEDIT_FRAME);
	if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
	{
		rcSocket = rcArea;

		CRect rcFrame;
		pWnd->GetWindowRect(&rcFrame);
		rcSocket.left = rcSocket.right - rcFrame.Width();
		rcSocket.bottom = rcLOD.top - 2;
		rcSocket.top = rcSocket.bottom - rcFrame.Height();
		LayoutSocketEdit(rcSocket);
	}

	if(::IsWindow(m_SocketList.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_SocketList.GetWindowRect(&rcWnd);
		ScreenToClient(&rcWnd);
		m_SocketList.SetWindowPos(NULL, rcArea.right - rcWnd.right + rcWnd.left, rcWnd.top, rcWnd.Width(), rcSocket.top - rcWnd.top - 2, SWP_NOZORDER);
	}

	return true;
}

bool CModelEditDlg::LayoutLists(CRect rcArea)
{
	CRect rcChildModels = rcArea;
	if(::IsWindow(m_ChildModelList.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_ChildModelList.GetWindowRect(&rcWnd);
		rcChildModels.left = rcChildModels.right - rcWnd.Width();
		LayoutChildModels(rcChildModels);
	}

	CRect rcAnims = rcArea;
	rcAnims.right = rcChildModels.left - 6;
	if(::IsWindow(m_AnimList.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_AnimList.GetWindowRect(&rcWnd);
		rcAnims.left = rcAnims.right - rcWnd.Width();
		LayoutAnimList(rcAnims);
	}

	CRect rcNodes = rcArea;
	rcNodes.right = rcAnims.left - 6;
	if(::IsWindow(m_NodeList.GetSafeHwnd()))
	{
		CRect rcWnd;
		m_NodeList.GetWindowRect(&rcWnd);
		rcNodes.left = rcNodes.right - rcWnd.Width();
		LayoutPieces(rcNodes);
	}

	return true;
}


// Hook Stdlith's base allocators.
void* DefStdlithAlloc(uint32 size)
{
        return malloc(size);
}

void DefStdlithFree(void *ptr)
{
        free(ptr);
}



