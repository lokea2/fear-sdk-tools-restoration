// Compare record. See GDBEditRecordCompare.h about the names.
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditRecordCompare.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditDoc.h"
#include "GDBEditMgr.h"
#include "UndoMgr.h"
#include "ltstrutils.h"

CGDBEditRecordCompare::CGDBEditRecordCompare()
{
	m_nChanging = 0;
	m_nLocked = 0;
	m_dwFlags |= FLAG_COMPARE;
}

CGDBEditRecordCompare::~CGDBEditRecordCompare()
{
	Term();
}

CGDBEditRecordCompare* CGDBEditRecordCompare::Create(CGDBEditSchema* pSchema, CGDBEditCategory* pParent, const TRecordList& RecordList)
{
#line 50
	LTASSERT(pSchema, "CGDBEditRecordCompare::Create");
	LTASSERT(pParent, "CGDBEditRecordCompare::Create");
	LTASSERT(!RecordList.empty(), "CGDBEditRecordCompare::Create");
	if (!pSchema || !pParent || RecordList.empty())
		return NULL;

	CGDBEditRecordCompare* pRecord = new CGDBEditRecordCompare;
	++pRecord->m_nLocked;
	pRecord->m_pSchema = pSchema;
	*(CGDBEditRecord*)pRecord = *RecordList[0];
	if (pRecord->m_pParent)
		pRecord->m_pParent->Release();
	pRecord->m_pParent = pParent;
	pParent->AddRecord(pRecord);
	pParent->AddRef();

	CString sText;
	sText.Format(L"Compare - %s", pSchema->GetName());
	pRecord->m_dwFlags |= FLAG_VIRTUAL;
	std::wstring sName(sText);
	theApp.m_GDBEditMgr.GetUniqueRecordName(pParent, sName, NULL);
	pRecord->SetName(sName.c_str());
	for (uint32 i = 0; i < RecordList.size(); ++i)
	{
		pRecord->m_RecordList.push_back(RecordList[i]);
		RecordList[i]->AddRef();
		RecordList[i]->AddNotify(OnRecordNotify, pRecord);
	}
	pRecord->UpdateValues();
	--pRecord->m_nLocked;
	return pRecord;
}

void CGDBEditRecordCompare::Term()
{
	for (uint32 i = 0; i < m_RecordList.size(); ++i)
	{
		m_RecordList[i]->RemoveNotify(OnRecordNotify, this);
		m_RecordList[i]->Release();
	}
	m_RecordList.resize(0);
}

void CGDBEditRecordCompare::UpdateValues()
{
	std::wstring sValue;
	std::wstring sOther;
	++m_nLocked;
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		for (uint32 j = 0; j < m_aAttributes[i]->GetValueArray().GetValueList().size(); ++j)
		{
			sValue = m_RecordList[0]->m_aAttributes[i]->GetValue(j);
			uint32 k;
			for (k = 1; k < m_RecordList.size(); ++k)
			{
				sOther = m_RecordList[k]->m_aAttributes[i]->GetValue(j);
				if (!LTStrIEquals(sValue.c_str(), sOther.c_str()))
					break;
			}
			if (k != m_RecordList.size())
				m_aAttributes[i]->SetValue(j, L"");
			else
				m_aAttributes[i]->SetValue(j, m_RecordList[0]->m_aAttributes[i]->GetValue(j));
		}
	}
	--m_nLocked;
}

int CGDBEditRecordCompare::OnRecordNotify(uint32 nMsg, CGDBEditAttrib* pAttrib, void* pUser)
{
	CGDBEditRecordCompare* pRecord = (CGDBEditRecordCompare*)pUser;
	switch (nMsg)
	{
	case 0:
		if (pRecord->m_nChanging <= 0)
		{
			pRecord->UpdateValues();
			if (pRecord->m_pDocument)
				pRecord->m_pDocument->UpdateAllViews(NULL, 4);
		}
		break;
	}
	return 0;
}

int CGDBEditRecordCompare::OnAttributeChange(CGDBEditAttrib* pAttrib, uint32 nValue)
{
	if (m_nLocked > 0 || g_UndoMgr.IsRestoring())
		return CGDBEditRecord::OnAttributeChange(pAttrib, nValue);
	++m_nChanging;
	int idxAttrib = FindAttribute(pAttrib);
	if (idxAttrib != -1)
	{
		std::wstring sValue(pAttrib->GetValue(nValue));
		for (uint32 i = 0; i < m_RecordList.size(); ++i)
		{
#line 193
			LTASSERT((uint32)idxAttrib < m_RecordList[i]->GetAttributeList().size(), "CGDBEditRecordCompare::OnAttributeChange");
			m_RecordList[i]->GetAttributeList()[idxAttrib]->SetValue(nValue, sValue.c_str());
			if (m_RecordList[i]->m_pDocument)
				m_RecordList[i]->m_pDocument->UpdateAllViews(NULL, 4);
		}
	}
	--m_nChanging;
	return CGDBEditRecord::OnAttributeChange(pAttrib, nValue);
}
