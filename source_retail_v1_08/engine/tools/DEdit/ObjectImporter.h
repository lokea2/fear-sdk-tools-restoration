//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
// ObjectImporter.h: interface for the CObjectImporter class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_OBJECTIMPORTER_H__7D7E6313_E0C2_11D2_BE0B_0060971BDC6D__INCLUDED_)
#define AFX_OBJECTIMPORTER_H__7D7E6313_E0C2_11D2_BE0B_0060971BDC6D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "proplist.h"

class CWorldNode;
class CRegionDoc;

// Imports the properties of objects from an INI file. Each section of the file is an object, the
// name of the section has the format of <name>___<type>, and the keys are the names of the properties.
class CObjectImporter  
{
public:
	CObjectImporter();
	virtual ~CObjectImporter();

	// Imports the objects of the file into the document. If bUpdateOnly is false the user can
	// select if the existing objects are updated or if new ones are created.
	bool			Import(CRegionDoc *pDoc, const char *pszFilename, bool bUpdateOnly);

protected:
	bool		ImportObjects(CRegionDoc *pDoc, bool bUpdateOnly);

	// Updates the properties of the objects that are in the level
	void		UpdateObjects(CRegionDoc *pDoc);

	// Adds new objects to the level
	void		AddObjects(CRegionDoc *pDoc);

	// Parses the name_type string into separate strings
	bool		ParseNameAndType(const char *pszNameAndType, CString &sName, CString &sType);

	// Updates the properties of the object from the section of the file
	bool		UpdateObjectProperties(CWorldNode *pObject, const char *pszSection);

	// Updates the various properties from the file
	bool		UpdateStringProperty	(CStringProp	*pStringProp,	const char *pszSection);
	bool		UpdateRealProperty		(CRealProp		*pRealProp,		const char *pszSection);
	bool		UpdateBoolProperty		(CBoolProp		*pBoolProp,		const char *pszSection);
	bool		UpdateCommandProperty	(CCommandProp	*pCommandProp,	const char *pszSection);
	bool		UpdateStringIDProperty	(CStringIDProp	*pStringIDProp,	const char *pszSection);
	bool		UpdateVectorProperty	(CVectorProp	*pVectorProp,	const char *pszSection);
	bool		UpdateColorProperty		(CColorProp		*pColorProp,	const char *pszSection);
	bool		UpdateRotationProperty	(CRotationProp	*pRotationProp,	const char *pszSection);

	// Converts a string in the form of <x,y,z> to a vector
	LTVector	ParseVector(const char *pszVector);

protected:
	CStringArray		m_tagArray;			// The names of the sections of the file
	CString				m_sFilename;		// The file that the objects are imported from
};

#endif // !defined(AFX_OBJECTIMPORTER_H__7D7E6313_E0C2_11D2_BE0B_0060971BDC6D__INCLUDED_)
