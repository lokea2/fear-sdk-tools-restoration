//------------------------------------------------------------------
//
//   FILE	  : ChangeCallback.h
//
//   PURPOSE  : Tells the owner of a control that its value was changed
//
//   The names in this file are ours. The exe only shows that the buttons share such a member and
//   that it has a constructor of its own.
//
//------------------------------------------------------------------

#ifndef __CHANGECALLBACK_H__
#define __CHANGECALLBACK_H__

typedef void (*TChangeCallbackFn)(void* pUserData);

struct SChangeCallback
{
	SChangeCallback() :
		m_bUpdating(FALSE),
		m_pfnChanged(NULL),
		m_pUserData(NULL)
	{
	}

	void Call()
	{
		if (!m_bUpdating && m_pfnChanged)
			m_pfnChanged(m_pUserData);
	}

	// Set while the program itself changes the control

	BOOL				m_bUpdating;
	TChangeCallbackFn	m_pfnChanged;
	void*				m_pUserData;
};

#endif // __CHANGECALLBACK_H__
