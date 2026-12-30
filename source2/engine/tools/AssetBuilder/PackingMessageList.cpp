#include "stdafx.h"
#include "PackingMessageList.h"

CPackingMessageList::CPackingMessageList()
{
}

CPackingMessageList::~CPackingMessageList()
{
	FreeMessages();
}

void CPackingMessageList::FreeMessages()
{
	for(TMessageList::iterator it = m_MessageList.begin(); it != m_MessageList.end(); it++)
		delete *it;
	m_MessageList.clear();
}

bool CPackingMessageList::AddMessage(EMessageSeverity eSeverity, const char* pszMessage)
{
	SMessage* pMessage = new SMessage;
	if(!pMessage)
		return false;

	pMessage->m_eSeverity = eSeverity;
	pMessage->m_sMessage = pszMessage;
	m_MessageList.push_back(pMessage);
	return true;
}

const char* CPackingMessageList::GetMessage(uint32 nIndex) const
{
#line 45
	LTASSERT(nIndex < m_MessageList.size(), "Error: Invalid message index");
	return m_MessageList[nIndex]->m_sMessage.c_str();
}

EMessageSeverity CPackingMessageList::GetMessageSeverity(uint32 nIndex) const
{
	LTASSERT(nIndex < m_MessageList.size(), "Error: Invalid message index");
	return m_MessageList[nIndex]->m_eSeverity;
}
