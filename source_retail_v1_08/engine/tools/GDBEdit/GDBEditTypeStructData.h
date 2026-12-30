// The schema data of the value type Struct and the .struct files. (File, class CGDBEditTypeStructData, m_pStructFile and
// SynchronizeStructAttributes are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPESTRUCTDATA_H__
#define __GDBEDITTYPESTRUCTDATA_H__

#include "GDBEditSchemaAttribData.h"
#include "GDBEditRecord.h"
#include "GDBEditSourceControlFile.h"

class CGDBEditTypeStruct;

// One .struct file: its attributes are the template of all values of this struct
class CGDBEditStructFile : public CGDBEditRecord, public CGDBEditSourceControlFile
{
public:
	CGDBEditStructFile() {}
	virtual ~CGDBEditStructFile() { Term(); }

	virtual void	Term();

	using CGDBEditSourceControlFile::CheckOut;

	virtual bool	Save();
	virtual bool	UndoCheckOut();
	virtual bool	Refresh();
	virtual bool	GetName(std::wstring& sName);
	virtual bool	GetFileName(std::wstring& sFileName) { sFileName = m_sStructFile; return true; }
	virtual bool	GetTypeName(std::wstring& sType) { sType = L"Struct"; return true; }

	bool	LoadStruct(const wchar_t* szFileName);
	bool	LoadStruct(const SGDBEditSchemaAttribParams& Params);
	bool	Reload();
	bool	AddStructAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	bool	SynchronizeStructs();

public:
	std::wstring							m_sStructFile;
	std::vector<CGDBEditSchemaAttribData*>	m_aAttribData;
	std::vector<CGDBEditTypeStruct*>		m_aStructs;		// the values with this struct
};

class CGDBEditTypeStructData : public CGDBEditSchemaAttribData
{
public:
	CGDBEditTypeStructData() : m_pStructFile(NULL) {}
	CGDBEditTypeStructData(const SGDBEditSchemaAttribParams& Params);
	static bool s_bRegistered;
	virtual ~CGDBEditTypeStructData() {}

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	bool	SynchronizeStructAttributes();

	int FindAttribute(const CGDBEditAttrib* pAttrib) const
	{
		if (!m_pStructFile)
			return -1;
		for (int i = 0; i < (int)m_pStructFile->m_aAttributes.size(); ++i)
		{
			if (m_pStructFile->m_aAttributes[i] == pAttrib)
				return i;
		}
		return -1;
	}
	int FindSameAttribute(const CGDBEditAttrib* pAttrib) const;

	CGDBEditStructFile*	GetStructFile() const { return m_pStructFile; }

public:
	CGDBEditStructFile*	m_pStructFile;
};

#endif
