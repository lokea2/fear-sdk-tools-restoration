//------------------------------------------------------------------
//
//   FILE	  : NotifyCtrls.h
//
//   PURPOSE  : Edit and combo boxes that tell their owner about a new value
//
//   The names in this file are ours.
//
//------------------------------------------------------------------

#ifndef __NOTIFYCTRLS_H__
#define __NOTIFYCTRLS_H__

#include "ChangeCallback.h"

class CNotifyComboBox : public CComboBox
{
	public :

		CNotifyComboBox();
		virtual ~CNotifyComboBox();

		SChangeCallback				m_Callback;

	protected :

		afx_msg void OnSelChange();

		DECLARE_MESSAGE_MAP()
};

class CNotifyEdit : public CEdit
{
	public :

		CNotifyEdit();
		virtual ~CNotifyEdit();

		SChangeCallback				m_Callback;

	protected :

		afx_msg void OnChange();

		DECLARE_MESSAGE_MAP()
};

#endif // __NOTIFYCTRLS_H__
