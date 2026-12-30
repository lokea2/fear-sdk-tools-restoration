//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

#include "bdefs.h"
#include "regiondoc.h"
#include "editpoly.h"
#include "editregion.h"
#include "edit_actions.h"
#include "undowarningdlg.h"
#include "dedit.h"
#include "optionsmisc.h"
#include "ltstlutils.h"
#include <algorithm>


extern BOOL g_bGlobalUndoDisable;


// Called when they do an action.  Setup an edit action which will undo the pre action.
typedef CEditAction* (*PreReverseFn)(CUndoMgr *pMgr, CPreAction *pPreAction);

// Called when they undo an action.  Setup a redo for it.
typedef CEditAction* (*EditReverseFn)(CUndoMgr *pMgr, CEditAction *pAction);

// Actually do an edit action.
typedef void (*ExecuteActionFn)(CUndoMgr *pMgr, CEditAction *pAction);



// ------------------------------------------------------------------ //
// Tables for each function type.
// ------------------------------------------------------------------ //

#define NUM_PREREVERSE_FNS() (sizeof(g_PreReverseFns) / sizeof(g_PreReverseFns[0]))
#define NUM_EDITREVERSE_FNS() (sizeof(g_EditReverseFns) / sizeof(g_EditReverseFns[0]))
#define NUM_EXECUTE_FNS() (sizeof(g_ExecuteFns) / sizeof(g_ExecuteFns[0]))

static struct {
	int m_Type;
	PreReverseFn m_Fn;
} g_PreReverseFns[] =
{
	ACTION_MODIFYNODE, ModifyNode_CreatePreReverse,
	ACTION_ADDEDNODE, AddedNode_CreatePreReverse,
};

static struct {
	int m_Type;
	EditReverseFn m_Fn;
} g_EditReverseFns[] =
{
	EDITACTION_REPLACENODE, ReplaceNode_CreateEditReverse,
};

static struct {
	int m_Type;
	ExecuteActionFn m_Fn;
} g_ExecuteFns[] =
{
	EDITACTION_REPLACENODE, ReplaceNode_Execute,
};


// ------------------------------------------------------------------ //
// Helper functions to find each function type.
// ------------------------------------------------------------------ //

static PreReverseFn FindPreReverseFn(int type)
{
	for(int i=0; i < NUM_PREREVERSE_FNS(); i++)
		if(g_PreReverseFns[i].m_Type == type)
			return g_PreReverseFns[i].m_Fn;

	ASSERT(false);
	return NULL;
}

static EditReverseFn FindEditReverseFn(int type)
{
	for(int i=0; i < NUM_EDITREVERSE_FNS(); i++)
		if(g_EditReverseFns[i].m_Type == type)
			return g_EditReverseFns[i].m_Fn;

	ASSERT(false);
	return NULL;
}

static ExecuteActionFn FindExecuteFn(int type)
{
	for(int i=0; i < NUM_EXECUTE_FNS(); i++)
		if(g_ExecuteFns[i].m_Type == type)
			return g_ExecuteFns[i].m_Fn;

	ASSERT(false);
	return NULL;
}




CUndoMgr::CUndoMgr()
{
	m_nMaxUndos = 0;
	m_nWorldNodeCount = 0;
	m_nNextNodeCountWarning = 1024;
	m_bShowingWarningDialog = false;
	m_bShowNodeCountWarning = GetApp()->GetOptions().GetMiscOptions()->GetShowUndoWarnings();
	m_bAlwaysClearUndo		= false;
	m_bCanAddActions = true;
}


CUndoMgr::~CUndoMgr()
{
	Term();
}


bool CUndoMgr::Init(CRegionDoc *pDoc, uint32 nMaxUndos)
{
	m_nMaxUndos = nMaxUndos;

	ClearActionList(m_Undos);
	ClearActionList(m_Redos);

	m_pDoc = pDoc;
	m_nWorldNodeCount = 0;
	return true;
}


void CUndoMgr::Term()
{
	ClearActionList(m_Undos);
	ClearActionList(m_Redos);

	m_nWorldNodeCount = 0;
}


void CUndoMgr::PreAction(CPreAction *pAction)
{
	PreActionList theList;
	
	theList.push_front(pAction);
	PreActions(&theList, false);
}


void CUndoMgr::PreActions(PreActionList *pList, bool bClearList)
{
	// No undos if they REALLY don't want them.
	if(g_bGlobalUndoDisable)
		return;

	if(m_bCanAddActions)
	{
		ClearActionList(m_Redos);

		// Setup a slot for a new undo action.
		EditActionList *pUndo = SetupNewUndoSlot();

		// Setup its reversal action.
		SetupReversePreActions(pList, pUndo);

		// Count number of World Nodes added
		m_nWorldNodeCount += pUndo->size();

		if (m_nWorldNodeCount >= m_nNextNodeCountWarning)  DoNodeCountWarning();
	}

	if(bClearList)
	{
		std::for_each(pList->begin(), pList->end(), ltstd::delete_object());
		pList->clear();
	}
}





void CUndoMgr::Undo()
{
	if(m_Undos.size() == 0)
	{
		LTERROR("Undo called with empty undo buffer");
		return;
	}

	// It does this stuff here because someone added bad code that caused it do
	// do an undo in SynchronizePropertyLists() when LoadDataIntoRegion was called! 
	m_bCanAddActions = false;

	EditActionList *pUndo = &m_Undos.back();
	m_nWorldNodeCount -= pUndo->size(); // subtract the number of items that are being undone

	// Add a redo.
	m_Redos.push_back(EditActionList());
		
	// Setup its reverse so we can redo it.
	SetupReverseEditActions(pUndo, &m_Redos.back());
		
	// Do the action!
	ExecuteActions(pUndo);

	std::for_each(pUndo->begin(), pUndo->end(), ltstd::delete_object());
	m_Undos.pop_back();

	m_bCanAddActions = true;
}






void CUndoMgr::Redo()
{
	if(m_Redos.size() == 0)
	{
		LTERROR("Redo called with empty redo buffer");
		return;
	}

	m_bCanAddActions = false;

	EditActionList *pRedo = &m_Redos.back();
	m_nWorldNodeCount += pRedo->size(); // add the number of items that are being redone
		
	// Add its reverse so we can undo it.
	SetupReverseEditActions(pRedo, SetupNewUndoSlot());

	// Do the redo.
	ExecuteActions(pRedo);

	std::for_each(pRedo->begin(), pRedo->end(), ltstd::delete_object());
	m_Redos.pop_back();

	m_bCanAddActions = true;
}


EditActionList* CUndoMgr::SetupNewUndoSlot()
{
	if(m_Undos.size() >= m_nMaxUndos)
	{
		EditActionList& Oldest = m_Undos.front();
		m_nWorldNodeCount -= Oldest.size(); // subtract the number of items that are being wiped out

		std::for_each(Oldest.begin(), Oldest.end(), ltstd::delete_object());
		m_Undos.pop_front();
	}

	m_Undos.push_back(EditActionList());
	return &m_Undos.back();
}


void CUndoMgr::SetupReversePreActions(PreActionList *pMain, EditActionList *pReverse)
{
	std::for_each(pReverse->begin(), pReverse->end(), ltstd::delete_object());
	ltstd::reset_vector(*pReverse);
	pReverse->reserve(pMain->size());

	for(PreActionList::reverse_iterator it = pMain->rbegin(); it != pMain->rend(); ++it)
	{
		CPreAction *pAction = *it;
		
		CEditAction *pReverseAction = FindPreReverseFn(pAction->m_ActionType)(this, pAction);
		if(pReverseAction)
		{
			pReverse->push_back(pReverseAction);
		}
	}
}


void CUndoMgr::SetupReverseEditActions(EditActionList *pMain, EditActionList *pReverse)
{
	std::for_each(pReverse->begin(), pReverse->end(), ltstd::delete_object());
	ltstd::reset_vector(*pReverse);
	pReverse->reserve(pMain->size());

	for(EditActionList::reverse_iterator it = pMain->rbegin(); it != pMain->rend(); ++it)
	{
		CEditAction *pAction = *it;
		
		pReverse->push_back(FindEditReverseFn(pAction->m_ActionType)(this, pAction));
	}
}


void CUndoMgr::ExecuteActions(EditActionList *pList)
{
	for(EditActionList::iterator it = pList->begin(); it != pList->end(); ++it)
	{
		CEditAction *pAction = *it;
	
		FindExecuteFn(pAction->m_ActionType)(this, pAction);
	}

	m_pDoc->NotifySelectionChange();
}


void CUndoMgr::ClearActionList(UndoActionList& List)
{
	while(!List.empty())
	{
		std::for_each(List.front().begin(), List.front().end(), ltstd::delete_object());
		List.pop_front();
	}
}


void CUndoMgr::ClearOldestUndos()
{
	while((m_nWorldNodeCount >= m_nNextNodeCountWarning) && !m_Undos.empty())
	{
		m_nWorldNodeCount -= m_Undos.front().size(); // subtract the number of items that are being wiped out

		std::for_each(m_Undos.front().begin(), m_Undos.front().end(), ltstd::delete_object());
		m_Undos.pop_front();
	}
}


void CUndoMgr::DoNodeCountWarning()
{
	if (!m_bShowNodeCountWarning)
	{
		if (m_bAlwaysClearUndo) // remove first item from undo stack since we're over the size limit
		{
			ClearOldestUndos();
		}

		return;
	}


	if(!m_bShowingWarningDialog)
	{
		m_bShowingWarningDialog = true; // necessary for odd thread sync issues

		CUndoWarningDlg Dlg;
		Dlg.m_nWorldNodeCount = m_nWorldNodeCount;

		switch (Dlg.DoModal())
		{
		case IDC_UW_ALWAYS:
			m_bShowNodeCountWarning = false;
			m_bAlwaysClearUndo		= true;

		case IDC_UW_YES:
			ClearOldestUndos();
			break;

		case IDC_UW_NEVER:
			m_bShowNodeCountWarning = false;

		case IDC_UW_NO:
			m_nNextNodeCountWarning += m_nWorldNodeCount; // double the threshhold for the next warning
			break;
		}

		m_bShowingWarningDialog = false;
	}
}
