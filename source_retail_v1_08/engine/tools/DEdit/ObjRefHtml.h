// Writes the object reference, a set of HTML pages that describes the classes of the game.
#ifndef __OBJREFHTML_H__
#define __OBJREFHTML_H__

#ifndef __LTSERVEROBJ_H__
#	include "ltserverobj.h"
#endif

#include <vector>

class CEditProjectMgr;

// A class of the game that can be found by its name
class CObjRefClass
{
public:
	CObjRefClass(ClassDef* pClass) : m_pClass(pClass) { }

	bool operator<(const CObjRefClass& Other) const		{ return LTStrICmp(m_pClass->m_ClassName, Other.m_pClass->m_ClassName) < 0; }
	bool operator<(const char* pszName) const			{ return LTStrICmp(m_pClass->m_ClassName, pszName) < 0; }

	const char*	GetName() const								{ return m_pClass->m_ClassName; }
	const char*	GetDescription() const						{ return m_pClass->m_ClassDesc; }

	ClassDef*	m_pClass;
};

// A property of a class with its texts for the reference
class CObjRefProperty
{
public:
	CObjRefProperty(PropDef* pProp) : m_pProp(pProp) { }

	bool operator==(const char* pszName) const			{ return LTStrIEquals(m_pProp->m_PropName, pszName); }

	const char*	GetName() const								{ return m_pProp->m_PropName; }
	const char*	GetDescription() const						{ return m_pProp->m_PropDesc; }
	BOOL		IsHidden() const							{ return m_pProp->m_PropFlags & PF_HIDDEN; }

	CString		GetTypeAsString() const;
	CString		GetDefaultAsString() const;

	PropDef*	m_pProp;
};

// A message that an object understands
class CObjRefMessage
{
public:
	CObjRefMessage(const char* pszName, const char* pszSyntax, const char* pszDescription, const char* pszExample) :
		m_pszName		( pszName ),
		m_pszSyntax		( pszSyntax ),
		m_pszDescription( pszDescription ),
		m_pszExample	( pszExample )
	{ }

	bool operator==(const char* pszName) const			{ return LTStrIEquals(m_pszName, pszName); }

	const char*	GetSyntax() const							{ return m_pszSyntax; }
	const char*	GetDescription() const						{ return m_pszDescription; }
	const char*	GetExample() const							{ return m_pszExample; }

private:
	const char*	m_pszName;
	const char*	m_pszSyntax;
	const char*	m_pszDescription;
	const char*	m_pszExample;
};

// The text for an object, sorted by the names of the objects
class CObjRefItem
{
public:
	CObjRefItem(const char* pszName, const char* pszText)
	{
		m_sName = pszName;
		m_sText = pszText;
	}

	bool operator<(const CObjRefItem& Other) const		{ return LTStrICmp(m_sName, Other.m_sName) < 0; }

	const char* GetName() const							{ return m_sName; }
	const char* GetText() const							{ return m_sText; }

private:
	CString		m_sName;
	CString		m_sText;
};

class CObjRefHtml
{
public:
	typedef std::vector<CObjRefClass>		TClassList;
	typedef std::vector<CObjRefProperty>	TPropertyList;
	typedef std::vector<CObjRefMessage>		TMessageList;
	typedef std::vector<CObjRefItem>		TItemList;

	CObjRefHtml();
	~CObjRefHtml() { }

	// Builds the pages for the named project if the game module is newer than them
	bool Generate(const char* pszProject);

	// The directory with the pages
	const CString& GetDirectory() const	{ return m_sDirectory; }

	// The name of the file for an object
	bool GetObjectFilename(const char* pszName, CString& sFilename) const;
	bool GetTocFilename(CString& sFilename) const;

	bool DoesObjectFileExist(const char* pszName) const
	{
		CString sFilename;
		GetObjectFilename(pszName, sFilename);
		return GetFileAttributes(sFilename) != INVALID_FILE_ATTRIBUTES;
	}

private:
	// Reads a template from the resources
	bool LoadTemplate(WORD nResourceID, CString& sTemplate);

	// Writes the page of a single object
	bool WriteObject(const char* pszName, const char* pszText);

	// Lists the messages and properties of a class and of its parents
	bool GetMessages(CEditProjectMgr* pProject, ICommandClassDef* pClasses, uint32 nNumClasses, uint32 nClass, TMessageList& Messages);
	bool GetProperties(ClassDef* pClass, TPropertyList& Properties);

	bool WriteTOC();
	bool WriteObjectList();

	// The files that the HTML help compiler needs
	bool WriteContents();
	bool WriteIndex();
	bool WriteProject();

	CString	m_sAllTemplate;
	CString	m_sObjectTemplate;
	CString	m_sSingleTemplate;
	CString	m_sTOCTemplate;
	CString	m_sTOCItemTemplate;
	CString	m_sMessageTemplate;
	CString	m_sPropertyTemplate;
	CString	m_sContentsTemplate;
	CString	m_sContentsItemTemplate;
	CString	m_sIndexTemplate;
	CString	m_sIndexItemTemplate;
	CString	m_sProjectTemplate;
	CString	m_sDirectory;

	static CObjRefHtml*	m_pSingleton;
};

extern CObjRefHtml g_ObjRefHtml;

#endif // __OBJREFHTML_H__
