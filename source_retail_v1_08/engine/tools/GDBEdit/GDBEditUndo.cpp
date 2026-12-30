// The undo steps of categories and records. (Our names.)
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditUndo.h"
#include "GDBEditMgr.h"

CGDBEditUndoRecord::CGDBEditUndoRecord(CGDBEditRecord* pRecord, int nType) : m_nType(nType)
{
	m_pRecord = pRecord;
	m_pRecord->AddRef();
}

bool CGDBEditUndoRecord::RestoreClone(bool bRedo)
{
	theApp.m_GDBEditMgr.DeleteRecord(m_pRecord, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoRecord::RestoreReference(bool bRedo)
{
	if (m_pRecord->m_pParentRecord)
		m_pRecord->m_pParentRecord->RemoveChild(m_pRecord);
	theApp.m_GDBEditMgr.DeleteRecord(m_pRecord, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoRecord::RestoreInsert(bool bRedo)
{
	theApp.m_GDBEditMgr.DeleteRecord(m_pRecord, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoRecord::RestoreDelete(bool bRedo)
{
	theApp.m_GDBEditMgr.RestoreRecord(m_pRecord);
	if (m_pRecord->m_pParentRecord)
		m_pRecord->m_pParentRecord->AddChild(m_pRecord);
	if (bRedo)
		m_nType = UNDO_REFERENCE;
	return true;
}

bool CGDBEditUndoRecord::Restore(bool bRedo)
{
	switch (m_nType)
	{
	case UNDO_CLONE:
		return RestoreClone(bRedo);
	case UNDO_REFERENCE:
		return RestoreReference(bRedo);
	case UNDO_INSERT:
		return RestoreInsert(bRedo);
	case UNDO_DELETE:
		return RestoreDelete(bRedo);
	}
	return false;
}

bool CGDBEditUndoRecord::Redo()
{
	switch (m_nType)
	{
	case UNDO_CLONE:
		return RestoreClone(true);
	case UNDO_REFERENCE:
		return RestoreReference(true);
	case UNDO_INSERT:
		return RestoreInsert(true);
	case UNDO_DELETE:
		return RestoreDelete(true);
	}
	return false;
}

CGDBEditUndoRecordMove::CGDBEditUndoRecordMove(CGDBEditRecord* pRecord, int nType, CGDBEditCategory* pParent) : CGDBEditUndoRecord(pRecord, nType), m_pParent(pParent)
{
	if (m_pParent)
		m_pParent->AddRef();
}

bool CGDBEditUndoRecordMove::Restore(bool bRedo)
{
	if (m_nType != UNDO_MOVE)
		return CGDBEditUndoRecord::Restore(bRedo);
	CGDBEditCategory* pParent = m_pRecord->m_pParent;
	theApp.m_GDBEditMgr.MoveRecord(m_pParent, m_pRecord, false);
	m_pParent->Release();
	m_pParent = NULL;
	if (bRedo)
	{
		m_pParent = pParent;
		m_pParent->AddRef();
	}
	return true;
}

bool CGDBEditUndoRecordMove::Redo()
{
	if (m_nType != UNDO_MOVE)
		return CGDBEditUndoRecord::Redo();
	CGDBEditCategory* pParent = m_pRecord->m_pParent;
	theApp.m_GDBEditMgr.MoveRecord(m_pParent, m_pRecord, false);
	m_pParent->Release();
	m_pParent = pParent;
	m_pParent->AddRef();
	return true;
}

CGDBEditUndoRecordRename::CGDBEditUndoRecordRename(CGDBEditRecord* pRecord, int nType, const wchar_t* szName) : CGDBEditUndoRecord(pRecord, nType)
{
	m_sName = szName;
}

bool CGDBEditUndoRecordRename::RestoreName(bool bRedo)
{
	std::wstring sName(m_pRecord->GetName());
	if (!theApp.m_GDBEditMgr.RenameRecord(m_pRecord, m_sName.c_str()))
		return false;
	if (bRedo)
		m_sName = sName;
	return true;
}

bool CGDBEditUndoRecordRename::Restore(bool bRedo)
{
	if (m_nType != UNDO_RENAME)
		return CGDBEditUndoRecord::Restore(bRedo);
	return RestoreName(bRedo);
}

bool CGDBEditUndoRecordRename::Redo()
{
	if (m_nType != UNDO_RENAME)
		return CGDBEditUndoRecord::Redo();
	return RestoreName(true);
}

CGDBEditUndoCategory::CGDBEditUndoCategory(CGDBEditCategory* pCategory, int nType) : m_nType(nType)
{
	m_pCategory = pCategory;
	m_pCategory->AddRef();
}

bool CGDBEditUndoCategory::RestoreClone(bool bRedo)
{
	theApp.m_GDBEditMgr.DeleteCategory(m_pCategory, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoCategory::RestoreReference(bool bRedo)
{
	theApp.m_GDBEditMgr.DeleteCategory(m_pCategory, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoCategory::RestoreInsert(bool bRedo)
{
	theApp.m_GDBEditMgr.DeleteCategory(m_pCategory, true);
	if (bRedo)
		m_nType = UNDO_DELETE;
	return true;
}

bool CGDBEditUndoCategory::RestoreDelete(bool bRedo)
{
	theApp.m_GDBEditMgr.RestoreCategory(m_pCategory);
	if (bRedo)
		m_nType = UNDO_REFERENCE;
	return true;
}

bool CGDBEditUndoCategory::Restore(bool bRedo)
{
	switch (m_nType)
	{
	case UNDO_CLONE:
		return RestoreClone(bRedo);
	case UNDO_REFERENCE:
		return RestoreReference(bRedo);
	case UNDO_INSERT:
		return RestoreInsert(bRedo);
	case UNDO_DELETE:
		return RestoreDelete(bRedo);
	}
	return false;
}

bool CGDBEditUndoCategory::Redo()
{
	switch (m_nType)
	{
	case UNDO_CLONE:
		return RestoreClone(true);
	case UNDO_REFERENCE:
		return RestoreReference(true);
	case UNDO_INSERT:
		return RestoreInsert(true);
	case UNDO_DELETE:
		return RestoreDelete(true);
	}
	return false;
}

CGDBEditUndoCategoryMove::CGDBEditUndoCategoryMove(CGDBEditCategory* pCategory, int nType, CGDBEditCategory* pParent) : CGDBEditUndoCategory(pCategory, nType), m_pParent(pParent)
{
	if (m_pParent)
		m_pParent->AddRef();
}

bool CGDBEditUndoCategoryMove::Restore(bool bRedo)
{
	if (m_nType != UNDO_MOVE)
		return CGDBEditUndoCategory::Restore(bRedo);
	CGDBEditCategory* pParent = m_pCategory->m_pParent;
	theApp.m_GDBEditMgr.MoveCategory(m_pParent, m_pCategory);
	m_pParent->Release();
	m_pParent = NULL;
	if (bRedo)
	{
		m_pParent = pParent;
		m_pParent->AddRef();
	}
	return true;
}

bool CGDBEditUndoCategoryMove::Redo()
{
	if (m_nType != UNDO_MOVE)
		return CGDBEditUndoCategory::Redo();
	CGDBEditCategory* pParent = m_pCategory->m_pParent;
	theApp.m_GDBEditMgr.MoveCategory(m_pParent, m_pCategory);
	m_pParent->Release();
	m_pParent = pParent;
	m_pParent->AddRef();
	return true;
}

CGDBEditUndoCategoryRename::CGDBEditUndoCategoryRename(CGDBEditCategory* pCategory, int nType, const wchar_t* szName) : CGDBEditUndoCategory(pCategory, nType)
{
	m_sName = szName;
}

bool CGDBEditUndoCategoryRename::RestoreName(bool bRedo)
{
	std::wstring sName(m_pCategory->GetName());
	theApp.m_GDBEditMgr.RenameCategory(m_pCategory, m_sName.c_str());
	if (bRedo)
		m_sName = sName;
	return true;
}

bool CGDBEditUndoCategoryRename::Restore(bool bRedo)
{
	if (m_nType != UNDO_RENAME)
		return CGDBEditUndoCategory::Restore(bRedo);
	return RestoreName(bRedo);
}

bool CGDBEditUndoCategoryRename::Redo()
{
	if (m_nType != UNDO_RENAME)
		return CGDBEditUndoCategory::Redo();
	return RestoreName(true);
}

