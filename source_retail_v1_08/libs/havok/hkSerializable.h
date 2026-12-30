/* HKSERIALIZABLE.H: the reference-counted object base and hkSerializable, whose name
   virtuals go through the object name registry. */

#ifndef HKSERIALIZABLE_H
#define HKSERIALIZABLE_H

#include "hkbasedefs.h"
#include "globals.h"
#include "hkReferencedObject.h"

class hkClass;
extern hkClass hkSerializableClass;

struct hkSerializable : hkReferencedObject
{

	hkSerializable() {}
	hkSerializable(unsigned short references) { m_referenceCount = references; }

	HK_FORCE_INLINE virtual ~hkSerializable()
	{
		if (m_memSizeAndFlags & 0x8000)
		{
			m_memSizeAndFlags &= 0x7fff;
			setName(0);
		}
	}

	virtual unsigned int getName(char *buffer, unsigned int size);
	virtual void setName(char const *name);
	virtual void *getClass() { return &hkSerializableClass; }
	virtual void reserved(hkUint32 unused) {}
};

#endif
