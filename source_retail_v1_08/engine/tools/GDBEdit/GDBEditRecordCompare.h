// A record that shows the common values of several records of a schema. (File, class and the asserted names are the
// authors'; the others are ours.)
#ifndef __GDBEDITRECORDCOMPARE_H__
#define __GDBEDITRECORDCOMPARE_H__

#include "GDBEditRecord.h"

class CGDBEditSchema;

class CGDBEditRecordCompare : public CGDBEditRecord
{
public:
	CGDBEditRecordCompare();
	virtual ~CGDBEditRecordCompare();

	static CGDBEditRecordCompare*	Create(CGDBEditSchema* pSchema, CGDBEditCategory* pParent, const TRecordList& RecordList);

	virtual HRECORDCREATOR	SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HCATEGORYCREATOR hCategory) { return NULL; }
	virtual int				OnValueChanged(CGDBEditAttrib* pAttrib, uint32 nValue) { return OnAttributeChange(pAttrib, nValue); }
	virtual void			Term();
	virtual BOOL			IsCompare() { return TRUE; }

	int		OnAttributeChange(CGDBEditAttrib* pAttrib, uint32 nValue);
	void	UpdateValues();
	static int	OnRecordNotify(uint32 nMsg, CGDBEditAttrib* pAttrib, void* pUser);

public:
	TRecordList		m_RecordList;
	CGDBEditSchema*	m_pSchema;
	int				m_nChanging;	// no update of the values
	int				m_nLocked;		// no change of the records
};

#endif
