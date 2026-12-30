// The document of an open record. (File and class name are the authors'; the members are ours.)
#ifndef __GDBEDITDOC_H__
#define __GDBEDITDOC_H__

class CGDBEditRecord;

class CGDBEditDoc : public CDocument
{
    DECLARE_DYNCREATE(CGDBEditDoc)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEditDoc();
    virtual ~CGDBEditDoc();
    virtual BOOL IsModified();
    virtual void SetModifiedFlag(BOOL bModified = TRUE);
    virtual void OnCloseDocument();
    virtual BOOL OnOpenDocument(LPCTSTR szPathName);
    virtual BOOL OnNewDocument(CGDBEditRecord* pRecord);
    bool SetRecord(CGDBEditRecord* pRecord);
    static int OnDatabaseNotify(uint32 nMessage, void* pData, void* pUser);
	bool			CloseRecord();
	CGDBEditRecord*	GetRecord() const { return m_pRecord; }

public:
	CGDBEditRecord*	m_pRecord;
};

#endif
