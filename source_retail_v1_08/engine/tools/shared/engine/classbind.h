
// The ClassBind module just loads up an object module with classes,
// and gets a list of the classes that it supports.

#ifndef __CLASSBIND_H__
#define __CLASSBIND_H__

    #ifndef __LTSERVEROBJ_H__
	#include "ltserverobj.h"
    #endif

	
	typedef void* HCLASSMODULE;


	#define CB_NOERROR			-1
	#define CB_CANTFINDMODULE	0
	#define CB_NOTCLASSMODULE	1
	#define CB_VERSIONMISMATCH	2



	// Returns a CB_ status. version is set if it returns CB_VERSIONMISMATCH.
	// pSetupFn is called with pProjectDir after the module was loaded.
	int			cb_LoadModule(const char *pModuleName, HCLASSMODULE *phModule, int *version, const char *pSetupFn, const char *pProjectDir);
	void		cb_UnloadModule(HCLASSMODULE hModule, const char *pTeardownFn);
	void*		cb_GetFunctionPointer(HCLASSMODULE hModule, const char *pName);

	int			cb_GetNumClassDefs(HCLASSMODULE hModule);
	ClassDef**	cb_GetClassDefs(HCLASSMODULE hModule);

	// Helpers..
	ClassDef*	cb_FindClass(HCLASSMODULE hModule, const char *pClassName);
	PropDef*	cb_FindVarFull(HCLASSMODULE hModule, ClassDef *pClass, const char *pVarName);
	ClassDef *	cb_IsClassFlagSet( HCLASSMODULE hModule, ClassDef *pClass, const uint32 dwClassFlag );
	bool		cb_IsChildClass( HCLASSMODULE hModule, const char *pChildName, const char *pParentName );

#ifdef DIRECTEDITOR_BUILD
	// The commands of the game module, its classes that take messages, and the messages of a class. They are read when they are needed first.
	uint32		cb_GetNumCommandDefs(HCLASSMODULE hModule);
	ICommandDef*	cb_GetCommandDefs(HCLASSMODULE hModule);
	uint32		cb_GetNumCommandClassDefs(HCLASSMODULE hModule);
	ICommandClassDef*	cb_GetCommandClassDefs(HCLASSMODULE hModule);
	uint32		cb_GetNumClassMessages(HCLASSMODULE hModule, const char* pszClassName);
	ICommandMessageDef*	cb_GetClassMessages(HCLASSMODULE hModule, const char* pszClassName);
#endif

#endif  // __CLASSBIND_H__

