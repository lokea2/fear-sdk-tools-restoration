// The value type Vector. (File, class, SaveToOverride and GetVectorAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEVECTOR_H__
#define __GDBEDITTYPEVECTOR_H__

#include "GDBEditType.h"

#define TYPENAME_VECTOR	L"Vector"
#define TYPENAME_VECTOR2	L"Vector2"
#define TYPENAME_VECTOR3	L"Vector3"
#define TYPENAME_VECTOR4	L"Vector4"

class CGDBEditSchemaAttribDataVector : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataVector() {}
	CGDBEditSchemaAttribDataVector(const SGDBEditSchemaAttribParams& Params) : CGDBEditSchemaAttribData(Params) {}
	virtual ~CGDBEditSchemaAttribDataVector() {}

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);
};

class CGDBEditTypeVector : public CGDBEditType
{
public:
	// Vector kind names are reconstructed from the schema registration.
	enum EVectorKind { VECTOR_INVALID, VECTOR_2, VECTOR_3, VECTOR_4 };

	CGDBEditTypeVector() : m_eVectorKind(VECTOR_INVALID) {}
	virtual ~CGDBEditTypeVector() {}
	static CGDBEditType* Create2(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);
	static CGDBEditType* Create3(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);
	static CGDBEditType* Create4(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);
	void InitVector(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, EVectorKind eKind);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib& operator=(const CGDBEditAttrib& Other);
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_VECTOR; }
	virtual const wchar_t*		GetClassTypeName() const;
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	LTVector4				GetVector(int nValue);
	void						SetVector(int nValue, LTVector4 vValue);
	CGDBEditSchemaAttribDataVector* GetVectorAttribData() { return (CGDBEditSchemaAttribDataVector*)m_pAttribData; }

	EVectorKind m_eVectorKind;
};

#endif
