// A folder of the database. (File, class, GetSchema and SaveToFile are the authors'; the others are ours.)
#ifndef __GDBEDITCATEGORY_H__
#define __GDBEDITCATEGORY_H__

#include "GDBEditRecord.h"

class CGDBEditSchema;

// A folder of the disk; the others exist only in the database (the name is the authors')
enum { CATEGORY_FLAG_SYSTEM = 1 };

class CGDBEditCategory : public CGDBEditRef
{
public:
	CGDBEditCategory();
	CGDBEditCategory(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szComment, CGDBEditCategory* pParent, CGDBEditSchema* pSchema, bool bSystem);
	virtual ~CGDBEditCategory();

	static CGDBEditCategory*	CreateFromFile(const wchar_t* szFileName, CGDBEditCategory* pParent);

	virtual bool				SaveToFile(const wchar_t* szPath);
	virtual HCATEGORYCREATOR	SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase);
	virtual uint32				GetSpecialID() { return 0; }	// not 0: made by the program, not kept on the disk
	virtual CGDBEditCategory*	Clone();
	virtual CGDBEditCategory&	operator=(const CGDBEditCategory& Other);

	bool			TestFlag(uint32 dwFlag) const { return (m_dwFlags & dwFlag) != 0; }
	const wchar_t*	GetName() const { return m_sName.c_str(); }
	const wchar_t*	GetComment() const { return m_sComment.c_str(); }
	const wchar_t*	GetHelpText() const { return m_sHelpText.c_str(); }
	const wchar_t*	GetFileName() const { return m_sFileName.c_str(); }
	CGDBEditSchema*	GetSchema() const { return m_pSchema; }
	CGDBEditCategory*	GetParent() const { return m_pParent; }	// this one and the lists: our names
	const std::vector<CGDBEditRecord*>&		GetRecordList() const { return m_aRecords; }
	const std::vector<CGDBEditCategory*>&	GetCategoryList() const { return m_aCategories; }

	bool	LoadFromFile();
	void	Term();
	bool	Validate(CValidationCore* pCore);
	bool	CheckOut();
	void	SetHelpText(const wchar_t* szHelpText);
	void	SetComment(const wchar_t* szComment);

	void	AddRecord(CGDBEditRecord* pRecord)
	{
		std::vector<CGDBEditRecord*>::iterator it = std::find(m_aRecords.begin(), m_aRecords.end(), pRecord);
		if (it != m_aRecords.end())
			return;
		pRecord->AddRef();
		m_aRecords.push_back(pRecord);
	}

	void	AddCategory(CGDBEditCategory* pCategory)
	{
		pCategory->AddRef();
		m_aCategories.push_back(pCategory);
	}
	bool RemoveCategory(CGDBEditCategory* pObject)
	{
		std::vector<CGDBEditCategory*>::iterator it = std::find(m_aCategories.begin(), m_aCategories.end(), pObject);
		if (it == m_aCategories.end())
			return false;
		m_aCategories.erase(it);
		pObject->Release();
		return true;
	}
	bool RemoveRecord(CGDBEditRecord* pObject)
	{
		std::vector<CGDBEditRecord*>::iterator it = std::find(m_aRecords.begin(), m_aRecords.end(), pObject);
		if (it == m_aRecords.end())
			return false;
		m_aRecords.erase(it);
		pObject->Release();
		return true;
	}

	// The time of the last change of the file
	bool GetFileTime(uint32* pTime)
	{
		if (m_sFileName.empty() || !m_sFileName[0])
			return false;
		const wchar_t* szFileName = m_sFileName.c_str();
		HANDLE hFile = ::CreateFile(szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			FILETIME Time;
			::GetFileTime(hFile, NULL, NULL, &Time);
			::CloseHandle(hFile);
			::FileTimeToDosDateTime(&Time, (LPWORD)pTime + 1, (LPWORD)pTime);
		}
		else
			*pTime = 0;
		return true;
	}

	// Is the file on the disk another one than at loading? (our name)
	bool IsFileChanged()
	{
		if (!GetFileName() || !GetFileName()[0])
			return false;
		uint32 nTime;
		GetFileTime(&nTime);
		if (nTime == m_nFileTime)
			return false;
		return true;
	}

public:
	uint32							m_dwFlags;
	std::wstring					m_sName;
	std::wstring					m_sComment;
	std::wstring					m_sHelpText;
	std::wstring					m_sFileName;
	CGDBEditSchema*					m_pSchema;
	CGDBEditCategory*				m_pParent;
	uint32							m_nFileTime;
	std::vector<CGDBEditRecord*>	m_aRecords;
	std::vector<CGDBEditCategory*>	m_aCategories;
};

#endif
