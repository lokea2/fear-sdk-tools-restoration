#ifndef HKSINGLETON_H
#define HKSINGLETON_H
// Havok (third-party physics library): the services hkBaseSystemInit creates. Each service's own file holds its record:
// the create function, the next record (0 until linked) and the global the created object is stored in.
#include "hkReferencedObject.h"

typedef hkReferencedObject *(__cdecl *hkSingletonCreateFunc)();

struct hkSingletonInitNode
{
	hkSingletonCreateFunc m_createFunc;
	hkSingletonInitNode *m_next;
	hkReferencedObject **m_value;
};

extern hkSingletonInitNode *hkSingletonInitList;

// Links one record at startup; the record itself stays plain data.
struct hkSingletonRegistrar
{
	hkSingletonRegistrar(hkSingletonInitNode *entry)
	{
		entry->m_next = hkSingletonInitList;
		hkSingletonInitList = entry;
	}
};

#endif
