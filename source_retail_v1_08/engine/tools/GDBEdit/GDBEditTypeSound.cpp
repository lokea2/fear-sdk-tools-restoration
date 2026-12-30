#include "stdafx.h"
#include "GDBEditTypeSound.h"
#include "GDBEditTypeSoundView.h"
#include "GDBEditTypeFileFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "ltstrutils.h"
#include <mmsystem.h>

const GUID CGDBEditTypeSound::s_TypeID = { 0x670da725, 0xe113, 0x423c, { 0xb9, 0xbf, 0x52, 0x2a, 0x66, 0x73, 0xa4, 0x42 } };
static SGDBEditTypeRegister s_RegisterSound(L"Sound", CGDBEditTypeSound::Create);

CGDBEditTypeSound::~CGDBEditTypeSound()
{
}

bool CGDBEditTypeSound::Execute(const wchar_t* szFile)
{
	if (!szFile || !*szFile)
		return false;
	return ::PlaySound(szFile, NULL, SND_FILENAME | SND_ASYNC) == TRUE;
}

CGDBEditType* CGDBEditTypeSound::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeSound* pType = new CGDBEditTypeSound;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeSound::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeSound* pType = new CGDBEditTypeSound;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

IGDBEditTypeView* CGDBEditTypeSound::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeSoundView* pView = new CGDBEditTypeSoundView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeSound::GetTypeID() const { return s_TypeID; }
const wchar_t* CGDBEditTypeSound::GetDisplayTypeName() const { return L"Sound"; }
const wchar_t* CGDBEditTypeSound::GetClassTypeName() const { return L"Sound"; }
