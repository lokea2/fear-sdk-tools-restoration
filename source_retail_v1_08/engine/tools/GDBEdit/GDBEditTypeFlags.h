// The value type Flags. (File, class, SaveToOverride and GetFlagsAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEFLAGS_H__
#define __GDBEDITTYPEFLAGS_H__

#include "GDBEditType.h"

#define TYPENAME_FLAGS	L"Flags"

class CGDBEditSchemaAttribDataFlags : public CGDBEditSchemaAttribData
{
public:
	// The name of one bit
	struct SFlag
	{
		SFlag(int nFlag, const wchar_t* szName, const wchar_t* szHelpText)
		{
			m_nFlag = nFlag;
			m_sName = szName;
			m_sHelpText = szHelpText;
		}
		bool operator==(int nFlag) const { return m_nFlag == nFlag; }

		int				m_nFlag;	// 1..32
		std::wstring	m_sName;
		std::wstring	m_sHelpText;
	};
	typedef std::vector<CGDBEditSchemaAttribDataFlags*>	TAttribDataList;

	CGDBEditSchemaAttribDataFlags() {}
	CGDBEditSchemaAttribDataFlags(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataFlags();

	virtual void						ParseDataItem(const wchar_t* szItem);
	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);
	static TAttribDataList				GetAttribDataList() { return s_aAttribData; }

	std::vector<SFlag>		m_aFlags;

private:
	static TAttribDataList	s_aAttribData;	// all that came from a schema
};

class CGDBEditTypeFlags : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeFlags() {}
	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual void				Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_FLAGS; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_FLAGS; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	uint32						GetFlags(int nValue)
	{
		if (nValue < 0 || (int)m_Values.GetValueList().size() <= nValue)
			return static_cast<CGDBEditTypeFlags*>(m_pDefault)->GetFlags(0);
		uint32 nFlags = 0;
		swscanf(CGDBEditAttrib::GetValue(nValue), L"0x%X", &nFlags);
		return nFlags;
	}
	void						SetFlags(int nValue, uint32 nFlags);
	CGDBEditSchemaAttribDataFlags* GetFlagsAttribData() { return (CGDBEditSchemaAttribDataFlags*)m_pAttribData; }
};

#endif
