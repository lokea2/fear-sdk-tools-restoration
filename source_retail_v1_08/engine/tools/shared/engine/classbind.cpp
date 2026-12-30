#include <stddef.h>
#include "bdefs.h"
#include "classbind.h"
#include "ltstrutils.h"

struct ClassBindModule
{
	ClassBindModule()
		: m_hModule(NULL), m_pClassDefs(NULL), m_nClassDefs(0),
		  m_pCommandDefs(NULL), m_nCommandDefs(0), m_pCommandClassDefs(NULL),
		  m_nCommandClassDefs(0)
	{
	}

	HMODULE				m_hModule;
	ClassDef**			m_pClassDefs;
	int					m_nClassDefs;
	ICommandDef*		m_pCommandDefs;
	uint32				m_nCommandDefs;
	ICommandClassDef*	m_pCommandClassDefs;
	uint32				m_nCommandClassDefs;
};

typedef ClassDef** (*ObjectDLLSetupFn)(int*, ILTServer*, int*);
typedef bool (*ClassModuleSetupFn)(const char*);
typedef void (*ClassModuleTeardownFn)();

// Each of these fills in the definitions if there is a place for them, and the number of them if there is a place for that
typedef void (*DEditGetCommandDefsFn)(ICommandDef* pDefs, uint32* pnNumDefs);
typedef void (*DEditGetCommandClassDefsFn)(ICommandClassDef* pDefs, uint32* pnNumDefs);
typedef void (*DEditGetClassMessageDefsFn)(const char* pszClassName, ICommandMessageDef* pDefs, uint32* pnNumDefs);

int cb_LoadModule(const char* pszModule, HCLASSMODULE* phModule, int* pVersion,
                  const char* pszSetup, const char* pszProjectDir)
{
	HMODULE hLibrary = LoadLibraryA(pszModule);
	if (!hLibrary)
		return CB_CANTFINDMODULE;

	const FARPROC pObjectDLLSetup = GetProcAddress(hLibrary, "ObjectDLLSetup");
	if (!pObjectDLLSetup)
	{
		FreeLibrary(hLibrary);
		return CB_NOTCLASSMODULE;
	}

	ClassBindModule* pModule = new ClassBindModule;
	if (!pModule)
	{
		FreeLibrary(hLibrary);
		return CB_NOTCLASSMODULE;
	}

	pModule->m_hModule = hLibrary;
	pModule->m_pClassDefs = reinterpret_cast<ObjectDLLSetupFn>(pObjectDLLSetup)(
		&pModule->m_nClassDefs, NULL, pVersion);
	if (*pVersion != SERVEROBJ_VERSION)
	{
		delete pModule;
		FreeLibrary(hLibrary);
		return CB_VERSIONMISMATCH;
	}

	if (pszSetup)
	{
		ClassModuleSetupFn pSetup =
			reinterpret_cast<ClassModuleSetupFn>(GetProcAddress(hLibrary, pszSetup));
		if (pSetup)
		{
			if (!pSetup(pszProjectDir))
			{
				delete pModule;
				goto loadFailed;
			}
		}
	}

	*phModule = pModule;
	return CB_NOERROR;

loadFailed:
	FreeLibrary(hLibrary);
	return CB_NOTCLASSMODULE;
}

void* cb_GetFunctionPointer(HCLASSMODULE hModule, const char* pszName)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (pModule && pModule->m_hModule)
		return reinterpret_cast<void*>(GetProcAddress(pModule->m_hModule, pszName));
	return NULL;
}

int cb_GetNumClassDefs(HCLASSMODULE hModule)
{
	return ((ClassBindModule*)hModule)->m_nClassDefs;
}

ClassDef** cb_GetClassDefs(HCLASSMODULE hModule)
{
	return ((ClassBindModule*)hModule)->m_pClassDefs;
}

ClassDef* cb_IsClassFlagSet(HCLASSMODULE, ClassDef* pClass, const uint32 nClassFlag)
{
	while (pClass)
	{
		if (pClass->m_ClassFlags & nClassFlag)
			return pClass;
		pClass = pClass->m_ParentClass;
	}
	return NULL;
}
#ifdef DIRECTEDITOR_BUILD
uint32 cb_GetNumCommandDefs(HCLASSMODULE hModule)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return 0;

	if (!pModule->m_nCommandDefs && pModule->m_hModule)
	{
		DEditGetCommandDefsFn pGetDefs = (DEditGetCommandDefsFn)GetProcAddress(pModule->m_hModule, "DEditGetCommandDefs");
		if (pGetDefs)
			pGetDefs(NULL, &pModule->m_nCommandDefs);
	}

	return pModule->m_nCommandDefs;
}

uint32 cb_GetNumCommandClassDefs(HCLASSMODULE hModule)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return 0;

	if (!pModule->m_nCommandClassDefs && pModule->m_hModule)
	{
		DEditGetCommandClassDefsFn pGetDefs = (DEditGetCommandClassDefsFn)GetProcAddress(pModule->m_hModule, "DEditGetCommandClassDefs");
		if (pGetDefs)
			pGetDefs(NULL, &pModule->m_nCommandClassDefs);
	}

	return pModule->m_nCommandClassDefs;
}
#endif
void cb_UnloadModule(HCLASSMODULE hModule, const char* pszTeardown)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return;

	if (pszTeardown)
	{
		ClassModuleTeardownFn pTeardown =
			reinterpret_cast<ClassModuleTeardownFn>(cb_GetFunctionPointer(hModule, pszTeardown));
		if (pTeardown)
			pTeardown();
	}

	if (pModule->m_pCommandDefs)
		delete[] pModule->m_pCommandDefs;
	if (pModule->m_pCommandClassDefs)
	{
		for (uint32 i = 0; i < pModule->m_nCommandClassDefs; ++i)
		{
			if (pModule->m_pCommandClassDefs[i].m_pMsgDefs)
				delete[] pModule->m_pCommandClassDefs[i].m_pMsgDefs;
		}
		delete[] pModule->m_pCommandClassDefs;
	}
	FreeLibrary(pModule->m_hModule);
	delete pModule;
}

ClassDef* cb_FindClass(HCLASSMODULE hModule, const char* pClassName)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	for (int i = 0; i < pModule->m_nClassDefs; ++i)
	{
		const char* pszName = pModule->m_pClassDefs[i]->m_ClassName;
		if (LTStrEquals(pszName, pClassName))
			return pModule->m_pClassDefs[i];
	}
	return NULL;
}

PropDef* cb_FindVarFull(HCLASSMODULE hModule, ClassDef* pClass, const char* pVarName)
{
	while (pClass)
	{
		for (uint32 i = 0; i < pClass->m_nProps; i++)
		{
			const char* pszName = pClass->m_Props[i].m_PropName;
			if (LTStrEquals(pszName, pVarName))
				return &pClass->m_Props[i];
		}

		pClass = pClass->m_ParentClass;
	}

	return NULL;
}

bool cb_IsChildClass(HCLASSMODULE hModule, const char* pChildName, const char* pParentName)
{
	ClassDef* pClassDef = cb_FindClass(hModule, pChildName);

	// Walk up the heirarchy looking for the parent name
	while (pClassDef)
	{
		// Did we find the parent?
		const char* pszName = pClassDef->m_ClassName;
		if (LTStrEquals(pszName, pParentName))
			return true;

		// Go up the heirarchy
		pClassDef = pClassDef->m_ParentClass;
	}

	// We didn't find the parent...
	return false;
}
#ifdef DIRECTEDITOR_BUILD
ICommandDef* cb_GetCommandDefs(HCLASSMODULE hModule)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return NULL;

	if (!pModule->m_pCommandDefs && pModule->m_hModule)
	{
		DEditGetCommandDefsFn pGetDefs = (DEditGetCommandDefsFn)GetProcAddress(pModule->m_hModule, "DEditGetCommandDefs");
		if (pGetDefs)
		{
			cb_GetNumCommandDefs(hModule);
			if (pModule->m_nCommandDefs > 0)
			{
				pModule->m_pCommandDefs = new ICommandDef[pModule->m_nCommandDefs];
				if (pModule->m_pCommandDefs)
					pGetDefs(pModule->m_pCommandDefs, NULL);
			}
		}
	}

	return pModule->m_pCommandDefs;
}













































ICommandClassDef* cb_GetCommandClassDefs(HCLASSMODULE hModule)
{
	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return NULL;

	if (!pModule->m_pCommandClassDefs && (cb_GetNumCommandClassDefs(hModule) > 0) && pModule->m_hModule)
	{
		DEditGetCommandClassDefsFn pGetDefs = (DEditGetCommandClassDefsFn)GetProcAddress(pModule->m_hModule, "DEditGetCommandClassDefs");
		if (pGetDefs)
		{
			pModule->m_pCommandClassDefs = new ICommandClassDef[pModule->m_nCommandClassDefs];
			if (pModule->m_pCommandClassDefs)
				pGetDefs(pModule->m_pCommandClassDefs, NULL);

			// Get the messages of all classes
			for (uint32 i = 0; i < pModule->m_nCommandClassDefs; i++)
			{
				ICommandClassDef* pClass = &pModule->m_pCommandClassDefs[i];
				LTASSERT(pClass, "Invalid command class definition");
				if (!pClass)
					continue;

				cb_GetClassMessages(hModule, pClass->m_pszName);
			}
		}
	}

	return pModule->m_pCommandClassDefs;
}





uint32 cb_GetNumClassMessages(HCLASSMODULE hModule, const char* pszClassName)
{
	if (!pszClassName || !pszClassName[0])
		return 0;

	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return 0;

	if (!pModule->m_pCommandClassDefs)
	{
		cb_GetCommandClassDefs(hModule);
		LTASSERT(pModule->m_pCommandClassDefs, "Unable to retrieve command class definitions!");
		if (!pModule->m_pCommandClassDefs)
			return 0;
	}
	for (uint32 i = 0; i < pModule->m_nCommandClassDefs; i++)
	{
		ICommandClassDef* pClass = &pModule->m_pCommandClassDefs[i];
		LTASSERT(pClass, "Invalid command class definition");
		if (!pClass)
			continue;

		const char* pszName = pClass->m_pszName;
		if (LTStrIEquals(pszName, pszClassName))
		{
			if (!pClass->m_nNumMsgs)
			{
				DEditGetClassMessageDefsFn pGetDefs = (DEditGetClassMessageDefsFn)cb_GetFunctionPointer(hModule, "DEditGetClassMessageDefs");
				if (pGetDefs)
					pGetDefs(pClass->m_pszName, NULL, &pClass->m_nNumMsgs);
			}

			return pClass->m_nNumMsgs;
		}
	}

	return 0;
}



ICommandMessageDef* cb_GetClassMessages(HCLASSMODULE hModule, const char* pszClassName)
{
	if (!pszClassName || !pszClassName[0])
		return NULL;

	ClassBindModule* pModule = static_cast<ClassBindModule*>(hModule);
	if (!pModule)
		return NULL;

	if (!pModule->m_pCommandClassDefs)
	{
		cb_GetCommandClassDefs(hModule);
		LTASSERT(pModule->m_pCommandClassDefs, "Unable to retrieve command class definitions!");
		if (!pModule->m_pCommandClassDefs)
			return NULL;
	}
	for (uint32 i = 0; i < pModule->m_nCommandClassDefs; i++)
	{
		ICommandClassDef* pClass = &pModule->m_pCommandClassDefs[i];
		LTASSERT(pClass, "Invalid command class definition");
		if (!pClass)
			continue;

		const char* pszName = pClass->m_pszName;
		if (LTStrIEquals(pszName, pszClassName))
		{
			if (!pClass->m_pMsgDefs)
			{
				cb_GetNumClassMessages(hModule, pClass->m_pszName);
				if (pClass->m_nNumMsgs > 0)
				{
					DEditGetClassMessageDefsFn pGetDefs = (DEditGetClassMessageDefsFn)cb_GetFunctionPointer(hModule, "DEditGetClassMessageDefs");
					if (pGetDefs)
					{
						pClass->m_pMsgDefs = new ICommandMessageDef[pClass->m_nNumMsgs];
						if (pClass->m_pMsgDefs)
							pGetDefs(pClass->m_pszName, pClass->m_pMsgDefs, NULL);
					}
				}
			}

			return pClass->m_pMsgDefs;
		}
	}

	return NULL;
}
#endif
