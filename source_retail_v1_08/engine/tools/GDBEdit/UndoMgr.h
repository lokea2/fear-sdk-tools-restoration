#ifndef __UNDOMGR_H__
#define __UNDOMGR_H__

// Restore point and group interfaces, reconstructed names except the asserted methods.
class CUndoRestorePoint
{
public:
    virtual bool Restore(bool bRedo) = 0;
    virtual bool Redo() = 0;
    virtual unsigned int GetMemoryUsage() = 0;
    virtual bool References(const void* pObject) = 0;
    virtual void Release() = 0;
    CUndoRestorePoint() : m_bRedo(true) {}
    bool m_bRedo;
};

class CUndoGroup
{
public:
    bool Accept(LPCTSTR pszName);
    bool Restore(bool bRedo);
    bool CanRestore();
    unsigned int GetMemoryUsage();
    void SetRedo(bool bRedo);
    void Release();
    void AddRestorePoint(CUndoRestorePoint* pPoint);
    const wchar_t* GetName() const { return m_sName; }
    std::vector<CUndoRestorePoint*> m_Points;
    CString m_sName;
};

class CUndoMgr
{
public:
    CUndoMgr();
    ~CUndoMgr();
    bool BeginGroup(const char* pszFile, int nLine);
    bool AcceptGroup(LPCTSTR pszName);
    bool RestoreGroup();
    bool ReleaseGroup();
    bool CancelGroup();
    void AddRestorePoint(CUndoRestorePoint* pPoint);
    unsigned int GetMemoryUsage();
    void ClearRedo();
    void Clear();
    void Trim();
    bool Undo(int nCount);	// (our names)
    bool Redo(int nCount);
    enum { GROUP_OPEN = 1, LIMIT_GROUPS = 2, LIMIT_MEMORY = 4, UNDOING = 8, REDOING = 0x10 };
    typedef std::vector<CUndoGroup*> TGroupList;
    const TGroupList& GetUndoList() const { return m_UndoList; }
    const TGroupList& GetRedoList() const { return m_RedoList; }
    bool IsRestoring() const { return (m_dwFlags & 0x18) != 0; }
    bool IsRecording() const { return (m_dwFlags & GROUP_OPEN) != 0; }
    DWORD m_dwFlags;
    DWORD m_dwGroupRef;
    DWORD m_dwMaxMemory;
    DWORD m_dwMaxGroups;
    TGroupList m_UndoList;
    TGroupList m_RedoList;
    CUndoGroup* m_pCurrentGroup;
};
extern CUndoMgr g_UndoMgr;
#endif
