// A schema: the attributes that every record of a category has. (File, class and the asserted names are the authors'; the
// members are ours.)
#ifndef __GDBEDITSCHEMA_H__
#define __GDBEDITSCHEMA_H__

#include <string>
#include <vector>
#include "GDBEditRecord.h"
#include "UnicodeFileParse.h"

class CGDBEditSchema : public CGDBEditRef
{
public:
	enum { FLAG_MODIFIED = 1 };

	CGDBEditSchema(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szParent);
	virtual ~CGDBEditSchema();

	static void				SortAttributes(CUnicodeFileParse_ReadOnly::TSectionList& Sections, const wchar_t* szFileName);	// the authors' name
	static CGDBEditSchema*	CreateFromFile(const wchar_t* szFileName, CGDBEditSchema* pSchema);

	const wchar_t*	GetName() const { return m_sName.c_str(); }
	const wchar_t*	GetHelpText() const { return m_sHelpText.c_str(); }
	const wchar_t*	GetParentName() const { return m_sParent.c_str(); }	// (our name)
	const wchar_t*	GetFileName() const { return m_sFileName.c_str(); }

	bool			AddAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	bool			ResolveParent();
	void			Term();
	bool			Reload();
	bool			SaveToFile(const wchar_t* szPath, bool bForce);

	const std::vector<CGDBEditSchemaAttribData*>&	GetAttribDataList() const { return m_aAttribData; }	// the authors' name
	CGDBEditRecord*	GetTemplateRecord() const { return m_pTemplateRecord; }	// our name
	CGDBEditSchema*	GetParent() const { return m_pParent; }	// our name

	bool IsDerivedFrom(const CGDBEditSchema* pSchema) const
	{
		const CGDBEditSchema* pParent = this;
		while (pParent)
		{
			if (pParent == pSchema)
				break;
			pParent = pParent->m_pParent;
		}
		return pParent != NULL;
	}


	CGDBEditRecord*	CloneRecordFromTemplate()
	{
#line 168
		LTASSERT(m_pTemplateRecord, "CGDBEditSchema::CloneRecordFromTemplate");
		if (!m_pTemplateRecord)
			return NULL;
		return m_pTemplateRecord->Clone();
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
	uint32									m_dwFlags;
	CGDBEditSchema*							m_pParent;
	std::wstring							m_sName;
	std::wstring							m_sHelpText;
	std::wstring							m_sParent;
	std::wstring							m_sFileName;
	CGDBEditRecord*							m_pTemplateRecord;
	uint32									m_nFileTime;
	std::vector<CGDBEditSchemaAttribData*>	m_aAttribData;
	std::vector<CGDBEditSchema*>			m_aChildren;	// our name; nothing in GDBEdit.exe fills this list
};

// The sections "Attrib.name.build" of schema and struct files (our names)
int GetAttributeBuild(const wchar_t* szSection);
bool GetAttributeName(const wchar_t* szSection, std::wstring& sName);

#endif
