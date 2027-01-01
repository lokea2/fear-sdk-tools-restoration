// A record of the database. (Class, file and the asserted method names are the authors'; the others are ours.)
#ifndef __GDBEDITRECORD_H__
#define __GDBEDITRECORD_H__

#include "GDBEditType.h"
#include "ltstrutils.h"

class CGDBEditCategory;
class CGDBEditDoc;
class CGDBEditListView;
class IDatabaseCreatorMgr;


class CGDBEditRecord : public CGDBEditRef
{
public:
	enum { FLAG_MODIFIED = 0x1, FLAG_VIRTUAL = 0x2, FLAG_COMPARE = 0x10000 };

	typedef std::vector<CGDBEditType*>		TAttributeList;
	typedef std::vector<CGDBEditRecord*>	TRecordList;

	typedef int (*NotifyFn)(uint32 nMsg, CGDBEditAttrib* pAttrib, void* pUser);
	struct SNotify
	{
		SNotify(NotifyFn pFn, void* pUser) : m_pFn(pFn), m_pUser(pUser) {}
		bool operator==(const SNotify& Other) const { return m_pFn == Other.m_pFn && m_pUser == Other.m_pUser; }

		NotifyFn	m_pFn;
		void*		m_pUser;
	};

	CGDBEditRecord();
	virtual ~CGDBEditRecord();

	static CGDBEditRecord*	CreateFromFile(const wchar_t* szFileName, CGDBEditCategory* pParent);

	virtual bool			LoadFromFile();
	virtual bool			SaveToFile(const wchar_t* szPath, bool bForce);
	virtual HRECORDCREATOR	SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HCATEGORYCREATOR hCategory);
	virtual int				OnAttributeChange(CGDBEditAttrib* pAttrib, uint32 nValue);
	virtual void			NotifyChildren(uint32 nMsg, CGDBEditAttrib* pAttrib, uint32 n1, uint32 n2);
	virtual void			OnParentNotify(uint32 nMsg, CGDBEditRecord* pParent, CGDBEditAttrib* pAttrib, uint32 n1, uint32 n2);
	virtual void			Term();
	virtual BOOL			IsCompare() { return FALSE; }
	virtual CGDBEditRecord*	Clone();
	virtual CGDBEditRecord*	CreateReference();
	virtual CGDBEditRecord&	operator=(const CGDBEditRecord& Other);

	void	CloseDocument();
	void	SetDocument(CGDBEditDoc* pDocument);
	void	SetModified(bool bModified);

	bool	ReloadReferences();
	bool	CreateViews(CGDBEditListView* pView);
	bool	DeleteViews(CGDBEditListView* pView);
	bool	UpdateView(CGDBEditListView* pView);
	bool	Validate(CValidationCore* pCore);

	bool	CheckOut();
	bool	IsUnderSourceControl();
	bool	SetName(const wchar_t* szName);
	bool	SetComment(const wchar_t* szComment);
	bool	SetParent(CGDBEditCategory* pParent, bool bNoCheckOut);

	bool	AddAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	bool	InheritAttributes(CGDBEditRecord* pParent);
	bool	AddChild(CGDBEditRecord* pRecord);
	bool	RemoveChild(CGDBEditRecord* pRecord);
	bool	ResolveParentRecord();

	void	Notify(uint32 nMsg, CGDBEditAttrib* pAttrib);
	bool	AddNotify(NotifyFn pFn, void* pUser);
	bool	RemoveNotify(NotifyFn pFn, void* pUser);

	const wchar_t*			GetName() const { return m_sName.c_str(); }
	const wchar_t*			GetComment() const { return m_sComment.c_str(); }
	const wchar_t*			GetFileName() const { return m_sFileName.c_str(); }
	CGDBEditCategory*		GetParent() const { return m_pParent; }
	CGDBEditRecord*			GetParentRecord() const { return m_pParentRecord; }
	const TAttributeList&	GetAttributeList() const { return m_aAttributes; }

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

	int FindAttribute(const CGDBEditAttrib* pAttrib) const
	{
		for (int i = 0; i < (int)m_aAttributes.size(); ++i)
		{
			if (m_aAttributes[i] == pAttrib)
				return i;
		}
		return -1;
	}

public:
	uint32					m_dwFlags;
	std::wstring			m_sName;
	std::wstring			m_sComment;
	std::wstring			m_sParentRecord;	// path of the referenced record until all are loaded
	std::wstring			m_sFileName;
	CGDBEditCategory*		m_pParent;
	CGDBEditRecord*			m_pParentRecord;
	TAttributeList			m_aAttributes;
	TRecordList				m_aChildren;
	CGDBEditDoc*			m_pDocument;
	uint32					m_nFileTime;
	std::vector<SNotify>	m_aNotify;
};

#endif
