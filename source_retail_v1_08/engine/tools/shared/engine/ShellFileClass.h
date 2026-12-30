// ShellFileClass.h: registers the file types of the tools with the shell
//
//////////////////////////////////////////////////////////////////////

#ifndef __SHELLFILECLASS_H__
#define __SHELLFILECLASS_H__

class CShellFileClass
{
public:

	enum EFlags
	{
		eFlag_Overwrite	= 0x1,
		eFlag_DefaultVerb	= 0x2,
		eFlag_ExtendedVerb	= 0x4
	};

	//builds a program ID out of its parts: Program.Component.Version
	static bool		BuildProgID(LPTSTR szProgID, uint32 nBufferSize, LPCTSTR szComponent, uint32 nVersion, LPCTSTR szProgram);

	//registers the program ID of a file type. The icon and the texts are resources of this module
	static bool		RegisterClass(LPCTSTR szProgID, LPCTSTR szDescription, uint32 nFlags, DWORD dwEditFlags,
								  WORD nIconID, WORD nFriendlyTypeNameID, WORD nInfoTipID);

	//registers a command for the files of a program ID
	static bool		RegisterVerb(LPCTSTR szProgID, uint32 nFlags, LPCTSTR szArguments, LPCTSTR szVerb,
								 LPCTSTR szDescription, LPCTSTR szApplication);

	//the same, but it also passes flags to the application
	static bool		RegisterVerbWithFlags(LPCTSTR szProgID, uint32 nFlags, LPCTSTR szArguments, LPCTSTR szFlags, LPCTSTR szVerb,
										  LPCTSTR szDescription, LPCTSTR szApplication);

	//makes the files with this extension use the program ID
	static bool		AssociateExtension(LPCTSTR szProgID, LPCTSTR szExtensionWithDot, uint32 nFlags);
};

#endif  // __SHELLFILECLASS_H__
