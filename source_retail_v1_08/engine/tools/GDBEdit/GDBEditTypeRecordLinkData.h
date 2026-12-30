#ifndef __GDBEDITTYPERECORDLINKDATA_H__
#define __GDBEDITTYPERECORDLINKDATA_H__

#include "GDBEditSchemaAttribData.h"

class CGDBEditCategory;
class CGDBEditRecord;

class CGDBEditTypeRecordLinkData : public CGDBEditSchemaAttribData
{
public:
	typedef std::vector<CGDBEditCategory*> TCategories;
	typedef std::vector<CGDBEditSchema*> TSchemas;
	CGDBEditTypeRecordLinkData();
	CGDBEditTypeRecordLinkData(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditTypeRecordLinkData();
	virtual void ParseDataItem(const wchar_t* szItem);
	virtual CGDBEditSchemaAttribData* Clone() const;
	static CGDBEditSchemaAttribData* Create(const SGDBEditSchemaAttribParams& Params);

	bool AddCategory(CGDBEditCategory* pCategory);
	bool RemoveCategory(CGDBEditCategory* pCategory);
	TCategories& GetCategories() { return m_aCategories; }
	TSchemas& GetSchemas() { return m_aSchemas; }

private:
	void AddChildSchemas(CGDBEditSchema* pSchema);
	static int OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser);
	TCategories m_aCategories;
	TSchemas m_aSchemas;
};

#endif
