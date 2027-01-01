// The manager of the database: attributes that change or end with a build of the game.
// (The assert texts give the names of the functions, idxToCopy, pSchemaToFix and pAttribDataToCopy.) See GDBEditMgr.h about the others.
#include "stdafx.h"
#include "GDBEditTypeStructData.h"
#include "GDBEdit.h"
#include "GDBEditMgr.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditRecord.h"
#include "GDBEditType.h"
#include "BaseFrame.h"
#include "ltstrutils.h"

// The attributes of one name stand together, the newest build first
bool CGDBEditMgr::ComputeDeferAttributeLocation(CGDBEditRecord* pRecord, const wchar_t* szName, uint32 nBuild, uint32* piDeferIndex)
{
#line 487
	LTASSERT(piDeferIndex, "CGDBEditMgr::ComputeDeferAttributeLocation");
	if (!piDeferIndex)
		return false;
	uint32 i;
	for (i = 0; i < pRecord->m_aAttributes.size(); ++i)
	{
		if (LTStrIEquals(pRecord->m_aAttributes[i]->GetName(), szName))
			break;
	}
	for (; i < pRecord->m_aAttributes.size(); ++i)
	{
		if (!LTStrIEquals(pRecord->m_aAttributes[i]->GetName(), szName))
		{
			*piDeferIndex = i;
			return true;
		}
		if (nBuild > (uint32)pRecord->m_aAttributes[i]->m_nBuild)
		{
			*piDeferIndex = i;
			return true;
		}
	}
	return false;
}

bool CGDBEditMgr::UpdateAttributeBuild_Schema(CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild, int nDeleted, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditAttrib** ppUnused)
{
	if (pSchema == pSchemaToFix)
	{
		CGDBEditRecord* pTemplate = pSchemaToFix->m_pTemplateRecord;
		if (!pTemplate)
			return false;
		CGDBEditType* pTemplateAttrib = NULL;
		for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
		{
			if (LTStrIEquals(pTemplate->m_aAttributes[i]->GetName(), pAttrib->GetName()) && pTemplate->m_aAttributes[i]->m_nBuild == nOldBuild)
			{
				pTemplateAttrib = pTemplate->m_aAttributes[i];
				break;
			}
		}
		if (!pTemplateAttrib)
			return false;
		for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
		{
			if (LTStrIEquals(pTemplate->m_aAttributes[i]->GetName(), pAttrib->GetName()) && pTemplate->m_aAttributes[i]->m_nBuild == nNewBuild && pTemplate->m_aAttributes[i] != pTemplateAttrib)
				return false;
		}
		int idxToModify = pTemplate->FindAttribute(pTemplateAttrib);
		pTemplateAttrib->m_nBuild = nNewBuild;
		bool bCheckedOut = theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pSchemaToFix);
		if (!bCheckedOut)
		{
			CString sText;
			sText.Format(L"Failed to check the schema '%s' for edit.  Deletion of this attribute has been aborted.", pSchemaToFix->GetName());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Deferred Delete Aborted", MB_ICONERROR);
			return false;
		}
#line 637
		LTASSERT((int32)pSchemaToFix->GetAttribDataList().size() > idxToModify, "CGDBEditMgr::DeferDeleteAttribute - pSchemaToFix->GetAttribDataList()[iIndex]");
		CGDBEditSchemaAttribData* pAttribDataToModify = pSchemaToFix->GetAttribDataList()[idxToModify];
#line 640
		LTASSERT(pAttribDataToModify, "CGDBEditMgr::DeferDeleteAttribute - pSchemaToFix->GetAttribDataList()[idxToCopy]");
		if (nDeleted > 0)
			pAttribDataToModify->m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
		else if (nDeleted == 0)
			pAttribDataToModify->m_dwFlags &= ~SCHEMA_ATTRIB_DEFERRED;
		pAttribDataToModify->m_nBuild = nNewBuild;
		pSchemaToFix->m_dwFlags |= CGDBEditSchema::FLAG_MODIFIED;
	}
	ChangeAttributeBuild(pSchemaToFix, pAttrib, nOldBuild, nNewBuild);
	return true;
}

bool CGDBEditMgr::DeleteDeferredAttribute(CGDBEditSchema* pSchema, uint32 nAttrib)
{
#line 365
	LTASSERT(pSchema, "CGDBEditMgr::DeleteDeferredAttribute");
	if (!pSchema)
		return false;
	CGDBEditRecord* pSchemaTemplate = pSchema->m_pTemplateRecord;
	if (nAttrib >= pSchemaTemplate->m_aAttributes.size())
		return false;
	if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pSchema))
	{
		CString sText;
		const wchar_t* szSchema = pSchema->GetName();
		sText.Format(L"Failed to check the schema '%s' for edit.  Deletion of this attribute has been aborted.", szSchema);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Delete Aborted", MB_ICONERROR);
		return false;
	}
	int nBuild = pSchema->m_aAttribData[nAttrib]->m_nBuild;
	std::wstring sName(pSchema->m_aAttribData[nAttrib]->GetName());
	pSchema->m_aAttribData[nAttrib]->Release();
	pSchema->m_aAttribData.erase(pSchema->m_aAttribData.begin() + nAttrib);
	pSchema->m_dwFlags |= CGDBEditSchema::FLAG_MODIFIED;
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (!m_aSchemas[i]->IsDerivedFrom(pSchema))
			continue;
		CGDBEditSchema* pChildSchema = m_aSchemas[i];
		CGDBEditRecord* pTemplate = pChildSchema->m_pTemplateRecord;
		uint32 j;
		for (j = 0; j < pTemplate->m_aAttributes.size(); ++j)
		{
			if (LTStrIEquals(pTemplate->m_aAttributes[j]->GetName(), sName.c_str()) && pTemplate->m_aAttributes[j]->m_nBuild == nBuild)
				break;
		}
		if (j != pTemplate->m_aAttributes.size())
		{
			CGDBEditType* pAttrib = pTemplate->m_aAttributes[j];
			if (pAttrib)
				pAttrib->AddRef();
			pTemplate->m_aAttributes[j]->Release();
			pTemplate->m_aAttributes.erase(pTemplate->m_aAttributes.begin() + j);
			UpdateSchemaRecords(pChildSchema, true);
			Notify(GDBEDIT_NOTIFY_ATTRIB_DELETED, pAttrib);
			if (pAttrib)
				pAttrib->Release();
		}
	}
	return true;
}

bool CGDBEditMgr::UpdateAttributeBuild(CGDBEditAttrib* pAttrib, int nNewBuild, int nDeleted)
{
#line 520
	LTASSERT(pAttrib, "CGDBEditMgr::UpdateAttribute");
	if (!pAttrib)
		return false;
	if (!pAttrib->m_pParentRecord || !pAttrib->m_pParentRecord->m_pParent)
		return false;
	CGDBEditSchema* pSchema = pAttrib->m_pParentRecord->m_pParent->GetSchema();
	if (!pSchema)
		return false;
	while (pSchema)
	{
		uint32 i;
		for (i = 0; i < pSchema->m_aAttribData.size(); ++i)
		{
			if (LTStrIEquals(pSchema->m_aAttribData[i]->GetName(), pAttrib->GetName()) && pAttrib->m_nBuild == pSchema->m_aAttribData[i]->m_nBuild)
				break;
		}
		if (i != pSchema->m_aAttribData.size())
			break;
		pSchema = pSchema->m_pParent;
	}
	if (!pSchema)
		return false;
	int nOldBuild = pAttrib->m_nBuild;
	CGDBEditAttrib* pUnused;
	if (!UpdateAttributeBuild_Schema(pAttrib, nOldBuild, nNewBuild, nDeleted, pSchema, pSchema, &pUnused))
		return false;
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (m_aSchemas[i] != pSchema && m_aSchemas[i]->IsDerivedFrom(pSchema))
			UpdateAttributeBuild_Schema(pAttrib, nOldBuild, nNewBuild, nDeleted, pSchema, m_aSchemas[i], &pUnused);
	}
	return true;
}

bool CGDBEditMgr::DeferDeprecateAttribute_Schema(CGDBEditAttrib* pAttrib, int nBuild, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditSchemaAttribData** ppAttribDataToCreate)
{
	CGDBEditRecord* pTemplate = pSchemaToFix->m_pTemplateRecord;
	if (!pTemplate)
		return false;
	for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
	{
		if (LTStrIEquals(pTemplate->m_aAttributes[i]->GetName(), pAttrib->GetName()) && pTemplate->m_aAttributes[i]->m_nBuild == nBuild)
		{
			pSchemaToFix->m_aAttribData[i]->m_dwFlags &= ~SCHEMA_ATTRIB_DEFERRED;
			return true;
		}
	}
	uint32 nDeferIndex;
	if (!ComputeDeferAttributeLocation(pTemplate, pAttrib->GetName(), nBuild, &nDeferIndex))
		return false;
	CGDBEditType* pTemplateAttrib = NULL;
	for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
	{
		if (pTemplate->m_aAttributes[i]->IsSame(pAttrib))
		{
			pTemplateAttrib = pTemplate->m_aAttributes[i];
			break;
		}
	}
	if (!pTemplateAttrib)
		return false;
	int idxToCopy = pTemplate->FindAttribute(pTemplateAttrib);
	CGDBEditRecord* pRecord = pTemplateAttrib->m_pParentRecord;
	CGDBEditType* pNewAttrib = pTemplateAttrib->Clone(pRecord);
	if (!pNewAttrib)
		return false;
	pNewAttrib->m_nBuild = nBuild;
	pTemplate->m_aAttributes.insert(pTemplate->m_aAttributes.begin() + nDeferIndex, pNewAttrib);
	if (pSchema == pSchemaToFix)
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pSchemaToFix))
		{
			CString sText;
			sText.Format(L"Failed to check the schema '%s' for edit.  Deletion of this attribute has been aborted.", pSchemaToFix->GetName());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Deferred Delete Aborted", MB_ICONERROR);
			return false;
		}
#line 164
		LTASSERT((int32)pSchemaToFix->GetAttribDataList().size() > idxToCopy, "CGDBEditMgr::DeferDeprecateAttribute - pSchema->GetAttribDataList()[iIndex]");
		CGDBEditSchemaAttribData* pAttribDataToCopy = pSchemaToFix->GetAttribDataList()[idxToCopy];
#line 167
		LTASSERT(pAttribDataToCopy, "CGDBEditMgr::DeferDeprecateAttribute - pSchema->GetAttribDataList()[idxToCopy]");
		*ppAttribDataToCreate = pAttribDataToCopy->Clone();
		if (!*ppAttribDataToCreate)
		{
#line 173
			LTASSERT(*ppAttribDataToCreate, "CGDBEditMgr::DeferDeprecateAttribute - pAttribDataToCopy->Clone() failed");
			return false;
		}
		(*ppAttribDataToCreate)->m_dwFlags &= ~SCHEMA_ATTRIB_DEFERRED;
		(*ppAttribDataToCreate)->m_nBuild = nBuild;
		pSchemaToFix->m_aAttribData.insert(pSchemaToFix->m_aAttribData.begin() + nDeferIndex, *ppAttribDataToCreate);
		pSchemaToFix->m_dwFlags |= CGDBEditSchema::FLAG_MODIFIED;
	}
	pNewAttrib->SetSchemaData(*ppAttribDataToCreate);
	UpdateSchemaRecords(pSchemaToFix, false);
	Notify(GDBEDIT_NOTIFY_ATTRIB_DEPRECATED, pTemplateAttrib);
	return true;
}

bool CGDBEditMgr::DeferDeleteAttribute_Schema(CGDBEditAttrib* pAttrib, int nBuild, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditSchemaAttribData** ppAttribDataToCreate)
{
	CGDBEditRecord* pTemplate = pSchemaToFix->m_pTemplateRecord;
	if (!pTemplate)
		return false;
	for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
	{
		if (LTStrIEquals(pTemplate->m_aAttributes[i]->GetName(), pAttrib->GetName()) && pTemplate->m_aAttributes[i]->m_nBuild == nBuild)
		{
			pSchemaToFix->m_aAttribData[i]->m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
			return true;
		}
	}
	uint32 nDeferIndex;
	if (!ComputeDeferAttributeLocation(pTemplate, pAttrib->GetName(), nBuild, &nDeferIndex))
		return false;
	CGDBEditType* pTemplateAttrib = NULL;
	for (uint32 i = 0; i < pTemplate->m_aAttributes.size(); ++i)
	{
		if (pTemplate->m_aAttributes[i]->IsSame(pAttrib))
		{
			pTemplateAttrib = pTemplate->m_aAttributes[i];
			break;
		}
	}
	if (!pTemplateAttrib)
		return false;
	int idxToCopy = pTemplate->FindAttribute(pTemplateAttrib);
	CGDBEditRecord* pRecord = pTemplateAttrib->m_pParentRecord;
	CGDBEditType* pNewAttrib = pTemplateAttrib->Clone(pRecord);
	if (!pNewAttrib)
		return false;
	pNewAttrib->m_nBuild = nBuild;
	pTemplate->m_aAttributes.insert(pTemplate->m_aAttributes.begin() + nDeferIndex, pNewAttrib);
	if (pSchema == pSchemaToFix)
	{
		if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(pSchemaToFix))
		{
			CString sText;
			sText.Format(L"Failed to check the schema '%s' for edit.  Deletion of this attribute has been aborted.", pSchemaToFix->GetName());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Deferred Delete Aborted", MB_ICONERROR);
			return false;
		}
#line 331
		LTASSERT((int32)pSchemaToFix->GetAttribDataList().size() > idxToCopy, "CGDBEditMgr::DeferDeleteAttribute - pSchemaToFix->GetAttribDataList()[iIndex]");
		CGDBEditSchemaAttribData* pAttribDataToCopy = pSchemaToFix->GetAttribDataList()[idxToCopy];
#line 334
		LTASSERT(pAttribDataToCopy, "CGDBEditMgr::DeferDeleteAttribute - pSchemaToFix->GetAttribDataList()[idxToCopy]");
		*ppAttribDataToCreate = pAttribDataToCopy->Clone();
		(*ppAttribDataToCreate)->m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
		(*ppAttribDataToCreate)->m_nBuild = nBuild;
		pSchemaToFix->m_aAttribData.insert(pSchemaToFix->m_aAttribData.begin() + nDeferIndex, *ppAttribDataToCreate);
		pSchemaToFix->m_dwFlags |= CGDBEditSchema::FLAG_MODIFIED;
	}
	pNewAttrib->SetSchemaData(*ppAttribDataToCreate);
	UpdateSchemaRecords(pSchemaToFix, false);
	Notify(GDBEDIT_NOTIFY_ATTRIB_DELETED, pTemplateAttrib);
	return true;
}

bool CGDBEditMgr::DeferDeprecateAttribute(CGDBEditAttrib* pAttrib, int nBuild)
{
#line 34
	LTASSERT(pAttrib, "CGDBEditMgr::DeferDeprecateAttribute");
	if (!pAttrib)
		return false;
	CGDBEditAttrib* pParentAttrib = pAttrib->m_pParentAttrib;
	if (pParentAttrib)
		return pParentAttrib->DeferDeprecateAttribute(pAttrib, nBuild);
	CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
	if (!pRecord)
		return false;
	CGDBEditCategory* pCategory = pRecord->m_pParent;
	if (!pCategory)
		return false;
	CGDBEditSchema* pSchema = pCategory->GetSchema();
	if (!pSchema)
		return false;
	while (pSchema)
	{
		uint32 i;
		for (i = 0; i < pSchema->GetAttribDataList().size(); ++i)
		{
			if (LTStrICmp((pSchema->GetAttribDataList()[i]->GetName()), pAttrib->GetName()) == 0 && pAttrib->m_nBuild == pSchema->GetAttribDataList()[i]->m_nBuild)
				break;
		}
		if (i != pSchema->GetAttribDataList().size())
			break;
		pSchema = pSchema->m_pParent;
	}
	if (!pSchema)
		return false;
	CGDBEditSchemaAttribData* pAttribDataToCreate = NULL;
	if (!DeferDeprecateAttribute_Schema(pAttrib, nBuild, pSchema, pSchema, &pAttribDataToCreate))
		return false;
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (m_aSchemas[i] != pSchema && m_aSchemas[i]->IsDerivedFrom(pSchema))
			DeferDeprecateAttribute_Schema(pAttrib, nBuild, pSchema, m_aSchemas[i], &pAttribDataToCreate);
	}
	return true;
}

bool CGDBEditMgr::DeferDeleteAttribute(CGDBEditAttrib* pAttrib, int nBuild)
{
#line 201
	LTASSERT(pAttrib, "CGDBEditMgr::DeferDeleteAttribute");
	if (!pAttrib)
		return false;
	CGDBEditAttrib* pParentAttrib = pAttrib->m_pParentAttrib;
	if (pParentAttrib)
		return pParentAttrib->DeferDeleteAttribute(pAttrib, nBuild);
	CGDBEditRecord* pRecord = pAttrib->m_pParentRecord;
	if (!pRecord)
		return false;
	CGDBEditCategory* pCategory = pRecord->m_pParent;
	if (!pCategory)
		return false;
	CGDBEditSchema* pSchema = pCategory->GetSchema();
	if (!pSchema)
		return false;
	while (pSchema)
	{
		uint32 i;
		for (i = 0; i < pSchema->GetAttribDataList().size(); ++i)
		{
			if (LTStrICmp((pSchema->GetAttribDataList()[i]->GetName()), pAttrib->GetName()) == 0 && pAttrib->m_nBuild == pSchema->GetAttribDataList()[i]->m_nBuild)
				break;
		}
		if (i != pSchema->GetAttribDataList().size())
			break;
		pSchema = pSchema->m_pParent;
	}
	if (!pSchema)
		return false;
	CGDBEditSchemaAttribData* pAttribDataToCreate = NULL;
	if (!DeferDeleteAttribute_Schema(pAttrib, nBuild, pSchema, pSchema, &pAttribDataToCreate))
		return false;
	for (uint32 i = 0; i < m_aSchemas.size(); ++i)
	{
		if (m_aSchemas[i] != pSchema && m_aSchemas[i]->IsDerivedFrom(pSchema))
			DeferDeleteAttribute_Schema(pAttrib, nBuild, pSchema, m_aSchemas[i], &pAttribDataToCreate);
	}
	return true;
}

bool CGDBEditMgr::DeleteDeferredAttribute(CGDBEditTypeStructData* pStructData, uint32 nAttrib)
{
#line 444
	LTASSERT(pStructData, "CGDBEditMgr::DeleteDeferredAttribute");
	if (!pStructData)
		return false;
	CGDBEditStructFile* pStructFile = pStructData->m_pStructFile;
	if (!pStructFile)
		return false;
	if (nAttrib >= pStructFile->m_aAttributes.size())
		return false;
	std::wstring sFile;
	CGDBEditSourceControlFile* pFile = pStructFile;
	pFile->GetFileName(sFile);
	bool bFailed = !theApp.m_GDBEditMgr.GetSourceControl().CheckOut(sFile.c_str());
	if (bFailed)
	{
		CString sText;
		sText.Format(L"Failed to check the following struct.  Deletion of this attribute has been aborted.\n\n%s", sFile.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Delete Aborted", MB_ICONERROR);
		return false;
	}
	std::wstring sName(pStructFile->m_aAttributes[nAttrib]->m_pAttribData->GetName());
	pStructFile->m_aAttributes[nAttrib]->Release();
	pStructFile->m_aAttributes.erase(pStructFile->m_aAttributes.begin() + nAttrib);
	pStructFile->m_aAttribData[nAttrib]->Release();
	pStructFile->m_aAttribData.erase(pStructFile->m_aAttribData.begin() + nAttrib);
	pFile->SetModified(true);
	pStructFile->SynchronizeStructs();
	return true;
}
