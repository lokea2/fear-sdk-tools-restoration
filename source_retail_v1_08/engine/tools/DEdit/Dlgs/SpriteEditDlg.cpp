//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// SpriteEditDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "spriteeditdlg.h"
#include "projectbar.h"
#include "sourcecontrolmgr.h"
#include "filefilter.h"
#include "iltstream.h"
#include "ltstrutils.h"
#include "iltoutstream.h"
#include <algorithm>
#include <string>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSpriteEditDlg dialog


CSpriteEditDlg::CSpriteEditDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSpriteEditDlg::IDD, pParent),
	m_bSyncingSelection(false)
{
}

CSpriteEditDlg::~CSpriteEditDlg()
{
	Term( );
}

void CSpriteEditDlg::Term( )
{
	m_Frames.Term( );
	m_StringHolder.ClearStrings( );
}

void CSpriteEditDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSpriteEditDlg)
	DDX_Control(pDX, IDC_FRAMERATE_SPIN, m_FrameRate);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSpriteEditDlg, CDialog)
	//{{AFX_MSG_MAP(CSpriteEditDlg)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_ADD, OnAddTexture)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_REMOVE, OnRemoveTexture)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_DUPLICATE, OnDuplicateTexture)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_MOVE_UP, OnMoveUp)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_MOVE_DOWN, OnMoveDown)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_SORT, OnSort)
	ON_BN_CLICKED(IDC_BUTTON_SPRITE_SHUFFLE, OnShuffle)
	ON_NOTIFY(UDN_DELTAPOS, IDC_FRAMERATE_SPIN, OnDeltaFramerate)
	ON_LBN_SELCHANGE(IDC_SPRITETEXTURENAMES, OnSelChangeNames)
	ON_WM_SIZE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()



/////////////////////////////////////////////////////////////////////////////
// CSpriteEditDlg custom functions

//loads the texture list of a texture animation file
bool LoadTextureAnim(ILTInStream* pStream, STextureAnim& Anim)
{
	Anim.m_nFlags = 1;
	Anim.m_Frames.clear();

	//an empty file is an empty animation
	if(pStream->GetLen() > 0)
	{
		uint32 nFileID, nVersion;
		pStream->Read(&nFileID, sizeof(nFileID));
		pStream->Read(&nVersion, sizeof(nVersion));
		if(nFileID != TEXTUREANIM_FILE_ID)
			return false;
		if(nVersion != TEXTUREANIM_FILE_VERSION)
			return false;

		uint32 nStringTableSize, nNumFrames;
		pStream->Read(&Anim.m_nFlags, sizeof(Anim.m_nFlags));
		pStream->Read(&nStringTableSize, sizeof(nStringTableSize));
		pStream->Read(&nNumFrames, sizeof(nNumFrames));

		char* pszStringTable = new char[nStringTableSize];
		if(!pszStringTable)
			return false;
		pStream->Read(pszStringTable, nStringTableSize);

		Anim.m_Frames.reserve(nNumFrames);
		for(uint32 nCurrFrame = 0; nCurrFrame < nNumFrames; nCurrFrame++)
		{
			uint32 nOffset = 0;
			pStream->Read(&nOffset, sizeof(nOffset));
			Anim.m_Frames.push_back(std::string(&pszStringTable[nOffset]));
		}

		delete [] pszStringTable;
	}

	return true;
}

//loads the texture animation with the given relative filename
bool LoadTextureAnim(const char* pszFile, uint32& nFrameRate, std::vector<std::string>& Frames)
{
	ILTInStream* pStream = dfm_OpenFileRelative(GetFileMgr(), pszFile);
	if(!pStream)
		return false;

	STextureAnim Anim;
	if(!LoadTextureAnim(pStream, Anim))
	{
		pStream->Release();
		return false;
	}

	nFrameRate = Anim.m_nFlags;
	Frames = Anim.m_Frames;

	pStream->Release();
	return true;
}

bool CSpriteEditDlg::LoadSpriteFile()
{
	uint32 nFrameRate;
	std::vector<std::string> Frames;

	if(!LoadTextureAnim(m_pFile->m_Filename, nFrameRate, Frames))
		return false;

	for(std::vector<std::string>::iterator it = Frames.begin(); it != Frames.end(); ++it)
	{
		AddFrame(it->c_str(), -1);
	}

	m_FrameRate.SetPos(nFrameRate);

	UpdateData( FALSE );
	return true;
}

bool CSpriteEditDlg::SaveSpriteFile()
{
	UpdateData();

	//check the file out first
	CString sFullName = dfm_GetFullFilename(GetFileMgr(), m_pFile->m_Filename);
	if(!CSourceControlMgr::GetSingleton().EditFile(sFullName))
	{
		CString sMsg;
		sMsg.Format("An error occurred while checking out the following texture animation. The file cannot be saved.\n\n%s", sFullName);
		MessageBox(sMsg, "Error Saving Texture Animation", MB_OK | MB_ICONERROR);
		return false;
	}

	ILTOutStream* pStream = dfm_CreateFileRelative(GetFileMgr(), m_pFile->m_Filename);
	if(!pStream)
	{
		CString sMsg;
		sMsg.Format("An error occurred while saving the following texture animation. Please make sure that the file is writable and that there is adequate disk space.\n\n%s", sFullName);
		MessageBox(sMsg, "Error Saving Texture Animation", MB_OK | MB_ICONERROR);
		return false;
	}

	//the header
	*pStream << (uint32)TEXTUREANIM_FILE_ID;
	*pStream << (uint32)TEXTUREANIM_FILE_VERSION;
	*pStream << (uint32)m_FrameRate.GetPos();

	//each name is only saved once, and the frames hold the offset of their name
	std::vector<uint32> Offsets;
	Offsets.reserve(m_Frames.GetSize());

	std::vector<const char*> Names;
	Names.reserve(m_Frames.GetSize());

	uint32 nStringBytes = 0;

	for(uint32 nFrame = 0; nFrame < m_Frames.GetSize(); nFrame++)
	{
		uint32 nOffset = 0;
		bool bFound = false;

		for(std::vector<const char*>::iterator it = Names.begin(); it != Names.end(); ++it)
		{
			if(LTStrIEquals(m_Frames[nFrame], *it))
			{
				bFound = true;
				break;
			}
			nOffset += strlen(*it) + 1;
		}

		Offsets.push_back(nOffset);

		if(!bFound)
		{
			Names.push_back(m_Frames[nFrame]);
			nStringBytes += LTStrLen(m_Frames[nFrame]) + 1;
		}
	}

	*pStream << nStringBytes;
	*pStream << (uint32)m_Frames.GetSize();

	for(std::vector<const char*>::iterator itName = Names.begin(); itName != Names.end(); ++itName)
	{
		pStream->Write(*itName, LTStrLen(*itName) + 1);
	}

	for(std::vector<uint32>::iterator itOffset = Offsets.begin(); itOffset != Offsets.end(); ++itOffset)
	{
		*pStream << *itOffset;
	}

	pStream->Release();
	return true;
}

//adds a texture. An index of -1 adds it to the end.
bool CSpriteEditDlg::AddFrame(const char* pszTexture, int nIndex)
{
	if(nIndex < 0)
		nIndex = m_Frames.GetSize();

	if((uint32)nIndex > m_Frames.GetSize())
		return false;

	const char* pszName = m_StringHolder.AddString(pszTexture);
	m_Frames.Insert(nIndex, pszName);

	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	if(m_SpriteList.InsertString(nIndex, "") != LB_ERR)
	{
		DFileIdent* pIdent = NULL;
		dfm_GetFileIdentifier(GetFileMgr(), pszTexture, &pIdent);
		if(pIdent)
			m_SpriteList.SetItemDataPtr(nIndex, pIdent);

		pNames->InsertString(nIndex, pszTexture);
	}

	UpdateDuration(m_FrameRate.GetPos());
	UpdateNames();
	return true;
}

bool CSpriteEditDlg::RemoveFrame(uint32 nIndex)
{
	if(nIndex >= m_Frames.GetSize())
		return false;

	m_Frames.Remove(nIndex);
	m_SpriteList.DeleteString(nIndex);
	((CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES))->DeleteString(nIndex);

	UpdateDuration(m_FrameRate.GetPos());
	UpdateNames();
	return true;
}

//numbers the names of the textures
void CSpriteEditDlg::UpdateNames()
{
	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	for(uint32 nItem = 0; nItem < (uint32)pNames->GetCount(); nItem++)
	{
		BOOL bSelected = pNames->GetSel(nItem);
		pNames->DeleteString(nItem);

		CString sName;
		sName.Format("%d) %s", nItem, m_Frames[nItem]);
		pNames->InsertString(nItem, sName);
		pNames->SetSel(nItem, bSelected);
	}
}

//shows how long the animation takes
void CSpriteEditDlg::UpdateDuration(int nFrameRate)
{
	UpdateData();

	uint32 nDuration = m_Frames.GetSize() * 1000 / LTMAX(1, nFrameRate);

	CString sDuration;
	sDuration.Format("%dms", nDuration);
	GetDlgItem(IDC_SPRITE_DURATION)->SetWindowText(sDuration);
}

//enables the buttons that require a selection
void CSpriteEditDlg::UpdateControls()
{
	BOOL bSelection = m_SpriteList.GetSelCount() > 0;

	GetDlgItem(IDC_BUTTON_SPRITE_REMOVE)->EnableWindow(bSelection);
	GetDlgItem(IDC_BUTTON_SPRITE_DUPLICATE)->EnableWindow(bSelection);
	GetDlgItem(IDC_BUTTON_SPRITE_MOVE_UP)->EnableWindow(bSelection);
	GetDlgItem(IDC_BUTTON_SPRITE_MOVE_DOWN)->EnableWindow(bSelection);
}

//selects the same items in both of the lists
void CSpriteEditDlg::SyncSelection(CListBox* pSrc, CListBox* pDest)
{
	m_bSyncingSelection = true;

	if(!pSrc || !pDest)
		return;

	if(pSrc->GetCount() != pDest->GetCount())
		return;

	for(uint32 nItem = 0; nItem < (uint32)pSrc->GetCount(); nItem++)
	{
		pDest->SetSel(nItem, pSrc->GetSel(nItem));
	}

	m_bSyncingSelection = false;

	UpdateControls();
}

void CSpriteEditDlg::NotifySelChange( CFrameList *pList, int curSel )
{
	if(!m_bSyncingSelection)
		SyncSelection(&m_SpriteList, (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES));
}

void CSpriteEditDlg::NotifyDblClk( CFrameList *pList, int curSel )
{
	if(pList && (curSel >= 0) && (curSel < pList->GetCount()))
	{
		DFileIdent* pIdent = (DFileIdent*)pList->GetItemDataPtr(curSel);
		GetProjectBar()->EditFile(pIdent->m_Filename);
	}
}

void CSpriteEditDlg::NotifyReCreate(CFrameList *pList)
{
	m_SpriteList.DestroyWindow();
	InitSpriteList();

	CRect cClientRect;
	GetClientRect(cClientRect);
	m_cResizer.Resize(this, cClientRect);
}

/////////////////////////////////////////////////////////////////////////////
// CSpriteEditDlg message handlers

BOOL CSpriteEditDlg::OnInitDialog() 
{
	char			path[MAX_PATH + 1], fullFilename[MAX_PATH + 1], fileName[MAX_PATH + 1], ext[MAX_PATH + 1];
	CWnd *pWnd;
	
	if(!CDialog::OnInitDialog())
		return FALSE;

	m_ToolTip.Create(this);

	if(pWnd = GetDlgItem(IDC_FRAMERATE_VALUE))
		m_FrameRate.SetBuddy(pWnd);

	m_FrameRate.SetRange(1, 10000);
	m_FrameRate.SetPos(15);

	InitSpriteList();
	LoadSpriteFile();

	CHelpers::ExtractPathAndFileName( m_pFile->m_Filename, path, fullFilename );
	CHelpers::ExtractFileNameAndExtension( fullFilename, fileName, ext );

	//the pictures of the buttons
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_ADD))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_ADD)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_REMOVE))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_REMOVE)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_DUPLICATE))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_DUPLICATE)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_MOVE_UP))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_MOVE_UP)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_MOVE_DOWN))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_MOVE_DOWN)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_SORT))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_SORT)));
	((CButton*)GetDlgItem(IDC_BUTTON_SPRITE_SHUFFLE))->SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SPRITE_SHUFFLE)));

	//and what they do
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_ADD), "Allows the addition of textures to the end of this sprite");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_REMOVE), "Removes the currently selected textures from this sprite");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_DUPLICATE), "Duplicates the selected textures within this sprite so they will play for twice as long");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_MOVE_UP), "Moves all currently selected textures up in the file list so they will play earlier");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_MOVE_DOWN), "Moves all currently selected textures down in the file list so they will play later");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_SORT), "Sorts the list of textures alphabetically");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_BUTTON_SPRITE_SHUFFLE), "Randomly shuffles the list of textures in the sprite");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_FRAMERATE_SPIN), "Controls the speed that this sprite animates at, measured in frames per second");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_SPRITETEXTURENAMES), "The filenames of the textures used in the animation listed in the order that they will be played");
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_SPRITEFRAMELIST), "The images of the textures used in the animation");

	CRect cClientRect;
	GetClientRect(cClientRect);

	CResizeAnchorOffset *pAnchor;

	// Set up the resizing anchors
		// The texture list box
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_SPRITEFRAMELIST, CResizeAnchorOffset::eAnchorSize));
		// The texture list
	pAnchor = new CResizeAnchorOffset(IDC_SPRITETEXTURENAMES, CResizeAnchorOffset::eAnchorPosition);
	pAnchor->SetBinding(ANCHOR_LEFT, ANCHOR_LEFT);
	m_cResizer.AddAnchor(pAnchor);
		// The framerate, and how long the animation takes
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_FRAMERATE_TEXT, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_FRAMERATE_VALUE, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_FRAMERATE_SPIN, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_SPRITE_DURATION_TEXT, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_SPRITE_DURATION, CResizeAnchorOffset::eAnchorPosition));
		// The buttons on the right side
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_ADD, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_REMOVE, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_DUPLICATE, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_MOVE_UP, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_MOVE_DOWN, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDC_BUTTON_SPRITE_SORT, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDOK, CResizeAnchorOffset::eAnchorPosition));
	m_cResizer.AddAnchor(new CResizeAnchorOffset(IDCANCEL, CResizeAnchorOffset::eAnchorPosition));

	// Lock the resizing anchors
	m_cResizer.Lock(this, cClientRect);

	UpdateControls();
	UpdateDuration(m_FrameRate.GetPos());

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CSpriteEditDlg::InitSpriteList()
{
	CRect			rcSpriteFrameList;

	GetDlgItem(IDC_SPRITEFRAMELISTPOS)->GetWindowRect( &rcSpriteFrameList );
	ScreenToClient( &rcSpriteFrameList );

	m_SpriteList.m_pNotifier = this;
	m_SpriteList.Create(WS_VISIBLE | WS_CHILD | LBS_MULTICOLUMN | LBS_HASSTRINGS | LBS_OWNERDRAWFIXED | WS_HSCROLL |
					   LBS_NOINTEGRALHEIGHT | WS_BORDER | LBS_DISABLENOSCROLL | LBS_NOTIFY | LBS_EXTENDEDSEL,
					   rcSpriteFrameList,
					   this,
					   IDC_SPRITEFRAMELIST);

	m_SpriteList.m_bDrawNumbers = TRUE;
}

void CSpriteEditDlg::OnOK() 
{
	if(SaveSpriteFile())
	{
		Term( );
		CDialog::OnOK();
	}
}


void CSpriteEditDlg::OnCancel() 
{
	Term( );
	CDialog::OnCancel();
}

void CSpriteEditDlg::OnAddTexture()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_TextureSource, eFileFilter_All);

	CFileDialog FileDlg(TRUE, "dds", NULL, OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT, sFilter.c_str(), this);
	if(FileDlg.DoModal() != IDOK)
		return;

	POSITION Pos = FileDlg.GetStartPosition();

	while(Pos)
	{
		CString sFile = FileDlg.GetNextPathName(Pos);

		if(dfm_GetRelativeFilename(GetFileMgr(), sFile))
			AddFrame(sFile, -1);
	}

	UpdateControls();
}

void CSpriteEditDlg::OnRemoveTexture()
{
	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	for(int nItem = pNames->GetCount() - 1; nItem >= 0; nItem--)
	{
		if(pNames->GetSel(nItem))
			RemoveFrame(nItem);
	}

	UpdateControls();
}

void CSpriteEditDlg::OnDuplicateTexture()
{
	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	for(uint32 nItem = 0; nItem < (uint32)pNames->GetCount(); nItem++)
	{
		if(pNames->GetSel(nItem))
			AddFrame(m_Frames[nItem], nItem + 1);
	}
}

void CSpriteEditDlg::OnMoveUp()
{
	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	//move the texture that is in front of a selected one to its other side
	for(int nItem = 0; nItem < pNames->GetCount() - 1; nItem++)
	{
		if(!pNames->GetSel(nItem) && pNames->GetSel(nItem + 1))
		{
			AddFrame(m_Frames[nItem], nItem + 2);
			RemoveFrame(nItem);
		}
	}
}

void CSpriteEditDlg::OnMoveDown()
{
	CListBox* pNames = (CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES);

	for(int nItem = pNames->GetCount() - 1; nItem > 0; nItem--)
	{
		if(!pNames->GetSel(nItem) && pNames->GetSel(nItem - 1))
		{
			AddFrame(m_Frames[nItem], nItem - 1);
			RemoveFrame(nItem + 1);
		}
	}
}

static bool CompareNames(const char* pszName1, const char* pszName2)
{
	return stricmp(pszName1, pszName2) < 0;
}

void CSpriteEditDlg::OnSort()
{
	//take all the textures out, and add them again in their new order
	std::vector<const char*> Names;
	Names.reserve(m_Frames.GetSize());

	while(m_Frames.GetSize() > 0)
	{
		Names.push_back(m_Frames[0]);
		RemoveFrame(0);
	}

	std::sort(Names.begin(), Names.end(), CompareNames);

	for(std::vector<const char*>::iterator it = Names.begin(); it != Names.end(); ++it)
	{
		AddFrame(*it, -1);
	}
}

void CSpriteEditDlg::OnShuffle()
{
	if(m_Frames.GetSize() < 2)
		return;

	//take all the textures out, and add them again in their new order
	std::vector<const char*> Names;
	Names.reserve(m_Frames.GetSize());

	while(m_Frames.GetSize() > 0)
	{
		Names.push_back(m_Frames[0]);
		RemoveFrame(0);
	}

	for(uint32 nSwap = Names.size() * 50; nSwap > 0; nSwap--)
	{
		uint32 nFirst = rand() % Names.size();
		uint32 nSecond = rand() % Names.size();
		std::swap(Names[nFirst], Names[nSecond]);
	}

	for(std::vector<const char*>::iterator it = Names.begin(); it != Names.end(); ++it)
	{
		AddFrame(*it, -1);
	}
}

void CSpriteEditDlg::OnDeltaFramerate(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_UPDOWN* pUpDown = (NM_UPDOWN*)pNMHDR;
	UpdateDuration(pUpDown->iPos + pUpDown->iDelta);

	*pResult = 0;
}

void CSpriteEditDlg::OnSelChangeNames()
{
	if(!m_bSyncingSelection)
		SyncSelection((CListBox*)GetDlgItem(IDC_SPRITETEXTURENAMES), &m_SpriteList);
}

void CSpriteEditDlg::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);
	
	// Don't resize if the window doesn't really exist..
	if (!IsWindow(m_hWnd))
		return;

	// Resize the controls
	CRect cNewSize(0,0, cx, cy);
	m_cResizer.Resize(this, cNewSize);

	// Redraw to clean up resize artifacts
	RedrawWindow();
}
