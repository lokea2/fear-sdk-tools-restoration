#include "PackerFactory.h"
#include "PCWorldPacker.h"

IWorldPacker* CPackerFactory::Create(const char* pszPlatform)
{
	if(LTStrICmp(pszPlatform, "PC") == 0)
		return new CPCWorldPacker;

	return NULL;
}
