// The document of the string editor. (Names that no assert gives are reconstructed.)
#ifndef __STRINGEDITDOC_H__
#define __STRINGEDITDOC_H__

#include <string>
#include <vector>
#include <hash_map>
#include "ltstrutils.h"
#include "projectdirinfo.h"
#include "UnicodeFileParse.h"
#include "StringEdit.h"

// The state of a value or an item. The other states come from the comparison with another database.
enum EStringState
{
	STRINGSTATE_NONE		= 0,
	STRINGSTATE_NORMAL	= 1,
	STRINGSTATE_CHANGED	= 2,
	STRINGSTATE_DELETED		= 3,
	STRINGSTATE_ADDED		= 4
};

enum EItemState
{
	ITEMSTATE_NORMAL			= 0,
	ITEMSTATE_NEW			= 1,
	ITEMSTATE_DELETED		= 2
};

// Hints for the views
enum
{
	UPDATEHINT_CLOSE		= 1,
	UPDATEHINT_REFILL		= 2,
	UPDATEHINT_DIFFERENCE	= 3
};

// What a string item has in one column
struct SStringValue
{
	SStringValue& operator=(const wchar_t* wszValue);
	SStringValue(const wchar_t* wszValue = L"") : m_sValue(wszValue), m_nState(STRINGSTATE_NONE)	{}

	std::wstring	m_sValue;
	EStringState	m_nState;
};

// One row
struct SStringItem
{
	SStringItem(uint32 nID, const wchar_t* wszStringID) : m_nID(nID), m_sStringID(wszStringID), m_nState(ITEMSTATE_NORMAL)	{}

	uint32						m_nID;
	std::wstring				m_sStringID;
	std::vector<SStringValue>	m_Values;
	uint32						m_nState;
};

// The items in the order of their string IDs
struct SSortedItem
{
	SSortedItem(uint32 nID, SStringItem* pItem) : m_nID(nID), m_pItem(pItem)	{}
	bool operator<(const SSortedItem& Other) const	{ return m_pItem->m_sStringID.compare(Other.m_pItem->m_sStringID) < 0; }

	uint32			m_nID;
	SStringItem*	m_pItem;
};

// A language that the database is compiled for
struct SStringLanguage
{
	SStringLanguage()	{ m_wszCode[0] = L'\0'; }
	SStringLanguage(const wchar_t* wszName, const wchar_t* wszCode) : m_sName(wszName)	{ LTSubStrCpy(m_wszCode, wszCode, LTARRAYSIZE(m_wszCode), LTStrLen(wszCode)); }
	bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_sName.c_str(), wszName); }

	wchar_t			m_wszCode[8];
	std::wstring	m_sName;
};

struct SStringColumn
{
	enum EType
	{
		TYPE_TEXT,
		TYPE_MEMO,
		TYPE_ENUM,
		TYPE_FILE,
		TYPE_SOUND
	};

	SStringColumn() : m_bModified(false), m_bCompile(false), m_eType(TYPE_MEMO)	{}
	SStringColumn(const wchar_t* wszName, const wchar_t* wszFile) :
		m_sName(wszName), m_bModified(false), m_bCompile(false), m_eType(TYPE_MEMO)
	{
		if(wszFile)
			m_sFile = wszFile;
	}

	bool SetType(const wchar_t* wszType);
	bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_sName.c_str(), wszName); }

	std::wstring	m_sFile;
	std::wstring	m_sName;
	bool			m_bModified;
	bool			m_bCompile;
	EType			m_eType;
	std::wstring	m_sData;
};

// One condition of a filter
struct SFilterCriteria
{
	enum EOperator
	{
		OP_EQUAL,
		OP_NOTEQUAL,
		OP_LESS,
		OP_LESSEQUAL,
		OP_GREATER,
		OP_GREATEREQUAL,
		OP_CONTAINS,
		OP_STARTSWITH,
		OP_ENDSWITH
	};

	SFilterCriteria(const wchar_t* wszColumn, const wchar_t* wszOperator, const wchar_t* wszValue) :
		m_sColumn(wszColumn), m_sValue(wszValue)
	{
		SetOperator(wszOperator);
	}

	void SetOperator(const wchar_t* wszOperator);

	std::wstring	m_sColumn;
	std::wstring	m_sValue;
	EOperator		m_eOperator;
};

struct SStringFilter
{
	SStringFilter()	{}
	SStringFilter(const wchar_t* wszName) : m_sName(wszName)	{}
	bool operator==(const wchar_t* wszName) const	{ return LTStrIEquals(m_sName, wszName); }

	CString							m_sName;
	std::vector<SFilterCriteria>	m_Criteria;
};

// The items by their string ID in lower case
struct SStringIDHash : public stdext::hash_compare<std::wstring>
{
	size_t operator()(const std::wstring& sKey) const
	{
		uint32 nHash = 5381;
		uint32 nLen = LTStrLen(sKey.c_str());
		for(uint32 nCurr = 0; nCurr < nLen; nCurr++)
			nHash = nHash * 33 + sKey.c_str()[nCurr];
		return nHash;
	}

	bool operator()(const std::wstring& sLeft, const std::wstring& sRight) const
	{
		return LTStrCmp(sLeft.c_str(), sRight.c_str()) != 0;
	}
};
typedef stdext::hash_map<std::wstring, SStringItem*, SStringIDHash> TStringItemMap;

typedef std::vector<SSortedItem>		TSortedItemList;
typedef std::vector<SStringLanguage>	TStringLanguageList;
typedef std::vector<SStringColumn>		TStringColumnList;
typedef std::vector<SStringFilter>		TStringFilterList;

class CStringEditDoc : public CDocument
{
	DECLARE_DYNCREATE(CStringEditDoc)

public:
	CStringEditDoc();
	virtual ~CStringEditDoc();

	virtual BOOL OnNewDocument();
	virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);
	virtual BOOL OnSaveDocument(LPCTSTR lpszPathName);
	virtual void OnCloseDocument();

	virtual BOOL DoSave(LPCTSTR lpszPathName, BOOL bReplace = TRUE)	{ return CDocument::DoSave(lpszPathName, bReplace); }
	virtual BOOL IsModified()						{ return m_bModified; }
	virtual void SetModifiedFlag(BOOL bModified = TRUE)	{ m_bModified = bModified; }

	virtual BOOL SaveAll();

	// The index of a column, it is added if there is none
	virtual int GetColumnIndex(const wchar_t* wszColumn, const wchar_t* wszFile = NULL, const wchar_t* wszType = NULL, const wchar_t* wszData = NULL);
	virtual void SetColumnCompile(int nColumn);
	virtual void SetColumnModified(int nColumn);
	virtual bool AddStringValue(const wchar_t* wszStringID, int nColumn, const wchar_t* wszValue);

	virtual BOOL OnCompileDocument(LPCTSTR lpszPathName);
	virtual void OnReleaseDocument();
	virtual BOOL OnImportDocument(LPCTSTR lpszPathName);
	virtual BOOL OnExportDocument(LPCTSTR lpszPathName);
	virtual BOOL OnDifferenceDocument(LPCTSTR lpszPathName);

	bool IsValidStringID(const wchar_t* wszStringID);
	bool IsUniqueStringID(const wchar_t* wszStringID);
	bool InsertStringItem(SStringItem* pItem, const wchar_t* wszStringID);
	bool DeleteStringItem(SStringItem* pItem);
	void OnStringIDChange(SStringItem* pItem, const wchar_t* wszOldStringID, const wchar_t* wszNewStringID);

	bool ResolveDotDirectories(const wchar_t* wszPath, std::wstring& sResult);

	void SetBasePath(const wchar_t* szPath);
	bool BasePathWithSlashForLanguage(const wchar_t* wszLanguage, CString& sPath);
	bool VoicePathFromStringID(const wchar_t* wszStringID, std::wstring& sPath);

	void SetFilter(const wchar_t* wszName);
	bool MatchFilterCriteria(const SStringItem* pItem);
	bool ResetDifference();

	bool SaveDependencies(const wchar_t* wszFile);

	bool CreateGUID();
	bool GetSettingsFile(std::wstring& sFile);
	void SaveSettings();
	void LoadSettings();

	// Replaces the name of a column with the name of its language
	bool GetLanguageName(std::wstring& sName);

//private:
	void Clear();
	void UpdateColumns();
	bool ExpandPostBuildStep();
	void LoadFilters();
	void LoadFilter(const wchar_t* wszName, const wchar_t* wszFile);
	bool CompareValue(const wchar_t* wszValue, const SFilterCriteria& Criteria);
	bool MatchFilterCriteriaDifference(const SStringItem* pItem, bool& bMatch);

	TStringItemMap				m_StringItems;
	const wchar_t*				GetBasePathWithSlash() const { return m_sBasePathWithSlash; }	// (name ours)

	TSortedItemList				m_SortedItems;
	std::wstring				m_sName;
	std::wstring				m_sGUID;
	GUID						m_GUID;
	std::wstring				m_sVoicePath;
	std::wstring				m_sPostBuildStep;
	std::vector<std::wstring>	m_PostBuildFiles;
	bool						m_bRequireVoice;
	TStringLanguageList			m_Languages;
	TStringColumnList			m_Columns;
	CUnicodeFileParse_ReadWrite	m_Settings;
	CProjectDirInfo				m_ProjectDir;
	CString						m_sBasePathWithSlash;
	CString						m_sBasePath;
	std::wstring				m_sDirectory;
	bool						m_bSaveAll;
	bool						m_bDifference;
	uint32						m_nNextID;
	TStringFilterList			m_Filters;
	int							m_nFilter;

	DECLARE_MESSAGE_MAP()
};

#endif // __STRINGEDITDOC_H__
