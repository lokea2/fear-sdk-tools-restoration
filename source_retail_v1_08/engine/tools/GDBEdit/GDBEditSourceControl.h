// Source control. (The file name, the class, m_pSrcCtrlPvdr, CheckOutForEdit, RemoveFromCheckOutList, IsCheckedOutToThisUser,
// IsUnderSourceControl, Move, CanCategoryBeCheckedOut, CanFileBeCheckedOut, GetCheckOutUsers, GetCheckOutComment and
// AddCategoryTree are the authors'; the others are ours.)
#ifndef __GDBEDITSOURCECONTROL_H__
#define __GDBEDITSOURCECONTROL_H__

#include <string>
#include <vector>
#include "SourceControlProvider.h"

class CGDBEditRecord;
class CGDBEditCategory;
class CGDBEditSchema;

class CGDBEditSourceControl
{
public:
	typedef std::vector<std::wstring>		TFileList;
	typedef std::vector<CGDBEditRecord*>	TRecordList;
	typedef std::vector<CGDBEditCategory*>	TCategoryList;
	typedef std::vector<CGDBEditSchema*>	TSchemaList;

	// What this user has checked out
	enum ECheckOut
	{
		CHECKOUT_UNKNOWN,
		CHECKOUT_NONE,
		CHECKOUT_EDIT,
		CHECKOUT_DELETE
	};

	enum EStatus
	{
		STATUS_UNKNOWN,
		STATUS_NOT_MANAGED,
		STATUS_CHECKED_OUT,
		STATUS_UNUSED,
		STATUS_CHECKED_OUT_OTHER_USER,
		STATUS_AVAILABLE
	};

	CGDBEditSourceControl();
	~CGDBEditSourceControl();

	ISourceControlProviderPtr	GetProvider() { return m_pSrcCtrlPvdr; }

	bool		Init();
	bool		CloseProvider();
	bool		SetParentWindow(void* hWndParent);
	bool		GetUserName(std::wstring& sUser);
	uint32		GetSupportFlags();

	bool		AddMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags);
	bool		Add(CGDBEditRecord* pRecord);
	bool		Add(CGDBEditCategory* pCategory);
	bool		Add(const wchar_t* szFileName);
	bool		AddCategoryTree(CGDBEditCategory* pCategory);

	bool		CheckOutForEdit(CGDBEditRecord* pRecord);
	bool		CheckOutForEdit(CGDBEditCategory* pCategory);
	bool		CheckOutForEdit(CGDBEditSchema* pSchema);
	bool		CheckOut(const wchar_t* szFileName);
	bool		CheckOutMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags);
	bool		CheckOutForDelete(CGDBEditRecord* pRecord);
	bool		CheckOutForDelete(CGDBEditCategory* pCategory);
	bool		RemoveFromCheckOutList(const wchar_t* szLocalFile);

	bool		CheckIn(CGDBEditRecord* pRecord);
	bool		CheckIn(CGDBEditCategory* pCategory);
	bool		CheckIn(const wchar_t* szFileName);
	bool		CheckInMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags);
	bool		SubmitAll();

	bool		UndoCheckOut(CGDBEditRecord* pRecord);
	bool		UndoCheckOut(CGDBEditCategory* pCategory);
	bool		UndoCheckOut(const wchar_t* szFileName);
	bool		UndoCheckOutMultiple(const TFileList& aFiles, const wchar_t* szComment, uint32 dwFlags);
	bool		UndoCheckOutAll();

	bool		GetLatest(CGDBEditRecord* pRecord);
	bool		GetLatest(CGDBEditCategory* pCategory);
	bool		GetLatest(const wchar_t* szPath);
	bool		Sync(const wchar_t* szPath, bool bRefresh);

	int			GetCheckOut(const wchar_t* szFileName);
	int			GetCheckOut(CGDBEditRecord* pRecord);
	int			GetCheckOut(CGDBEditCategory* pCategory);
	int			GetStatus(const wchar_t* szFileName);
	bool		IsCheckedOutToThisUser(CGDBEditRecord* pRecord);
	bool		IsCheckedOutToThisUser(CGDBEditCategory* pCategory);
	bool		IsCheckedOutToThisUser(CGDBEditSchema* pSchema);
	bool		IsCheckedOutToThisUser(const wchar_t* wszPath);
	bool		IsUnderSourceControl(CGDBEditRecord* pRecord);
	bool		IsUnderSourceControl(CGDBEditCategory* pCategory);
	bool		IsUnderSourceControl(CGDBEditSchema* pSchema);
	bool		IsUnderSourceControl(const wchar_t* wszPath);
	bool		IsCheckedOutForDelete(CGDBEditRecord* pRecord);
	bool		IsCheckedOutForDelete(CGDBEditCategory* pCategory);

	bool		Rename(CGDBEditRecord* pRecord, const wchar_t* szName);
	bool		DeleteMultiple(const TFileList& aFiles, uint32 dwFlags);
	bool		Move(CGDBEditRecord* pRecord, CGDBEditCategory* pDest);
	bool		Refresh();

	bool		CanCategoryBeCheckedOut(CGDBEditCategory* pCategory);
	bool		CanChildrenBeCheckedOut(CGDBEditCategory* pCategory);
	bool		CanFileBeCheckedOut(const wchar_t* wszFile);
	bool		GetCheckOutUsers(const wchar_t* wszLocalFile, TFileList& aUsers);
	bool		GetCheckOutComment(const wchar_t* wszLocalFile, const wchar_t* wszUser, std::wstring& sComment);

	bool		CreateFolders(const wchar_t* szFileName);
	bool		CheckInFolders(const wchar_t* szFileName);
	bool		GetCategoryFiles(CGDBEditCategory* pCategory, TFileList& aFiles, TRecordList& aRecords);

public:
	ISourceControlManagerPtr	m_pManager;
	ISourceControlProviderPtr	m_pSrcCtrlPvdr;
	GUID						m_ProviderID;
	std::wstring				m_sDatabase;
	bool						m_bChangeSet;
};

#endif
