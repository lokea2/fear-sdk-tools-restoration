//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : EditProjectMgr.h
//
//	PURPOSE	  : Defines the CEditProjectMgr class, derived from
//              CProjectMgr .. it adds on tracking of different
//              file types, classified into worlds and sprites and stuff.
//
//	CREATED	  : December 16 1996
//
//
//------------------------------------------------------------------

#ifndef __EDITPROJECTMGR_H__
	#define __EDITPROJECTMGR_H__


	// Includes....
	#include "dibmgr.h"
	#include "proplist.h"
	#include "classbind.h"
	#include "d_filemgr.h"
	#include "projectdirinfo.h"
	#include "iltinstream.h"
	#include "iltoutstream.h"
	
	#define CLASSFILENAME_LEN			40

	class CClass;



	class CProjectClass
	{
		public:

										~CProjectClass();
			
			ClassDef					*m_pClass;
			CMoArray<CProjectClass*>	m_Children;
			
			// The props from BuildClassDefPropList.
			CMoArray<PropDef*>			m_Props;

	};

	class CEditProjectMgr
	{
		public:

										CEditProjectMgr();
										~CEditProjectMgr();


			// Call when a new project is being opened.
			bool						OnOpenProject(const char *pDir, const char *pProjectFile);
			void						Term();
			
			
			// Load and save any other info...
			void						LoadProjectFile( ILTInStream &file );
			void						SaveProjectFile( ILTOutStream &file );

			// Find a class definition..
			ClassDef*					FindClassDef(const char *pName);
			
			PropDef*					FindPropInList(CMoArray<PropDef*> &propList, const char *pPropName, uint32 *pIndex=NULL);

			// These functions are ALWAYS used when setting up an object's properties.
			// These functions take property overriding and flags into account to build
			// the final property list.
			void						RecurseAndBuildClassDefPropList(
				CProjectClass *pProjectClass);

			void						BuildClassDefPropList(
				ClassDef *pClass, 
				CMoArray<PropDef*> &propList);

			// Fast access to the results from BuildClassDefPropList. Use this whenever
			// possible.
			CMoArray<PropDef*>*			GetClassDefProps(
				ClassDef *pClass);

			CProjectClass*				FindClassInTree( const char *pName );
			CProjectClass*				RecurseAndFindClass( CMoArray<CProjectClass*> &classes, const char *pName );

			// Fills sDestBaseClass in with the base class of sClassName.  FALSE is returned if
			// sClassName could not be found.
			BOOL						GetBaseClassName(CString sClassName, CString &sDestBaseClass);

		// Accessors.
		public:

			CDibMgr*					GetDibMgr()					{ return &m_DibMgr; }

			CMoArray<CProjectClass*>&	GetClasses()				{ return m_Classes; }
		

			CString						GetBaseProjectDir()			{ return m_BaseProjectDir; }

		private:

			// Loads the object module that is named in the project
			bool						LoadClasses();
			bool						LoadBinaries();
			void						UnloadBinaries();

			bool						MakeClassTree();
			bool						InitSourceControl();
			CProjectClass*				FindClassInArray(ClassDef *pClass, CMoArray<CProjectClass*> *pArray);


		public:

			CDibMgr						m_DibMgr;
			DFILEMGR					m_hFileMgr;

			// The directories, binaries and launch settings of the project.
			CProjectDirInfo				m_DirInfo;


			// Class stuff.
			CMoArray<CProjectClass*>	m_Classes;

			// This is the ClassDef list, copied from the object DLL (the object DLL
			// is closed after copying the classdef list over).
			ClassDef					*m_ClassDefs;
			uint32						m_nClassDefs;

			CString						m_BaseProjectDir;

			HCLASSMODULE				m_hModule;

	};


#endif  // __EDITPROJECTMGR_H__
