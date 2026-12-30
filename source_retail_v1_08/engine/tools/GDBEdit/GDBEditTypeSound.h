// The file name follows the other types; no assertion of the original names it.
#ifndef __GDBEDITTYPESOUND_H__
#define __GDBEDITTYPESOUND_H__

#include "GDBEditTypeFile.h"

class CGDBEditSchemaAttribDataSound : public CGDBEditSchemaAttribDataFile
{
public:
	CGDBEditSchemaAttribDataSound();
	CGDBEditSchemaAttribDataSound(const SGDBEditSchemaAttribParams& Params);
	virtual CGDBEditSchemaAttribData* Clone() const;
	static CGDBEditSchemaAttribData* Create(const SGDBEditSchemaAttribParams& Params);
};

class CGDBEditTypeSound : public CGDBEditTypeFile
{
public:
	static CGDBEditType* Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData, CGDBEditRecord* pRecord);
	virtual ~CGDBEditTypeSound();
	virtual const GUID& GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual const wchar_t* GetDisplayTypeName() const;
	virtual CGDBEditAttrib& operator=(const CGDBEditAttrib& Other) { CGDBEditTypeFile::operator=(Other); return *this; }
	virtual const wchar_t* GetClassTypeName() const;
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType* Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView* CreateView(CGDBEditListViewList* pList);
	virtual bool Execute(const wchar_t* szFile);
};

#endif
