// Names without assertions or runtime class records are reconstructed.
#ifndef __GDBEDITTYPECOLOR_H__
#define __GDBEDITTYPECOLOR_H__

#include "GDBEditType.h"
#include "MPColorDialog.h"

class CGDBEditSchemaAttribDataColor : public CGDBEditSchemaAttribData
{
public:
	enum EFormat
	{
		Float_RGB, Float_ARGB, Float_RGBA, Int_XRGB, Int_ARGB, Int_RGBA,
		Int_RGBX, Int_XBGR, Int_ABGR, Int_BGRA, Int_BGRX
	};
	CGDBEditSchemaAttribDataColor() {}
	CGDBEditSchemaAttribDataColor(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataColor() {}
	virtual void ParseDataItem(const wchar_t* szItem);
	virtual CGDBEditSchemaAttribData* Clone() const;
	static CGDBEditSchemaAttribData* Create(const SGDBEditSchemaAttribParams& Params);

	EFormat m_eFormat;
};

class CGDBEditTypeColor : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeColor() {}
	static CGDBEditType* Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData, CGDBEditRecord* pRecord);
	virtual void Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData);
	virtual bool SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID& GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib& operator=(const CGDBEditAttrib& Other) { CGDBEditType::operator=(Other); return *this; }
	virtual const wchar_t* GetDisplayTypeName() const;
	virtual const wchar_t* GetClassTypeName() const;
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType* Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView* CreateView(CGDBEditListViewList* pList);

	CMPColor GetColor(int nValue);
	void SetColor(int nValue, CMPColor Color);
	bool AddColor(CMPColor Color);
	CGDBEditSchemaAttribDataColor* GetColorAttribData() { return static_cast<CGDBEditSchemaAttribDataColor*>(m_pAttribData); }
};

#endif
