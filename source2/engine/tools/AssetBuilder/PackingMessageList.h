// The messages that came while a file was packed. (Class and file names are the authors' own.)
#ifndef __PACKINGMESSAGELIST_H__
#define __PACKINGMESSAGELIST_H__

#include "PackingInterface.h"

class CPackingMessageList
{
public:
	CPackingMessageList();
	~CPackingMessageList();

	void				FreeMessages();
	bool				AddMessage(EMessageSeverity eSeverity, const char* pszMessage);

	uint32				GetNumMessages() const	{ return (uint32)m_MessageList.size(); }
	const char*			GetMessage(uint32 nIndex) const;
	EMessageSeverity	GetMessageSeverity(uint32 nIndex) const;

private:
	struct SMessage
	{
		EMessageSeverity	m_eSeverity;
		std::string			m_sMessage;
	};
	typedef std::vector<SMessage*> TMessageList;

	TMessageList	m_MessageList;
};

#endif
