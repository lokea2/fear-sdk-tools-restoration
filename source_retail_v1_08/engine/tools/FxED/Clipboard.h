//------------------------------------------------------------------
//
//   MODULE  : CLIPBOARD.H
//
//   PURPOSE : What was copied last: a key, a property set or a property
//
//   The names of this file, of the class and of its members are ours.
//
//------------------------------------------------------------------

#ifndef __CLIPBOARD_H__
#define __CLIPBOARD_H__

// Includes....

#include "Key.h"

class CClipboard
{
	public :

		// Constructor

		CClipboard();

		// Destructor

		~CClipboard();

		// Member Functions

		bool						SetKey(const CKey *pKey);
		bool						SetPropertySet(const CEffectPropertySet *pPropertySet);
		void						SetProperty(const CEffectProperty *pProperty);

		// Accessors

		CKey*						GetKey();
		CEffectPropertySet*			GetPropertySet();
		CEffectProperty*			GetProperty();

	private :

		// Member Variables

		CKey					   *m_pKey;
		CEffectPropertySet		   *m_pPropertySet;
		CEffectProperty			   *m_pProperty;
};

#endif
