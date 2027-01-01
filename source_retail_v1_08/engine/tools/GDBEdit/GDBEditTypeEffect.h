// The value type Effect. (File, class, SaveToOverride, SaveToDependency, Validate and GetEffectAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEEFFECT_H__
#define __GDBEDITTYPEEFFECT_H__

#include "GDBEditType.h"
#include "ltstrutils.h"

#define TYPENAME_EFFECT	L"Effect"

class CGDBEditSchemaAttribDataEffect : public CGDBEditSchemaAttribData
{
public:
	// A string that is compared without regard to case. (The program has three such classes, for effects, enums and record links; their names are ours.)
	struct SEffectName : public std::wstring
	{
		SEffectName() {}
		SEffectName(const wchar_t* sz) { std::wstring::operator=(sz); }

		bool operator==(const wchar_t* sz) const { return LTStrIEquals(c_str(), sz); }
	};

	typedef std::vector<SEffectName>	TEffects;

	CGDBEditSchemaAttribDataEffect() {}
	CGDBEditSchemaAttribDataEffect(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataEffect() {}

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	static TEffects	s_aEffects;		// "<none>" and all effects of the packed files

private:
	static bool		ReadEffectFile(CString sFileName);
	static void		ReadEffectFiles(CString sDirectory);
	static void		LoadEffects();
	static int		OnNotify(uint32 nMsg, void* pData, void* pUser);
};

class CGDBEditTypeEffect : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeEffect() {}
	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual void				Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual bool				SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath);
	virtual bool				Validate(CValidationCore* pCore);
	virtual const wchar_t*		GetValue(uint32 nValue);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_EFFECT; }
	virtual bool SetValue(uint32 nValue, const wchar_t* szValue) { return CGDBEditType::SetValue(nValue, szValue); }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_EFFECT; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	CGDBEditSchemaAttribDataEffect* GetEffectAttribData() { return (CGDBEditSchemaAttribDataEffect*)m_pAttribData; }
};

#endif
