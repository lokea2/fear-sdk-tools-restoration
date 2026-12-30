// What the schema says about an attribute. (The authors' file GDBEditSchemaAttribDataMgr belongs to it; class and member names are ours.)
#ifndef __GDBEDITSCHEMAATTRIBDATA_H__
#define __GDBEDITSCHEMAATTRIBDATA_H__

#include <string>
#include "GDBEditRef.h"

// Flags of CGDBEditSchemaAttribData
#define SCHEMA_ATTRIB_UNICODE	0x00000001
#define SCHEMA_ATTRIB_DEFERRED	0x00000002	// deleted from the schema, still in older builds
#define SCHEMA_ATTRIB_INHERIT	0x00000004	// new child records inherit the value

class CGDBEditSchema;

// The parameters of a new attribute
struct SGDBEditSchemaAttribParams
{
	SGDBEditSchemaAttribParams() : m_nSize(sizeof(*this)) {}
	SGDBEditSchemaAttribParams(const wchar_t* szName, const wchar_t* szData, const wchar_t* szHelpText, const wchar_t* szFileName,
			int nNumValues, int nBuild, bool bUnicode, bool bDeferred, bool bInherit, CGDBEditSchema* pSchema)
		: m_nSize(sizeof(*this)), m_szName(szName), m_szData(szData), m_szHelpText(szHelpText), m_szFileName(szFileName),
		  m_nNumValues(nNumValues), m_nBuild(nBuild), m_bUnicode(bUnicode), m_bDeferred(bDeferred), m_bInherit(bInherit), m_pSchema(pSchema)
	{
	}

	uint32			m_nSize;
	const wchar_t*	m_szName;
	const wchar_t*	m_szData;
	const wchar_t*	m_szHelpText;
	const wchar_t*	m_szFileName;	// of the schema
	int				m_nNumValues;
	int				m_nBuild;
	bool			m_bUnicode;
	bool			m_bDeferred;
	bool			m_bInherit;
	CGDBEditSchema*	m_pSchema;
};

class CGDBEditSchemaAttribData : public CGDBEditRef
{
public:
	CGDBEditSchemaAttribData() {}
	CGDBEditSchemaAttribData(const SGDBEditSchemaAttribParams& Params)
		: m_dwFlags(0)
	{
		m_sName = Params.m_szName;
		m_sData = Params.m_szData;
		m_sHelpText = Params.m_szHelpText;
		m_nNumValues = Params.m_nNumValues;
		m_pSchema = Params.m_pSchema;
		m_nBuild = Params.m_nBuild;
		if (Params.m_bUnicode)
			m_dwFlags |= SCHEMA_ATTRIB_UNICODE;
		if (Params.m_bDeferred)
			m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
		if (Params.m_bInherit)
			m_dwFlags |= SCHEMA_ATTRIB_INHERIT;
	}

	CGDBEditSchemaAttribData(const CGDBEditSchemaAttribData& Other)
	{
		m_sName = Other.m_sName;
		m_sData = Other.m_sData;
		m_sHelpText = Other.m_sHelpText;
		m_nNumValues = Other.m_nNumValues;
		m_nBuild = Other.m_nBuild;
		m_pSchema = Other.m_pSchema;
		m_dwFlags = Other.m_dwFlags;
	}
	virtual ~CGDBEditSchemaAttribData();

	// (without the reference count)
	CGDBEditSchemaAttribData& operator=(const CGDBEditSchemaAttribData& Other)
	{
		m_sName = Other.m_sName;
		m_sData = Other.m_sData;
		m_sHelpText = Other.m_sHelpText;
		m_nNumValues = Other.m_nNumValues;
		m_nBuild = Other.m_nBuild;
		m_pSchema = Other.m_pSchema;
		m_dwFlags = Other.m_dwFlags;
		return *this;
	}

	virtual void						ParseDataItem(const wchar_t* szItem) {}
	virtual CGDBEditSchemaAttribData*	Clone() const
	{
		CGDBEditSchemaAttribData* pData = new CGDBEditSchemaAttribData(*this);
		if (!pData)
			return NULL;
		pData->AddRef();
		return pData;
	}

	void			ParseData(const wchar_t* szData, wchar_t chDelimiter);
	bool			IsUnicode() const { return (m_dwFlags & SCHEMA_ATTRIB_UNICODE) == SCHEMA_ATTRIB_UNICODE; }
	bool			IsInherit() const { return (m_dwFlags & SCHEMA_ATTRIB_INHERIT) == SCHEMA_ATTRIB_INHERIT; }
	bool			IsDeferred() const { return (m_dwFlags & SCHEMA_ATTRIB_DEFERRED) == SCHEMA_ATTRIB_DEFERRED; }
	int				GetNumValues() const { return m_nNumValues; }
	int				GetBuild() const { return m_nBuild; }	// this one and GetSchema: our names
	CGDBEditSchema*	GetSchema() const { return m_pSchema; }
	const wchar_t*	GetName() const { return m_sName.empty() ? L"" : m_sName.c_str(); }
	const wchar_t*	GetData() const { return m_sData.empty() ? L"" : m_sData.c_str(); }
	const wchar_t*	GetHelpText() const { return m_sHelpText.empty() ? L"" : m_sHelpText.c_str(); }

public:
	uint32			m_dwFlags;
	std::wstring	m_sName;
	std::wstring	m_sData;
	std::wstring	m_sHelpText;
	int				m_nNumValues;	// -1: a list of any length
	int				m_nBuild;
	CGDBEditSchema*	m_pSchema;
};

#endif
